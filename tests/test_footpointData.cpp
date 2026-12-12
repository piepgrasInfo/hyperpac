// Tests for src/footpointData — one record of the EUV footpoint analysis (pfssSolution's): a solution, the mapping
// and the EUV map it was compared with, the statistics of the EUV map at the open field lines' footpoints and
// elsewhere; written as one line of a record file and read back; the file cleared of duplicate records.
// Characterization first, against the code as it was (refactor/units/src/footpointData/plan.md).

#include <gtest/gtest.h>

#include "src/footpointData.h"
#include "src/pfssSolutionInfo.h"
#include "engine/hcConstants.h"

#include <cmath>
#include <filesystem>
#include <fstream>
#include <iterator>
#include <sstream>
#include <string>
#include <type_traits>
#include <unistd.h>
#include <vector>

namespace {

PFSSsolutionInfo solution(uint cr = 2100, methodID method = METH_NUMERIC, hcFloat ell = 1.0)
{
	return PFSSsolutionInfo(SynopticInfo(ORIGIN_WSO, 0.9, cr, 0), sizeof(hcFloat), MODEL_PFSS, method, GROUP_KIEL,
							2.5 * r_sol, ell, 0, 35, 87, 175);
}

// statistics whose every number tells where it came from
ImageStatistics stats(hcFloat base)
{
	std::vector<hcFloat> sorted(19);
	for (uint i = 0; i < sorted.size(); ++i)
		sorted[i] = base + i;
	return ImageStatistics(percentiles::fromSortedSamples(sorted.data(), 19), 100 + static_cast<uint>(base), base + 0.5,
						   base + 0.25);
}

FootpointData record(uint cr = 2100, euvID wl = W195, hcFloat latThresh = 0.3)
{
	return FootpointData(solution(cr), stats(10), stats(20), stats(30), stats(40), stats(50), 90, 180, 0.95, latThresh, wl,
						 360, 180, 7, 1.25, 0.5);
}

std::vector<std::string> fields(const std::string &line)
{
	std::istringstream in(line);
	return {std::istream_iterator<std::string>(in), std::istream_iterator<std::string>()};
}

::testing::AssertionResult sameStats(const ImageStatistics &a, const ImageStatistics &b)
{
	if (a.numPixels != b.numPixels)
		return ::testing::AssertionFailure() << "pixels " << a.numPixels << " vs " << b.numPixels;
	if (std::fabs(a.mean - b.mean) > 1E-4 || std::fabs(a.stddev - b.stddev) > 1E-4)
		return ::testing::AssertionFailure() << "mean/stddev " << a.mean << "/" << a.stddev << " vs " << b.mean << "/" << b.stddev;
	if (std::fabs(a.perc.perc50() - b.perc.perc50()) > 1E-4)
		return ::testing::AssertionFailure() << "median " << a.perc.perc50() << " vs " << b.perc.perc50();
	return ::testing::AssertionSuccess();
}

class FootpointFile : public ::testing::Test
{
protected:
	std::filesystem::path file = std::filesystem::temp_directory_path()
								 / ("hyperpac_test_footpoints_" + std::to_string(getpid()) + ".fs");
	void TearDown() override { std::filesystem::remove(file); }
	std::vector<std::string> lines() const
	{
		std::ifstream in(file);
		std::vector<std::string> all;
		for (std::string line; std::getline(in, line);)
			all.push_back(line);
		return all;
	}
};

}	// namespace

//------------------------------------------------------------------------------------------------------------
// a record

TEST(FootpointData_, ADefaultRecordHasNoThresholdAndNoWavelength)
{
	const FootpointData none;
	EXPECT_EQ(none.mapNumTheta, 0u);
	EXPECT_EQ(none.mapMaxSinLat, 1.0);
	EXPECT_TRUE(std::isinf(none.latThresh));
	EXPECT_EQ(none.wavelength, WUNKNOWN);
	EXPECT_EQ(none.euvNumInvalidPixels, 0u);
	EXPECT_EQ(none.ratioRand, 0.0);
	EXPECT_EQ(none.ratioOC, 0.0);
	EXPECT_EQ(none.statsFoot.numPixels, 0u);
}

TEST(FootpointData_, ARecordKeepsWhatItIsMadeOf)
{
	const FootpointData data = record();
	EXPECT_EQ(data.solutionInfo.CRnum, 2100u);
	EXPECT_EQ(data.statsEUVcopy.numPixels, 110u);
	EXPECT_EQ(data.statsFoot.numPixels, 120u);
	EXPECT_EQ(data.statsOpen.numPixels, 130u);
	EXPECT_EQ(data.statsClosed.numPixels, 140u);
	EXPECT_EQ(data.statsRandMean.numPixels, 150u);
	EXPECT_EQ(data.mapNumTheta, 90u);
	EXPECT_EQ(data.mapNumPhi, 180u);
	EXPECT_EQ(data.mapMaxSinLat, 0.95);
	EXPECT_EQ(data.latThresh, 0.3);
	EXPECT_EQ(data.wavelength, W195);
	EXPECT_EQ(data.euvNumTheta, 360u);
	EXPECT_EQ(data.euvNumPhi, 180u);
	EXPECT_EQ(data.euvNumInvalidPixels, 7u);
	EXPECT_EQ(data.ratioRand, 1.25);
	EXPECT_EQ(data.ratioOC, 0.5);

	FootpointData copy;
	copy = data;
	EXPECT_EQ(copy.statsClosed.numPixels, 140u);
	EXPECT_EQ(FootpointData(data).ratioOC, 0.5);
}

//------------------------------------------------------------------------------------------------------------
// its line

TEST(FootpointData_, ALineIsTheWavelengthTheSolutionTheMapAndFiveStatistics)
{
	const std::vector<std::string> f = fields(record().toString());
	ASSERT_EQ(f.size(), 1u + 10u + 9u + 5u * 22u);
	EXPECT_EQ(f[0], getStringFromEUVid(W195));
	EXPECT_EQ(f[1], "2100")																	<< "the solution's";
	EXPECT_EQ(f[11], "90")																	<< "the map's";
	EXPECT_EQ(f[12], "180");
	EXPECT_EQ(f[13], "0.9500");
	EXPECT_EQ(f[14], "0.3000")																<< "the latitude threshold";
	EXPECT_EQ(f[17], "7");
	EXPECT_EQ(f[18], "1.2500");
	EXPECT_EQ(f[19], "0.5000");
	EXPECT_EQ(f[20], "110")																	<< "the EUV map's statistics";
	EXPECT_EQ(f[42], "120")																	<< "the footpoints'";
	EXPECT_EQ(f[108], "150")																<< "the random footpoints'";
}

TEST(FootpointData_, ALineIsReadBack)
{
	const FootpointData data = record();
	const FootpointData read(data.toString());
	EXPECT_EQ(read.wavelength, W195);
	EXPECT_EQ(read.solutionInfo.CRnum, 2100u);
	EXPECT_EQ(read.solutionInfo.instrument, ORIGIN_WSO);
	EXPECT_EQ(read.solutionInfo.method, METH_NUMERIC);
	EXPECT_NEAR(read.solutionInfo.rss, 2.5 * r_sol, 1.0);
	EXPECT_EQ(read.solutionInfo.numR, 35u);
	EXPECT_EQ(read.solutionInfo.numTheta, 87u);
	EXPECT_EQ(read.solutionInfo.numPhi, 175u);
	EXPECT_NEAR(read.solutionInfo.maxSinLat, 0.9, 1E-4);
	EXPECT_EQ(read.mapNumTheta, 90u);
	EXPECT_EQ(read.mapNumPhi, 180u);
	EXPECT_NEAR(read.mapMaxSinLat, 0.95, 1E-4);
	EXPECT_NEAR(read.latThresh, 0.3, 1E-4);
	EXPECT_EQ(read.euvNumTheta, 360u);
	EXPECT_EQ(read.euvNumPhi, 180u);
	EXPECT_EQ(read.euvNumInvalidPixels, 7u);
	EXPECT_NEAR(read.ratioRand, 1.25, 1E-4);
	EXPECT_NEAR(read.ratioOC, 0.5, 1E-4);
	EXPECT_TRUE(sameStats(read.statsEUVcopy, data.statsEUVcopy));
	EXPECT_TRUE(sameStats(read.statsFoot, data.statsFoot));
	EXPECT_TRUE(sameStats(read.statsOpen, data.statsOpen));
	EXPECT_TRUE(sameStats(read.statsClosed, data.statsClosed));
	EXPECT_TRUE(sameStats(read.statsRandMean, data.statsRandMean));
	EXPECT_TRUE(FootpointData(data.toString()) == data)										<< "the same record";
}

TEST(FootpointData_, TheLineHoldsNeitherTheModelNorTheGroup)
{
	PFSSsolutionInfo info = solution();
	info.model = MODEL_CSSS;
	info.group = GROUP_STANFORD;
	const FootpointData data(info, stats(10), stats(20), stats(30), stats(40), stats(50), 90, 180, 0.95, 0.3, W195, 360, 180,
							 7, 1.25, 0.5);
	const FootpointData read(data.toString());
	EXPECT_EQ(read.solutionInfo.model, MODEL_PFSS)											<< "read back as PFSS";
	EXPECT_EQ(read.solutionInfo.group, GROUP_KIEL)											<< "and Kiel";
}

TEST(FootpointData_, NoThresholdIsWrittenAndReadAsInfinity)
{
	const FootpointData read(record(2100, W195, INFINITY).toString());
	EXPECT_TRUE(std::isinf(read.latThresh));
}

TEST(FootpointData_, ALineThatIsNoRecordIsReportedAndLeavesTheDefaults)
{
	testing::internal::CaptureStderr();
	const FootpointData read("W195 2100 GridSph WSO");
	const std::string said = testing::internal::GetCapturedStderr();
	EXPECT_NE(said.find("W195 2100 GridSph WSO"), std::string::npos)						<< said;
	EXPECT_EQ(read.wavelength, WUNKNOWN);
	EXPECT_EQ(read.mapNumTheta, 0u);
}

//------------------------------------------------------------------------------------------------------------
// the same record, the order of records

TEST(FootpointData_, TwoRecordsAreTheSameForTheSameSolutionMapThresholdAndWavelength)
{
	FootpointData a = record(), b = record();
	b.statsFoot = stats(99);
	b.ratioRand = 9.0;
	b.euvNumInvalidPixels = 1;
	EXPECT_TRUE(a == b)																		<< "the results do not count";
	b.mapMaxSinLat = 0.95 + 1E-7;
	EXPECT_TRUE(a == b)																		<< "1E-6 apart are the same";
	b = record(2100, W171);
	EXPECT_FALSE(a == b);
	b = record(2100, W195, 0.4);
	EXPECT_FALSE(a == b);
	b = record(2101);
	EXPECT_FALSE(a == b);
	b = record();
	b.mapNumPhi = 90;
	EXPECT_FALSE(a == b);
}

TEST(FootpointData_, RecordsAreOrderedBySolutionMapThresholdAndWavelength)
{
	FootpointData a = record(2100), b = record(2101);
	EXPECT_TRUE(b > a);
	EXPECT_TRUE(a < b);
	EXPECT_TRUE(a <= b);
	EXPECT_FALSE(a >= b);
	EXPECT_TRUE(a >= a);
	EXPECT_TRUE(a <= a);
	EXPECT_FALSE(a < a);
	EXPECT_FALSE(a > a);

	a = record(2100, W195, 0.3);
	b = record(2100, W195, 0.4);
	EXPECT_TRUE(b > a)																		<< "by threshold";
	a = record(2100, W171);
	b = record(2100, W195);
	EXPECT_TRUE(b > a)																		<< "by wavelength";
}

//------------------------------------------------------------------------------------------------------------
// the file

TEST_F(FootpointFile, DuplicateRecordsAreClearedAndTheRestSorted)
{
	{
		std::ofstream out(file);
		out << record(2102).toString() << "\n" << record(2100).toString() << "\n" << record(2101).toString() << "\n";
		FootpointData again = record(2100);
		again.ratioRand = 9.0;															// another result, the same record
		out << again.toString() << "\n" << record(2100, W171).toString() << "\n";
	}
	testing::internal::CaptureStdout();
	clearDuplicateEntriesFromFootpointFile(file.string());
	const std::string said = testing::internal::GetCapturedStdout();
	EXPECT_NE(said.find("Duplicate data found!"), std::string::npos);

	const std::vector<std::string> all = lines();
	ASSERT_EQ(all.size(), 4u);
	const FootpointData first(all[0]), second(all[1]), third(all[2]), fourth(all[3]);
	EXPECT_EQ(first.solutionInfo.CRnum, 2100u);
	EXPECT_EQ(first.wavelength, W171);
	EXPECT_EQ(second.solutionInfo.CRnum, 2100u);
	EXPECT_EQ(second.wavelength, W195);
	EXPECT_EQ(third.solutionInfo.CRnum, 2101u);
	EXPECT_EQ(fourth.solutionInfo.CRnum, 2102u);
}

TEST_F(FootpointFile, ABlankLineIsSkippedAndADamagedOneKept)
{
	// FD1 (refactor/BUGS.md): both became a record of defaults, written back - the damaged line's data lost
	{
		std::ofstream out(file);
		out << record(2101).toString() << "\n\n   \nW195 2100 GridSph damaged\n" << record(2100).toString() << "\n";
	}
	testing::internal::CaptureStderr();
	testing::internal::CaptureStdout();
	clearDuplicateEntriesFromFootpointFile(file.string());
	testing::internal::GetCapturedStdout();
	const std::string said = testing::internal::GetCapturedStderr();
	EXPECT_NE(said.find("W195 2100 GridSph damaged"), std::string::npos)						<< said;

	const std::vector<std::string> all = lines();
	ASSERT_EQ(all.size(), 3u);
	EXPECT_EQ(FootpointData(all[0]).solutionInfo.CRnum, 2100u);
	EXPECT_EQ(FootpointData(all[1]).solutionInfo.CRnum, 2101u);
	EXPECT_EQ(all[2], "W195 2100 GridSph damaged")											<< "kept as it was, after the records";
}

TEST_F(FootpointFile, AFileIsSortedWithItsDuplicates)
{
	// sortFootpointFile was empty; written as decided at the gate: the clearing without the clearing
	{
		std::ofstream out(file);
		FootpointData again = record(2100);
		again.ratioRand = 9.0;
		out << record(2102).toString() << "\n" << record(2100).toString() << "\n" << again.toString() << "\n"
			<< "damaged\n" << record(2101).toString() << "\n";
	}
	testing::internal::CaptureStderr();
	sortFootpointFile(file.string());
	testing::internal::GetCapturedStderr();

	const std::vector<std::string> all = lines();
	ASSERT_EQ(all.size(), 5u);
	EXPECT_EQ(FootpointData(all[0]).solutionInfo.CRnum, 2100u);
	EXPECT_EQ(FootpointData(all[1]).solutionInfo.CRnum, 2100u)								<< "both kept";
	EXPECT_EQ(FootpointData(all[2]).solutionInfo.CRnum, 2101u);
	EXPECT_EQ(FootpointData(all[3]).solutionInfo.CRnum, 2102u);
	EXPECT_EQ(all[4], "damaged");
}

TEST(FootpointData_, DumpPrintsTheRecord)
{
	testing::internal::CaptureStdout();
	record().dump();
	const std::string out = testing::internal::GetCapturedStdout();
	EXPECT_NE(out.find("Dumping FootpointData"), std::string::npos);
	EXPECT_NE(out.find("euvNumInvalidPixels:7"), std::string::npos)						<< out;
}

//------------------------------------------------------------------------------------------------------------
// the contract, after the refactoring

static_assert(std::is_default_constructible_v<FootpointData> && std::is_copy_constructible_v<FootpointData>
			  && std::is_nothrow_move_constructible_v<FootpointData> == std::is_nothrow_move_constructible_v<PFSSsolutionInfo>,
			  "a value, copied by the rule of zero");
static_assert(!std::is_convertible_v<std::string, FootpointData>, "a line is read on purpose: the constructor is explicit");

TEST(FootpointData_, ALineTheOldCodeWroteIsReadAndWrittenAlike)
{
	// record(2101) as the code before the refactoring wrote it (the FD1 test's failure printed it, d69d319)
	const std::string golden =
		"W195 2101    GridSph        WSO 2.5000 1.0000    0   35   87  175 0.9000    90  180 0.9500 0.3000  360  180      7 "
		"1.2500 0.5000    110 10.5000 10.2500  10.0000  10.0000  10.0000  10.0000  11.0000  13.0000  14.0000  15.0000  "
		"17.0000  19.0000  21.0000  23.0000  24.0000  25.0000  27.0000  28.0000  28.0000  28.0000  28.0000    120 20.5000 "
		"20.2500  20.0000  20.0000  20.0000  20.0000  21.0000  23.0000  24.0000  25.0000  27.0000  29.0000  31.0000  "
		"33.0000  34.0000  35.0000  37.0000  38.0000  38.0000  38.0000  38.0000    130 30.5000 30.2500  30.0000  30.0000  "
		"30.0000  30.0000  31.0000  33.0000  34.0000  35.0000  37.0000  39.0000  41.0000  43.0000  44.0000  45.0000  "
		"47.0000  48.0000  48.0000  48.0000  48.0000    140 40.5000 40.2500  40.0000  40.0000  40.0000  40.0000  41.0000  "
		"43.0000  44.0000  45.0000  47.0000  49.0000  51.0000  53.0000  54.0000  55.0000  57.0000  58.0000  58.0000  "
		"58.0000  58.0000    150 50.5000 50.2500  50.0000  50.0000  50.0000  50.0000  51.0000  53.0000  54.0000  55.0000  "
		"57.0000  59.0000  61.0000  63.0000  64.0000  65.0000  67.0000  68.0000  68.0000  68.0000  68.0000 ";
	EXPECT_EQ(record(2101).toString(), golden)												<< "written as before";
	EXPECT_EQ(FootpointData(golden).toString(), golden)										<< "read and written again, alike";
}

TEST_F(FootpointFile, SortingASortedFileChangesNothing)
{
	{
		std::ofstream out(file);
		out << record(2102).toString() << "\n" << record(2100).toString() << "\n" << record(2101, W171).toString() << "\n";
	}
	sortFootpointFile(file.string());
	const std::vector<std::string> once = lines();
	sortFootpointFile(file.string());
	EXPECT_EQ(lines(), once);
	testing::internal::CaptureStdout();
	clearDuplicateEntriesFromFootpointFile(file.string());
	EXPECT_EQ(testing::internal::GetCapturedStdout().find("Duplicate"), std::string::npos)	<< "no duplicates, none said";
	EXPECT_EQ(lines(), once)																<< "nor cleared";
}
