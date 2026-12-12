// MagMapping: a magnetic mapping - a field line traced from every pixel of a sine-latitude grid at one height through
// a PFSS solution, single- or multi-threaded - stored in binary, exported as images and text. Characterization first,
// against the code as it was (refactor/units/src/magMapping/plan.md). The solution is a radial field,
// B_r = (r_sol / r)^2: every line open and positive, its expansion factor 1.

#include <gtest/gtest.h>

#include "src/magMapping.h"
#include "src/pfssSolution.h"
#include "src/filenames.h"
#include "engine/hcConstants.h"
#include "engine/hcImageFITS.h"
#include "engine/hcProgress.h"
#include "engine/hcSpacecraft.h"

#include <chrono>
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
#include <utility>
#include <vector>

extern std::string dirData;

namespace fs = std::filesystem;

namespace {

#if defined(__SANITIZE_ADDRESS__)
constexpr bool sanitized = true;
#else
constexpr bool sanitized = false;
#endif

constexpr uint numTheta		= 5;
constexpr uint numPhi		= 10;
constexpr hcFloat maxSinLat	= 0.9;
const hcFloat height		= 2.0 * r_sol;

std::string quietly(const std::function<void()> &f)
{
	testing::internal::CaptureStdout();
	testing::internal::CaptureStderr();
	f();
	std::string out = testing::internal::GetCapturedStdout();
	out += testing::internal::GetCapturedStderr();
	return out;
}

// the COMMENT cards of a FITS file's header, joined: a long comment runs on over several cards
std::string fitsComments(const std::string &path)
{
	std::ifstream in(path, std::ios::binary);
	std::string comments;
	for (std::string card(80, ' '); in.read(card.data(), 80) && card.rfind("END ", 0) != 0;)
		if (card.rfind("COMMENT ", 0) == 0)
			comments += card.substr(8);
	return comments;
}

class MagMapping_ : public ::testing::Test
{
protected:
	PFSSsolution solution;
	fs::path dir;
	std::string keepData;

	void SetUp() override
	{
		ASSERT_TRUE(solution.solver.init(true, 14.5 / 15.0, 2.5 * r_sol, 15, 1.0));
		SphericalGrid &grid = *solution.solver.grid;
		solution.info = PFSSsolutionInfo(SynopticInfo(ORIGIN_WSO, 14.5 / 15.0, 2100), sizeof(hcFloat), MODEL_PFSS,
										 METH_NUMERIC, GROUP_KIEL, 2.5 * r_sol, 1.0, 0, grid.numR, grid.numTheta, grid.numPhi);
		for (uint i = 0; i < grid.numGridPoints; ++i)
		{
			const hcFloat r = grid.pos[i][0];
			grid.B[i]       = Vec3D(r_sol * r_sol / (r * r), 0.0, 0.0);
		}
		solution.solver.solutionComputed = true;

		dir = fs::temp_directory_path() / ("magMapping-" + std::to_string(getpid()) + "-"
										   + ::testing::UnitTest::GetInstance()->current_test_info()->name());
		fs::create_directories(dir);
		keepData = dirData;
		dirData  = dir.string() + "/";
	}
	void TearDown() override
	{
		dirData = keepData;
		fs::remove_all(dir);
	}

	[[nodiscard]] bool map(MagMapping &mapping, bool compCoords = true)
	{
		bool made = false;
		quietly([&] { made = mapping.createAtHeight(solution.info, solution.solver, height, numTheta, numPhi, maxSinLat, true, compCoords); });
		return made;
	}

	static hcFloat thetaOf(uint j) { return PI / 2 - std::asin(maxSinLat - j * 2 * maxSinLat / (numTheta - 1)); }
	static hcFloat phiOf(uint k) { return k * 2 * PI / numPhi; }
};

}	// namespace

//------------------------------------------------------------------------------------------------------------
// mapping

TEST_F(MagMapping_, ANewMappingHasNoLines)
{
	MagMapping mapping;
	EXPECT_FALSE(mapping.isComputed());
	EXPECT_EQ(mapping.getNumTheta(), 0u);
	EXPECT_EQ(mapping.getNumPhi(), 0u);
}

TEST_F(MagMapping_, ItsPixelsAreASineLatitudeGridAtItsHeight)
{
	MagMapping mapping;
	ASSERT_TRUE(map(mapping));
	ASSERT_TRUE(mapping.isComputed());
	EXPECT_EQ(mapping.getNumTheta(), numTheta);
	EXPECT_EQ(mapping.getNumPhi(), numPhi);
	EXPECT_DOUBLE_EQ(mapping.getHeight(), height);
	for (uint j = 0; j < numTheta; ++j)
		for (uint k = 0; k < numPhi; ++k)
		{
			const Vec3D c = mapping.getCoords(j, k);
			EXPECT_DOUBLE_EQ(c[0], height);
			EXPECT_NEAR(c[1], thetaOf(j), 1E-12)														<< j << ", " << k;
			EXPECT_NEAR(c[2], phiOf(k), 1E-12)															<< j << ", " << k;
		}
}

TEST_F(MagMapping_, ALatitudeLatticesRowsAreSpacedInLatitude)
{
	// MM17: init() spaced the rows of a lattice linear in latitude by 0 - every row at the northernmost latitude
	const MagMapping mapping(solution.info, false, true, maxSinLat, numTheta, numPhi, height);
	const hcFloat dLat = 2 * std::asin(maxSinLat) / (numTheta - 1);
	for (uint j = 0; j < numTheta; ++j)
		EXPECT_NEAR(mapping.getCoords(j, 0)[1], PI / 2 - std::asin(maxSinLat) + j * dLat, 1E-12)	<< "row " << j;
}

TEST_F(MagMapping_, ARadialFieldsLinesAreOpenPositiveAndThroughTheirPixels)
{
	MagMapping mapping;
	ASSERT_TRUE(map(mapping));
	for (uint j = 0; j < numTheta; ++j)
		for (uint k = 0; k < numPhi; ++k)
		{
			const Magline &line = mapping(j, k);
			ASSERT_TRUE(line.valid)																	<< j << ", " << k;
			EXPECT_FALSE(line.closed);
			EXPECT_TRUE(line.polarity);
			Vec3D pos, mag;
			ASSERT_TRUE(line.getValuesAtHeight(height, pos, mag));
			EXPECT_NEAR(pos[1], thetaOf(j), 1E-4)														<< j << ", " << k;
			EXPECT_NEAR(std::fmod(pos[2] + 2 * PI, 2 * PI), phiOf(k), 1E-4)								<< j << ", " << k;
		}
}

TEST_F(MagMapping_, OneThreadMapsWhatSeveralDo)
{
	MagMapping several, one;
	ASSERT_TRUE(map(several));
	quietly([&] { ASSERT_TRUE(one.createAtHeight_SP(solution.info, solution.solver, height, numTheta, numPhi, maxSinLat, true, true)); });
	for (uint j = 0; j < numTheta; ++j)
		for (uint k = 0; k < numPhi; ++k)
		{
			ASSERT_EQ(one(j, k).numSamples, several(j, k).numSamples)									<< j << ", " << k;
			for (uint i = 0; i < one(j, k).numSamples; ++i)
				EXPECT_EQ(one(j, k).posdata[i][0], several(j, k).posdata[i][0]);
		}
}

TEST_F(MagMapping_, SeveralThreadsMapWithoutWaitingASecond)
{
	// MM6: the main thread spun while the lines were traced and slept a second after the last - every mapping took more
	// than a second (1.13 s for these 50 lines)
	if (sanitized)
		GTEST_SKIP() << "timing under the sanitizers says nothing";
	MagMapping mapping;
	const auto start = std::chrono::steady_clock::now();
	ASSERT_TRUE(map(mapping));
	const std::chrono::duration<double> took = std::chrono::steady_clock::now() - start;
	EXPECT_LT(took.count(), 0.9);
}

TEST_F(MagMapping_, AnUncomputedSolutionIsNotMapped)
{
	solution.solver.solutionComputed = false;
	MagMapping mapping;
	EXPECT_FALSE(map(mapping));
}

TEST_F(MagMapping_, AMappingTellsAProgressTheShareOfItsLinesTraced)
{
	MagMapping mapping;
	hcProgress progress;
	progress.start(1);
	progress.begin("tracing");
	bool made = false;
	quietly([&] { made = mapping.createAtHeightReporting(solution.info, solution.solver, height, numTheta, numPhi, maxSinLat, true, true, &progress); });
	EXPECT_TRUE(made);
	EXPECT_DOUBLE_EQ(progress.snapshot().fraction, 1.0)											<< "every line reported";
	EXPECT_TRUE(mapping(numTheta - 1, numPhi - 1).valid);

	MagMapping one;
	progress.begin("on one thread");
	quietly([&] { made = one.createAtHeight_SP(solution.info, solution.solver, height, numTheta, numPhi, maxSinLat, true, true, &progress); });
	EXPECT_TRUE(made);
	EXPECT_GT(progress.snapshot().fraction, 0.9)												<< "told before each line: the last at 49 of 50";
}

TEST_F(MagMapping_, AStoppedMappingIsRefused)
{
	hcProgress progress;
	progress.start(1);
	progress.requestStop();
	MagMapping mapping;
	bool made = true;
	const std::string out = quietly([&] { made = mapping.createAtHeightReporting(solution.info, solution.solver, height, numTheta, numPhi, maxSinLat, true, true, &progress); });
	EXPECT_FALSE(made)																			<< "its lines are not traced: not to be used";
	EXPECT_NE(out.find("the mapping was stopped"), std::string::npos)							<< out;
	EXPECT_FALSE(mapping(0, 0).valid);

	MagMapping one;
	quietly([&] { made = one.createAtHeight_SP(solution.info, solution.solver, height, numTheta, numPhi, maxSinLat, true, true, &progress); });
	EXPECT_FALSE(made);
}

TEST_F(MagMapping_, ItTellsHowLongTheMappingTook)
{
	MagMapping mapping;
	std::string out;
	out = quietly([&] { (void)mapping.createAtHeight(solution.info, solution.solver, height, numTheta, numPhi, maxSinLat, true, true); });
	const size_t took = out.find("took ");
	ASSERT_NE(took, std::string::npos)																<< out;
	// MM2: the start was never set - a default date, J2000: "took 8.44938e+08 s"
	EXPECT_LT(std::stod(out.substr(took + 5)), 3600.0)											<< out;
}

TEST_F(MagMapping_, APixelOutOfRangeIsReportedAndTheFirstLineGiven)
{
	MagMapping mapping;
	ASSERT_TRUE(map(mapping));
	const Magline *line = nullptr;
	const std::string out = quietly([&] { line = &mapping(numTheta, 0); });
	EXPECT_EQ(line, &mapping(0, 0));
	EXPECT_NE(out.find("out of bounds"), std::string::npos)										<< out;
}

TEST_F(MagMapping_, APixelOfAMappingWithoutLinesIsReportedNotTheProgramsEnd)
{
	// MM5: with no lines it ended the program (exit(1))
	MagMapping mapping;
	const Magline *line = nullptr;
	const std::string out = quietly([&] { line = &mapping(0, 0); });
	ASSERT_NE(line, nullptr);
	EXPECT_EQ(line->numSamples, 0u);
	EXPECT_FALSE(line->valid);
	EXPECT_FALSE(out.empty())																		<< "reported";
}

TEST_F(MagMapping_, CopiesCarryEveryLine)
{
	MagMapping mapping;
	ASSERT_TRUE(map(mapping));
	const MagMapping copy(mapping);
	MagMapping assigned;
	assigned = mapping;
	for (const MagMapping *other : {&copy, static_cast<const MagMapping *>(&assigned)})
	{
		EXPECT_EQ(other->getNumTheta(), numTheta);
		EXPECT_DOUBLE_EQ(other->getHeight(), height);
		EXPECT_EQ((*other)(2, 3).numSamples, mapping(2, 3).numSamples);
		EXPECT_NE(&(*other)(2, 3), &mapping(2, 3))													<< "its own lines";
	}
}

TEST_F(MagMapping_, AMoveTakesTheLinesOver)
{
	MagMapping mapping;
	ASSERT_TRUE(map(mapping));
	const uint samples	= mapping(2, 3).numSamples;
	const Magline *line	= &mapping(2, 3);
	MagMapping moved(std::move(mapping));
	EXPECT_EQ(&moved(2, 3), line)																	<< "the lines themselves, not copies";
	EXPECT_EQ(moved(2, 3).numSamples, samples);
	MagMapping assigned;
	assigned = std::move(moved);
	EXPECT_EQ(&assigned(2, 3), line);
	EXPECT_DOUBLE_EQ(assigned.getCoords(2, 3)[0], height);
}

//------------------------------------------------------------------------------------------------------------
// storage

TEST_F(MagMapping_, ItsBinaryFormIsItsHeaderTheCoordinatesThenTheLines)
{
	// stored solutions' mappings are files of this form: it must not change
	MagMapping mapping;
	ASSERT_TRUE(map(mapping));
	const std::string file = (dir / "map.bin").string();
	quietly([&] { EXPECT_TRUE(mapping.exportBinary(file)); });
	std::ifstream in(file, std::ios::binary);
	const std::vector<char> bytes((std::istreambuf_iterator<char>(in)), std::istreambuf_iterator<char>());
	ASSERT_GT(bytes.size(), 183u + numTheta * numPhi * 3 * sizeof(hcFloat));
	uint32_t floatSize = 0, theta = 0, phi = 0;
	std::memcpy(&floatSize, bytes.data(), 4);
	EXPECT_EQ(floatSize, sizeof(hcFloat));
	const size_t afterInfo = 4 + 153;																// PFSSsolutionInfo's 153
	EXPECT_EQ(bytes[afterInfo], 1)																	<< "sinLatFormat";
	double maxSL = 0.0, h = 0.0;
	std::memcpy(&maxSL, bytes.data() + afterInfo + 1, 8);
	EXPECT_DOUBLE_EQ(maxSL, maxSinLat);
	EXPECT_EQ(bytes[afterInfo + 9], 1)																<< "compCoords";
	std::memcpy(&theta, bytes.data() + afterInfo + 10, 4);
	std::memcpy(&phi, bytes.data() + afterInfo + 14, 4);
	std::memcpy(&h, bytes.data() + afterInfo + 18, 8);
	EXPECT_EQ(theta, numTheta);
	EXPECT_EQ(phi, numPhi);
	EXPECT_DOUBLE_EQ(h, height);
	double r00 = 0.0;
	std::memcpy(&r00, bytes.data() + afterInfo + 26, 8);
	EXPECT_DOUBLE_EQ(r00, height)																	<< "the first pixel's r";
}

TEST_F(MagMapping_, ItsBinaryFormReadsBack)
{
	// MM1: importBinary deleted its float buffer through a char * - ASan: new-delete-type-mismatch; it runs under it now
	MagMapping mapping;
	ASSERT_TRUE(map(mapping));
	const std::string file = (dir / "map.bin").string();
	ASSERT_TRUE(mapping.exportBinary(file));
	MagMapping back;
	bool read = false;
	quietly([&] { read = back.importBinary(file); });
	ASSERT_TRUE(read);
	EXPECT_EQ(back.getNumTheta(), numTheta);
	EXPECT_EQ(back.getNumPhi(), numPhi);
	EXPECT_DOUBLE_EQ(back.getHeight(), height);
	EXPECT_EQ(back.info.CRnum, 2100u);
	for (uint j = 0; j < numTheta; ++j)
		for (uint k = 0; k < numPhi; ++k)
		{
			EXPECT_EQ(back(j, k).numSamples, mapping(j, k).numSamples);
			EXPECT_DOUBLE_EQ(back.getCoords(j, k)[1], mapping.getCoords(j, k)[1]);
		}
}

TEST_F(MagMapping_, AFileCutOffIsNotRead)
{
	// MM1: the stream was never asked - a map cut off after its header read as a mapping of default lines
	MagMapping mapping;
	ASSERT_TRUE(map(mapping));
	const std::string file = (dir / "cut.bin").string();
	ASSERT_TRUE(mapping.exportBinary(file));
	fs::resize_file(file, 4 + 153 + 26 + 100);					// the header and a part of the coordinates
	MagMapping back;
	bool read = true;
	quietly([&] { read = back.importBinary(file); });
	EXPECT_FALSE(read);
}

TEST_F(MagMapping_, AFileCutOffInItsHeaderLeavesTheMappingAsItWas)
{
	// MM14: the header's sizes were read into the mapping before the stream was asked - cut off before its height, a
	// file of 7 rows left a mapping of 5 rows' lines claiming 7: its pixels past them read beyond its lines
	MagMapping mapping;
	ASSERT_TRUE(map(mapping));
	const std::string file = (dir / "cut.bin").string();
	ASSERT_TRUE(mapping.exportBinary(file));
	{
		std::fstream patch(file, std::ios::in | std::ios::out | std::ios::binary);
		const uint rows = 7;
		patch.seekp(4 + 153 + 1 + sizeof(hcFloat) + 1);
		patch.write(reinterpret_cast<const char *>(&rows), sizeof(uint));
	}
	fs::resize_file(file, 4 + 153 + 1 + sizeof(hcFloat) + 1 + 2 * sizeof(uint));	// cut off before the height
	bool read = true;
	quietly([&] { read = mapping.importBinary(file); });
	EXPECT_FALSE(read);
	EXPECT_EQ(mapping.getNumTheta(), numTheta);
	EXPECT_EQ(mapping.getNumPhi(), numPhi);
	EXPECT_TRUE(mapping(numTheta - 1, numPhi - 1).valid)											<< "its lines kept";
}

TEST_F(MagMapping_, AMissingFileIsNotRead)
{
	MagMapping back;
	EXPECT_FALSE(back.importBinary((dir / "none.bin").string()));
}

//------------------------------------------------------------------------------------------------------------
// exports

TEST_F(MagMapping_, ThePolarityImageIsWrittenOnce)
{
	MagMapping mapping;
	ASSERT_TRUE(map(mapping));
	bool written = false;
	quietly([&] { written = mapping.exportImagePolarity(); });
	EXPECT_TRUE(written);
	const std::string fn = getFilename_magMappingImg(mapping.info, height, true, true, numTheta, numPhi);
	EXPECT_TRUE(fs::exists(fn))																		<< fn;
	quietly([&] { written = mapping.exportImagePolarity(); });
	EXPECT_FALSE(written)																			<< "it exists: not again";
}

TEST_F(MagMapping_, ARadialFieldsExpansionFactorIsOneEverywhere)
{
	MagMapping mapping;
	ASSERT_TRUE(map(mapping));
	bool written = false;
	quietly([&] { written = mapping.exportExpansionFactorImage(); });
	ASSERT_TRUE(written);
	hcImageFITS image;
	quietly([&] { EXPECT_TRUE(image.load(getFilename_magMappingExpansion(mapping.info, height, true, true, numTheta, numPhi))); });
	ASSERT_EQ(image.width, numPhi);
	for (uint y = 0; y < numTheta; ++y)
		for (uint x = 0; x < numPhi; ++x)
			EXPECT_NEAR(image.content(x, y), 1.0, 1E-3)												<< x << ", " << y;
}

TEST_F(MagMapping_, TheImagesCommentsCarryTheSolutionsParameters)
{
	// MM13: they were read back from the file's name - its daily ID, computation time and date lost (0, 0, 1970)
	solution.info.dailyID			= 7;
	solution.info.computationTime	= 42;
	MagMapping mapping;
	ASSERT_TRUE(map(mapping));
	quietly([&] { ASSERT_TRUE(mapping.exportExpansionFactorImage()); ASSERT_TRUE(mapping.exportImageMagfield()); });
	const std::string expected = "method: " + getStringFromMethodID(METH_NUMERIC) + ", rss: 2.5 r_sol";
	for (const std::string &file : {getFilename_magMappingExpansion(mapping.info, height, true, true, numTheta, numPhi),
									getFilename_magMappingMagfield_r(mapping.info, height, true, true, numTheta, numPhi)})
	{
		const std::string comments = fitsComments(file);
		EXPECT_NE(comments.find("dailyID: 7, computation time: 42,"), std::string::npos)			<< comments;
		EXPECT_NE(comments.find(expected), std::string::npos)										<< comments;
	}
}

TEST_F(MagMapping_, TheFieldImagesHoldTheFieldAtTheHeight)
{
	MagMapping mapping;
	ASSERT_TRUE(map(mapping));
	bool written = false;
	quietly([&] { written = mapping.exportImageMagfield(); });
	ASSERT_TRUE(written);
	hcImageFITS br;
	quietly([&] { EXPECT_TRUE(br.load(getFilename_magMappingMagfield_r(mapping.info, height, true, true, numTheta, numPhi))); });
	ASSERT_EQ(br.width, numPhi);
	EXPECT_NEAR(br.content(3, 2), 0.25, 1E-3)														<< "(r_sol / 2 r_sol)^2";
}

TEST_F(MagMapping_, TheTextExportHasAHeaderAndALinePerPixel)
{
	MagMapping mapping;
	ASSERT_TRUE(map(mapping, false));													// world coordinates
	const std::string file = (dir / "map.txt").string();
	hcFloat heights[1] = {1.5 * r_sol};
	bool written = false;
	quietly([&] { written = mapping.exportASCII(file, heights, 1, r_sol, 2.5 * r_sol); });
	ASSERT_TRUE(written);
	std::ifstream in(file);
	std::string line, header;
	uint pixels = 0;
	while (std::getline(in, line))
	{
		if (line.rfind("#", 0) == 0)
			header += line + "\n";
		else if (!line.empty())
		{
			++pixels;
			EXPECT_NE(line.find(" P "), std::string::npos)											<< line;
		}
	}
	EXPECT_EQ(pixels, numTheta * numPhi);
	EXPECT_NE(header.find("# sinLatFormat: 1"), std::string::npos)								<< header;
	// MM7: the computational-coordinates line printed sinLatFormat (1 here, mapped in world coordinates)
	EXPECT_NE(header.find("# computationalCoordinates: 0"), std::string::npos)					<< header;
}

TEST_F(MagMapping_, TheTextExportsHeaderNamesEveryColumn)
{
	// MM15: it named a line's columns from theta on - every line starts with the pixel's r, since its coordinates
	// were a Vec2D (as MM3, MM4)
	MagMapping mapping;
	ASSERT_TRUE(map(mapping));
	const std::string file = (dir / "map.txt").string();
	quietly([&] { ASSERT_TRUE(mapping.exportASCII(file, nullptr, 0, r_sol, 2.5 * r_sol)); });
	std::ifstream in(file);
	const std::string text((std::istreambuf_iterator<char>(in)), std::istreambuf_iterator<char>());
	EXPECT_NE(text.find("#\tr(height) theta(height) phi(height) X theta(phot)"), std::string::npos)		<< text;
	EXPECT_NE(text.find("# r(height) theta(height) phi(height) X theta(phot)"), std::string::npos)		<< text;
	EXPECT_EQ(text.find("# theta(height)"), std::string::npos)										<< text;
}

TEST_F(MagMapping_, ATextExportThatCannotBeOpenedIsRefused)
{
	// MM16: fopen's null was written through - a directory by the name ended the program
	MagMapping mapping;
	ASSERT_TRUE(map(mapping));
	fs::create_directories(dir / "taken");
	bool written = true;
	const std::string out = quietly([&] { written = mapping.exportASCII((dir / "taken").string(), nullptr, 0, r_sol, 2.5 * r_sol); });
	EXPECT_FALSE(written);
	EXPECT_FALSE(out.empty())																		<< "reported";
}

TEST_F(MagMapping_, ItsDumpCountsTheValidLines)
{
	MagMapping mapping;
	ASSERT_TRUE(map(mapping));
	const std::string out = quietly([&] { mapping.dump(); });
	EXPECT_NE(out.find("numValid:"), std::string::npos)											<< out;
	EXPECT_NE(out.find("50"), std::string::npos);
}

TEST_F(MagMapping_, ItsDumpLeavesCoutsAlignmentAlone)
{
	// MM20: it set std::left and the fill on cout, for the whole program (as IS2, CR6, IN14)
	MagMapping mapping;
	ASSERT_TRUE(map(mapping));
	const std::ios::fmtflags flags = std::cout.flags();
	const char fill = std::cout.fill('*');
	quietly([&] { mapping.dump(2); });
	EXPECT_EQ(std::cout.flags(), flags);
	EXPECT_EQ(std::cout.fill(), '*');
	std::cout.fill(fill);
}

//------------------------------------------------------------------------------------------------------------
// parked (refactored at the gate): no caller

TEST_F(MagMapping_, TheOpenFluxOfARadialFieldIsItsFluxThroughTheMappedBand)
{
	// MM4: the pixels' coordinates were read as (theta, phi) - they are (r, theta, phi): the height taken for a theta,
	// no pixel matched its line, every one skipped - 0, with a message for each. MM3: each skip leaked two arrays.
	// 19 rows: the outermost pixels' bounds stay inside sin(lat) = 1
	MagMapping mapping;
	quietly([&] { ASSERT_TRUE(mapping.createAtHeight(solution.info, solution.solver, height, 19, numPhi, maxSinLat, true, true)); });
	hcFloat flux = 0.0;
	const std::string out = quietly([&] { flux = mapping.getOpenFlux(); });
	const double expected = r_sol * r_sol * 2 * PI * 2 * std::asin(0.95);		// B_r h^2 = r_sol^2 over the band
	EXPECT_NEAR(flux / expected, 1.0, 1E-2);
	EXPECT_EQ(out.find("does not coincide"), std::string::npos)									<< out.substr(0, 200);
}

TEST_F(MagMapping_, FootpointsOfMappingsAtTwoHeightsCompare)
{
	// MM4: the pixels were compared as (theta, phi), that is height and theta: two heights' mappings never compared
	MagMapping low, high;
	ASSERT_TRUE(map(low));
	quietly([&] { ASSERT_TRUE(high.createAtHeight(solution.info, solution.solver, 2.4 * r_sol, numTheta, numPhi, maxSinLat, true, true)); });
	hcFloat diff = -1.0;
	const std::string out = quietly([&] { diff = low.diffFootpoints(high); });
	EXPECT_EQ(out.find("ERROR"), std::string::npos)												<< out.substr(0, 200);
	EXPECT_NEAR(diff, 0.0, 1E-6)																	<< "radial lines: the same feet";
}

TEST_F(MagMapping_, FootpointsAcrossLongitudeZeroAreCloseEitherWay)
{
	// MM19: the longitude difference wrapped one way only - feet at 0.05 and 2 pi - 0.05 were 6.18 apart, or 0.1
	// with the mappings swapped
	MagMapping mapping;
	ASSERT_TRUE(map(mapping));
	MagMapping east = mapping, west = mapping;
	east(0, 0).posdata[0](2) = 0.05;
	west(0, 0).posdata[0](2) = 2 * PI - 0.05;
	east(0, 0).posdata[0](1) = west(0, 0).posdata[0][1];
	const hcFloat expected = 0.1 * 0.1 / (numTheta * numPhi);
	EXPECT_NEAR(east.diffFootpoints(west), expected, 1E-9);
	EXPECT_NEAR(west.diffFootpoints(east), expected, 1E-9);
}

TEST_F(MagMapping_, TheFootpointImageShowsEveryOpenFootpoint)
{
	// MM4: its latitude range came from the height - no footpoint landed in the image
	MagMapping mapping;
	ASSERT_TRUE(map(mapping));
	Magline::initStaticMembers();
	const std::string file = (dir / "feet.bmp").string();
	bool written = false;
	quietly([&] { written = mapping.exportImageFootpoint(file); });
	ASSERT_TRUE(written);
	hcImageRGBA image;
	ASSERT_TRUE(image.load(file));
	uint positive = 0;
	for (uint y = 0; y < image.height; ++y)
		for (uint x = 0; x < image.width; ++x)
			positive += image.content(x, y) == Magline::colorPositive ? 1u : 0u;
	// 9 before MM4's fix; 45 before MM8's - its longitude scale was (numPhi - 1) / (2 pi), two longitudes in one column
	EXPECT_EQ(positive, numTheta * numPhi);
}

TEST_F(MagMapping_, AFootpointSouthOfTheImageIsLeftOut)
{
	// MM18: its row, negative, was cast to uint before the range was asked - undefined (UBSan: float-cast-overflow)
	MagMapping mapping;
	quietly([&] { ASSERT_TRUE(mapping.createAtHeight(solution.info, solution.solver, height, numTheta, numPhi, 0.5, true, true)); });
	Magline::initStaticMembers();
	mapping(0, 0).posdata[0] = Vec3D(r_sol, PI, 0.0);											// the south pole: row -2
	const std::string file = (dir / "feet.bmp").string();
	bool written = false;
	quietly([&] { written = mapping.exportImageFootpoint(file); });
	ASSERT_TRUE(written);
	hcImageRGBA image;
	ASSERT_TRUE(image.load(file));
	uint positive = 0;
	for (uint y = 0; y < image.height; ++y)
		for (uint x = 0; x < image.width; ++x)
			positive += image.content(x, y) == Magline::colorPositive ? 1u : 0u;
	EXPECT_EQ(positive, numTheta * numPhi - 1);
}

//------------------------------------------------------------------------------------------------------------
// the projected view

namespace {

struct AnAUAway : hcSpacecraft
{
	Vec3D getPos(const hcDate &) const override { return Vec3D(215.0 * r_sol, 0.0, 0.0); }
};

}	// namespace

TEST_F(MagMapping_, AProjectedViewShowsTheSunAndItsLinesAroundIt)
{
	// commented out before, against APIs since gone; made to work at the gate
	MagMapping mapping;
	ASSERT_TRUE(map(mapping));
	Magline::initStaticMembers();
	const hcDate noon(2007, 0, 0, 12, 0, 0, HC_UTC);
	std::ofstream(dir / "config") << ObservationImage(noon, INST_SOHO_LASCOC2, "none.fits").toString() << "\n";
	AnAUAway craft;
	const std::string file = (dir / "view.bmp").string();
	bool drawn = false;
	quietly([&] {
		Imager coronagraph(0.05, (dir / "config").string(), &craft);
		Imager photosphere(0.05, (dir / "config").string(), &craft);
		drawn = mapping.createProjectedView(file, coronagraph, photosphere, hcObliquity(), noon);
	});
	ASSERT_TRUE(drawn);
	hcImageRGBA image;
	ASSERT_TRUE(image.load(file));
	ASSERT_EQ(image.width, 2000u);
	ASSERT_EQ(image.height, 1000u);

	// the Sun's disk: a radius of (width-1)/2 times its angular radius over the view's half-width, about 200 pixels
	const hcFloat d = 215.0 * r_sol, clip = 5.0 * r_sol;
	const hcFloat radius = (image.width - 1) / 2.0 * std::tan(std::asin(r_sol / d)) / std::tan(std::asin(clip / d));
	const uint grey = char2RGBA8(150, 150, 150, 255), black = char2RGBA8(0, 0, 0, 255);
	uint sun = 0, outside = 0, other = 0;
	for (uint y = 0; y < image.height; ++y)
		for (uint x = 0; x < image.width; ++x)
		{
			const uint c = image.content(x, y);
			const bool onDisk = std::hypot(x - (image.width - 1) / 2.0, y - (image.height - 1) / 2.0) < radius - 1.0;
			if (c == grey)								++sun;
			else if (c == Magline::colorPositive)		outside += onDisk ? 0u : 1u;
			else if (c != black)						++other;
			if (!onDisk && std::hypot(x - (image.width - 1) / 2.0, y - (image.height - 1) / 2.0) > radius + 1.0)
			{
				EXPECT_NE(c, grey)																	<< x << "/" << y << ": off the disk";
			}
		}
	EXPECT_GT(sun, 0.8 * PI * radius * radius)														<< "the disk, less the lines before it";
	EXPECT_LT(sun, 1.01 * PI * radius * radius);
	EXPECT_GT(outside, 200u)																		<< "the lines around the Sun";
	EXPECT_EQ(other, 0u)																			<< "radial: every line open, positive";
	EXPECT_EQ(image.content(0, 0), black);
	EXPECT_EQ(image.content(image.width - 1, image.height - 1), black);
}

TEST_F(MagMapping_, AMappingWithoutLinesHasNoView)
{
	MagMapping mapping;
	AnAUAway craft;
	const hcDate noon(2007, 0, 0, 12, 0, 0, HC_UTC);
	const std::string file = (dir / "view.bmp").string();
	bool drawn = true;
	const std::string out = quietly([&] {
		Imager coronagraph(0.05, "", &craft);
		drawn = mapping.createProjectedView(file, coronagraph, coronagraph, hcObliquity(), noon);
	});
	EXPECT_FALSE(drawn);
	EXPECT_FALSE(fs::exists(file));
	EXPECT_NE(out.find("not computed"), std::string::npos)											<< out;
}

//------------------------------------------------------------------------------------------------------------
// the text map's image and the ecliptic (free functions, parked: refactored at the gate)

TEST_F(MagMapping_, ATextMapBecomesAPolarityImageNorthUp)
{
	// MM11: its first row - the northernmost pixels - was the bitmap's bottom row, against exportImagePolarity
	MagMapping mapping;
	ASSERT_TRUE(map(mapping));
	for (uint k = 0; k < numPhi; ++k)
		mapping(0, k).polarity = false;
	const std::string txt = (dir / "map.txt").string();
	quietly([&] { ASSERT_TRUE(mapping.exportASCII(txt, nullptr, 0, r_sol, 2.5 * r_sol)); });
	bool converted = false;
	quietly([&] { converted = convertMagMap2bmp(txt); });
	ASSERT_TRUE(converted);
	hcImageRGBA image;
	ASSERT_TRUE(image.load(txt + ".bmp"));
	ASSERT_EQ(image.width, numPhi);
	ASSERT_EQ(image.height, numTheta);
	for (uint x = 0; x < numPhi; ++x)
		for (uint y = 0; y < numTheta; ++y)
			EXPECT_EQ(image.content(x, y), y == numTheta - 1 ? char2RGBA8(255, 0, 0, 255) : char2RGBA8(0, 255, 0, 255))
																									<< x << "/" << y;
}


TEST_F(MagMapping_, AMissingTextMapIsNotConverted)
{
	bool converted = true;
	const std::string out = quietly([&] { converted = convertMagMap2bmp((dir / "none.txt").string()); });
	EXPECT_FALSE(converted);
	EXPECT_FALSE(out.empty());
}

TEST_F(MagMapping_, ATextMapWithoutPixelsIsRefused)
{
	// MM9: no row of pixels left the longitudes per row 0, and the rows were divided by it
	const std::string txt = (dir / "map.txt").string();
	std::ofstream(txt) << "# a header\n#\n";
	bool converted = true;
	const std::string out = quietly([&] { converted = convertMagMap2bmp(txt); });
	EXPECT_FALSE(converted);
	EXPECT_FALSE(fs::exists(txt + ".bmp"));
	EXPECT_FALSE(out.empty())																		<< "reported";
}


TEST_F(MagMapping_, ATextMapOfOneRowIsOneRowHigh)
{
	// MM9: a row that never wraps to longitude 0 left the longitudes per row 0 as well
	const std::string txt = (dir / "map.txt").string();
	std::ofstream(txt) << "1.000000E+00 1.500000E+00 0.000000E+00 P\n1.000000E+00 1.500000E+00 3.141593E+00 N\n";
	bool converted = false;
	quietly([&] { converted = convertMagMap2bmp(txt); });
	ASSERT_TRUE(converted);
	hcImageRGBA image;
	ASSERT_TRUE(image.load(txt + ".bmp"));
	EXPECT_EQ(image.width, 2u);
	EXPECT_EQ(image.height, 1u);
	EXPECT_EQ(image.content(1, 0), char2RGBA8(255, 0, 0, 255));
}


TEST_F(MagMapping_, ATextMapOfRowsOfUnequalLengthIsRefused)
{
	// MM12: the pixels beyond the last full row were written below the image - out_of_range through the caller
	const std::string txt = (dir / "map.txt").string();
	std::ofstream(txt) << "1.0E+00 1.000000E+00 0.000000E+00 P\n1.0E+00 1.000000E+00 3.141593E+00 P\n"
						  "1.0E+00 2.000000E+00 0.000000E+00 N\n";
	bool converted = true;
	std::string out;
	EXPECT_NO_THROW(out = quietly([&] { converted = convertMagMap2bmp(txt); }));
	EXPECT_FALSE(converted);
	EXPECT_FALSE(fs::exists(txt + ".bmp"));
	EXPECT_FALSE(out.empty())																		<< "reported";
}

TEST_F(MagMapping_, ATextMapLineThatIsNoPixelIsRefused)
{
	// MM10: the pattern's group was read unmatched - bad_lexical_cast through the caller
	const std::string txt = (dir / "map.txt").string();
	std::ofstream(txt) << "1.000000E+00 1.500000E+00 0.000000E+00 P\nnot a pixel\n";
	bool converted = true;
	std::string out;
	EXPECT_NO_THROW(out = quietly([&] { converted = convertMagMap2bmp(txt); }));
	EXPECT_FALSE(converted);
	EXPECT_FALSE(out.empty())																		<< "reported";
}


TEST(drawEcliptic_, TheEclipticIsDrawnWhereEarthLooksDown)
{
	// a degree a row, four a column: at CR 2100 (summer 2010) the Earth looked down from 4 to 7 degrees north - the band blends
	// black into the image within a degree of it, as dark as it is near; nothing else is touched
	const uint red = char2RGBA8(255, 0, 0, 255);
	hcImageRGBA image(90, 180, red);
	drawEcliptic(image, 1.0, false, 2100);
	for (uint x = 0; x < image.width; ++x)
	{
		uint darkened = 0;
		for (uint y = 0; y < image.height; ++y)
		{
			const uint c = image.content(x, y);
			if (c == red)	continue;
			++darkened;
			const hcFloat latitude = 90.0 - (image.height - 1 - y) * 180.0 / (image.height - 1);
			EXPECT_GT(latitude, 3.0)																<< x << "/" << y;
			EXPECT_LT(latitude, 8.0)																<< x << "/" << y;
			EXPECT_EQ(c & 0xFFFFFF00u, 0xFF000000u)												<< "red darkened, opaque: " << std::hex << c;
		}
		EXPECT_GE(darkened, 1u)																		<< "column " << x;
		EXPECT_LE(darkened, 3u)																		<< "column " << x;
	}
}

//------------------------------------------------------------------------------------------------------------
// the contract after the refactoring (pass F)

static_assert(std::is_nothrow_move_constructible_v<MagMapping> && std::is_nothrow_move_assignable_v<MagMapping>,
			  "the lines are taken over, not copied");
static_assert(std::is_copy_constructible_v<MagMapping> && std::is_copy_assignable_v<MagMapping>, "copied with its lines");
static_assert(std::has_virtual_destructor_v<MagMapping>, "deleted through it as a DMagMapping");
static_assert(std::is_same_v<decltype(std::declval<const MagMapping &>()(0u, 0u)), const Magline &>,
			  "a const mapping's lines are read, not written");
