// Characterization tests for engine/hcImageFITS — a floating-point image backed by a FITS file (CFITSIO), with
// its header keys, statistics, rescaling (FreeImage), the sine-latitude regridding and the FFT (FFTW). Written
// before the refactoring, against the code as it was (refactor/units/engine/hcImageFITS/plan.md). Where that
// behaviour was a bug, the test describes the correct behaviour and names the bug's id (FT1–FT14, the plan and
// refactor/BUGS.md): all fixed, but FT10, which the test showed not to be one. The last construction tests
// pin the contract the refactoring gave the class: the file moves with the image, never with a copy.
//
// The files are temporary FITS files, written by save() or by CFITSIO directly. Three CFITSIO calls have a
// seam: the test binary defines them, keeps CFITSIO's contract (a call made with an error pending does
// nothing), fails them on request and otherwise forwards to the library — the only way to reach the retry
// and error paths of load() and writeKeyString().

#include <gtest/gtest.h>

#include "engine/hcImageFITS.h"

#include <dlfcn.h>

#include <cmath>
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <iterator>
#include <string>
#include <type_traits>
#include <unistd.h>
#include <utility>
#include <vector>

//------------------------------------------------------------------------------------------------------------
// the seam

namespace seam {
int failOpens		= 0;	// the next n fits_open_file calls fail
int opens			= 0;	// fits_open_file calls that reached the seam with no error pending
int failSizeReads	= 0;	// the next n fits_read_keys_lng calls fail
int failKeyUpdates	= 0;	// the next n fits_update_key calls fail
}

extern "C" int ffopentest(int soname, fitsfile **fptr, const char *filename, int iomode, int *status)
{
	if (*status > 0)
		return *status;
	++seam::opens;
	if (seam::failOpens > 0)
	{
		--seam::failOpens;
		return *status = FILE_NOT_OPENED;
	}
	using Fn = int (*)(int, fitsfile **, const char *, int, int *);
	static const auto real = reinterpret_cast<Fn>(dlsym(RTLD_NEXT, "ffopentest"));
	return real(soname, fptr, filename, iomode, status);
}

extern "C" int ffgknj(fitsfile *fptr, const char *keyname, int nstart, int nmax, long *value, int *nfound, int *status)
{
	if (*status > 0)
		return *status;
	if (seam::failSizeReads > 0)
	{
		--seam::failSizeReads;
		return *status = KEY_NO_EXIST;
	}
	using Fn = int (*)(fitsfile *, const char *, int, int, long *, int *, int *);
	static const auto real = reinterpret_cast<Fn>(dlsym(RTLD_NEXT, "ffgknj"));
	return real(fptr, keyname, nstart, nmax, value, nfound, status);
}

extern "C" int ffuky(fitsfile *fptr, int datatype, const char *keyname, void *value, const char *comm, int *status)
{
	if (*status > 0)
		return *status;
	if (seam::failKeyUpdates > 0)
	{
		--seam::failKeyUpdates;
		return *status = BAD_KEYCHAR;
	}
	using Fn = int (*)(fitsfile *, int, const char *, void *, const char *, int *);
	static const auto real = reinterpret_cast<Fn>(dlsym(RTLD_NEXT, "ffuky"));
	return real(fptr, datatype, keyname, value, comm, status);
}

namespace {

std::filesystem::path tempFile(const std::string &name)
{
	return std::filesystem::temp_directory_path() / ("hyperpac_test_hcImageFITS_" + std::to_string(getpid()) + "_" + name);
}

// a temporary file, removed when the test ends
struct TempFile
{
	std::filesystem::path path;
	explicit TempFile(const std::string &name) : path(tempFile(name)) { std::filesystem::remove(path); }
	~TempFile() { std::filesystem::remove(path); }
	[[nodiscard]] std::string str() const { return path.string(); }
};

// a FITS file written by CFITSIO itself: naxes.size() axes, the values in FITS order (first axis fastest)
void writeFits(const std::filesystem::path &path, std::vector<long> naxes, std::vector<double> values)
{
	int status = 0;
	fitsfile *file = nullptr;
	fits_create_file(&file, path.string().c_str(), &status);
	fits_create_img(file, DOUBLE_IMG, static_cast<int>(naxes.size()), naxes.data(), &status);
	fits_write_img(file, TDOUBLE, 1, static_cast<LONGLONG>(values.size()), values.data(), &status);
	fits_close_file(file, &status);
	ASSERT_EQ(status, 0) << "writing the test file";
}

struct FitsContent
{
	int bitpix = 0;
	std::vector<long> naxes;
	std::vector<double> values;
};

// what a FITS file holds, read by CFITSIO itself
FitsContent readFits(const std::filesystem::path &path)
{
	FitsContent content;
	int status = 0, naxis = 0;
	fitsfile *file = nullptr;
	fits_open_file(&file, path.string().c_str(), READONLY, &status);
	fits_get_img_type(file, &content.bitpix, &status);
	fits_get_img_dim(file, &naxis, &status);
	content.naxes.resize(static_cast<size_t>(naxis));
	fits_get_img_size(file, naxis, content.naxes.data(), &status);
	long count = 1;
	for (long n : content.naxes)
		count *= n;
	content.values.resize(static_cast<size_t>(count));
	int anynull = 0;
	fits_read_img(file, TDOUBLE, 1, count, nullptr, content.values.data(), &anynull, &status);
	fits_close_file(file, &status);
	EXPECT_EQ(status, 0) << "reading " << path;
	return content;
}

// the file descriptors this process has open: one per open FITS file
long openFiles()
{
	return std::distance(std::filesystem::directory_iterator("/proc/self/fd"), std::filesystem::directory_iterator{});
}

// a w×h image whose pixel (x, y) is x + 10 y + 0.5 — exactly representable as float
hcImageFITS ramp(uint w, uint h)
{
	hcImageFITS img(w, h);
	for (uint x = 0; x < w; ++x)
		for (uint y = 0; y < h; ++y)
			img(x, y) = x + 10.0 * y + 0.5;
	return img;
}

// 0, -1, 1e-20 (the files' "no data" value) and 1 … 10 in one row
hcImageFITS statisticsSample()
{
	const std::vector<hcFloat> values = {0.0, -1.0, 1e-20, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10};
	hcImageFITS img(static_cast<uint>(values.size()), 1);
	for (uint x = 0; x < img.width; ++x)
		img(x, 0) = values[x];
	return img;
}

}	// namespace

//------------------------------------------------------------------------------------------------------------
// construction, files, keys

TEST(hcImageFITS, ADefaultImageHasNoFile)
{
	hcImageFITS img;
	EXPECT_EQ(img.width, 0u);
	EXPECT_EQ(img.height, 0u);
	EXPECT_TRUE(img.filename.empty());

	hcFloat value = 0;
	std::string text = "untouched";
	EXPECT_FALSE(img.readKeyFloat("GAIN", value));
	EXPECT_FALSE(img.readKeyString("OBSERVER", text));
	EXPECT_EQ(text, "")									<< "cleared before failing";
	EXPECT_FALSE(img.writeKeyFloat("GAIN", "", 1.0));
	EXPECT_FALSE(img.writeKeyString("OBSERVER", "", "x"));
	EXPECT_FALSE(img.writeKeyComment("x"));
	EXPECT_FALSE(img.dumpAllKeys());
}

TEST(hcImageFITS, ASizedImageIsZeroed)
{
	const hcImageFITS img(3, 2);
	EXPECT_EQ(img.width, 3u);
	EXPECT_EQ(img.height, 2u);
	for (uint x = 0; x < 3; ++x)
		for (uint y = 0; y < 2; ++y)
			EXPECT_EQ(img.content(x, y), 0.0);
}

TEST(hcImageFITS, SavingWritesASinglePrecisionImageRowByRow)
{
	TempFile file("save.fits");
	hcImageFITS img = ramp(3, 2);
	ASSERT_TRUE(img.save(file.str()));

	const FitsContent content = readFits(file.path);
	EXPECT_EQ(content.bitpix, FLOAT_IMG);
	EXPECT_EQ(content.naxes, (std::vector<long>{3, 2}))	<< "NAXIS1 is the width";
	EXPECT_EQ(content.values, (std::vector<double>{0.5, 1.5, 2.5, 10.5, 11.5, 12.5}))	<< "row y = 0 first";
}

TEST(hcImageFITS, SavingReopensTheFile)
{
	TempFile file("reopen.fits");
	hcImageFITS img(2, 1);
	img(0, 0) = 0.1;
	ASSERT_TRUE(img.save(file.str()));
	EXPECT_EQ(img.filename, file.str());
	EXPECT_EQ(img.content(0, 0), static_cast<hcFloat>(0.1f))	<< "read back: single precision";
	EXPECT_TRUE(img.writeKeyFloat("GAIN", "", 2.0))		<< "the file is open for its keys";
}

TEST(hcImageFITS, LoadingReadsAFileCfitsioWrote)
{
	TempFile file("cfitsio.fits");
	writeFits(file.path, {4, 3}, {0, 1, 2, 3, 10, 11, 12, 13, 20.25, 21, 22, 23});

	const hcImageFITS img(file.str());
	ASSERT_EQ(img.width, 4u);
	ASSERT_EQ(img.height, 3u);
	EXPECT_EQ(img.filename, file.str());
	EXPECT_EQ(img.content(3, 0), 3.0);
	EXPECT_EQ(img.content(0, 2), 20.25);
	EXPECT_EQ(img.content(3, 2), 23.0);
}

TEST(hcImageFITS, LoadingACubeReadsItsFirstPlane)
{
	TempFile file("cube.fits");
	writeFits(file.path, {2, 2, 2}, {1, 2, 3, 4, 5, 6, 7, 8});

	const hcImageFITS img(file.str());
	ASSERT_EQ(img.width, 2u);
	ASSERT_EQ(img.height, 2u);
	EXPECT_EQ(img.content(1, 1), 4.0);
}

TEST(hcImageFITS, KeysAreWrittenAndReadBack)
{
	TempFile file("keys.fits");
	{
		hcImageFITS img(2, 2);
		ASSERT_TRUE(img.save(file.str()));
		EXPECT_TRUE(img.writeKeyFloat("GAIN", "detector gain", 2.5));
		EXPECT_TRUE(img.writeKeyString("OBSERVER", "who", "hyperpac"));
		EXPECT_TRUE(img.writeKeyComment("written by the test"));

		hcFloat gain = 0;
		std::string observer;
		EXPECT_TRUE(img.readKeyFloat("GAIN", gain));
		EXPECT_DOUBLE_EQ(gain, 2.5);
		EXPECT_TRUE(img.readKeyString("OBSERVER", observer));
		EXPECT_EQ(observer, "hyperpac");
		EXPECT_TRUE(img.dumpAllKeys());
	}

	hcImageFITS reopened(file.str());
	hcFloat gain = 0;
	std::string observer;
	EXPECT_TRUE(reopened.readKeyFloat("GAIN", gain))	<< "the keys are in the file";
	EXPECT_DOUBLE_EQ(gain, 2.5);
	EXPECT_TRUE(reopened.readKeyString("OBSERVER", observer));
	EXPECT_EQ(observer, "hyperpac");
}

TEST(hcImageFITS, SavingAgainUnderTheSameNameKeepsTheKeys)
{
	TempFile file("resave.fits");
	hcImageFITS img(2, 1);
	ASSERT_TRUE(img.save(file.str()));
	ASSERT_TRUE(img.writeKeyFloat("GAIN", "", 3.0));

	img(1, 0) = 7.0;
	ASSERT_TRUE(img.save(file.str()));
	EXPECT_EQ(readFits(file.path).values, (std::vector<double>{0.0, 7.0}));
	hcFloat gain = 0;
	EXPECT_TRUE(img.readKeyFloat("GAIN", gain))			<< "written into the open file, not a new one";
	EXPECT_DOUBLE_EQ(gain, 3.0);
}

TEST(hcImageFITS, ReadingAMissingFloatKeyFails)
{
	TempFile file("nokey.fits");
	hcImageFITS img(1, 1);
	ASSERT_TRUE(img.save(file.str()));
	hcFloat value = 0;
	EXPECT_FALSE(img.readKeyFloat("NOSUCHKY", value));
}

TEST(hcImageFITS, ReadingAMissingStringKeyGivesNothing)
{
	// the key buffer is never initialised here, but CFITSIO empties it even when the key is missing (FT10,
	// dismissed: this passes on the unchanged code, plain and under ASan, whose allocator fills with 0xbe)
	TempFile file("nostring.fits");
	hcImageFITS img(1, 1);
	ASSERT_TRUE(img.save(file.str()));
	std::string value = "untouched";
	EXPECT_FALSE(img.readKeyString("NOSUCHKY", value));
	EXPECT_EQ(value, "");
}

TEST(hcImageFITS, ACopyHasThePixelsButNotTheFile)
{
	TempFile file("copy.fits");
	hcImageFITS original = ramp(2, 2);
	ASSERT_TRUE(original.save(file.str()));

	hcImageFITS copy(original);
	hcImageFITS assigned;
	assigned = original;
	for (const hcImageFITS *img : std::initializer_list<const hcImageFITS *>{&copy, &assigned})
	{
		EXPECT_EQ(img->width, 2u);
		EXPECT_EQ(img->content(1, 1), 11.5);
		EXPECT_TRUE(img->filename.empty());
	}
	EXPECT_FALSE(copy.writeKeyFloat("GAIN", "", 1.0))	<< "no file to write to";
	EXPECT_TRUE(original.writeKeyFloat("GAIN", "", 1.0))	<< "the original keeps its file";
}

TEST(hcImageFITS, ClearClosesTheFile)
{
	TempFile file("clear.fits");
	writeFits(file.path, {2, 1}, {1, 2});
	hcImageFITS img(file.str());
	const long open = openFiles();
	img.clear();
	EXPECT_EQ(openFiles(), open - 1);
	EXPECT_EQ(img.width, 2u)							<< "the pixels stay: it closes the file";
	EXPECT_FALSE(img.writeKeyFloat("GAIN", "", 1.0));
}

TEST(hcImageFITS, ClearForgetsTheFileName)
{
	// FT1: initNULL() wrote a NUL over the first character and kept the rest
	TempFile file("forget.fits");
	writeFits(file.path, {1, 1}, {1});
	hcImageFITS img(file.str());
	img.clear();
	EXPECT_EQ(img.filename, "");
}

TEST(hcImageFITS, AssigningOverAnOpenFileClosesIt)
{
	// FT2: the assignment dropped the file handle without closing it
	TempFile file("assign.fits");
	writeFits(file.path, {1, 1}, {1});
	hcImageFITS img(file.str());
	const long open = openFiles();
	img = hcImageFITS(2, 2);
	EXPECT_EQ(openFiles(), open - 1);
}

TEST(hcImageFITS, SavingUnderANewNameClosesTheOldFile)
{
	// FT8: the new file's handle overwrote the open one's
	TempFile first("first.fits"), second("second.fits");
	hcImageFITS img(1, 1);
	ASSERT_TRUE(img.save(first.str()));
	const long open = openFiles();
	ASSERT_TRUE(img.save(second.str()));
	EXPECT_EQ(openFiles(), open)						<< "the first closed, the second open";
	EXPECT_EQ(img.filename, second.str());
}

// the contract: moves cannot throw and carry the open file; a file name does not convert to an image
static_assert(std::is_nothrow_move_constructible_v<hcImageFITS>);
static_assert(std::is_nothrow_move_assignable_v<hcImageFITS>);
static_assert(std::is_copy_constructible_v<hcImageFITS> && std::is_copy_assignable_v<hcImageFITS>);
static_assert(!std::is_convertible_v<std::string, hcImageFITS>, "the constructor from a file name is explicit");
static_assert(std::has_virtual_destructor_v<hcImageFITS>);

TEST(hcImageFITS, AMoveTakesTheOpenFile)
{
	TempFile file("move.fits");
	writeFits(file.path, {2, 1}, {1, 2});
	hcImageFITS img(file.str());
	const long open = openFiles();

	hcImageFITS moved(std::move(img));
	EXPECT_EQ(openFiles(), open)						<< "neither closed nor reopened";
	EXPECT_EQ(moved.filename, file.str());
	EXPECT_EQ(moved.content(1, 0), 2.0);
	EXPECT_TRUE(moved.writeKeyFloat("GAIN", "", 1.0))	<< "the moved image has the file";
	EXPECT_FALSE(img.writeKeyFloat("GAIN", "", 1.0))	<< "the source has none";	// NOLINT(bugprone-use-after-move)
	EXPECT_EQ(img.width, 0u);
}

TEST(hcImageFITS, AMoveAssignmentClosesTheTargetsFile)
{
	TempFile first("target.fits"), second("source.fits");
	writeFits(first.path, {1, 1}, {1});
	writeFits(second.path, {1, 1}, {2});
	hcImageFITS target(first.str()), source(second.str());
	const long open = openFiles();

	target = std::move(source);
	EXPECT_EQ(openFiles(), open - 1)					<< "the target's own file is closed";
	EXPECT_EQ(target.filename, second.str());
	EXPECT_EQ(target.content(0, 0), 2.0);
	EXPECT_TRUE(target.writeKeyFloat("GAIN", "", 1.0));
}

TEST(hcImageFITS, AssigningAnImageToItselfKeepsItsFile)
{
	TempFile file("self.fits");
	writeFits(file.path, {1, 1}, {3});
	hcImageFITS img(file.str());
	const hcImageFITS &alias = img;						// the alias keeps -Wself-assign quiet
	img = alias;
	EXPECT_EQ(img.filename, file.str());
	EXPECT_TRUE(img.writeKeyFloat("GAIN", "", 1.0));
	EXPECT_EQ(img.content(0, 0), 3.0);
}

TEST(hcImageFITS, LoadingAMissingFileFails)
{
	hcImageFITS img(1, 1);
	EXPECT_FALSE(img.load(tempFile("missing.fits").string()));
}

TEST(hcImageFITS, LoadingAFileThatIsNotFitsFails)
{
	// FT4: load() called exit(1)
	TempFile file("text.fits");
	std::ofstream(file.path) << "not a FITS file\n";
	hcImageFITS img = ramp(2, 1);
	EXPECT_FALSE(img.load(file.str()));
	EXPECT_EQ(img.width, 2u)							<< "left as it was";
	EXPECT_EQ(img.content(1, 0), 1.5);
	EXPECT_NO_FATAL_FAILURE(hcImageFITS{file.str()})	<< "and the constructor from a file name";
}

TEST(hcImageFITS, AOneDimensionalFileIsRejected)
{
	// FT6: NAXIS2 was not checked: the height was whatever the buffer held
	TempFile file("line.fits");
	writeFits(file.path, {5}, {1, 2, 3, 4, 5});
	hcImageFITS img = ramp(2, 1);
	EXPECT_FALSE(img.load(file.str()));
	EXPECT_EQ(img.width, 2u);
}

TEST(hcImageFITS, LoadingRetriesAFailedOpen)
{
	// FT3: the status was not reset between attempts, so CFITSIO ignored every retry
	TempFile file("retry.fits");
	writeFits(file.path, {1, 1}, {4});
	seam::opens		= 0;
	seam::failOpens	= 1;
	hcImageFITS img;
	EXPECT_TRUE(img.load(file.str()));
	EXPECT_EQ(seam::opens, 2);
	EXPECT_EQ(img.content(0, 0), 4.0);
}

TEST(hcImageFITS, LoadingRetriesWhenTheSizeCannotBeRead)
{
	// FT5: the retry called clear(), which locks the FITS mutex load() already holds: a deadlock
	TempFile file("resize.fits");
	writeFits(file.path, {1, 1}, {4});
	seam::failSizeReads = 1;
	hcImageFITS img;
	EXPECT_TRUE(img.load(file.str()));
	EXPECT_EQ(img.content(0, 0), 4.0);
}

TEST(hcImageFITS, AFailedSaveLeavesTheNextOneWorking)
{
	// FT7: save() returned with the FITS mutex locked, and the next FITS call hung
	TempFile file("after.fits");
	hcImageFITS img(1, 1);
	EXPECT_FALSE(img.save((tempFile("no_such_dir") / "x.fits").string()));
	EXPECT_TRUE(img.save(file.str()));
}

TEST(hcImageFITS, AFailedKeyWriteLeavesTheNextOneWorking)
{
	// FT9: writeKeyString() returned with the FITS mutex locked, and the next FITS call hung
	TempFile file("keyfail.fits");
	hcImageFITS img(1, 1);
	ASSERT_TRUE(img.save(file.str()));
	seam::failKeyUpdates = 1;
	EXPECT_FALSE(img.writeKeyString("OBSERVER", "", "x"));
	EXPECT_TRUE(img.writeKeyFloat("GAIN", "", 1.0));
}

//------------------------------------------------------------------------------------------------------------
// statistics

TEST(hcImageFITS, PercentilesAreOfThePositivePixels)
{
	const percentiles perc = statisticsSample().getPercentiles();
	EXPECT_EQ(perc.perc00(), 1.0)						<< "0, -1 and 1e-20 are not data";
	EXPECT_EQ(perc.perc25(), 3.0);
	EXPECT_EQ(perc.perc50(), 6.0);
	EXPECT_EQ(perc.perc90(), 10.0);
	EXPECT_EQ(perc.perc100(), 10.0);

	hcImageFITS img = statisticsSample();
	percentiles viaFunction;
	getPercentiles(img, viaFunction);
	EXPECT_EQ(viaFunction.perc50(), 6.0);
}

TEST(hcImageFITS, StatisticsCountTheNonZeroPixels)
{
	const ImageStatistics stats = statisticsSample().getImageStatistics();
	EXPECT_EQ(stats.numPixels, 12u)						<< "every pixel that is not 0, the negative one included";
	EXPECT_DOUBLE_EQ(stats.mean, 5.5)					<< "of the positive ones";
	EXPECT_DOUBLE_EQ(stats.stddev, std::sqrt(8.25));
	EXPECT_EQ(stats.perc.perc50(), 6.0);
}

TEST(hcImageFITS, MeanOfAnImageAndOfAnArray)
{
	hcFloat mean = 0, stddev = 0;
	getMean(statisticsSample(), mean, stddev);
	EXPECT_DOUBLE_EQ(mean, 5.5);
	EXPECT_DOUBLE_EQ(stddev, std::sqrt(8.25));

	std::vector<hcFloat> values = {0.0, -1.0, 1e-20, 2, 4};
	getMean(values.data(), static_cast<uint>(values.size()), mean, stddev);
	EXPECT_DOUBLE_EQ(mean, 3.0);
	EXPECT_DOUBLE_EQ(stddev, 1.0);
}

TEST(hcImageFITS, TheHistogramMaximumIsTheFullestBinsCentre)
{
	// FT11: the pixel at the 90th percentile was counted one past the last bin
	// ten pixels at 1, ten spread up to 10: the 90th percentile is 9.5, five bins of 1.9
	const std::vector<hcFloat> values = {1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 2.5, 3.5, 4.5, 5.5, 6.5, 7.5, 8.5, 9, 9.5, 10};
	hcImageFITS img(static_cast<uint>(values.size()), 1);
	for (uint x = 0; x < img.width; ++x)
		img(x, 0) = values[x];
	EXPECT_NEAR(img.getHistogramMaximum(5), 0.95, 1e-12);
}

TEST(hcImageFITS, NormalizingMapsTheRangeOntoZeroToOne)
{
	hcImageFITS img(3, 1);
	img(0, 0) = -2;
	img(1, 0) = 0;
	img(2, 0) = 2;
	img.normalize();
	EXPECT_DOUBLE_EQ(img(0, 0), 0.0);
	EXPECT_DOUBLE_EQ(img(1, 0), 0.5);
	EXPECT_DOUBLE_EQ(img(2, 0), 1.0);
}

TEST(hcImageFITS, CrosscorrelationWithItselfIsOne)
{
	const hcImageFITS img = ramp(4, 3);
	hcImageFITS negative(img);
	for (uint x = 0; x < 4; ++x)
		for (uint y = 0; y < 3; ++y)
			negative(x, y) = -negative(x, y);
	hcImageFITS self(img);
	EXPECT_NEAR(self.crosscor(img, 0, 0), 1.0, 1e-12);
	EXPECT_NEAR(self.crosscor(negative, 0, 0), -1.0, 1e-12);
}

//------------------------------------------------------------------------------------------------------------
// rescaling

TEST(hcImageFITS, RescalingKeepsAUniformImage)
{
	hcImageFITS img(8, 4);
	for (uint x = 0; x < 8; ++x)
		for (uint y = 0; y < 4; ++y)
			img(x, y) = 3.0;
	img.rescale(4, 2);
	ASSERT_EQ(img.width, 4u);
	ASSERT_EQ(img.height, 2u);
	for (uint x = 0; x < 4; ++x)
		for (uint y = 0; y < 2; ++y)
			EXPECT_NEAR(img(x, y), 3.0, 1e-5);

	hcImageFITS out;
	EXPECT_TRUE(rescaleImage(img, out, 16, 8));
	ASSERT_EQ(out.width, 16u);
	ASSERT_EQ(out.height, 8u);
	EXPECT_NEAR(out(15, 7), 3.0, 1e-5);
}

TEST(hcImageFITS, RegriddingInSineLatitudeKeepsAUniformImage)
{
	hcImageFITS in(20, 10);
	for (uint x = 0; x < 20; ++x)
		for (uint y = 0; y < 10; ++y)
			in(x, y) = 1.0;

	// the same grid, and coarser in both directions; each grid's outermost pixels end at the poles
	for (const auto &[w, h] : {std::pair{20u, 10u}, std::pair{10u, 5u}})
	{
		hcImageFITS out;
		ASSERT_TRUE(rescaleSinLatGrid(in, getMaxSinLat(10, 1.0), out, w, h, getMaxSinLat(h, 1.0)));
		ASSERT_EQ(out.width, w);
		ASSERT_EQ(out.height, h);
		for (uint x = 0; x < w; ++x)
			for (uint y = 0; y < h; ++y)
				EXPECT_NEAR(out(x, y), 1.0, 1e-9)			<< w << "x" << h << " at " << x << "," << y;
	}
}

TEST(hcImageFITS, RegriddingBeyondThePoleFails)
{
	hcImageFITS in(4, 4), out;
	EXPECT_FALSE(rescaleSinLatGrid(in, 0.9, out, 4, 4, 1.0))	<< "half a pixel above sin(latitude) 1";
}

TEST(hcImageFITS, RegriddingFinerInOneDirectionAndCoarserInTheOtherFails)
{
	// FT4: the two unfinished cases called exit(1)
	hcImageFITS in(10, 10), out;
	EXPECT_FALSE(rescaleSinLatGrid(in, 0.9, out, 5, 20, getMaxSinLat(20, 1.0)))	<< "finer in latitude, coarser in longitude";
	EXPECT_FALSE(rescaleSinLatGrid(in, 0.9, out, 20, 5, getMaxSinLat(5, 1.0)))	<< "coarser in latitude, finer in longitude";
}

//------------------------------------------------------------------------------------------------------------
// the Fourier transform

TEST(hcImageFITS, TheTransformOfAConstantIsItsSum)
{
	// FT13: FFTW's half spectrum was read with the stride of a full one
	hcImageFITS img(4, 3), real, imag;
	for (uint x = 0; x < 4; ++x)
		for (uint y = 0; y < 3; ++y)
			img(x, y) = 2.0;
	img.fft(real, imag);
	ASSERT_EQ(real.width, 4u);
	ASSERT_EQ(real.height, 3u);
	for (uint x = 0; x < 4; ++x)
		for (uint y = 0; y < 3; ++y)
		{
			EXPECT_NEAR(real(x, y), x == 0 && y == 0 ? 24.0 : 0.0, 1e-12)	<< x << "," << y;
			EXPECT_NEAR(imag(x, y), 0.0, 1e-12)							<< x << "," << y;
		}
}

TEST(hcImageFITS, TheTransformOfACosineAlongXHasTwoPeaks)
{
	// FT13: FFTW's half spectrum was read with the stride of a full one
	hcImageFITS img(4, 2), real, imag;
	for (uint x = 0; x < 4; ++x)
		for (uint y = 0; y < 2; ++y)
			img(x, y) = std::cos(2 * M_PI * x / 4.0);
	img.fft(real, imag);
	for (uint x = 0; x < 4; ++x)
		for (uint y = 0; y < 2; ++y)
			EXPECT_NEAR(real(x, y), (x == 1 || x == 3) && y == 0 ? 4.0 : 0.0, 1e-12)	<< x << "," << y;
}

TEST(hcImageFITS, TheInverseTransformGivesTheImageBack)
{
	// FT13: FFTW's half spectrum was read with the stride of a full one
	for (const auto &[w, h] : {std::pair{4u, 4u}, std::pair{4u, 3u}, std::pair{5u, 2u}})
	{
		const hcImageFITS img = ramp(w, h);
		hcImageFITS copy(img), real, imag, back;
		copy.fft(real, imag);
		ASSERT_TRUE(back.fft_inv(real, imag));
		for (uint x = 0; x < w; ++x)
			for (uint y = 0; y < h; ++y)
				EXPECT_NEAR(back(x, y), img.content(x, y), 1e-9)	<< w << "x" << h << " at " << x << "," << y;
	}
}

TEST(hcImageFITS, TheTransformIsTheDiscreteFourierTransform)
{
	// FT13: odd sizes, so that the half FFTW does not store (height 3: row 2) is checked against the sum
	for (const auto &[w, h] : {std::pair{3u, 3u}, std::pair{2u, 5u}})
	{
		hcImageFITS img = ramp(w, h), real, imag;
		img(0, h - 1) = -4.0;								// not symmetric
		img.fft(real, imag);
		for (uint kx = 0; kx < w; ++kx)
			for (uint ky = 0; ky < h; ++ky)
			{
				double re = 0, im = 0;
				for (uint x = 0; x < w; ++x)
					for (uint y = 0; y < h; ++y)
					{
						const double phase = -2 * M_PI * (static_cast<double>(kx * x) / w + static_cast<double>(ky * y) / h);
						re += img.content(x, y) * std::cos(phase);
						im += img.content(x, y) * std::sin(phase);
					}
				EXPECT_NEAR(real(kx, ky), re, 1e-9)			<< w << "x" << h << " at " << kx << "," << ky;
				EXPECT_NEAR(imag(kx, ky), im, 1e-9)			<< w << "x" << h << " at " << kx << "," << ky;
			}
	}
}

TEST(hcImageFITS, TheInverseTransformInvertsTheDiscreteFourierTransform)
{
	// FT13: a spectrum summed here, not one from fft(): the round trip above cancels a shared layout error
	for (const auto &[w, h] : {std::pair{3u, 3u}, std::pair{2u, 5u}})
	{
		hcImageFITS img = ramp(w, h), real(w, h), imag(w, h), back;
		img(0, h - 1) = -4.0;
		for (uint kx = 0; kx < w; ++kx)
			for (uint ky = 0; ky < h; ++ky)
				for (uint x = 0; x < w; ++x)
					for (uint y = 0; y < h; ++y)
					{
						const double phase = -2 * M_PI * (static_cast<double>(kx * x) / w + static_cast<double>(ky * y) / h);
						real(kx, ky) += img.content(x, y) * std::cos(phase);
						imag(kx, ky) += img.content(x, y) * std::sin(phase);
					}
		ASSERT_TRUE(back.fft_inv(real, imag));
		for (uint x = 0; x < w; ++x)
			for (uint y = 0; y < h; ++y)
				EXPECT_NEAR(back(x, y), img.content(x, y), 1e-9)	<< w << "x" << h << " at " << x << "," << y;
	}
}

TEST(hcImageFITS, TheInverseTransformNeedsMatchingParts)
{
	hcImageFITS real(2, 2), imag(3, 2), back;
	EXPECT_FALSE(back.fft_inv(real, imag));
}

//------------------------------------------------------------------------------------------------------------
// the WSO-like contour map (parked; moved from engine/negotiator) - characterization before its strict-warnings pass

TEST(createWSOlikeContourMap, AContourIsDrawnOnTheCellsItCrosses)
{
	// +150 microtesla in columns 0 and 1, -150 in 2 and 3, WSO's photospheric contours: the 0 contour marks column 1
	// black, +100 then column 1 pale blue, -100 column 2 pale red; +-500 and beyond cross no cell - columns 0 and 3
	// stay white. The rows are alike, so the map's flip does not show.
	TempFile map("contour.fits");
	TempFile bmp("contour.fits.contour.BMP");
	hcImageFITS field(4, 4);
	for(uint x = 0; x < 4; ++x)
		for(uint y = 0; y < 4; ++y)
			field(x, y) = x < 2 ? 150.0f : -150.0f;
	ASSERT_TRUE(field.save(map.str()));

	const std::string path = map.str();
	std::vector<char> name(path.begin(), path.end());
	name.push_back('\0');
	createWSOlikeContourMap(name.data(), true, 0);

	hcImageRGBA drawn;
	ASSERT_TRUE(drawn.load(bmp.str()))														<< "written next to the map";
	ASSERT_EQ(drawn.width, 4u);
	ASSERT_EQ(drawn.height, 4u);
	for(uint y = 0; y < 4; ++y)
	{
		EXPECT_EQ(drawn(0, y), char2RGBA8(255, 255, 255, 255))								<< "row " << y;
		EXPECT_EQ(drawn(1, y), char2RGBA8(150, 150, 255, 255))								<< "row " << y;
		EXPECT_EQ(drawn(2, y), char2RGBA8(255, 150, 150, 255))								<< "row " << y;
		EXPECT_EQ(drawn(3, y), char2RGBA8(255, 255, 255, 255))								<< "row " << y;
	}
}

TEST(createWSOlikeContourMap, AMissingMapIsReportedAndNothingWritten)
{
	TempFile bmp("nomap.fits.contour.BMP");
	std::string missing = TempFile("nomap.fits").str();
	testing::internal::CaptureStderr();
	createWSOlikeContourMap(missing.data(), true, 0);
	EXPECT_NE(testing::internal::GetCapturedStderr().find("not found"), std::string::npos);
	EXPECT_FALSE(std::filesystem::exists(bmp.path));
}
