// SynopticInfo and SynPhotMagfield: a synoptic magnetogram's record - instrument, rotation, latitude format - and the
// magnetogram itself, a FITS image in Gauss read from the observatories' files, cropped, remeshed and freed of its
// monopole for the PFSS solver's boundary. Characterization first, against the code as it was
// (refactor/units/src/synPhotMagfield/plan.md).

#include <gtest/gtest.h>

#include "src/synPhotMagfield.h"
#include "engine/hcConstants.h"

#include <cmath>
#include <cstdint>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <functional>
#include <iterator>
#include <string>
#include <type_traits>
#include <unistd.h>
#include <vector>

namespace fs = std::filesystem;

namespace {

#if defined(__SANITIZE_ADDRESS__)
constexpr bool sanitized = true;
#else
constexpr bool sanitized = false;
#endif

// a scratch folder of its own, removed afterwards
struct Scratch
{
	const fs::path dir = fs::path(::testing::TempDir()) / ("test_synPhotMagfield_" + std::to_string(getpid()));
	Scratch()  { fs::create_directories(dir); }
	~Scratch() { fs::remove_all(dir); }
	[[nodiscard]] std::string file(const std::string &name) const { return (dir / name).string(); }
};

std::string quietly(const std::function<void()> &f)
{
	testing::internal::CaptureStdout();
	testing::internal::CaptureStderr();
	f();
	std::string out = testing::internal::GetCapturedStdout();
	out += testing::internal::GetCapturedStderr();
	return out;
}

// a WSO synoptic chart in Stanford's text form: three header lines, then per longitude a "CT" line and its 30
// latitudes, eight to a line, in micro Tesla
void writeChart(const std::string &path, double (*value)(int longitude, int latitude))
{
	std::ofstream out(path);
	out << "header 1\nheader 2\nheader 3\n";
	for (int j = 0; j < 72; ++j)
		for (int i = 0; i < 30; ++i)
		{
			if (i % 8 == 0)
				out << (i == 0 ? "CT2066:" + std::to_string(360 - 5 * j) : std::string("          "));
			char field[32];
			std::snprintf(field, sizeof field, " %8.2f", value(j, i));
			out << field;
			if (i % 8 == 7 || i == 29)
				out << "\n";
		}
}

// every number the same length: the converter reads them right as it is
double evenValue(int longitude, int latitude) { return -(100.0 + longitude + latitude / 100.0); }

// a short number after a longer one on the same line
double unevenValue(int longitude, int latitude) { return latitude % 2 == 0 ? -(123.45 + longitude) : -(6.7 + latitude * 0.01); }

}	// namespace

//------------------------------------------------------------------------------------------------------------
// SynopticInfo

TEST(SynopticInfo, ADefaultInfoIsAnUnknownInstrumentsFullSineLatitudeMap)
{
	const SynopticInfo info;
	EXPECT_EQ(info.instrument, ORIGIN_UNKNOWN);
	EXPECT_EQ(info.dailyID, 0u);
	EXPECT_TRUE(info.sinLatFormat);
	EXPECT_DOUBLE_EQ(info.maxSinLat, 1.0);
	EXPECT_EQ(info.CRnum, 0u);
}

TEST(SynopticInfo, AnInfoKeepsWhatItIsGiven)
{
	SynopticInfo info;
	quietly([&] { info = SynopticInfo(ORIGIN_WSO, 14.5 / 15.0, 2066, 3); });
	EXPECT_EQ(info.instrument, ORIGIN_WSO);
	EXPECT_DOUBLE_EQ(info.maxSinLat, 14.5 / 15.0);
	EXPECT_EQ(info.CRnum, 2066u);
	EXPECT_EQ(info.dailyID, 3u);
	EXPECT_TRUE(info.sinLatFormat);
	const SynopticInfo copy(info);
	EXPECT_EQ(copy.CRnum, 2066u);
	EXPECT_EQ(copy.instrument, ORIGIN_WSO);
}

TEST(SynopticInfo, InfosAreOrderedByRotationThenInstrumentLatitudeAndDay)
{
	SynopticInfo a, b, c, d;
	quietly([&] {
		a = SynopticInfo(ORIGIN_WSO, 0.9, 2066, 0);
		b = SynopticInfo(ORIGIN_WSO, 0.9, 2067, 0);
		c = SynopticInfo(ORIGIN_SDOHMI, 0.9, 2066, 0);
		d = SynopticInfo(ORIGIN_WSO, 0.9, 2066, 1);
	});
	EXPECT_TRUE(a < b);
	EXPECT_TRUE(b > a);
	EXPECT_EQ(a < c, ORIGIN_WSO < ORIGIN_SDOHMI)													<< "then the instrument";
	EXPECT_TRUE(a < d)																				<< "then the day";
	SynopticInfo same = a;
	EXPECT_TRUE(same == a);
	EXPECT_FALSE(same < a);
	EXPECT_FALSE(same > a);
}

TEST(SynopticInfo, InfosDifferingOnlyInTheirLatitudeFormatAreOrdered)
{
	// SP6: == compared the format, > and < did not - neither was greater, they were not equal, so each was less
	SynopticInfo a, b;
	quietly([&] {
		a = SynopticInfo(ORIGIN_WSO, 0.9, 2066, 0);
		b = SynopticInfo(ORIGIN_WSO, 0.9, 2066, 0);
	});
	b.sinLatFormat = false;
	EXPECT_FALSE(a == b);
	EXPECT_NE(a < b, b < a)																			<< "one of them first";
	EXPECT_TRUE(b < a)																				<< "false before true";
}

TEST(SynopticInfo, ItsBinaryFormIsTheFloatSizeTheRotationThenItsOwnFields)
{
	// part of every stored solution (PFSSsolutionInfo's record): it must not change
	const Scratch scratch;
	SynopticInfo info;
	quietly([&] { info = SynopticInfo(ORIGIN_WSO, 0.875, 2066, 3); });
	const std::string file = scratch.file("info.bin");
	{
		std::ofstream out(file, std::ios::binary);
		EXPECT_TRUE(info.exportBinary(out));
	}
	std::ifstream in(file, std::ios::binary);
	const std::vector<char> bytes((std::istreambuf_iterator<char>(in)), std::istreambuf_iterator<char>());
	ASSERT_EQ(bytes.size(), 73u)																	<< "pfssSolutionInfo's tests count 73";
	uint32_t floatSize = 0, instrument = 0, daily = 0;
	std::memcpy(&floatSize, bytes.data(), 4);
	EXPECT_EQ(floatSize, sizeof(hcFloat));
	std::memcpy(&instrument, bytes.data() + 73 - 8 - 1 - 4 - 4, 4);
	std::memcpy(&daily, bytes.data() + 73 - 8 - 1 - 4, 4);
	EXPECT_EQ(instrument, static_cast<uint32_t>(ORIGIN_WSO));
	EXPECT_EQ(daily, 3u);
	EXPECT_EQ(bytes[73 - 8 - 1], 1)																	<< "sinLatFormat";
	double maxSinLat = 0.0;
	std::memcpy(&maxSinLat, bytes.data() + 73 - 8, 8);
	EXPECT_DOUBLE_EQ(maxSinLat, 0.875);
}

TEST(SynopticInfo, ItsBinaryFormReadsBack)
{
	// SP1: importBinary deleted its float through a char * - ASan: new-delete-type-mismatch; it runs under it now
	const Scratch scratch;
	SynopticInfo info;
	quietly([&] { info = SynopticInfo(ORIGIN_SDOHMI, 0.875, 2100, 7); });
	info.sinLatFormat = false;
	const std::string file = scratch.file("info.bin");
	{
		std::ofstream out(file, std::ios::binary);
		EXPECT_TRUE(info.exportBinary(out));
	}
	SynopticInfo back;
	std::ifstream in(file, std::ios::binary);
	bool read = false;
	quietly([&] { read = back.importBinary(in); });
	EXPECT_TRUE(read);
	EXPECT_EQ(back.instrument, ORIGIN_SDOHMI);
	EXPECT_EQ(back.CRnum, 2100u);
	EXPECT_EQ(back.dailyID, 7u);
	EXPECT_FALSE(back.sinLatFormat);
	EXPECT_DOUBLE_EQ(back.maxSinLat, 0.875);
}

TEST(SynopticInfo, ARecordCutOffIsRefused)
{
	// SP1: the stream was never asked - a record cut off before its latitude (65 of 73 bytes) read as an info
	const Scratch scratch;
	const std::string file = scratch.file("cut.bin");
	SynopticInfo info;
	quietly([&] { info = SynopticInfo(ORIGIN_WSO, 0.875, 2066, 3); });
	{
		std::ofstream out(file, std::ios::binary);
		EXPECT_TRUE(info.exportBinary(out));
	}
	fs::resize_file(file, 65);
	SynopticInfo back;
	std::ifstream in(file, std::ios::binary);
	bool read = true;
	quietly([&] { read = back.importBinary(in); });
	EXPECT_FALSE(read);
}

//------------------------------------------------------------------------------------------------------------
// SynPhotMagfield

TEST(SynPhotMagfield, AWSOChartBecomesAMapInGaussMirroredInBothAxes)
{
	const Scratch scratch;
	const std::string chart = scratch.file("WSO.2066.F.txt");
	writeChart(chart, evenValue);
	SynPhotMagfield map;
	bool converted = false;
	quietly([&] { converted = map.convertWSOtxtToWSOfits(chart, chart + ".FITS"); });
	ASSERT_TRUE(converted);
	ASSERT_EQ(map.width, 72u);
	ASSERT_EQ(map.height, 30u);
	for (int j = 0; j < 72; ++j)
		for (int i = 0; i < 30; ++i)
			ASSERT_NEAR(map(72 - j - 1, 30 - i - 1), evenValue(j, i) * 1E-2, 1E-6)				<< "uT -> G, float in the FITS: " << j << ", " << i;
	EXPECT_TRUE(fs::exists(chart + ".FITS"))														<< "saved as FITS";
}

TEST(SynPhotMagfield, AShortNumberAfterALongerOneIsReadAsItIs)
{
	// SP4: each number was copied over the line's previous one without a terminator - "-6.71" after "-123.45" read
	// "-6.715"
	const Scratch scratch;
	const std::string chart = scratch.file("WSO.2066.F.txt");
	writeChart(chart, unevenValue);
	SynPhotMagfield map;
	bool converted = false;
	quietly([&] { converted = map.convertWSOtxtToWSOfits(chart, chart + ".FITS"); });
	ASSERT_TRUE(converted);
	uint wrong = 0;
	for (int j = 0; j < 72; ++j)
		for (int i = 0; i < 30; ++i)
			if (std::fabs(map(72 - j - 1, 30 - i - 1) - unevenValue(j, i) * 1E-2) > 1E-6)
				++wrong;
	EXPECT_EQ(wrong, 0u);
	EXPECT_NEAR(map(71, 28), -6.71E-2, 1E-6)														<< "longitude 0, latitude 1";
}

TEST(SynPhotMagfield, AWSOChartIsLoadedByItsName)
{
	const Scratch scratch;
	const std::string chart = scratch.file("WSO.2066.F.txt");
	writeChart(chart, evenValue);
	SynPhotMagfield map;
	bool loaded = false;
	quietly([&] { loaded = map.load(chart); });
	ASSERT_TRUE(loaded);
	EXPECT_EQ(map.synInfo.instrument, ORIGIN_WSO);
	EXPECT_EQ(map.synInfo.CRnum, 2066u);
	EXPECT_DOUBLE_EQ(map.synInfo.maxSinLat, 14.5 / 15.0);
	EXPECT_FALSE(fs::exists(chart + ".FITS"))														<< "the intermediate FITS removed";
}

TEST(SynPhotMagfield, ItsOwnFormatIsSavedWithItsKeysAndReopened)
{
	const Scratch scratch;
	SynPhotMagfield map;
	map.init(8, 6);
	for (uint y = 0; y < 6; ++y)
		for (uint x = 0; x < 8; ++x)
			map(x, y) = 0.5 * x - y;
	quietly([&] { map.synInfo.init(ORIGIN_WSO, 0.9, 2066, 0); });
	const std::string file = scratch.file("map_2066_OWN_test.fits");
	bool saved = false;
	quietly([&] { saved = map.save(file); });
	ASSERT_TRUE(saved);
	hcFloat maxSinLat = 0.0, minSinLat = 0.0;
	EXPECT_TRUE(map.readKeyFloat("MAXSINLA", maxSinLat));
	EXPECT_TRUE(map.readKeyFloat("MINSINLA", minSinLat));
	EXPECT_NEAR(maxSinLat, 0.9, 1E-6);
	EXPECT_NEAR(minSinLat, -0.9, 1E-6);

	SynPhotMagfield back;
	bool opened = false;
	quietly([&] { opened = back.load(file); });
	ASSERT_TRUE(opened);
	EXPECT_EQ(back.synInfo.CRnum, 2066u);
	EXPECT_EQ(back.synInfo.instrument, ORIGIN_OWN)													<< "the file name's, not stored";
	EXPECT_NEAR(back.synInfo.maxSinLat, 0.9, 1E-6);
	ASSERT_EQ(back.width, 8u);
	ASSERT_EQ(back.height, 6u);
	EXPECT_NEAR(back(3, 2), -0.5, 1E-6);
}

TEST(SynPhotMagfield, CroppingThePolesKeepsTheLatitudeSpacing)
{
	SynPhotMagfield map;
	map.init(8, 6);
	for (uint y = 0; y < 6; ++y)
		for (uint x = 0; x < 8; ++x)
			map(x, y) = y;
	quietly([&] { map.synInfo.init(ORIGIN_WSO, 0.9, 2066, 0); });
	quietly([&] { map.cropPolesFromImage(1); });
	ASSERT_EQ(map.height, 4u);
	EXPECT_EQ(map.width, 8u);
	EXPECT_NEAR(map.synInfo.maxSinLat, 0.54, 1E-12)												<< "(4 - 1) * (2 * 0.9 / 5) / 2";
	EXPECT_DOUBLE_EQ(map(0, 0), 1.0)																<< "the first row cropped";
	EXPECT_DOUBLE_EQ(map(0, 3), 4.0);
	EXPECT_FALSE(quietly([&] { map.cropPolesFromImage(2); }).empty())								<< "nothing left: reported";
	EXPECT_EQ(map.height, 4u);
}

TEST(SynPhotMagfield, AUniformMapLosesItsMonopoleEntirely)
{
	SynPhotMagfield map;
	map.init(8, 6);
	for (uint y = 0; y < 6; ++y)
		for (uint x = 0; x < 8; ++x)
			map(x, y) = 2.5;
	quietly([&] { map.synInfo.init(ORIGIN_WSO, 0.9, 2066, 0); });
	map.removeMonopole();
	for (uint y = 0; y < 6; ++y)
		for (uint x = 0; x < 8; ++x)
			EXPECT_NEAR(map(x, y), 0.0, 1E-12);
}

TEST(SynPhotMagfield, RemeshingGivesTheNewSizeAndKeepsTheHemispheresSigns)
{
	SynPhotMagfield map;
	map.init(8, 6);
	for (uint y = 0; y < 6; ++y)
		for (uint x = 0; x < 8; ++x)
			map(x, y) = y < 3 ? 1.0 : -1.0;
	quietly([&] { map.synInfo.init(ORIGIN_WSO, 0.9, 2066, 0); });
	bool remeshed = false;
	quietly([&] { remeshed = map.remeshImage(16, 12, 3); });
	EXPECT_TRUE(remeshed);
	ASSERT_EQ(map.width, 16u);
	ASSERT_EQ(map.height, 12u);
	EXPECT_GT(map(4, 0), 0.0);
	EXPECT_LT(map(4, 11), 0.0);
}

TEST(SynPhotMagfield, AFailedRemeshKeepsTheMap)
{
	// SP3: an unknown method (or a failed rescale) returned false with the map already replaced by the new, empty image
	SynPhotMagfield map;
	map.init(8, 6);
	for (uint y = 0; y < 6; ++y)
		for (uint x = 0; x < 8; ++x)
			map(x, y) = 1.0 + x;
	quietly([&] { map.synInfo.init(ORIGIN_WSO, 0.9, 2066, 0); });
	bool remeshed = true;
	const std::string out = quietly([&] { remeshed = map.remeshImage(20, 16, 99); });
	EXPECT_FALSE(remeshed);
	EXPECT_FALSE(out.empty())																		<< "reported";
	ASSERT_EQ(map.width, 8u);
	ASSERT_EQ(map.height, 6u);
	EXPECT_DOUBLE_EQ(map(3, 3), 4.0);
}

TEST(SynPhotMagfield, AMapOfNoKnownInstrumentIsNotLoaded)
{
	SynPhotMagfield map;
	bool loaded = true;
	const std::string out = quietly([&] { loaded = map.load("/nowhere/unknown_map.fits"); });
	EXPECT_FALSE(loaded);
	EXPECT_FALSE(out.empty());
}

// SP2: the copies printed "not implemented" and ended the program (exit(1)); nothing copies a map
static_assert(!std::is_copy_constructible_v<SynPhotMagfield> && !std::is_copy_assignable_v<SynPhotMagfield>,
			  "a magnetogram is not copied");

//------------------------------------------------------------------------------------------------------------
// the contract

static_assert(std::is_copy_constructible_v<SynopticInfo> && std::is_copy_assignable_v<SynopticInfo>, "a record: a value");
static_assert(std::is_nothrow_move_constructible_v<SynopticInfo> && std::is_nothrow_move_assignable_v<SynopticInfo>,
			  "moved without throwing");
static_assert(std::has_virtual_destructor_v<SynopticInfo>, "PFSSsolutionInfo derives");
static_assert(std::has_virtual_destructor_v<SynPhotMagfield>, "an image, deleted through its bases");

TEST(SynopticInfo, ConstRecordsCompare)
{
	SynopticInfo first, second;
	quietly([&] {
		first	= SynopticInfo(ORIGIN_WSO, 0.9, 2066, 0);
		second	= SynopticInfo(ORIGIN_WSO, 0.9, 2067, 0);
	});
	const SynopticInfo &a = first, &b = second;
	EXPECT_TRUE(a < b);
	EXPECT_TRUE(a != b);
	EXPECT_TRUE(a == a);
	EXPECT_TRUE((a <=> b) < 0);
}
