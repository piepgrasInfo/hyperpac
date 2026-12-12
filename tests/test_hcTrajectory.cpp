// Characterization tests for engine/hcTrajectory — a spacecraft's positions over time, read from the project's own
// trajectory files (hcTrajectory) and drawn as a line (hcDTrajectory), and the offline tools that make those files from
// the missions' formats and from SPICE. Written before the refactoring, against the code as it was
// (refactor/units/engine/hcTrajectory/plan.md). Where that behaviour was a bug, the test describes the correct
// behaviour, names the bug's id (the plan, refactor/BUGS.md) and is skipped until its own fix. Two findings are
// deferred and pinned as they were, then fixed as their pages beside the plan propose: TR14, the positions' precision
// (positions-precision.pdf), and TR6, the line's window after 136 years (window-wrap.pdf).
//
// The trajectories here are synthetic: ranges, latitudes and longitudes exact in float, so that reading them back
// loses nothing, and dates in UTC on whole seconds, as the files hold them.

#include "tests/support/headlessGL.h"	// first: GLEW before GL

#include <gtest/gtest.h>

#include "engine/hcTrajectory.h"
#include "engine/hcConstants.h"
#include "engine/math/hcCoordTransform.h"
#include "engine/spice.h"

#include <cmath>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <iomanip>
#include <memory>
#include <sstream>
#include <string>
#include <type_traits>
#include <utility>
#include <vector>

#include <unistd.h>

namespace fs = std::filesystem;

namespace {

constexpr int128 day = 86400 * hcDate::facSec;

// a directory of its own for each test, removed afterwards
class TempDir{
public:
	TempDir()
	{
		const ::testing::TestInfo *info = ::testing::UnitTest::GetInstance()->current_test_info();
		path_ = fs::temp_directory_path()
				/ ("hcTrajectory_" + std::to_string(getpid()) + "_" + info->test_suite_name() + "_" + info->name());
		fs::remove_all(path_);
		fs::create_directories(path_);
	}
	TempDir(const TempDir &) = delete;
	TempDir &operator=(const TempDir &) = delete;
	~TempDir() { std::error_code ignored; fs::remove_all(path_, ignored); }

	std::string operator/(const std::string &name) const { return (path_ / name).string(); }
	std::string str() const { return path_.string(); }

private:
	fs::path path_;
};

// one line of a trajectory file: a date, the heliocentric range (m), ecliptic latitude and longitude (rad)
struct Fix{
	hcDate date;
	double r	= 0.0;
	double lat	= 0.0;
	double lon	= 0.0;
};

hcDate utc(long year, uint dayOfYear, uint hours = 0, uint minutes = 0, uint seconds = 0)
{
	return hcDate(year, dayOfYear, hours, minutes, seconds, HC_UTC, HC_GREGORIAN);
}

// daily fixes from 1 January 2001, midnight UTC (no leap second until the end of 2005); every value exact in float
std::vector<Fix> daily(uint n)
{
	std::vector<Fix> fixes;
	for(uint i=0; i<n; ++i)
		fixes.push_back({utc(2001, 0) + int128(i) * day, 137438953472.0 + 1048576.0 * i,
						 0.25 - 0.0009765625 * (i % 64), 0.5 + 0.0009765625 * (i % 1024)});
	return fixes;
}

// a trajectory file in the project's format, as save() writes one: comment lines, then "date range latitude
// longitude", here with every digit
void writeUK(const std::string &filename, const std::vector<Fix> &fixes)
{
	std::ofstream out(filename);
	out << "# a trajectory for the tests\n" << std::setprecision(17);
	for(const Fix &fix : fixes)
		out << fix.date.toString() << " " << fix.r << " " << fix.lat << " " << fix.lon << "\n";
}

std::vector<std::string> linesOf(const std::string &filename)
{
	std::vector<std::string> lines;
	std::ifstream in(filename);
	for(std::string line; std::getline(in, line);)
		lines.push_back(line);
	return lines;
}

// a place in the ecliptic frame from range, latitude and longitude
Vec3D place(double r, double lat, double lon)
{
	return Vec3D(r, PI / 2 - lat, lon).convCoordSpher2Cart();
}

Vec3D place(const Fix &fix)
{
	return place(fix.r, fix.lat, fix.lon);
}

::testing::AssertionResult near(const Vec3D &a, const Vec3D &b, double tolerance)
{
	for(uint i=0; i<3; ++i)
		if(!(std::fabs(a[i] - b[i]) <= tolerance))
			return ::testing::AssertionFailure() << "component " << i << ": " << a[i] << " vs " << b[i]
												 << " (tolerance " << tolerance << ")";
	return ::testing::AssertionSuccess();
}

// a millionth of the range: ample for the tests of reading and drawing; the round trips are checked exactly
constexpr double rel = 1e-6;

bool infinite(const Vec3D &v, double sign)
{
	return v[0] == sign * INFINITY && v[1] == sign * INFINITY && v[2] == sign * INFINITY;
}

}	// namespace

//------------------------------------------------------------------------------------------------------------
// reading

TEST(hcTrajectory, ADefaultTrajectoryIsEmpty)
{
	hcTrajectory trajectory;
	EXPECT_EQ(trajectory.getNumDataPoints(), 0u);
	EXPECT_EQ(trajectory.getDate(0), hcDate(2000, 0, 0, 12, 0, 0, HC_UTC, HC_GREGORIAN))	<< "out of range: J2000, UTC";
	EXPECT_TRUE(infinite(trajectory.evaluateAtIndex(0), 1.0));
	EXPECT_TRUE(near(trajectory.evaluateAt(utc(2001, 0)), Vec3D(0.0, 0.0, 0.0), 0.0))		<< "no data: the origin";
}

TEST(hcTrajectory, AFileIsReadPointByPoint)
{
	const TempDir dir;
	const std::vector<Fix> fixes = daily(3);
	writeUK(dir / "t.uk", fixes);

	hcTrajectory trajectory(dir / "t.uk", TRAJ_UK);
	ASSERT_EQ(trajectory.getNumDataPoints(), 3u)											<< "the comment line skipped";
	for(uint i=0; i<3; ++i)
	{
		EXPECT_EQ(trajectory.getDate(i), fixes[i].date);
		EXPECT_TRUE(near(trajectory.evaluateAtIndex(i), place(fixes[i]), rel * fixes[i].r));
	}
	EXPECT_TRUE(infinite(trajectory.evaluateAtIndex(3), 1.0))								<< "past the end";
	EXPECT_EQ(trajectory.getDate(3), hcDate(2000, 0, 0, 12, 0, 0, HC_UTC, HC_GREGORIAN));
}

TEST(hcTrajectory, ALineWithoutADateAndThreeNumbersIsSkipped)
{
	// TR16: such a line was read as a point at the Sun, range 0; data/trajectories/ace.uk ends in one
	const TempDir dir;
	const std::vector<Fix> fixes = daily(3);
	{
		std::ofstream out(dir / "t.uk");
		out << std::setprecision(17)
			<< fixes[0].date.toString() << " " << fixes[0].r << " " << fixes[0].lat << " " << fixes[0].lon << "\n"
			<< "\n"
			<< "no date 1 2 3\n"
			<< fixes[1].date.toString() << " " << fixes[1].r << " " << fixes[1].lat << " " << fixes[1].lon << "\n"
			<< fixes[2].date.toString() << " " << fixes[2].r << " 0.25 east\n"
			<< fixes[2].date.toString() << " " << fixes[2].r << " 0.25\n"
			<< fixes[2].date.toString();																// as ace.uk ends
	}
	hcTrajectory trajectory(dir / "t.uk", TRAJ_UK);
	ASSERT_EQ(trajectory.getNumDataPoints(), 2u);
	EXPECT_EQ(trajectory.getDate(0), fixes[0].date);
	EXPECT_EQ(trajectory.getDate(1), fixes[1].date);
	EXPECT_TRUE(near(trajectory.evaluateAtIndex(1), place(fixes[1]), rel * fixes[1].r));
}

TEST(hcTrajectory, AMissingFileGivesAnEmptyTrajectory)
{
	const TempDir dir;
	const hcTrajectory trajectory(dir / "none.uk", TRAJ_UK);
	EXPECT_EQ(trajectory.getNumDataPoints(), 0u);
}

TEST(hcTrajectory, OnlyTheProjectsOwnFormatIsRead)
{
	const TempDir dir;
	writeUK(dir / "t.uk", daily(3));
	const hcTrajectory trajectory(dir / "t.uk", TRAJ_ACE);
	EXPECT_EQ(trajectory.getNumDataPoints(), 0u);
}

TEST(hcTrajectory, TheColatitudeIsTakenWithDoublePrecision)
{
	// TR15: the colatitude was pi/2 - latitude with float's pi, 4.4e-8 rad off: 6 km at this range
	const TempDir dir;
	const Fix onTheEcliptic{utc(2001, 0), 137438953472.0, 0.0, 0.5}, above{utc(2001, 1), 137438953472.0, 0.25, 1.5};
	writeUK(dir / "t.uk", {onTheEcliptic, above});
	hcTrajectory trajectory(dir / "t.uk", TRAJ_UK);
	EXPECT_NEAR(trajectory.evaluateAtIndex(0)[2], 0.0, 1e-3)												<< "metres";
	EXPECT_TRUE(near(trajectory.evaluateAtIndex(1), place(above), 1e-3));
	EXPECT_TRUE(near(trajectory.evaluateAt(onTheEcliptic.date + day / 2), 0.5 * place(onTheEcliptic) + 0.5 * place(above),
					 1e-3));
}

TEST(hcTrajectory, ThePlaceBetweenTwoPointsIsOnTheChord)
{
	const TempDir dir;
	const std::vector<Fix> fixes = daily(3);
	writeUK(dir / "t.uk", fixes);
	hcTrajectory trajectory(dir / "t.uk", TRAJ_UK);

	const Vec3D p0 = trajectory.evaluateAtIndex(0), p1 = trajectory.evaluateAtIndex(1);
	EXPECT_TRUE(near(trajectory.evaluateAt(fixes[0].date), p0, 1e-6 * fixes[0].r))			<< "the first date";
	EXPECT_TRUE(near(trajectory.evaluateAt(fixes[1].date), p1, 1e-6 * fixes[0].r))			<< "a point's own date";
	EXPECT_TRUE(near(trajectory.evaluateAt(fixes[0].date + day / 4), 0.75 * p0 + 0.25 * p1, 1e-6 * fixes[0].r))
																							<< "linear in time, in cartesian coordinates";
}

TEST(hcTrajectory, OutsideTheTrajectoryThePlaceIsInfinite)
{
	const TempDir dir;
	const std::vector<Fix> fixes = daily(3);
	writeUK(dir / "t.uk", fixes);
	hcTrajectory trajectory(dir / "t.uk", TRAJ_UK);

	EXPECT_TRUE(infinite(trajectory.evaluateAt(fixes[0].date + (-1)), -1.0))				<< "before: minus infinity";
	EXPECT_TRUE(infinite(trajectory.evaluateAt(fixes[2].date + 1), 1.0))					<< "after: infinity";
}

TEST(hcTrajectory, AtTheLastDateThePlaceIsTheLastPoint)
{
	// TR1: the search for the next point walked past the arrays at exactly the last date (heap-buffer-overflow)
	const TempDir dir;
	const std::vector<Fix> fixes = daily(3);
	writeUK(dir / "t.uk", fixes);
	hcTrajectory trajectory(dir / "t.uk", TRAJ_UK);
	EXPECT_TRUE(near(trajectory.evaluateAt(fixes[2].date), trajectory.evaluateAtIndex(2), 0.0));

	writeUK(dir / "one.uk", {fixes[0]});
	hcTrajectory one(dir / "one.uk", TRAJ_UK);
	ASSERT_EQ(one.getNumDataPoints(), 1u);
	EXPECT_TRUE(near(one.evaluateAt(fixes[0].date), one.evaluateAtIndex(0), 0.0))			<< "a one-point trajectory";
}

TEST(hcTrajectory, CopiesAndAssignmentsAreDeep)
{
	const TempDir dir;
	const std::vector<Fix> fixes = daily(5);
	writeUK(dir / "t.uk", fixes);
	hcTrajectory original(dir / "t.uk", TRAJ_UK);

	hcTrajectory copy(original);
	hcTrajectory assigned;
	assigned = original;
	ASSERT_TRUE(original.changeCadance(86400 * 4));
	ASSERT_EQ(original.getNumDataPoints(), 2u);

	for(const hcTrajectory *other : {&copy, &assigned})
	{
		ASSERT_EQ(other->getNumDataPoints(), 5u);
		for(uint i=0; i<5; ++i)
			EXPECT_EQ(other->getDate(i), fixes[i].date);
	}

	hcTrajectory &self = assigned;
	assigned = self;
	EXPECT_EQ(assigned.getNumDataPoints(), 5u)												<< "self-assignment";
}

//------------------------------------------------------------------------------------------------------------
// the cadence, saving

TEST(hcTrajectory, TheCadenceKeepsTheFirstPointThenOneEveryIntervalAndTheLast)
{
	const TempDir dir;
	const std::vector<Fix> fixes = daily(11);
	writeUK(dir / "t.uk", fixes);
	hcTrajectory trajectory(dir / "t.uk", TRAJ_UK);

	ASSERT_TRUE(trajectory.changeCadance(3 * 86400));
	ASSERT_EQ(trajectory.getNumDataPoints(), 5u);
	const uint kept[] = {0, 3, 6, 9, 10};
	for(uint i=0; i<5; ++i)
	{
		EXPECT_EQ(trajectory.getDate(i), fixes[kept[i]].date);
		EXPECT_TRUE(near(trajectory.evaluateAtIndex(i), place(fixes[kept[i]]), rel * fixes[0].r));
	}
}

TEST(hcTrajectory, ACadenceOfZeroKeepsEveryPoint)
{
	const TempDir dir;
	writeUK(dir / "t.uk", daily(4));
	hcTrajectory trajectory(dir / "t.uk", TRAJ_UK);
	ASSERT_TRUE(trajectory.changeCadance(0));
	EXPECT_EQ(trajectory.getNumDataPoints(), 4u);

	hcTrajectory empty;
	EXPECT_FALSE(empty.changeCadance(86400))													<< "nothing to thin";
}

TEST(hcTrajectory, ASavedTrajectoryIsReadBackBitForBit)
{
	// TR14 (positions-precision.pdf): save() wrote six significant digits and the reader read floats - 137438953472 m
	// became 1.37439e+11, a range of Ulysses' 4 090 km off
	const TempDir dir;
	std::vector<Fix> fixes = daily(3);
	fixes[1].r		= 123456789012.34567;															// no float has these
	fixes[1].lat	= 0.12345678901234567;
	fixes[1].lon	= 2.3456789012345678;
	writeUK(dir / "t.uk", fixes);
	hcTrajectory trajectory(dir / "t.uk", TRAJ_UK);
	ASSERT_EQ(trajectory.getNumDataPoints(), 3u);
	EXPECT_TRUE(near(trajectory.evaluateAtIndex(1), place(fixes[1]), 0.0))							<< "read as doubles";
	ASSERT_TRUE(trajectory.save(dir / "saved.uk"));

	const std::vector<std::string> lines = linesOf(dir / "saved.uk");
	ASSERT_EQ(lines.size(), 8u);
	for(uint i=0; i<5; ++i)
		EXPECT_EQ(lines[i][0], '#')																<< "five lines of header";
	EXPECT_EQ(lines[5], fixes[0].date.toString() + " 137438953472 0.25 0.5")						<< "a double's digits, no more";

	hcTrajectory reread(dir / "saved.uk", TRAJ_UK);
	ASSERT_EQ(reread.getNumDataPoints(), 3u);
	for(uint i=0; i<3; ++i)
	{
		EXPECT_EQ(reread.getDate(i), fixes[i].date);
		EXPECT_TRUE(near(reread.evaluateAtIndex(i), trajectory.evaluateAtIndex(i), 0.0))			<< "point " << i;
	}
}

TEST(hcTrajectory, SavingNothingOrToNowhereFails)
{
	const TempDir dir;
	hcTrajectory empty;
	EXPECT_FALSE(empty.save(dir / "empty.uk"));

	writeUK(dir / "t.uk", daily(2));
	hcTrajectory trajectory(dir / "t.uk", TRAJ_UK);
	EXPECT_FALSE(trajectory.save(dir.str()))													<< "a directory";
}

//------------------------------------------------------------------------------------------------------------
// the tools: the missions' formats, SPICE and thinning, into the project's format

namespace {

// a file's trajectory compared with the places expected: what a tool computed, read back as written
void expectTrajectory(const std::string &filename, const std::vector<hcDate> &dates, const std::vector<Vec3D> &places)
{
	hcTrajectory trajectory(filename, TRAJ_UK);
	ASSERT_EQ(trajectory.getNumDataPoints(), dates.size());
	for(uint i=0; i<dates.size(); ++i)
	{
		EXPECT_EQ(trajectory.getDate(i), dates[i])												<< "point " << i;
		EXPECT_TRUE(near(trajectory.evaluateAtIndex(i), places[i], 1e-12 * places[i].length()))	<< "point " << i;
	}
}

// a place as the converters compute it, from the cartesian one: range, latitude and longitude, put back together
Vec3D throughSpherical(const Vec3D &cartesian)
{
	const Vec3D spherical = cartesian.convCoordCart2Spher();
	return place(spherical[0], PI / 2 - spherical[1], spherical[2]);
}

bool kernelsPresent() { return fs::exists("../data/kernels/de430.bsp"); }

// the tools that transform through SPICE (GSE2HAE, HEEQ2HAE), and createFromSpice
class hcTrajectorySpice : public ::testing::Test
{
protected:
	static void SetUpTestSuite() { if (kernelsPresent()) Spicer::initialize(); }
	void SetUp() override { if (!kernelsPresent()) GTEST_SKIP() << "no SPICE kernels under ../data/kernels"; }
};

}	// namespace

TEST_F(hcTrajectorySpice, ACEsGSEPositionsBecomeEcliptic)
{
	const TempDir dir;
	{
		std::ofstream in(dir / "ace.txt");
		in << "#Daily ACE position in GSE and J2000 GCI coordinate systems\n"
		   << "2001\t1\t0\t0\t1.4E+06\t2.0E+05\t-1.0E+05\t0\t0\t0\n"
		   << "2001\t2\t0\t1\t9.9E+06\t9.9E+06\t9.9E+06\t0\t0\t0\n"									// flagged invalid
		   << "2001\t3\t0\t0\t1.5E+06\t-2.0E+05\t1.0E+05\t0\t0\t0\n"
		   << "2001\t4\t0\t0\t1.6E+06\t1.0E+05\t0.0E+00\t0\t0\t0\n";
	}
	ASSERT_TRUE(hcTrajectory::convertACE(dir / "ace.txt", dir / "ace.uk", 0));

	const std::vector<hcDate> dates = {utc(2001, 0), utc(2001, 2), utc(2001, 3)};
	const std::vector<Vec3D> gse = {Vec3D(1.4e9, 2.0e8, -1.0e8), Vec3D(1.5e9, -2.0e8, 1.0e8), Vec3D(1.6e9, 1.0e8, 0.0)};
	std::vector<Vec3D> places;
	for(uint i=0; i<3; ++i)
		places.push_back(throughSpherical(GSE2HAE(gse[i], dates[i])));
	expectTrajectory(dir / "ace.uk", dates, places);

	ASSERT_TRUE(hcTrajectory::convertACE(dir / "ace.txt", dir / "ace2.uk", 3 * 86400));
	expectTrajectory(dir / "ace2.uk", {dates[0], dates[2]}, {places[0], places[2]});			// three days apart
}

TEST(hcTrajectoryTools, SOHOsDailyFilesAreJoinedInDateOrder)
{
	const TempDir dir;
	const auto sohoLine = [](uint doy, uint year, const std::string &hec)
	{
		std::string line = "x x " + std::to_string(year) + " " + std::to_string(doy) + " 43200000";
		for(uint i=5; i<26; ++i)
			line += " 0";
		line += " " + hec;
		for(uint i=29; i<38; ++i)
			line += " 0";
		return line + "\n";
	};
	{
		std::ofstream second(dir / "SO_OR_PRE_20010102.DAT");
		second << sohoLine(2, 2001, "1.0E+08 2.0E+07 -3.0E+06");
		std::ofstream first(dir / "SO_OR_PRE_20010101.DAT");
		first << sohoLine(1, 2001, "-1.0E+08 3.0E+07 2.0E+06") << sohoLine(1, 1990, "5 5 5");		// a corrupted year
	}
	ASSERT_TRUE(hcTrajectory::convertSOHO(dir.str(), dir / "soho.uk", 0));

	// noon in TAI, SOHO's time standard
	const std::vector<hcDate> dates = {hcDate(2001, 0, 12, 0, 0, HC_TAI, HC_GREGORIAN),
									   hcDate(2001, 1, 12, 0, 0, HC_TAI, HC_GREGORIAN)};
	const std::vector<Vec3D> places = {throughSpherical(Vec3D(-1.0e11, 3.0e10, 2.0e9)),
									   throughSpherical(Vec3D(1.0e11, 2.0e10, -3.0e9))};
	expectTrajectory(dir / "soho.uk", dates, places);
}

TEST(hcTrajectoryTools, SOHOWithoutFilesFails)
{
	const TempDir dir;
	EXPECT_FALSE(hcTrajectory::convertSOHO(dir.str(), dir / "soho.uk", 0));
}

TEST_F(hcTrajectorySpice, UlyssesHeliographicPositionsBecomeEcliptic)
{
	const TempDir dir;
	{
		std::ofstream in(dir / "ulysses.csv");
		in << "# YYYY,MM,DD,YYYY,DOY,JD,HH,MM,SS,...\n"
		   << "1995,1,1,1995,1,2449718.5,0,0,0,10.0,20.0,30.0,1.34,200000000.0,1.0,30.0,-45.0,100.0,-20.0,5.0,123.0\n"
		   << "1995,1,2,1995,2,2449719.5,0,0,0,10.0,20.0,30.0,1.35,201000000.0,1.0,30.0,-46.0,101.0,-21.0,5.0,124.5\n";
	}
	testing::internal::CaptureStdout();
	const bool converted = hcTrajectory::convertUlysses(dir / "ulysses.csv", dir / "ulysses.uk", 0);
	testing::internal::GetCapturedStdout();
	ASSERT_TRUE(converted);

	const std::vector<hcDate> dates = {utc(1995, 0), utc(1995, 1)};
	std::vector<Vec3D> places;
	const double r[] = {2.0e11, 2.01e11}, lat[] = {-45.0, -46.0}, lon[] = {123.0, 124.5};
	for(uint i=0; i<2; ++i)
		places.push_back(throughSpherical(HGC2HAE_c(place(r[i], lat[i] * deg2rad, lon[i] * deg2rad), dates[i])));
	expectTrajectory(dir / "ulysses.uk", dates, places);
}

TEST(hcTrajectoryTools, UlyssesWithoutItsFileFails)
{
	const TempDir dir;
	EXPECT_FALSE(hcTrajectory::convertUlysses(dir / "none.csv", dir / "ulysses.uk", 0));
}

namespace {

// one line of a STEREO HEEQ file: year, day of year, second of day, a flag, x, y, z (km)
std::string heeqLine(uint year, uint doy, uint secondOfDay, const Vec3D &km)
{
	std::ostringstream line;
	line << year << "   " << doy << "  " << secondOfDay << " 1 " << std::setprecision(17) << km[0] << " " << km[1]
		 << " " << km[2] << "\n";
	return line.str();
}

}	// namespace

TEST_F(hcTrajectorySpice, STEREOsHEEQPositionsBecomeEcliptic)
{
	// convertStereo was an unfinished copy of the Ulysses parser; finished as decided at the gate
	const TempDir dir;
	const Vec3D a(-1.4e8, -7.6e7, 1.6e7), b(-1.3e8, -7.5e7, 1.5e7), c(1.2e8, 7.0e7, -1.0e7);
	std::ofstream(dir / "heeq.txt") << heeqLine(2014, 1, 0, a) << heeqLine(2014, 2, 0, b) << heeqLine(2014, 4, 600, c);
	ASSERT_TRUE(hcTrajectory::convertStereo(dir / "heeq.txt", dir / "stereo.uk", 0));

	// read in TT, written in UTC to the second
	const hcDate tt[] = {hcDate(2014, 0, 0, 0, 0), hcDate(2014, 1, 0, 0, 0), hcDate(2014, 3, 0, 10, 0)};
	const Vec3D km[] = {a, b, c};
	std::vector<hcDate> dates;
	std::vector<Vec3D> places;
	for(uint i=0; i<3; ++i)
	{
		dates.push_back(hcDate(tt[i].toString()));
		places.push_back(throughSpherical(HEEQ2HAE(km[i] * 1000.0, tt[i])));
	}
	expectTrajectory(dir / "stereo.uk", dates, places);

	ASSERT_TRUE(hcTrajectory::convertStereo(dir / "heeq.txt", dir / "stereo2.uk", 2 * 86400));
	expectTrajectory(dir / "stereo2.uk", {dates[0], dates[2]}, {places[0], places[2]});			// two days apart

	EXPECT_FALSE(hcTrajectory::convertStereo(dir / "none.txt", dir / "none.uk", 0))			<< "no input";
}

TEST_F(hcTrajectorySpice, STEREOsYearFilesAreJoinedInYearOrder)
{
	const TempDir dir;
	const Vec3D a(-1.4e8, -7.6e7, 1.6e7), b(-1.3e8, -7.5e7, 1.5e7), c(1.2e8, 7.0e7, -1.0e7);
	fs::create_directories(dir / "heeq");
	{
		std::ofstream y2007(dir / "heeq/position_behind_2007_HEEQ.txt");
		y2007 << heeqLine(2007, 1, 600, c);
		std::ofstream y2006(dir / "heeq/position_behind_2006_HEEQ.txt");
		y2006 << heeqLine(2006, 1, 0, a) << heeqLine(2006, 1, 3600, b);
	}
	ASSERT_TRUE(createSTEREOtrajectoryFromHEEQ(dir / "heeq", dir / "stereo.uk"));

	// read in TT, written in UTC to the second
	const std::vector<hcDate> tt = {hcDate(2006, 0, 0, 0, 0), hcDate(2006, 0, 1, 0, 0), hcDate(2007, 0, 0, 10, 0)};
	std::vector<hcDate> dates;
	std::vector<Vec3D> places;
	const Vec3D km[] = {a, b, c};
	for(uint i=0; i<3; ++i)
	{
		dates.push_back(hcDate(tt[i].toString()));
		places.push_back(throughSpherical(HEEQ2HAE(km[i] * 1000.0, tt[i])));
	}
	expectTrajectory(dir / "stereo.uk", dates, places);
}

TEST_F(hcTrajectorySpice, STEREOsFilesWithoutAYearAreLeftOut)
{
	// a file not named *YYYY_HEEQ* was read once for every year from 2006 to 2018, and other years' files not at all
	const TempDir dir;
	const Vec3D a(-1.4e8, -7.6e7, 1.6e7), b(1.2e8, 7.0e7, -1.0e7);
	fs::create_directories(dir / "heeq");
	std::ofstream(dir / "heeq/position_ahead_2019_HEEQ.txt") << heeqLine(2019, 1, 0, b);
	std::ofstream(dir / "heeq/position_ahead_2005_HEEQ.txt") << heeqLine(2005, 1, 0, a);
	std::ofstream(dir / "heeq/readme.txt") << heeqLine(2010, 1, 0, a);
	ASSERT_TRUE(createSTEREOtrajectoryFromHEEQ(dir / "heeq", dir / "stereo.uk"));

	const hcDate tt2005(2005, 0, 0, 0, 0), tt2019(2019, 0, 0, 0, 0);
	expectTrajectory(dir / "stereo.uk", {hcDate(tt2005.toString()), hcDate(tt2019.toString())},
					 {throughSpherical(HEEQ2HAE(a * 1000.0, tt2005)), throughSpherical(HEEQ2HAE(b * 1000.0, tt2019))});

	fs::create_directories(dir / "none");
	EXPECT_FALSE(createSTEREOtrajectoryFromHEEQ(dir / "none", dir / "nothing.uk"))			<< "no year files";
}

TEST(hcTrajectoryTools, AThinnedTrajectoryIsEvaluatedAtEveryStep)
{
	const TempDir dir;
	const std::vector<Fix> fixes = daily(11);
	writeUK(dir / "t.uk", fixes);
	reduceTrajectory(dir / "t.uk", dir / "reduced.uk", 3 * 86400);

	hcTrajectory original(dir / "t.uk", TRAJ_UK);
	const std::vector<hcDate> dates = {fixes[0].date, fixes[3].date, fixes[6].date, fixes[9].date};
	std::vector<Vec3D> places;
	for(const hcDate &date : dates)
		places.push_back(original.evaluateAt(date));
	expectTrajectory(dir / "reduced.uk", dates, places);
}

TEST(hcTrajectoryTools, AThinnedTrajectoryMayEndOnItsLastDate)
{
	// TR1: a step onto the last date evaluated past the arrays
	const TempDir dir;
	const std::vector<Fix> fixes = daily(11);
	writeUK(dir / "t.uk", fixes);
	reduceTrajectory(dir / "t.uk", dir / "reduced.uk", 5 * 86400);
	expectTrajectory(dir / "reduced.uk", {fixes[0].date, fixes[5].date, fixes[10].date},
					 {place(fixes[0]), place(fixes[5]), place(fixes[10])});
}

TEST_F(hcTrajectorySpice, ABodysPlacesAreTakenFromTheKernels)
{
	const TempDir dir;
	const hcDate start = utc(2010, 0), end = utc(2010, 2);
	testing::internal::CaptureStdout();
	const bool created = hcTrajectory::createFromSpice({}, "EARTH", start, end, dir / "earth.uk", 86400);
	testing::internal::GetCapturedStdout();
	ASSERT_TRUE(created);

	std::string earth = "EARTH";
	const std::vector<hcDate> dates = {start, start + day}; 												// the end left out
	std::vector<Vec3D> places;
	for(const hcDate &date : dates)
		places.push_back(throughSpherical(Spicer::getPosHAE_J2000(date, earth)));
	expectTrajectory(dir / "earth.uk", dates, places);
}

TEST_F(hcTrajectorySpice, AFileThatCannotBeWrittenFails)
{
	// the file was opened unchecked and written through a null FILE*
	const TempDir dir;
	fs::create_directories(dir / "taken");
	EXPECT_FALSE(hcTrajectory::createFromSpice({}, "EARTH", utc(2010, 0), utc(2010, 2), dir / "taken", 86400));
}

//------------------------------------------------------------------------------------------------------------
// the line

namespace {

class hcDTrajectory_ : public HeadlessGL {};

Vec3D vertex(const hcDFragmentND<3, 9> &strip, uint i)
{
	return Vec3D(strip.vbo_frag_data[i][0], strip.vbo_frag_data[i][1], strip.vbo_frag_data[i][2]);
}

// the line's vertices are the trajectory's points from posFirst to posLast, in the drawing scale
::testing::AssertionResult drawsTheWindow(hcDTrajectory &line, hcTrajectory &trajectory)
{
	if(line.numVertices != line.lastShown() - line.firstShown() + 1)
		return ::testing::AssertionFailure() << line.numVertices << " vertices for the window [" << line.firstShown() << ", "
											 << line.lastShown() << "]";
	for(uint i=0; i<line.numVertices; ++i)
	{
		Vec3D expected = trajectory.evaluateAtIndex(line.firstShown() + i);
		expected.scale(drawScale);
		::testing::AssertionResult close = near(vertex(line, i), expected, 1e-5 * expected.length());
		if(!close)
			return close << " at vertex " << i;
	}
	return ::testing::AssertionSuccess();
}

}	// namespace

TEST_F(hcDTrajectory_, AWrapperDrawsTheWholeTrajectory)
{
	const TempDir dir;
	writeUK(dir / "t.uk", daily(5));
	hcTrajectory trajectory(dir / "t.uk", TRAJ_UK);

	hcDTrajectory line(trajectory);
	EXPECT_FALSE(line.ownsTrajectory());
	EXPECT_EQ(&line.trajectory(), &trajectory);
	EXPECT_EQ(line.firstShown(), 0u);
	EXPECT_EQ(line.lastShown(), 4u);
	EXPECT_TRUE(drawsTheWindow(line, trajectory));
	EXPECT_EQ(line.drawOptions.renderingMode, static_cast<GLenum>(GL_LINE_STRIP));
}

TEST_F(hcDTrajectory_, AnOwnerReadsItsFile)
{
	const TempDir dir;
	const std::vector<Fix> fixes = daily(4);
	writeUK(dir / "t.uk", fixes);

	hcDTrajectory line(dir / "t.uk");
	EXPECT_TRUE(line.ownsTrajectory());
	EXPECT_EQ(&line.trajectory(), static_cast<const hcTrajectory *>(&line));
	ASSERT_EQ(line.getNumDataPoints(), 4u);
	EXPECT_EQ(line.getDate(3), fixes[3].date);
	EXPECT_TRUE(drawsTheWindow(line, line));
}

TEST_F(hcDTrajectory_, TheTrajectoryFunctionsActOnTheWrappedTrajectory)
{
	const TempDir dir;
	const std::vector<Fix> fixes = daily(5);
	writeUK(dir / "t.uk", fixes);
	hcTrajectory trajectory(dir / "t.uk", TRAJ_UK);
	hcDTrajectory line(trajectory);

	EXPECT_EQ(line.getNumDataPoints(), 5u);
	EXPECT_EQ(line.getDate(2), fixes[2].date);
	EXPECT_TRUE(near(line.evaluateAtIndex(2), trajectory.evaluateAtIndex(2), 0.0));
	EXPECT_TRUE(near(line.evaluateAt(fixes[1].date + day / 2), trajectory.evaluateAt(fixes[1].date + day / 2), 0.0));

	ASSERT_TRUE(line.changeCadance(2 * 86400));
	EXPECT_EQ(trajectory.getNumDataPoints(), 3u)											<< "the wrapped one thinned";
	ASSERT_TRUE(line.save(dir / "saved.uk"));
	EXPECT_EQ(linesOf(dir / "saved.uk").size(), 5u + 3u);
}

TEST_F(hcDTrajectory_, ACopyOfAWrapperWrapsTheSameTrajectory)
{
	const TempDir dir;
	writeUK(dir / "t.uk", daily(800));
	hcTrajectory trajectory(dir / "t.uk", TRAJ_UK);
	hcDTrajectory line(trajectory);
	ASSERT_TRUE(line.update(trajectory.getDate(400)));

	const hcDTrajectory copy(line);
	EXPECT_FALSE(copy.ownsTrajectory());
	EXPECT_EQ(&copy.trajectory(), &trajectory);
	EXPECT_EQ(copy.firstShown(), line.firstShown());
	EXPECT_EQ(copy.lastShown(), line.lastShown());
	EXPECT_EQ(copy.numVertices, line.numVertices);
}

TEST_F(hcDTrajectory_, ACopyOfAnOwnerOwnsACopy)
{
	// TR4: the copy pointed at the original's data, and read freed memory once the original was gone
	const TempDir dir;
	const std::vector<Fix> fixes = daily(4);
	writeUK(dir / "t.uk", fixes);
	auto owner = std::make_unique<hcDTrajectory>(dir / "t.uk");
	const hcDTrajectory copy(*owner);
	owner.reset();

	EXPECT_TRUE(copy.ownsTrajectory());
	ASSERT_EQ(copy.getNumDataPoints(), 4u);
	EXPECT_EQ(copy.getDate(3), fixes[3].date);
	EXPECT_EQ(copy.numVertices, 4u);
}

TEST_F(hcDTrajectory_, AnAssignedLineShowsWhatItWasAssigned)
{
	// TR5: assignment copied the base's data and the line, but not what was wrapped, nor the window
	const TempDir dir;
	writeUK(dir / "a.uk", daily(3));
	writeUK(dir / "b.uk", daily(800));
	hcTrajectory a(dir / "a.uk", TRAJ_UK), b(dir / "b.uk", TRAJ_UK);
	hcDTrajectory lineA(a), lineB(b);
	ASSERT_TRUE(lineB.update(b.getDate(400)));

	lineA = lineB;
	EXPECT_FALSE(lineA.ownsTrajectory());
	EXPECT_EQ(&lineA.trajectory(), &b);
	EXPECT_EQ(lineA.getNumDataPoints(), 800u);
	EXPECT_EQ(lineA.firstShown(), lineB.firstShown());
	EXPECT_EQ(lineA.lastShown(), lineB.lastShown());
	EXPECT_TRUE(drawsTheWindow(lineA, b));

	auto owner = std::make_unique<hcDTrajectory>(dir / "a.uk");
	lineB = *owner;
	owner.reset();
	EXPECT_TRUE(lineB.ownsTrajectory())																<< "an owner's data copied";
	ASSERT_EQ(lineB.getNumDataPoints(), 3u);
	EXPECT_TRUE(drawsTheWindow(lineB, lineB));
}

TEST_F(hcDTrajectory_, AnEmptyTrajectoryDrawsNoLine)
{
	// TR7: an empty trajectory's line called exit(1)
	hcTrajectory empty;
	hcDTrajectory line(empty);
	EXPECT_EQ(line.numVertices, 0u);
	EXPECT_FALSE(line.update(utc(2001, 0)));
	EXPECT_EQ(line.numVertices, 0u);
}

//------------------------------------------------------------------------------------------------------------
// the window: the line shows the trajectory from a year before the date to a year after (TR6 characterized)

namespace {

class hcDTrajectoryWindow : public HeadlessGL
{
protected:
	void SetUp() override
	{
		HeadlessGL::SetUp();
		if (IsSkipped())								// no GL context: GTEST_SKIP() returned from the base only
			return;
		writeUK(dir / "t.uk", fixes);
		trajectory	= std::make_unique<hcTrajectory>(dir / "t.uk", TRAJ_UK);
		line		= std::make_unique<hcDTrajectory>(*trajectory);
	}

	void TearDown() override
	{
		line.reset();
		trajectory.reset();
		HeadlessGL::TearDown();
	}

	TempDir dir;
	const std::vector<Fix> fixes = daily(1500);
	std::unique_ptr<hcTrajectory> trajectory;
	std::unique_ptr<hcDTrajectory> line;
};

}	// namespace

TEST_F(hcDTrajectoryWindow, TheWindowReachesAYearEachWay)
{
	ASSERT_EQ(line->lastShown(), 1499u)															<< "at first, all of it";
	ASSERT_TRUE(line->update(fixes[750].date));
	EXPECT_EQ(line->firstShown(), 385u)															<< "365 days before";
	EXPECT_EQ(line->lastShown(), 1115u)															<< "365 days after";
	EXPECT_TRUE(drawsTheWindow(*line, *trajectory));
}

TEST_F(hcDTrajectoryWindow, TheWindowEndsOnThePointsJustBeyondAYear)
{
	ASSERT_TRUE(line->update(fixes[750].date + day / 2));
	EXPECT_EQ(line->firstShown(), 385u)															<< "365.5 days before";
	EXPECT_EQ(line->lastShown(), 1116u)															<< "365.5 days after";
}

TEST_F(hcDTrajectoryWindow, TheWindowMovesOnceTheDateIsTenDaysOn)
{
	ASSERT_TRUE(line->update(fixes[750].date));
	EXPECT_FALSE(line->update(fixes[751].date))												<< "a day on";
	EXPECT_FALSE(line->update(fixes[760].date))												<< "ten days on";
	EXPECT_EQ(line->firstShown(), 385u);
	ASSERT_TRUE(line->update(fixes[761].date))												<< "eleven days on";
	EXPECT_EQ(line->firstShown(), 396u);
	EXPECT_EQ(line->lastShown(), 1126u);
	EXPECT_TRUE(drawsTheWindow(*line, *trajectory));
}

TEST_F(hcDTrajectoryWindow, BeforeTheStartTheWindowBeginsAtTheFirstPoint)
{
	ASSERT_TRUE(line->update(fixes[0].date + (-5) * day));
	EXPECT_EQ(line->firstShown(), 0u);
	EXPECT_EQ(line->lastShown(), 360u)															<< "365 days after the date";
}

TEST_F(hcDTrajectoryWindow, AfterTheEndTheWindowEndsAtTheLastPoint)
{
	ASSERT_TRUE(line->update(fixes[1499].date + 5 * day));
	EXPECT_EQ(line->firstShown(), 1139u)														<< "365 days before the date";
	EXPECT_EQ(line->lastShown(), 1499u);
}

TEST_F(hcDTrajectoryWindow, LongAfterTheEndOnlyTheLastPointIsLeft)
{
	ASSERT_TRUE(line->update(fixes[1499].date + 1000 * day));
	EXPECT_EQ(line->firstShown(), 1499u);
	EXPECT_EQ(line->lastShown(), 1499u);
}

TEST_F(hcDTrajectoryWindow, CenturiesAfterTheEndOnlyTheLastPointIsLeft)
{
	// TR6 (window-wrap.pdf): the differences were cast to 32-bit seconds, which wrap after 49 710 days. Point 1224,
	// 50 075 days back, wrapped to 364.7 days, "within a year", and the window was [1223, 1499]
	const hcDate later = fixes[1499].date + int128(49800) * day;
	ASSERT_TRUE(line->update(later));
	EXPECT_EQ(line->firstShown(), 1499u);
	EXPECT_EQ(line->lastShown(), 1499u);

	const hcDate earlier = fixes[0].date + int128(-49800) * day;										// and before
	ASSERT_TRUE(line->update(earlier));
	EXPECT_EQ(line->firstShown(), 0u);
	EXPECT_EQ(line->lastShown(), 0u);
}

//------------------------------------------------------------------------------------------------------------
// the contract, after the refactoring

static_assert(!std::is_convertible_v<std::string, hcTrajectory>,		"a file name is not a trajectory: explicit");
static_assert(!std::is_convertible_v<std::string, hcDTrajectory>,		"nor a line: explicit");
static_assert(!std::is_convertible_v<hcTrajectory &, hcDTrajectory>,	"wrapping is explicit");
static_assert(std::is_nothrow_move_constructible_v<hcTrajectory> && std::is_nothrow_move_assignable_v<hcTrajectory>);
static_assert(std::is_nothrow_move_constructible_v<hcDTrajectory> && std::is_nothrow_move_assignable_v<hcDTrajectory>);
static_assert(std::has_virtual_destructor_v<hcTrajectory>,				"hcDTrajectory derives from it");
static_assert(std::is_final_v<hcDTrajectory>);

TEST(hcTrajectory, AMovedFromTrajectoryHasNoPoints)
{
	const TempDir dir;
	const std::vector<Fix> fixes = daily(3);
	writeUK(dir / "t.uk", fixes);
	hcTrajectory original(dir / "t.uk", TRAJ_UK);

	const hcTrajectory moved(std::move(original));
	EXPECT_EQ(original.getNumDataPoints(), 0u);												// NOLINT(bugprone-use-after-move)
	ASSERT_EQ(moved.getNumDataPoints(), 3u);
	EXPECT_EQ(moved.getDate(2), fixes[2].date);

	hcTrajectory assigned;
	assigned = moved;
	EXPECT_EQ(assigned.getNumDataPoints(), 3u);
}

TEST(hcTrajectory, AFileTheOldCodeWroteIsReadWhole)
{
	// STEREO-B, daily, written by the code before the refactoring: the round trip with the old code's output. (The live
	// Ulysses file would do as well, but its 86 546 lines take 21 s, 144 s under ASan: hcDate parses each date with
	// two std::regex built anew.)
	const std::string filename = "../data/trajectories/stereob.uk";
	if(!fs::exists(filename))
		GTEST_SKIP() << "no " << filename;
	const hcTrajectory stereoB(filename, TRAJ_UK);
	ASSERT_EQ(stereoB.getNumDataPoints(), 4449u);
	EXPECT_EQ(stereoB.getDate(0), hcDate("2006-10-26T235854Z"));
	EXPECT_EQ(stereoB.getDate(4448), hcDate("2018-12-30T235852Z"));
	EXPECT_TRUE(near(stereoB.evaluateAtIndex(0), place(1.48505e+11, -0.00023429, 0.582155), 0.0))	<< "as the text says";
}

TEST_F(hcDTrajectory_, AMovedOwnerTakesItsData)
{
	const TempDir dir;
	const std::vector<Fix> fixes = daily(4);
	writeUK(dir / "t.uk", fixes);
	auto owner = std::make_unique<hcDTrajectory>(dir / "t.uk");
	hcDTrajectory moved(std::move(*owner));
	owner.reset();

	EXPECT_TRUE(moved.ownsTrajectory());
	EXPECT_EQ(&moved.trajectory(), static_cast<const hcTrajectory *>(&moved));
	ASSERT_EQ(moved.getNumDataPoints(), 4u);
	EXPECT_EQ(moved.getDate(3), fixes[3].date);
	EXPECT_TRUE(drawsTheWindow(moved, moved));

	hcDTrajectory assigned;
	assigned = std::move(moved);
	EXPECT_TRUE(assigned.ownsTrajectory());
	EXPECT_EQ(&assigned.trajectory(), static_cast<const hcTrajectory *>(&assigned));
	EXPECT_EQ(assigned.getNumDataPoints(), 4u);
}

TEST_F(hcDTrajectory_, AMovedWrapperWrapsTheSameTrajectory)
{
	const TempDir dir;
	writeUK(dir / "t.uk", daily(800));
	hcTrajectory trajectory(dir / "t.uk", TRAJ_UK);
	hcDTrajectory line(trajectory);
	ASSERT_TRUE(line.update(trajectory.getDate(400)));
	const uint first = line.firstShown(), last = line.lastShown();

	hcDTrajectory moved(std::move(line));
	EXPECT_FALSE(moved.ownsTrajectory());
	EXPECT_EQ(&moved.trajectory(), &trajectory);
	EXPECT_EQ(moved.firstShown(), first);
	EXPECT_EQ(moved.lastShown(), last);
	EXPECT_TRUE(drawsTheWindow(moved, trajectory));
	EXPECT_EQ(trajectory.getNumDataPoints(), 800u)											<< "the wrapped one untouched";
}
