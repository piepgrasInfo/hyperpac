// Tests for src/XuBorovskyCompare - the comparison of the field a PFSS model maps back to the source surface with the
// field a spacecraft measured in situ, binned by Xu and Borovsky's solar wind classification. Parked: its one caller
// runs after an exit(1) in interpMagField. Characterization first, against the code as it was
// (refactor/units/src/XuBorovskyCompare/plan.md); the findings deferred at the gate are pinned as they are. No PFSS
// solution is here, so the analysis runs only as far as loading one: its configuration files are made empty, the
// solution's other files are missing. Not tested here: getPosBM_HGC_s and the analysis' loop past loading a solution
// (they need a PFSS solution's grid), and histogramSWstreams (file-local, never called).

#include <gtest/gtest.h>
#if defined(__SANITIZE_ADDRESS__)
#include <sanitizer/lsan_interface.h>
#endif

#include "src/XuBorovskyCompare.h"
#include "src/filenames.h"
#include "src/grids.h"
#include "src/instrumentsACE.h"
#include "src/instrumentsSTEREO.h"
#include "src/pfssSolutionInfo.h"
#include "engine/hcSpacecraft.h"
#include "engine/hcTools.h"

#include <algorithm>
#include <cmath>
#include <filesystem>
#include <fstream>
#include <functional>
#include <regex>
#include <type_traits>
#include <sstream>
#include <string>
#include <unistd.h>
#include <vector>

extern std::string dirData;
namespace fs = std::filesystem;

namespace {

const hcDate someDay(2008, 0, 25, 12, 0, 0);
const uint rotation = someDay.getCarringtonRotationNum();

struct Craft : hcSpacecraft
{
	explicit Craft(spacecraftID which = SC_ACE) { id = which; }
	Vec3D getPos(const hcDate &) const override { return Vec3D(120.0 * r_sol, 170.0 * r_sol, 20.0 * r_sol); }
};

// samples of each of Xu and Borovsky's types (q1, q2, q3 computed by hand from the scheme's formulas: ejecta q1 = 3.76;
// coronal hole q1 = 0.54, q2 = 31.4; sector reversal q1 = 0.29, q2 = 0.001, q3 = 0.15; streamer belt q3 = 2.64)
enum Kind { EJ, CH, SR, SB };

XuBorovskySample sample(Kind kind, uint cr, bool correct = true, const hcDate &date = someDay)
{
	const Vec3D foot(correct ? 1E-4 : -1E-4, 0.0, 0.0);
	switch(kind)
	{
	case EJ: return XuBorovskySample(date, foot, Vec3D(20E-9, 0.0, 0.0), 4E5, 5E6, 1E4, cr);
	case CH: return XuBorovskySample(date, foot, Vec3D(5E-9, 0.0, 0.0), 7E5, 2E6, 3E5, cr);
	case SR: return XuBorovskySample(date, foot, Vec3D(3E-9, 0.0, 0.0), 3.5E5, 20E6, 3E4, cr);
	default: return XuBorovskySample(date, foot, Vec3D(3E-9, 1E-9, 0.0), 4E5, 5E6, 1E5, cr);
	}
}

void add(XuBorovskyCompare &compare, const XuBorovskySample &s) { compare.addSample(s); }
void add(MagfieldInsituCompare &compare, const MagfieldInsituCompareSample &s) { compare.addSample(s); }

// a compare of the given rotations, on ACE's magnetometer and SWESWI
struct Compare
{
	Craft craft;
	InstACE_MAG_4min mag{"", &craft};
	InstACE_SWESWI sw{"", &craft};
	std::vector<uint> rotations;
	XuBorovskyCompare compare;

	explicit Compare(std::vector<uint> crs) :
		rotations(std::move(crs)),
		compare(&mag, &sw, someDay, someDay + static_cast<int128>(86400 * hcDate::facSec), {}, METH_SHC, 1.0, 2.5, 0, 35, 87, 175,
				"icmes", rotations)
	{}
};

std::string lineOf(const std::string &text, const std::string &head)
{
	std::istringstream in(text);
	std::string line;
	while(std::getline(in, line))
		if(line.rfind(head, 0) == 0)
			return line;
	return "";
}

std::string lastToken(const std::string &line)
{
	std::istringstream in(line);
	std::string token, last;
	while(in >> token)
		last = token;
	return last;
}

size_t count(const std::string &text, const std::string &what)
{
	size_t n = 0;
	for(size_t pos = text.find(what); pos != std::string::npos; pos = text.find(what, pos + 1))
		++n;
	return n;
}

}	// namespace

//------------------------------------------------------------------------------------------------------------
// MagfieldInsituCompareSample and XuBorovskySample

TEST(MagfieldInsituCompareSample, SamplesAreOrderedByDateAlone)
{
	const MagfieldInsituCompareSample a(someDay, Vec3D(1.0, 0.0, 0.0), Vec3D(1.0, 0.0, 0.0), 4E5);
	const MagfieldInsituCompareSample b(someDay + static_cast<int128>(60 * hcDate::facSec), Vec3D(-1.0, 0.0, 0.0));
	MagfieldInsituCompareSample c(someDay);
	EXPECT_TRUE(c == a)																	<< "the same date, other values";
	EXPECT_TRUE(c < b);
	EXPECT_TRUE(c <= b);
	EXPECT_FALSE(c > b);
	EXPECT_FALSE(c >= b);
	EXPECT_TRUE(c >= a);
	EXPECT_TRUE(c <= a);
}

TEST(MagfieldInsituCompareSample, ThePolarityIsCorrectWhenTheRadialComponentsShareTheirSign)
{
	EXPECT_TRUE(MagfieldInsituCompareSample(someDay, Vec3D(1.0, 5.0, 0.0), Vec3D(2.0, -5.0, 0.0)).correctPolarity());
	EXPECT_FALSE(MagfieldInsituCompareSample(someDay, Vec3D(1.0, 0.0, 0.0), Vec3D(-2.0, 0.0, 0.0)).correctPolarity());
	EXPECT_TRUE(MagfieldInsituCompareSample(someDay, Vec3D(-1.0, 0.0, 0.0), Vec3D(-2.0, 0.0, 0.0)).correctPolarity());
	EXPECT_TRUE(MagfieldInsituCompareSample(someDay).correctPolarity())					<< "0 is no sign: both false";
}

TEST(MagfieldInsituCompareSample, ACopyHasTheValues)
{
	const MagfieldInsituCompareSample a(someDay, Vec3D(1.0, 2.0, 3.0), Vec3D(4.0, 5.0, 6.0), 4E5);
	MagfieldInsituCompareSample b(a);
	EXPECT_EQ(b.date, a.date);
	EXPECT_EQ(b.magFoot, a.magFoot);
	EXPECT_EQ(b.magInsitu, a.magInsitu);
	EXPECT_EQ(b.speed, a.speed);
	MagfieldInsituCompareSample c;
	c = a;
	EXPECT_EQ(c.magInsitu, a.magInsitu);
	EXPECT_EQ(MagfieldInsituCompareSample().speed, 0.0);
}

TEST(MagfieldInsituCompareSample, ItsLineIsDateSpeedFootInsituAndPolarity)
{
	MagfieldInsituCompareSample a(someDay, Vec3D(1E-4, 0.0, 0.0), Vec3D(3E-9, 1E-9, 0.0), 4E5);
	EXPECT_EQ(a.toString(), someDay.toString() + "\t400000\t0.0001/0/0\t3e-09/1e-09/0\t1");
}

TEST(XuBorovskySample, TheSchemeTellsTheFourKinds)
{
	EXPECT_EQ(sample(EJ, rotation).getType(), 0u)		<< "ejecta";
	EXPECT_EQ(sample(CH, rotation).getType(), 1u)		<< "coronal hole";
	EXPECT_EQ(sample(SR, rotation).getType(), 2u)		<< "sector reversal";
	EXPECT_EQ(sample(SB, rotation).getType(), 3u)		<< "streamer belt";
}

TEST(XuBorovskySample, ASampleWithAMissingValueIsInvalid)
{
	const XuBorovskySample s = sample(SB, rotation);
	EXPECT_EQ(XuBorovskySample(s.date, s.magFoot, s.magInsitu, 0.0, 5E6, 1E5, rotation).getType(), 4u)		<< "speed";
	EXPECT_EQ(XuBorovskySample(s.date, s.magFoot, s.magInsitu, 4E5, 0.0, 1E5, rotation).getType(), 4u)		<< "density";
	EXPECT_EQ(XuBorovskySample(s.date, s.magFoot, s.magInsitu, 4E5, 5E6, 0.0, rotation).getType(), 4u)		<< "temperature";
	EXPECT_EQ(XuBorovskySample(s.date, Vec3D(0.0, 0.0, 0.0), s.magInsitu, 4E5, 5E6, 1E5).getType(), 4u)	<< "the footpoint's";
	EXPECT_EQ(XuBorovskySample(s.date, s.magFoot, Vec3D(0.0, 0.0, 0.0), 4E5, 5E6, 1E5).getType(), 4u)		<< "in situ";
	EXPECT_EQ(XuBorovskySample().getType(), 4u);
}

TEST(XuBorovskySample, ACopyHasThePlasmaToo)
{
	const XuBorovskySample a = sample(CH, 2066, false);
	XuBorovskySample b(a);
	EXPECT_EQ(b.density, 2E6);
	EXPECT_EQ(b.temperature, 3E5);
	EXPECT_EQ(b.CRnum, 2066u);
	EXPECT_EQ(b.magFoot, a.magFoot);
	XuBorovskySample c;
	c = a;
	EXPECT_EQ(c.speed, 7E5);
	EXPECT_EQ(c.CRnum, 2066u);
}

TEST(XuBorovskySample, ItsLineAddsPlasmaRotationAndKind)
{
	XuBorovskySample s = sample(SR, 2066);
	EXPECT_EQ(s.toString(), someDay.toString() + "\t350000\t0.0001/0/0\t3e-09/0/0\t1\t2e+07\t30000\t2066\t2");
}

//------------------------------------------------------------------------------------------------------------
// MagfieldInsituCompare - never made by the program

TEST(MagfieldInsituCompare, SamplesGoIntoTheirSpeedsBinOrTheInvalidOne)
{
	Craft craft;
	InstACE_MAG_4min mag("", &craft);
	InstACE_SWESWI sw("", &craft);
	hcFloat bounds[] = {5E5};
	MagfieldInsituCompare compare(&mag, &sw, 2, bounds);
	add(compare, MagfieldInsituCompareSample(someDay, Vec3D(1.0, 0.0, 0.0), Vec3D(1.0, 0.0, 0.0), 4E5));
	add(compare, MagfieldInsituCompareSample(someDay, Vec3D(1.0, 0.0, 0.0), Vec3D(-1.0, 0.0, 0.0), 6E5));
	add(compare, MagfieldInsituCompareSample(someDay, Vec3D(1.0, 0.0, 0.0), Vec3D(1.0, 0.0, 0.0), 6E5));
	add(compare, MagfieldInsituCompareSample(someDay, Vec3D(0.0, 0.0, 0.0), Vec3D(1.0, 0.0, 0.0), 4E5));
	add(compare, MagfieldInsituCompareSample(someDay, Vec3D(1.0, 0.0, 0.0), Vec3D(0.0, 0.0, 0.0), 0.0));

	EXPECT_EQ(compare.numRequestedSamples, 5u);
	EXPECT_EQ(compare.bins[0].numElements, 1u)			<< "below 500 km/s";
	EXPECT_EQ(compare.bins[1].numElements, 2u)			<< "above";
	EXPECT_EQ(compare.bins[2].numElements, 2u)			<< "invalid";
	EXPECT_EQ(compare.numAvailableSamples[2], 2u);
	EXPECT_EQ(compare.numCorrPolarity[1], 1u);
	EXPECT_EQ(compare.numFalsePolarity[1], 1u);
	EXPECT_EQ(compare.numAvailableSamplesSpeed, 4u)		<< "the invalid one with a speed counts";
	EXPECT_EQ(compare.numAvailableSamplesMag, 4u)		<< "the invalid one with an in-situ field counts";
}

TEST(MagfieldInsituCompare, ItsDumpTellsTheBins)
{
	Craft craft;
	InstACE_MAG_4min mag("", &craft);
	InstACE_SWESWI sw("", &craft);
	hcFloat bounds[] = {5E5};
	MagfieldInsituCompare compare(&mag, &sw, 2, bounds, someDay, someDay, 240.0, METH_NUMERIC);
	add(compare, MagfieldInsituCompareSample(someDay, Vec3D(1.0, 0.0, 0.0), Vec3D(1.0, 0.0, 0.0), 4E5));
	add(compare, MagfieldInsituCompareSample(someDay, Vec3D(1.0, 0.0, 0.0), Vec3D(-1.0, 0.0, 0.0), 6E5));
	const std::string dump = compare.dump();
	EXPECT_NE(dump.find("on spacecraft ACE\n"), std::string::npos);
	EXPECT_EQ(lineOf(dump, "method:"), "method:                 Spheric Grid");
	EXPECT_EQ(lineOf(dump, "numComparedPoints:"), "numComparedPoints:      2");
	EXPECT_EQ(lineOf(dump, "fraction correct:"), "fraction correct:       0.5");
	EXPECT_NE(dump.find("v < 500         v > 500         all\n"), std::string::npos);
}

TEST(MagfieldInsituCompare, ACopyLeavesOutTheInvalidSamples)
{
	// XB4 (deferred, refactor/BUGS.md): the copy copies numBins of the numBins+1 bins
	Craft craft;
	InstACE_MAG_4min mag("", &craft);
	InstACE_SWESWI sw("", &craft);
	hcFloat bounds[] = {5E5};
	MagfieldInsituCompare a(&mag, &sw, 2, bounds);
	add(a, MagfieldInsituCompareSample(someDay, Vec3D(0.0, 0.0, 0.0), Vec3D(1.0, 0.0, 0.0), 4E5));
	add(a, MagfieldInsituCompareSample(someDay, Vec3D(1.0, 0.0, 0.0), Vec3D(1.0, 0.0, 0.0), 4E5));
	const MagfieldInsituCompare b(a);
	EXPECT_EQ(b.bins[0].numElements, 1u);
	EXPECT_EQ(b.numCorrPolarity[0], 1u);
	EXPECT_EQ(b.numRequestedSamples, 2u);
	EXPECT_EQ(a.numAvailableSamples[2], 1u);
	EXPECT_EQ(b.numAvailableSamples[2], 0u)			<< "XB4";
	EXPECT_EQ(b.bins[2].numElements, 0u)			<< "XB4";
	EXPECT_NE(b.bins[0].elements[0], a.bins[0].elements[0])	<< "a sample of its own";
}

TEST(MagfieldInsituCompareDeathTest, WithoutBinsItDies)
{
	// XB3 (deferred): 0 bins make 2^32-1 bounds and read the null ones
	GTEST_FLAG_SET(death_test_style, "threadsafe");
	EXPECT_DEATH({ MagfieldInsituCompare compare; }, "");
}

TEST(MagfieldInsituCompareDeathTest, ItsDumpOfOneBinDies)
{
	// XB5 (deferred): the label of the last bin, which is the first, reads the bound before the first
	GTEST_FLAG_SET(death_test_style, "threadsafe");
	Craft craft;
	InstACE_MAG_4min mag("", &craft);
	InstACE_SWESWI sw("", &craft);
	MagfieldInsituCompare compare(&mag, &sw, 1, nullptr);
	EXPECT_DEATH(static_cast<void>(compare.dump()), "");
}

//------------------------------------------------------------------------------------------------------------
// XuBorovskyCompare

TEST(XuBorovskyCompare, SamplesAreCountedByRotationKindAndPolarity)
{
	Compare c({2066, 2067});
	XuBorovskyCompare &compare = c.compare;
	add(compare, sample(EJ, 2066));
	add(compare, sample(CH, 2067, false));
	add(compare, sample(CH, 2067));
	add(compare, XuBorovskySample(someDay, Vec3D(1E-4, 0.0, 0.0), Vec3D(3E-9, 0.0, 0.0), 0.0, 5E6, 1E5, 2067));

	EXPECT_EQ(compare.samplePeriod, 240.0)				<< "the magnetometer's";
	EXPECT_EQ(compare.numRequestedSamples[0], 1u);
	EXPECT_EQ(compare.numRequestedSamples[1], 3u);
	EXPECT_EQ(compare.numValidSamples[1], 2u);
	EXPECT_EQ(compare.bins[0][0].numElements, 1u);
	EXPECT_EQ(compare.bins[1][1].numElements, 2u);
	EXPECT_EQ(compare.bins[1][4].numElements, 1u)		<< "invalid";
	EXPECT_EQ(compare.numCorrPolarity[0][0], 1u);
	EXPECT_EQ(compare.numCorrPolarity[1][1], 1u);
	EXPECT_EQ(compare.numFalsePolarity[1][1], 1u);
	compare.excludeSample();
	EXPECT_EQ(compare.numExcludedSamples, 1u);
}

TEST(XuBorovskyCompare, ARotationOutsideTheListIsReportedAndDropped)
{
	Compare c({2066, 2067});
	testing::internal::CaptureStderr();
	c.compare.addSample(sample(EJ, 2070));
	EXPECT_NE(testing::internal::GetCapturedStderr().find("CRnum (2070) is outside"), std::string::npos);
	EXPECT_EQ(c.compare.numRequestedSamples[0] + c.compare.numRequestedSamples[1], 0u);
}

TEST(XuBorovskyCompare, ARotationInRangeButNotListedCountsForTheFirst)
{
	// XB8 (deferred): the range is checked, not the list
	Compare c({2050, 2052});
	add(c.compare, sample(EJ, 2051));
	EXPECT_EQ(c.compare.numRequestedSamples[0], 1u)		<< "XB8";
	EXPECT_EQ(c.compare.numRequestedSamples[1], 0u);
}

TEST(XuBorovskyCompareDeathTest, WithoutRotationsASampleDies)
{
	// XB8 (deferred): no rotations, and the range check reads past the empty list
	GTEST_FLAG_SET(death_test_style, "threadsafe");
	Compare c({});
	EXPECT_DEATH(add(c.compare, sample(EJ, 2051)), "");
}

TEST(XuBorovskyCompareDeathTest, ACompareOfNoMagnetometerDies)
{
	// XB1 (deferred): the sample period is read from a null magnetometer
	GTEST_FLAG_SET(death_test_style, "threadsafe");
	EXPECT_DEATH({ XuBorovskyCompare compare; }, "");
}

TEST(XuBorovskyCompare, ACopyCopiesNothing)
{
	// XB2 (deferred): the assignment says it is not implemented; the copy constructor uses it
	Compare c({2066, 2067});
	add(c.compare, sample(EJ, 2066));
	testing::internal::CaptureStderr();
	const XuBorovskyCompare copy(c.compare);
	EXPECT_NE(testing::internal::GetCapturedStderr().find("ass op not implemented"), std::string::npos);
	EXPECT_TRUE(copy.CRnumbers.empty())						<< "XB2";
	EXPECT_EQ(copy.instMag, nullptr);
	testing::internal::CaptureStderr();
	Compare d({2070});
	d.compare = c.compare;
	EXPECT_NE(testing::internal::GetCapturedStderr().find("ass op not implemented"), std::string::npos);
	EXPECT_EQ(d.compare.CRnumbers.size(), 1u)				<< "unchanged";
	EXPECT_EQ(d.compare.CRnumbers[0], 2070u);
}

TEST(XuBorovskyCompare, ItsDumpTellsTheSetupAndTheCounts)
{
	Compare c({2066, 2067, 2068});
	XuBorovskyCompare &compare = c.compare;
	compare.compTime = 42;
	add(compare, sample(EJ, 2066));
	add(compare, sample(CH, 2067));
	add(compare, sample(CH, 2067, false));
	add(compare, sample(SR, 2068, false));
	add(compare, sample(SR, 2068, false));
	add(compare, sample(SB, 2068, false));
	add(compare, sample(SB, 2068, false));
	compare.excludeSample();
	const std::string dump = compare.dump();

	EXPECT_NE(dump.find(" Xu-Borovsky analysis on spacecraft ACE\n"), std::string::npos);
	EXPECT_EQ(lineOf(dump, "number of threads:"), "number of threads:      12")		<< "NUMTHREADS, not the member";
	EXPECT_EQ(lineOf(dump, "analysis time:"), "analysis time:          42 s");
	EXPECT_EQ(lineOf(dump, "sample period (s):"), "sample period (s):      240");
	EXPECT_EQ(lineOf(dump, "maximal SHC order:"), "maximal SHC order:      0");
	EXPECT_EQ(lineOf(dump, "SS radius:"), "SS radius:              2.50");
	EXPECT_EQ(lineOf(dump, "grid resolution(r/t/p):"), "grid resolution(r/t/p): 35x87x175");
	EXPECT_EQ(lineOf(dump, "exclude ICMEs:"), "exclude ICMEs:          icmes");
	EXPECT_EQ(lineOf(dump, "numRequestedSamples:"), "numRequestedSamples:    7");
	EXPECT_EQ(lineOf(dump, "numExcludedSamples:"), "numExcludedSamples:     1");
	EXPECT_EQ(lineOf(dump, "numValidSamples:"), "numValidSamples:        7");
	EXPECT_EQ(lineOf(dump, "numCorrPolarity:"), "numCorrPolarity:        2");
	EXPECT_EQ(lineOf(dump, "numFalsePolarity:"), "numFalsePolarity:       5");
	EXPECT_EQ(lineOf(dump, "fraction correct:"), "fraction correct:       0.285714");
	EXPECT_EQ(lineOf(dump, "# samples       "), "# samples       1               2               2               2               7");
	EXPECT_EQ(lineOf(dump, "frac. corr.     "),
			  "frac. corr.     1.000000        0.500000        0.000000        0.000000        0.285714");
	EXPECT_NE(dump.find("CR2067          ejecta"), std::string::npos);
	EXPECT_EQ(lastToken(lineOf(dump, "w/o CR2066")), "0.166667")		<< "the others' 1 of 6";
	EXPECT_NE(lineOf(dump, "w/o CR2066").find("nan"), std::string::npos)	<< "no ejecta in the others: 0/0";
}

TEST(XuBorovskyCompare, TheCrossValidationsMedianIsOneElementHigh)
{
	// XB6 (deferred): leave-one-out fractions 1/6, 1/5 and 2/3 - the median printed is the largest, the "std. error"
	// the standard deviation about it: sqrt(((1/6-2/3)^2 + (1/5-2/3)^2)/2)
	Compare c({2066, 2067, 2068});
	add(c.compare, sample(SB, 2066));
	add(c.compare, sample(SB, 2067));
	add(c.compare, sample(SB, 2067, false));
	for(int i=0; i<4; ++i)
		add(c.compare, sample(SB, 2068, false));
	const std::string dump = c.compare.dump();
	EXPECT_EQ(lastToken(lineOf(dump, "w/o CR2066")), "0.166667");
	EXPECT_EQ(lastToken(lineOf(dump, "w/o CR2067")), "0.200000");
	EXPECT_EQ(lastToken(lineOf(dump, "w/o CR2068")), "0.666667");
	EXPECT_EQ(lastToken(lineOf(dump, "ave. corr.")), "0.666667")		<< "XB6: the median is 0.2";
	EXPECT_EQ(lastToken(lineOf(dump, "std. error")), "0.483621")		<< "XB6: 0.330824 about the median";
}

TEST(XuBorovskyCompare, ARotationWithoutSamplesIsAFoldOfTheWholeSet)
{
	// XB7 (deferred): 2068 has no samples - as an excluded rotation; its leave-one-out row is the whole set's 2/3, and
	// the (even, XB6) median of 0.5, 0.5, 2/3, 1 is (2/3 + 1)/2
	Compare c({2066, 2067, 2068, 2069});
	add(c.compare, sample(SB, 2066));
	add(c.compare, sample(SB, 2067, false));
	add(c.compare, sample(SB, 2069));
	const std::string dump = c.compare.dump();
	EXPECT_EQ(lastToken(lineOf(dump, "w/o CR2068")), "0.666667")		<< "XB7";
	EXPECT_EQ(lastToken(lineOf(dump, "ave. corr.")), "0.833333")		<< "XB6, XB7";
	EXPECT_EQ(lastToken(lineOf(dump, "std. error")), "0.304290");
	const std::string empty = dump.substr(dump.find("CR2068          ejecta"));
	EXPECT_EQ(lastToken(lineOf(empty, "num. samples")), "0");
	EXPECT_NE(lastToken(lineOf(empty, "frac. corr.")).find("nan"), std::string::npos)	<< "its own rows: 0/0";
}

//------------------------------------------------------------------------------------------------------------
// the analysis, as far as it runs without PFSS solutions

namespace {

// a period of one rotation, a directory of PFSS configurations (empty files), the instruments' compilations
struct Analysis : ::testing::Test
{
	fs::path dir;
	const hcFloat ss = 2.5;
	const hcDate start = someDay.getCarringtonRotStartDate();
	const hcDate end = someDay.getCarringtonRotEndDate();

	std::string keptDirData = dirData;

	// dirData the test's own folder: a solution's magnetogram and grid are looked up there, where there are none - the
	// solutions here cannot load (../data/ holds CR 2066's, which the configurations below would name)
	void SetUp() override
	{
		dir = fs::temp_directory_path() / ("XuBorovskyCompare_" + std::to_string(getpid()) + "_"
										   + ::testing::UnitTest::GetInstance()->current_test_info()->name());
		fs::remove_all(dir);
		fs::create_directories(dir / "in");
		dirData = dir.string() + "/";
	}

	void TearDown() override { dirData = keptDirData; fs::remove_all(dir); }

	std::string in() const { return (dir / "in").string(); }
	std::string out() const { return (dir / "out").string(); }

	// the configuration file loadSolution looks for, as it names it
	void solutionFor(uint cr) const
	{
		uint numTheta = 0, numPhi = 0;
		hcFloat factor = 0.0;
		SphericalGrid::getOptimalGridParameters(35, r_sol, ss * r_sol, factor, numTheta, numPhi);
		const PFSSsolutionInfo info(SynopticInfo(cr <= 2104 ? ORIGIN_SOHOMDI : ORIGIN_SDOHMI, 0.0, cr, 0), sizeof(hcFloat),
									MODEL_PFSS, METH_NUMERIC, GROUP_KIEL, ss * r_sol, 1.0, 0, 35, numTheta, numPhi);
		fs::create_directories(dir / "in" / std::to_string(cr));
		std::ofstream(dir / "in" / std::to_string(cr) / getFilename_pfssSolutionConfig(info));
	}

	static std::string compilation(const Instrument &inst, const hcDate &from, const hcDate &to, hcFloat period)
	{
		std::stringstream fn;
		fn.precision(2);
		fn << std::fixed << inst.directory << "/compilations/" << from.toString() << "_to_" << to.toString() << "_cad" << period;
		return fn.str();
	}

	// writes num records, one per period from the period's start, as the instrument's compilation of the period
	void compile(Instrument &inst, uint num, hcFloat period, const std::function<Observation *(uint)> &make) const
	{
		fs::create_directories(fs::path(inst.directory) / "compilations");
		for(uint i=0; i<num; ++i)
		{
			Observation *obs	= make(i);
			obs->date			= start + static_cast<int128>(i * period * hcDate::facSec);
			inst.observations.insertElement(*obs);
		}
		ASSERT_TRUE(inst.exportBinary(compilation(inst, start, end, period)));
		inst.observations.clear();
	}

	void analyze(InstrumentMagnetometer *mag, InstrumentXuBorovsky *xb, uint numExcluded = 0, uint *excluded = nullptr,
				 const hcDate &from = hcDate(), const hcDate &to = hcDate())
	{
		analyzeXuBorovsky(in(), out(), mag, xb, from == hcDate() ? someDay : from, to == hcDate() ? someDay : to,
						  numExcluded, excluded, 0.0, 1.0, ss);
	}

	std::string resultFile(spacecraftID sc, instrumentID magID, instrumentID xbID) const
	{
		return getFilenameAnalysisXB(out(), sc, rotation, rotation, magID, xbID, ss, METH_NUMERIC, 1.0);
	}
};

}	// namespace

TEST_F(Analysis, AnEmptyPeriodIsRefused)
{
	Craft craft;
	InstACE_MAG_4min mag("", &craft);
	InstACE_SWESWI sw("", &craft);
	testing::internal::CaptureStderr();
	analyze(&mag, &sw);
	EXPECT_NE(testing::internal::GetCapturedStderr().find("not before end date"), std::string::npos);
	EXPECT_FALSE(fs::exists(out()));
}

TEST_F(Analysis, NoPlasmaInstrumentIsRefusedAsNoMagnetometer)
{
	// XB10 (deferred): the plasma instrument is tested twice, the first time under the magnetometer's name
	Craft craft;
	InstACE_MAG_4min mag("", &craft);
	testing::internal::CaptureStderr();
	analyze(&mag, nullptr, 0, nullptr, start, end);
	EXPECT_NE(testing::internal::GetCapturedStderr().find("Magnetometer instrument = NULL"), std::string::npos);
	EXPECT_FALSE(fs::exists(out()));
}

TEST_F(Analysis, NoMagnetometerDies)
{
	// XB10 (deferred): the magnetometer is not tested; its spacecraft is read through the null
	GTEST_FLAG_SET(death_test_style, "threadsafe");
	Craft craft;
	InstACE_SWESWI sw("", &craft);
	EXPECT_DEATH(analyze(nullptr, &sw, 0, nullptr, start, end), "");
}

TEST_F(Analysis, AListOfAnotherSpacecraftIsRefused)
{
	Craft craft;
	InstACE_MAG_4min mag("", &craft);
	InstACE_SWESWI sw("", &craft);
	SWregime icmes;
	icmes.spacecraft = SC_STEREOA;
	testing::internal::CaptureStderr();
	analyzeXuBorovsky(in(), out(), &mag, &sw, start, end, 0, nullptr, 0.0, 1.0, ss, &icmes, true);
	EXPECT_NE(testing::internal::GetCapturedStderr().find("is for sc STEREO-A but instrument is mounted on ACE"),
			  std::string::npos);
}

TEST_F(Analysis, AnAnalysisDoneIsNotDoneAgain)
{
	Craft craft;
	InstACE_MAG_4min mag("", &craft);
	InstACE_SWESWI sw("", &craft);
	const std::string result = resultFile(SC_ACE, INST_ACE_MAG4MIN, INST_ACE_SWESWI);
	fs::create_directories(out());
	std::ofstream(result) << "done";
	testing::internal::CaptureStdout();
	analyze(&mag, &sw, 0, nullptr, start, end);
	EXPECT_NE(testing::internal::GetCapturedStdout().find("Analysis file does already exist. Skip recomputation."),
			  std::string::npos);
	EXPECT_EQ(mag.observations.numElements, 0u)							<< "nothing loaded";
}

TEST_F(Analysis, AMissingSolutionStopsIt)
{
	Craft craft;
	InstACE_MAG_4min mag("", &craft);
	InstACE_SWESWI sw("", &craft);
	testing::internal::CaptureStdout();
	analyze(&mag, &sw, 0, nullptr, start, end);
	const std::string said = testing::internal::GetCapturedStdout();
	EXPECT_NE(said.find("does not exist."), std::string::npos);
	EXPECT_EQ(said.find("all found."), std::string::npos);
	EXPECT_EQ(mag.observations.numElements, 0u)							<< "nothing loaded";
	EXPECT_TRUE(fs::exists(out()))										<< "the result's directory is made first";
	EXPECT_FALSE(fs::exists(resultFile(SC_ACE, INST_ACE_MAG4MIN, INST_ACE_SWESWI)));
}

TEST_F(Analysis, AnExcludedRotationNeedsNoSolution)
{
	Craft craft;
	InstACE_MAG_4min mag("", &craft);
	InstACE_SWESWI sw("", &craft);
	uint excluded[] = {rotation};
	testing::internal::CaptureStdout();
	testing::internal::CaptureStderr();
	analyze(&mag, &sw, 1, excluded, start, end);
	const std::string said = testing::internal::GetCapturedStdout();
	EXPECT_NE(testing::internal::GetCapturedStderr().find("one or both instruments cannot be loaded"), std::string::npos);
	EXPECT_NE(said.find("all found."), std::string::npos);
}

TEST_F(Analysis, WithoutObservationsNothingIsAnalysed)
{
	Craft craft;
	InstACE_MAG_4min mag((dir / "mag").string(), &craft);
	InstACE_SWESWI sw((dir / "sw").string(), &craft);
	solutionFor(rotation);
	testing::internal::CaptureStderr();
	analyze(&mag, &sw, 0, nullptr, start, end);
	EXPECT_NE(testing::internal::GetCapturedStderr().find("one or both instruments cannot be loaded"), std::string::npos);
	EXPECT_FALSE(fs::exists(resultFile(SC_ACE, INST_ACE_MAG4MIN, INST_ACE_SWESWI)));
}

TEST_F(Analysis, AnUnloadableSolutionMakesItInvalid)
{
	// the analysis proper: the moving average, then the multi-threaded loop, whose first sample cannot load its solution
	Craft craft;
	InstACE_MAG_4min mag((dir / "mag").string(), &craft);
	InstACE_SWESWI sw((dir / "sw").string(), &craft);
	solutionFor(rotation);
	compile(mag, 61, 240.0, [](uint i) { auto *o = new ObsACE_MAG_4min(); o->B = Vec3D((1.0 + i) * 1E-9, 1E-9, 0.0); return o; });
	compile(sw, 21, 720.0, [](uint) { return new ObsACE_SWESWI(); });
	testing::internal::CaptureStdout();
	analyze(&mag, &sw, 0, nullptr, start, end);
	const std::string said = testing::internal::GetCapturedStdout();
	EXPECT_NE(said.find("Loaded    61 magnetic observations (cadance = 240s) and 21 XB observations (cadance = 720s)"),
			  std::string::npos);
	EXPECT_NE(said.find("Resampled 21 magnetic observations (cadance = 720s)"), std::string::npos);
	EXPECT_NE(said.find("analysis is invalid, no file written."), std::string::npos);
	EXPECT_FALSE(fs::exists(resultFile(SC_ACE, INST_ACE_MAG4MIN, INST_ACE_SWESWI)));
}

TEST_F(Analysis, ItsBlocksRunOnThePool)
{
	// the multi-threaded driver: a rotation at 240 s is two blocks of 5000 samples, each on a worker of its own with a
	// solution of its own, which cannot load - both try, and the analysis is invalid. The pthreads it replaces read and
	// wrote their counters without the mutex, spun while every thread ran, polled the last ones once a second and could
	// exit(1); the races were read, not run (no ThreadSanitizer build): this passed on them too
	Craft craft;
	InstACE_MAG_4min mag((dir / "mag").string(), &craft);
	InstACE_SWEPAM_full swepam((dir / "swepam").string(), &craft);
	solutionFor(rotation);
	compile(mag, 61, 240.0, [](uint) { auto *o = new ObsACE_MAG_4min(); o->B = Vec3D(1E-9, 1E-9, 0.0); return o; });
	compile(swepam, 61, 0.0, [](uint) { return new ObsACE_SWEPAM_full(); });
	testing::internal::CaptureStdout();
	analyze(&mag, &swepam, 0, nullptr, start, end);
	const std::string said = testing::internal::GetCapturedStdout();
	EXPECT_EQ(count(said, "load new solution for rot " + std::to_string(rotation)), 2u)		<< "one per block";
	EXPECT_NE(said.find("analysis is invalid, no file written."), std::string::npos);
	EXPECT_FALSE(fs::exists(resultFile(SC_ACE, INST_ACE_MAG4MIN, INST_ACE_SWEPAM_full)));
}

TEST_F(Analysis, TheMovingAverageIsAveragedAgainOnTheNextRun)
{
	// XB11 (deferred): 61 records of 240 s make 21 bins of 720 s, the last of one record, so the averaged list is written
	// under the name of resample()'s compilation - which the next run reads, and averages again. The records leak
	// (sanitizer.supp). Expected values from the same steps done here: bins of three, then means of fifteen
	Craft craft;
	solutionFor(rotation);
	const auto field = [](uint i) { return (1.0 + i * i) * 1E-12; };
	{
		InstACE_MAG_4min mag((dir / "mag").string(), &craft);
		InstACE_SWESWI sw((dir / "sw").string(), &craft);
		compile(mag, 61, 240.0, [&](uint i) { auto *o = new ObsACE_MAG_4min(); o->B = Vec3D(field(i), 1E-9, 0.0); return o; });
		compile(sw, 21, 720.0, [](uint) { return new ObsACE_SWESWI(); });
	}
	std::vector<double> bins;
	for(uint j=0; j<21; ++j)
	{
		const uint last = std::min(3*j + 3, 61u);
		double sum = 0.0;
		for(uint i=3*j; i<last; ++i)
			sum += field(i);
		bins.push_back(sum / (last - 3*j));
	}
	const auto average = [](const std::vector<double> &b)
	{
		std::vector<double> a(b);
		for(uint i=7; i+7<b.size(); ++i)
		{
			a[i] = 0.0;
			for(uint k=i-7; k<=i+7; ++k)
				a[i] += b[k];
			a[i] /= 15;
		}
		return a;
	};
	const std::vector<double> once = average(bins);
	const std::vector<double> twice = average(once);

	for(int run=0; run<2; ++run)
	{
		InstACE_MAG_4min mag((dir / "mag").string(), &craft);
		InstACE_SWESWI sw((dir / "sw").string(), &craft);
		testing::internal::CaptureStdout();
		analyze(&mag, &sw, 0, nullptr, start, end);
		testing::internal::GetCapturedStdout();
		ASSERT_EQ(mag.observations.numElements, 21u);
		const hcFloat got		= dynamic_cast<ObservationMagnetometer &>(mag.observations[10]).B[0];
		const double expected	= run == 0 ? once[10] : twice[10];
		EXPECT_NEAR(got, expected, 1E-9 * expected)						<< "run " << run;
	}
	EXPECT_NEAR(once[10], 1.1306667E-9, 1E-15);
	EXPECT_NEAR(twice[10], 1.2085259E-9, 1E-15);
}

TEST_F(Analysis, TheMovingAverageOfAnotherMagnetometerDies)
{
	// XB11 (deferred): every record is cast to ACE's MAG record
	GTEST_FLAG_SET(death_test_style, "threadsafe");
	Craft craft(SC_STEREOA);
	InstSTEREO_MAG_1min mag((dir / "mag").string(), &craft);
	InstSTEREO_PLASTIC_1min plastic((dir / "pl").string(), &craft);
	solutionFor(rotation);
	compile(mag, 21, 60.0, [](uint) { auto *o = new ObsSTEREO_MAG_1min(); o->B = Vec3D(1E-9, 1E-9, 0.0); return o; });
	compile(plastic, 21, 60.0, [](uint) { return new ObsSTEREO_PLASTIC_1min(); });
	EXPECT_DEATH(analyze(&mag, &plastic, 0, nullptr, start, end), "");
}

TEST(XuBorovskyBatch, TheBatchRunsEighteenSourceSurfacesTimesTwentyThreeEllipticities)
{
	Craft craft;
	InstACE_MAG_4min mag("", &craft);
	InstACE_SWESWI sw("", &craft);
	SWregime icmes;
	icmes.spacecraft = SC_ACE;
	testing::internal::CaptureStdout();
	testing::internal::CaptureStderr();
	batchXuBorovsky("in", "out", &mag, &sw, icmes, someDay, someDay, 0, nullptr);
	const std::string said = testing::internal::GetCapturedStderr();
	testing::internal::GetCapturedStdout();
	EXPECT_EQ(count(said, "not before end date"), 18u * 23u);
}

//------------------------------------------------------------------------------------------------------------
// the contract

static_assert(!std::is_convertible_v<hcDate, MagfieldInsituCompareSample>,		"explicit: a date is no sample");
static_assert(!std::is_convertible_v<hcDate, XuBorovskySample>,					"explicit: a date is no sample");
static_assert(!std::is_convertible_v<InstrumentMagnetometer *, MagfieldInsituCompare>,	"explicit: an instrument is no compare");
static_assert(!std::is_convertible_v<InstrumentMagnetometer *, XuBorovskyCompare>,	"explicit: an instrument is no compare");
static_assert(std::is_nothrow_move_constructible_v<MagfieldInsituCompareSample> && std::is_nothrow_move_assignable_v<XuBorovskySample>,
			  "the samples move without throwing");
static_assert(std::has_virtual_destructor_v<MagfieldInsituCompareSample>,			"deleted through the base");

TEST(XuBorovskyContract, ConstSamplesCompareByTheirDates)
{
	const XuBorovskySample a = sample(EJ, rotation);
	const XuBorovskySample b = sample(CH, rotation, false, someDay + static_cast<int128>(60 * hcDate::facSec));
	EXPECT_TRUE(a < b);
	EXPECT_TRUE(b > a);
	EXPECT_TRUE(a == sample(SB, 2000, false));					// other fields, the same instant
	EXPECT_EQ(a <=> b, std::weak_ordering::less);
	const MagfieldInsituCompareSample &base = b;
	const std::string line = base.toString();
	EXPECT_EQ(line.substr(line.size() - 7), "\t" + std::to_string(rotation) + "\t1")	<< "XuBorovskySample's line, virtually: rotation, kind";
}

TEST(XuBorovskyContract, ACompareKeepsACopyOfWhatItIsGiven)
{
	// XB9: it kept - and deleted - the caller's sample, and one outside its rotations was neither kept nor freed
	Compare c({2066});
	XuBorovskySample mine = sample(EJ, 2066);
	c.compare.addSample(mine);
	ASSERT_EQ(c.compare.bins[0][0].numElements, 1u);
	EXPECT_NE(c.compare.bins[0][0].elements[0], &mine);
	mine.speed = 1.0;
	EXPECT_EQ(c.compare.bins[0][0].elements[0]->speed, 4E5)		<< "its own";
	testing::internal::CaptureStderr();
	c.compare.addSample(sample(EJ, 2070));						// a temporary: the compare does not keep it
	testing::internal::GetCapturedStderr();
	EXPECT_EQ(c.compare.bins[0][0].numElements, 1u);

	Craft craft;
	InstACE_MAG_4min mag("", &craft);
	InstACE_SWESWI sw("", &craft);
	const hcFloat bounds[] = {5E5};
	MagfieldInsituCompare speeds(&mag, &sw, 2, bounds);
	const MagfieldInsituCompareSample theirs(someDay, Vec3D(1.0, 0.0, 0.0), Vec3D(1.0, 0.0, 0.0), 4E5);
	speeds.addSample(theirs);
	EXPECT_NE(speeds.bins[0].elements[0], &theirs);
}

TEST(XuBorovskyContract, ACompareRunsOnThePoolsThreads)
{
	Compare c({2066});
#ifdef NUMTHREADS
	EXPECT_EQ(c.compare.numThreads, static_cast<uint>(NUMTHREADS));
#else
	EXPECT_EQ(c.compare.numThreads, 1u);
#endif
	testing::internal::CaptureStderr();
	const XuBorovskyCompare copy(c.compare);
	testing::internal::GetCapturedStderr();
	EXPECT_EQ(copy.numThreads, 1u)								<< "a copy of nothing (XB2)";
}

TEST(XuBorovskyContract, ItsDumpIsTheOldCodesByteForByte)
{
	// five rotations, the third empty, an elliptical model; the expected text is the dump of the code before pass D, its
	// time of day left out
	Craft craft;
	InstACE_MAG_4min mag("", &craft);
	InstACE_SWESWI sw("", &craft);
	const std::vector<uint> crs = {2060, 2061, 2062, 2063, 2064};
	const std::vector<uint> excluded = {2059, 2071};
	XuBorovskyCompare compare(&mag, &sw, someDay, someDay + static_cast<int128>(86400 * hcDate::facSec), excluded, METH_ELLIPTICAL,
							  1.37, 2.43, 7, 35, 87, 175, "icme-list", crs);
	compare.compTime = 17;
	const auto make = [](uint kind, uint cr, bool correct)
	{
		const Vec3D foot(correct ? 1E-4 : -1E-4, 0.0, 0.0);
		switch(kind)
		{
		case 0: return XuBorovskySample(someDay, foot, Vec3D(20E-9, 0.0, 0.0), 4E5, 5E6, 1E4, cr);
		case 1: return XuBorovskySample(someDay, foot, Vec3D(5E-9, 0.0, 0.0), 7E5, 2E6, 3E5, cr);
		case 2: return XuBorovskySample(someDay, foot, Vec3D(3E-9, 0.0, 0.0), 3.5E5, 20E6, 3E4, cr);
		case 3: return XuBorovskySample(someDay, foot, Vec3D(3E-9, 1E-9, 0.0), 4E5, 5E6, 1E5, cr);
		default: return XuBorovskySample(someDay, foot, Vec3D(3E-9, 1E-9, 0.0), 0.0, 5E6, 1E5, cr);
		}
	};
	uint k = 0;
	for(uint i=0; i<crs.size(); ++i)
	{
		if(i == 2) continue;
		for(uint j=0; j<=i+2; ++j, ++k)
			compare.addSample(make((k*7+i) % 5, crs[i], (k*3+i) % 4 != 0));
	}
	compare.excludeSample();

	const std::string expected = R"golden(----------------------------------------------------------------------------------------------------------
 Xu-Borovsky analysis on spacecraft ACE
----------------------------------------------------------------------------------------------------------

number of threads:      12
analysis time:          17 s

start date:             2008-01-26T115854Z (CR 2066)
end date:               2008-01-27T115854Z (CR 2066)
sample period (s):      240
method:                 Elliptic grid
ellipticity:            1.37
SS radius:              2.43
grid resolution(r/t/p): 35x87x175
excluded Carrington rot:2059,2071,
exclude ICMEs:          icme-list
numRequestedSamples:    20
numExcludedSamples:     1
numValidSamples:        16
numCorrPolarity:        11
numFalsePolarity:       5
fraction correct:       0.687500

                        instrument          sample period (s)       # samples loaded        
                        ----------------------------------------------------------------
magnetometer:           ACE-MAG_4min        240.000000              0                       
Xu-Borovsky device:     ACE-SWESWI          720.000000              0                       

------------------------------------------------------------------------------------------------
All CRs         ejecta          coronal-hole    sector-rev.     streamer-belt   all
------------------------------------------------------------------------------------------------
# samples       4               3               6               3               16
frac. of all    0.250000        0.187500        0.375000        0.187500        1.0
frac. corr.     0.500000        0.333333        0.833333        1.000000        0.687500
ave. corr.      0.666667        0.500000        0.833333        1.000000        0.714286       
std. error      0.353553        0.276385        0.096105        0.000000        0.060063       


------------------------------------------------------------------------------------------------
CR2060          ejecta          coronal-hole    sector-rev.     streamer-belt   all
------------------------------------------------------------------------------------------------
num. samples    1               0               1               0               2
frac. of all    0.500000        0.000000        0.500000        0.000000        1.0
frac. corr.     0.000000        0.000000        1.000000        0.000000        0.500000


------------------------------------------------------------------------------------------------
CR2061          ejecta          coronal-hole    sector-rev.     streamer-belt   all
------------------------------------------------------------------------------------------------
num. samples    0               1               1               1               3
frac. of all    0.000000        0.333333        0.333333        0.333333        1.0
frac. corr.     0.000000        0.000000        1.000000        1.000000        0.666667


------------------------------------------------------------------------------------------------
CR2062          ejecta          coronal-hole    sector-rev.     streamer-belt   all
------------------------------------------------------------------------------------------------
num. samples    0               0               0               0               0
frac. of all    -nan            -nan            -nan            -nan            1.0
frac. corr.     0.000000        0.000000        0.000000        0.000000        -nan


------------------------------------------------------------------------------------------------
CR2063          ejecta          coronal-hole    sector-rev.     streamer-belt   all
------------------------------------------------------------------------------------------------
num. samples    1               1               2               1               5
frac. of all    0.200000        0.200000        0.400000        0.200000        1.0
frac. corr.     0.000000        1.000000        0.500000        1.000000        0.600000


------------------------------------------------------------------------------------------------
CR2064          ejecta          coronal-hole    sector-rev.     streamer-belt   all
------------------------------------------------------------------------------------------------
num. samples    2               1               2               1               6
frac. of all    0.333333        0.166667        0.333333        0.166667        1.0
frac. corr.     1.000000        0.000000        1.000000        1.000000        0.833333


------------------------
Cross-validation scheme:
------------------------

                ejecta          coronal-hole    sector-rev.     streamer-belt   all
------------------------------------------------------------------------------------------------
ave. corr.      0.666667        0.500000        0.833333        1.000000        0.714286       
std. error      0.353553        0.276385        0.096105        0.000000        0.060063       

w/o CR2060      0.666667        0.333333        0.800000        1.000000        0.714286       
w/o CR2061      0.500000        0.500000        0.800000        1.000000        0.692308       
w/o CR2062      0.500000        0.333333        0.833333        1.000000        0.687500       
w/o CR2063      0.666667        0.000000        1.000000        1.000000        0.727273       
w/o CR2064      0.000000        0.500000        0.750000        1.000000        0.600000       
)golden";
	EXPECT_EQ(std::regex_replace(compare.dump(), std::regex("analysis done at:[^\n]*\n"), ""), expected);
}

//------------------------------------------------------------------------------------------------------------
// the analyses' results gathered into tables: createXBplotFile, createSingleRotXBanalysisFile (moved from main.cpp,
// parked). Characterization against the code as moved.

namespace {

// a folder of its own for a test, removed afterwards
class Results : public ::testing::Test
{
protected:
	fs::path dir;

	void SetUp() override
	{
		dir = fs::temp_directory_path() / ("XBresults_" + std::to_string(getpid()) + "_"
										   + ::testing::UnitTest::GetInstance()->current_test_info()->name());
		fs::remove_all(dir);
		fs::create_directories(dir / "in");
		fs::create_directories(dir / "out");
	}

	void TearDown() override { fs::remove_all(dir); }

	std::string in() const { return (dir / "in").string(); }
	std::string out() const { return (dir / "out").string(); }

	// an analysis of ACE's for CR 2060-2064, as XuBorovskyCompare::dump() writes its cross-validation's two rows
	void analysis(hcFloat ss, methodID method, hcFloat ell, const std::string &rows) const
	{
		std::ofstream(getFilenameAnalysisXB(in(), SC_ACE, 2060, 2064, INST_ACE_MAG4MIN, INST_ACE_SWESWI, ss, method, ell))
			<< "method:                 Spheric Grid\n" << rows << "\nw/o CR2060      0.1 0.2 0.3 0.4 0.5\n";
	}

	// the files a folder holds, by name
	static std::vector<std::string> files(const fs::path &folder)
	{
		std::vector<std::string> names;
		for(const auto &entry : fs::directory_iterator(folder))
			names.push_back(entry.path().filename().string());
		std::sort(names.begin(), names.end());
		return names;
	}

	static std::string read(const fs::path &file)
	{
		std::stringstream text;
		text << std::ifstream(file).rdbuf();
		return text.str();
	}
};

const std::string bothRows =	"ave. corr.      0.666667        0.500000        0.833333        1.000000        0.714286       \n"
								"std. error      0.353553        0.276385        0.096105        0.000000        0.060063       \n";

const std::string tableHead =	"#Xu-Borovsky analysis file for spacecraft ACE:ACE-MAG_4min/ACE-SWESWI\n#\n"
								"#ellipticity\tfracCorrEJ\tfracCorrCH\tfracCorrSR\tfracCorrSB\tfracCorrAll"
								"\terrEJ\t\terrCH\t\terrSR\t\terrSB\t\terrAll\n";

}	// namespace

TEST_F(Results, ASourceSurfacesAnalysesBecomeOneRowPerEllipticity)
{
	analysis(2.0, METH_NUMERIC, 1.0, bothRows);
	analysis(2.0, METH_ELLIPTICAL, 1.5, bothRows);
	analysis(2.0, METH_SHC, 0.9, bothRows);											// the SHC model as ellipticity 0.9
	EXPECT_TRUE(createXBplotFile(in(), out(), 2060, 2064));
	EXPECT_EQ(files(out()), std::vector<std::string>{"ACE_CR2060-2064_2.00"})				<< "the empty tables removed";
	const std::string row = "\t\t\t\t0.666667\t0.500000\t0.833333\t1.000000\t0.714286\t"
							"0.353553\t0.276385\t0.096105\t0.000000\t0.060063\t\n";
	EXPECT_EQ(read(dir / "out" / "ACE_CR2060-2064_2.00"), tableHead + "0.90" + row + "1.00" + row + "1.50" + row)
		<< "in the ellipticities' order: 0.9, 1.0, then 1/1.1 ... 1/2.0, then 1.1 ... 2.0";
}

TEST_F(Results, TheEmptyTablesAreRemovedWhateverTheFoldersName)
{
	// MA4: removed by a shell's rm, which took a name with a space for two
	const fs::path spaced = dir / "out folder";
	fs::create_directories(spaced);
	analysis(2.0, METH_NUMERIC, 1.0, bothRows);
	EXPECT_TRUE(createXBplotFile(in(), spaced.string(), 2060, 2064));
	EXPECT_EQ(files(spaced), std::vector<std::string>{"ACE_CR2060-2064_2.00"});
}

TEST_F(Results, WithoutItsFolderTheGatheringFails)
{
	testing::internal::CaptureStderr();
	EXPECT_FALSE(createXBplotFile(in(), (dir / "none").string(), 2060, 2064))		<< "it ended the program";
	EXPECT_NE(testing::internal::GetCapturedStderr().find("none"), std::string::npos)		<< "the table, reported";
}

TEST_F(Results, AnAnalysisWithoutItsErrorRowIsReportedAndLeftOut)
{
	analysis(2.0, METH_NUMERIC, 1.0, bothRows);
	analysis(2.0, METH_ELLIPTICAL, 1.5, bothRows.substr(0, bothRows.find('\n') + 1));	// it ended the program
	testing::internal::CaptureStderr();
	EXPECT_TRUE(createXBplotFile(in(), out(), 2060, 2064));
	const std::string reported = testing::internal::GetCapturedStderr();
	EXPECT_NE(reported.find("std. error"), std::string::npos)									<< reported;
	const std::string table = read(dir / "out" / "ACE_CR2060-2064_2.00");
	EXPECT_EQ(table.find("\n1.50"), std::string::npos)											<< table;
	EXPECT_NE(table.find("\n1.00"), std::string::npos);
}

TEST_F(Results, AnAnalysisWithoutItsCorrectFractionsIsReportedAndLeftOut)
{
	// MA3: its row was written from fractions never read
	analysis(2.0, METH_NUMERIC, 1.0, bothRows);
	analysis(2.0, METH_ELLIPTICAL, 1.5, bothRows.substr(bothRows.find('\n') + 1));		// "std. error" alone
	testing::internal::CaptureStderr();
	EXPECT_TRUE(createXBplotFile(in(), out(), 2060, 2064));
	const std::string reported = testing::internal::GetCapturedStderr();
	EXPECT_NE(reported.find("ave. corr."), std::string::npos)									<< reported;
	const std::string table = read(dir / "out" / "ACE_CR2060-2064_2.00");
	EXPECT_EQ(table.find("\n1.50"), std::string::npos)											<< table;
	EXPECT_NE(table.find("\n1.00"), std::string::npos)											<< "the others still in";
}

TEST_F(Results, EachRotationsCorrectFractionsBecomeATablePerKind)
{
	// the per-rotation rows, as XuBorovskyCompare::dump() writes them: the fractions 4 lines below the rotation
	const auto rotation = [](uint cr, const std::string &corr)
	{
		return "------\nCR" + std::to_string(cr) + "          ejecta          coronal-hole    sector-rev.     "
			   "streamer-belt   all\n------\nnum. samples    1 1 1 1 4\nfrac. of all    0.25 0.25 0.25 0.25 1.0\n"
			   "frac. corr.     " + corr + "\n\n\n";
	};
	std::ofstream(dir / "in" / "XuBorovsky_ACE_CR2060-CR2061_MAG_4min_SWESWI_rss2.00_Spheric")
		<< rotation(2060, "0.1 0.2 0.3 0.4 0.5") << rotation(2061, "0.6 0.7 0.8 0.9 0.95");
	std::ofstream(dir / "in" / "XuBorovsky_ACE_CR2060-CR2061_MAG_4min_SWESWI_rss1.30_Elliptic_ell0.50")
		<< rotation(2060, "0.11 0.21 0.31 0.41 0.51");
	testing::internal::CaptureStdout();
	createSingleRotXBanalysisFile(in(), "ACE", 2060, 2061);
	testing::internal::GetCapturedStdout();

	// a table: 18 source surfaces (1.3 ... 3.0) by 21 ellipticities (1/2.0 ... 1/1.1, 1.0, 1.1 ... 2.0)
	const auto entry = [this](uint cr, const std::string &kind, uint rss, uint ell)
	{
		std::ifstream table(dir / "in" / ("ACE_" + std::to_string(cr) + "_" + kind));
		std::string line;
		for(uint i = 0; i <= rss; ++i)
			std::getline(table, line);
		return strParser(line, "\t", ell);
	};
	EXPECT_EQ(entry(2060, "ej", 7, 10), "0.100000")											<< "rss 2.0, spherical";
	EXPECT_EQ(entry(2060, "all", 7, 10), "0.500000");
	EXPECT_EQ(entry(2061, "sb", 7, 10), "0.900000");
	EXPECT_EQ(entry(2060, "ch", 0, 0), "0.210000")											<< "rss 1.3, ellipticity 1/2";
	EXPECT_EQ(entry(2060, "ej", 3, 4), "0.000000")											<< "no analysis: 0";
	EXPECT_EQ(entry(2061, "ch", 0, 0), "0.000000")	<< "MA2: a rotation the file lacks is 0, not the last one's";
}

TEST_F(Results, TheTablesLeakNothing)
{
	// MA1: the five tables' row arrays were never freed
#if defined(__SANITIZE_ADDRESS__)
	ASSERT_EQ(__lsan_do_recoverable_leak_check(), 0)										<< "nothing leaked before";
	createSingleRotXBanalysisFile(in(), "ACE", 2060, 2060);
	EXPECT_EQ(__lsan_do_recoverable_leak_check(), 0);
#else
	GTEST_SKIP() << "needs LeakSanitizer: make check-asan";
#endif
}
