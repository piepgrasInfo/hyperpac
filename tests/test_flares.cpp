// Tests for src/flares — the GOES X-ray flare reports the star system reads at start-up into flares at the Sun.
// The parser (every field, a flare across midnight, a record without coordinates, a line that is none), the arrows
// the container makes of the flares (at the flare's Carrington longitude), the compound's slot 20 that takes the
// container over, a flare's dot on a synoptic image, the flares shown by date (determineVisibility), the contract.
// Characterization first, against the code as it was (refactor/units/src/flares/plan.md); then a test with each
// fix (FL1, FL2, FL4, refactor/BUGS.md) and with the finished determineVisibility. The first test came with the
// fix of the write past char mag[3].
//
// The container makes GL objects: the tests run in a context without a display (tests/support/headlessGL.h)
// and are skipped where there is none.

#include "tests/support/headlessGL.h"	// first: GLEW before GL

#include <gtest/gtest.h>

#include "src/flares.h"
#include "engine/hcDObject3D.h"
#include "engine/hcMenu.h"
#include "engine/hcTools.h"
#include "engine/math/hcMath.h"

#include <cmath>
#include <filesystem>
#include <fstream>
#include <stdexcept>
#include <string>
#include <type_traits>
#include <unistd.h>

namespace {

// three records of data/goes-xrs-report_2014.txt, and the blank line it ends with
const std::string report2014 =
	"31777140708  0342 0357 0353 N15W32                         C 12    G15  1.1E-03 12106 140705.7\n"
	"31777140708  0852 0922 0902 S07W17                         C 41    G15  5.1E-03 12108 140707.1\n"
	"31777140708  1606 1630 1620 N11E57                         M 65    G15  5.9E-02 12113 140712.9\n"
	" \n";

class Flares_ : public HeadlessGL
{
protected:
	std::filesystem::path file = std::filesystem::temp_directory_path()
								 / ("hyperpac_test_flares_" + std::to_string(getpid()) + ".txt");
	hcDCompoundObject3D sun;

	void TearDown() override { std::filesystem::remove(file); }

	// the report written, the container made as the star system makes it: the compound owns it
	FlareContainer &read(const std::string &report = report2014)
	{
		std::ofstream(file) << report;
		return *new FlareContainer(file.c_str(), sun);
	}
};

uint numFragments(hcDObject3D &object)
{
	uint n = 0;
	for (uint i = 0; i <= object.lastOccSlot(); ++i)
		if (object.isOccupied(i))
			++n;
	return n;
}

// where a flare stands on the unit sphere: its heliographic latitude and longitude
Vec3D onTheSphere(const Flare &flare)
{
	return Vec3D(1.0, PI / 2 - flare.pos[1], flare.pos[0]).convCoordSpher2Cart();
}

::testing::AssertionResult near3(const Vec3D &a, const Vec3D &b, double eps)
{
	for (uint i = 0; i < 3; ++i)
		if (!(std::fabs(a[i] - b[i]) <= eps))
			return ::testing::AssertionFailure() << "component " << i << ": " << a[i] << " vs " << b[i];
	return ::testing::AssertionSuccess();
}

}	// namespace

//------------------------------------------------------------------------------------------------------------
// the parser

TEST_F(Flares_, AReportIsReadIntoFlares)
{
	FlareContainer &flares = read();
	ASSERT_EQ(flares.size(), 3u);

	const Flare &first = flares[0];
	EXPECT_EQ(first.type, 'C');
	EXPECT_EQ(first.mag, 12u);
	EXPECT_EQ(first.timeStart, hcDate(2014, 6, 7, 3, 42, 0))		<< "2014-07-08 03:42 (month and day count from 0)";
	EXPECT_EQ(first.timeStop, hcDate(2014, 6, 7, 3, 57, 0));
	EXPECT_EQ(first.timeMax, hcDate(2014, 6, 7, 3, 53, 0));
	EXPECT_NEAR(first.pos[1], 15.0 * deg2rad, 1E-12)				<< "N15: latitude north";

	const Flare &second = flares[1];
	EXPECT_EQ(second.type, 'C');
	EXPECT_EQ(second.mag, 41u);
	EXPECT_NEAR(second.pos[1], -7.0 * deg2rad, 1E-12)				<< "S07";

	const Flare &third = flares[2];
	EXPECT_EQ(third.type, 'M');
	EXPECT_EQ(third.mag, 65u);
	EXPECT_EQ(third.timeStart, hcDate(2014, 6, 7, 16, 6, 0));
}

TEST_F(Flares_, EveryTimeOfARecordIsRead)
{
	FlareContainer &flares = read();
	ASSERT_EQ(flares.size(), 3u);
	EXPECT_EQ(flares[1].timeStart, hcDate(2014, 6, 7, 8, 52, 0));
	EXPECT_EQ(flares[1].timeStop, hcDate(2014, 6, 7, 9, 22, 0));
	EXPECT_EQ(flares[1].timeMax, hcDate(2014, 6, 7, 9, 2, 0));
	EXPECT_EQ(flares[2].timeStop, hcDate(2014, 6, 7, 16, 30, 0));
	EXPECT_EQ(flares[2].timeMax, hcDate(2014, 6, 7, 16, 20, 0));
	EXPECT_NEAR(flares[2].pos[1], 11.0 * deg2rad, 1E-12);
}

TEST_F(Flares_, AFlareAcrossMidnightEndsTheNextDay)
{
	FlareContainer &flares = read(
		"31777140708  2350 0010 0002 N10W10                         C 12    G15  1.1E-03 12106 140705.7\n");
	ASSERT_EQ(flares.size(), 1u);
	EXPECT_EQ(flares[0].timeStart, hcDate(2014, 6, 7, 23, 50, 0));
	EXPECT_EQ(flares[0].timeStop, hcDate(2014, 6, 8, 0, 10, 0))		<< "2014-07-09";
	EXPECT_EQ(flares[0].timeMax, hcDate(2014, 6, 8, 0, 2, 0));
}

TEST_F(Flares_, ARecordWithoutCoordinatesIsAtTheEquator)
{
	FlareContainer &flares = read(
		"31777140708  0342 0357 0353                                X 21    G15  1.1E-03 12106 140705.7\n");
	ASSERT_EQ(flares.size(), 1u);
	EXPECT_EQ(flares[0].type, 'X')										<< "the class where the coordinates would be";
	EXPECT_EQ(flares[0].mag, 21u);
	EXPECT_EQ(flares[0].pos[1], 0.0);
}

TEST_F(Flares_, ATwoDigitYearAbove70IsOfThe20thCentury)
{
	FlareContainer &flares = read(
		"31777990708  0342 0357 0353 S20E10                         B 50    G15  1.1E-03 12106 140705.7\n"
		"31777690708  0342 0357 0353 S20E10                         A 50    G15  1.1E-03 12106 140705.7\n");
	ASSERT_EQ(flares.size(), 2u);
	EXPECT_EQ(flares[0].timeStart, hcDate(1999, 6, 7, 3, 42, 0));
	EXPECT_EQ(flares[1].timeStart, hcDate(2069, 6, 7, 3, 42, 0));
	EXPECT_NEAR(flares[0].pos[1], -20.0 * deg2rad, 1E-12);
}

TEST_F(Flares_, ALineThatIsNoRecordIsReportedAndSkipped)
{
	// the old parser kept its fields from line to line: such a line became a flare made of the previous record
	testing::internal::CaptureStderr();
	FlareContainer &flares = read(
		"31777140708  0342 0357 0353 N15W32                         C 12    G15  1.1E-03 12106 140705.7\n"
		"31777140709  0852 0922\n"
		"\n"
		"   \n"
		"31777140708  1606 1630 1620 N11E57                         M 65    G15  5.9E-02 12113 140712.9\n");
	const std::string said = testing::internal::GetCapturedStderr();
	ASSERT_EQ(flares.size(), 2u);
	EXPECT_EQ(flares[1].type, 'M');
	EXPECT_NE(said.find("31777140709  0852 0922"), std::string::npos)	<< said;
	EXPECT_EQ(said.find("skipped: ''"), std::string::npos)				<< "blank lines are not reported";
}

TEST_F(Flares_, TheLongitudeIsInOneTurn)
{
	FlareContainer &flares = read();
	for (uint i = 0; i < 3; ++i)
	{
		EXPECT_GE(flares[i].pos[0], 0.0)								<< i;
		EXPECT_LT(flares[i].pos[0], 2 * PI)								<< i;
	}
}

TEST_F(Flares_, AFlareStandsAtItsCarringtonLongitude)
{
	// FL1 (refactor/BUGS.md): Carrington longitude = L0 + the longitude west of the central meridian (Thompson 2006),
	// L0 that of the flare's start; getCarringtonLongitude() is in degrees
	FlareContainer &flares = read(
		"31777140708  0342 0357 0353 N10W00                         C 12    G15  1.1E-03 12106 140705.7\n"
		"31777140708  0852 0922 0902 S07W30                         C 41    G15  5.1E-03 12108 140707.1\n"
		"31777140708  1606 1630 1620 N11E57                         M 65    G15  5.9E-02 12113 140712.9\n");
	ASSERT_EQ(flares.size(), 3u);
	const double west[] = {0.0, 30.0, -57.0};
	for (uint i = 0; i < 3; ++i)
	{
		const double L0 = flares[i].timeStart.getCarringtonLongitude();
		EXPECT_NEAR(flares[i].pos[0], cyclicPhi((L0 + west[i]) * deg2rad), 1E-6)	<< i << ": L0 " << L0;
	}
	EXPECT_NEAR(flares[2].pos[0], 162.15 * deg2rad, 0.01 * deg2rad)	<< "AR 12113's M6.5, 2014-07-08 16:06";
}

//------------------------------------------------------------------------------------------------------------
// the arrows, the compound

TEST_F(Flares_, EachFlareIsAHiddenArrowAtItsPlace)
{
	FlareContainer &flares = read();
	ASSERT_NE(flares.object, nullptr);
	ASSERT_EQ(numFragments(*flares.object), 3u);

	const uint colours[] = {Flare::colorC, Flare::colorC, Flare::colorM};
	const hcDVector3D plain(Vec3D(0.0, 0.0, 0.1));
	const double plainWidth = Vec3D(plain.TFfrag(0, 0), plain.TFfrag(1, 0), plain.TFfrag(2, 0)).length();
	for (uint i = 0; i < 3; ++i)
	{
		const Flare &flare = flares[i];
		const hcDFragmentND<3, 9> &arrow = flares.arrow(i);
		EXPECT_EQ(&arrow, &flares.object->fragmentAt(i))				<< i << ": in the flares' order";
		EXPECT_FALSE(arrow.drawOptions.visible)							<< i;
		EXPECT_EQ(arrow.drawOptions.color, colours[i])					<< i;

		const Vec3D at(arrow.TFfrag(0, 3), arrow.TFfrag(1, 3), arrow.TFfrag(2, 3));
		EXPECT_TRUE(near3(at, onTheSphere(flare), 1E-6))				<< i << ": on the surface, at the flare";
		Vec3D axis(arrow.TFfrag(0, 2), arrow.TFfrag(1, 2), arrow.TFfrag(2, 2));
		axis.normalize();
		EXPECT_TRUE(near3(axis, onTheSphere(flare), 1E-6))				<< i << ": pointing outwards";

		const Vec3D across(arrow.TFfrag(0, 0), arrow.TFfrag(1, 0), arrow.TFfrag(2, 0));
		EXPECT_NEAR(across.length(), plainWidth * flare.mag * 9.0 / 98.0, 1E-6)	<< i << ": 9/98 of its magnitude (12: C1.2) times as wide";
	}
}

TEST_F(Flares_, EachClassHasItsColour)
{
	FlareContainer &flares = read();
	const hcDate t(2014, 6, 7, 3, 42, 0);
	const std::pair<char, uint> classes[] = {{'A', Flare::colorA}, {'B', Flare::colorB}, {'C', Flare::colorC},
											 {'M', Flare::colorM}, {'X', Flare::colorX}, {'Q', Flare::colorX}};
	for (const auto &[type, colour] : classes)
	{
		flares.addFlare(t, t, t, Vec2D(1.0, 0.5), type, 10);
		EXPECT_EQ(flares.arrow(flares.size() - 1).drawOptions.color, colour)	<< type;
	}
	EXPECT_NE(Flare::colorA, Flare::colorX);
}

TEST_F(Flares_, TheContainerIsThePartAtSlot20OfTheCompound)
{
	FlareContainer &flares = read();
	ASSERT_TRUE(sun.compoundFragments.isSlotOccupied(20));
	EXPECT_EQ(&sun.compoundFragments.elementAt(20), static_cast<hcDCompoundFragment3D *>(&flares));
	EXPECT_EQ(sun.compoundFragments.numOccupiedSlots, 1u);
	EXPECT_TRUE(flares.isAppended);
	EXPECT_EQ(numFragments(sun), 3u)									<< "the three arrows";
}

TEST_F(Flares_, AMissingReportIsReportedAndGivesNoFlares)
{
	// FL2 (refactor/BUGS.md): no placeholder left in the compound, and the compound owns the container all the same
	testing::internal::CaptureStdout();
	testing::internal::CaptureStderr();
	auto *flares = new FlareContainer((file.string() + ".missing").c_str(), sun);
	std::fflush(stdout);
	const std::string said = testing::internal::GetCapturedStdout() + testing::internal::GetCapturedStderr();
	EXPECT_NE(said.find(".missing"), std::string::npos)				<< said;

	EXPECT_EQ(flares->size(), 0u);
	ASSERT_NE(flares->object, nullptr);
	EXPECT_EQ(numFragments(*flares->object), 0u);
	EXPECT_EQ(numFragments(sun), 0u)									<< "no sphere in the Sun";
	ASSERT_TRUE(sun.compoundFragments.isSlotOccupied(20))				<< "the container leaks";
	EXPECT_EQ(&sun.compoundFragments.elementAt(20), static_cast<hcDCompoundFragment3D *>(flares));

	flares->addFlare(hcDate(2014, 6, 16, 12, 0, 0), hcDate(2014, 6, 16, 13, 0, 0), hcDate(2014, 6, 16, 12, 30, 0),
					 Vec2D(270 * deg2rad, -10 * deg2rad), 'X', 50);	// as the star system does, then appends again
	sun.appendCompoundFragAtPos(*flares, 20);
	EXPECT_EQ(numFragments(sun), 1u)									<< "the one flare added";
}

TEST_F(Flares_, AFlareAddedLaterIsDrawnOnceThePartIsAppendedAgain)
{
	FlareContainer &flares = read();
	flares.addFlare(hcDate(2014, 6, 16, 12, 0, 0), hcDate(2014, 6, 16, 13, 0, 0), hcDate(2014, 6, 16, 12, 30, 0),
					Vec2D(270 * deg2rad, -10 * deg2rad), 'X', 50);		// as the star system does
	ASSERT_EQ(flares.size(), 4u);
	EXPECT_EQ(&flares.arrow(3), &flares.object->fragmentAt(3));
	EXPECT_EQ(numFragments(*flares.object), 4u);
	EXPECT_EQ(numFragments(sun), 3u)									<< "not in the compound yet";

	sun.appendCompoundFragAtPos(flares, 20);
	EXPECT_EQ(numFragments(sun), 4u);
	EXPECT_EQ(&sun.compoundFragments.elementAt(20), static_cast<hcDCompoundFragment3D *>(&flares));
	EXPECT_EQ(flares[3].pos[0], 270 * deg2rad)							<< "taken as given";
}

TEST_F(Flares_, SetVisibleShowsEveryArrow)
{
	FlareContainer &flares = read();
	flares.setVisible(true);											// F3, in the star system
	for (uint i = 0; i < 3; ++i)
		EXPECT_TRUE(flares.arrow(i).drawOptions.visible)	<< i;
	flares.setVisible(false);
	for (uint i = 0; i < 3; ++i)
		EXPECT_FALSE(flares.arrow(i).drawOptions.visible)	<< i;
}

//------------------------------------------------------------------------------------------------------------
// shown by date: determineVisibility, finished as decided at the gate (the plan)

namespace {

// the photosphere's synoptic image, as the star system makes it: 360 x 180, grey
struct Photosphere : hcMenuScribbleImage
{
	Photosphere() { loadSingleColor(360, 180, char2RGBA8(100, 100, 100, 255)); }
	uint dots() const { return scribbles.numOccupiedSlots; }
};

const hcDate duringTheFirst(2014, 6, 7, 3, 50, 0);		// 03:42 to 03:57
const hcDate betweenThem(2014, 6, 7, 4, 30, 0);
const hcDate duringTheSecond(2014, 6, 7, 8, 55, 0);		// 08:52 to 09:22

}	// namespace

TEST_F(Flares_, DuringAFlareItsArrowAndItsDotAreShown)
{
	FlareContainer &flares = read();
	Photosphere photosphere;

	flares.determineVisibility(duringTheFirst, true, photosphere, 0.1, PI - 0.1);
	EXPECT_TRUE(flares.arrow(0).drawOptions.visible);
	EXPECT_FALSE(flares.arrow(1).drawOptions.visible);
	EXPECT_FALSE(flares.arrow(2).drawOptions.visible);
	EXPECT_EQ(photosphere.dots(), 1u);

	const FlareScribble *dot = flares.dot(0);
	ASSERT_NE(dot, nullptr);
	EXPECT_EQ(dot->canvas, &photosphere.original);
	const FlareScribble expected(flares[0], photosphere.original, 0.1, PI - 0.1);
	EXPECT_EQ(dot->newRelPosX, expected.newRelPosX)						<< "where the flare is";
	EXPECT_EQ(dot->newRelPosY, expected.newRelPosY);
	EXPECT_EQ(flares.dot(1), nullptr);

	flares.determineVisibility(duringTheFirst, true, photosphere, 0.1, PI - 0.1);
	EXPECT_EQ(photosphere.dots(), 1u)									<< "one dot, however often asked";
	EXPECT_EQ(flares.dot(0), dot)										<< "the same";
}

TEST_F(Flares_, AfterAFlareItsDotIsTakenOff)
{
	FlareContainer &flares = read();
	Photosphere photosphere;

	flares.determineVisibility(duringTheFirst, true, photosphere, 0.1, PI - 0.1);
	flares.determineVisibility(betweenThem, true, photosphere, 0.1, PI - 0.1);
	for (uint i = 0; i < 3; ++i)
	{
		EXPECT_FALSE(flares.arrow(i).drawOptions.visible)				<< i;
		EXPECT_EQ(flares.dot(i), nullptr)								<< i;
	}
	EXPECT_EQ(photosphere.dots(), 0u);

	flares.determineVisibility(duringTheSecond, true, photosphere, 0.1, PI - 0.1);
	EXPECT_TRUE(flares.arrow(1).drawOptions.visible);
	EXPECT_NE(flares.dot(1), nullptr);
	EXPECT_EQ(photosphere.dots(), 1u);
}

TEST_F(Flares_, WithoutF3NoFlareIsShown)
{
	FlareContainer &flares = read();
	Photosphere photosphere;

	flares.determineVisibility(duringTheFirst, false, photosphere, 0.1, PI - 0.1);
	EXPECT_FALSE(flares.arrow(0).drawOptions.visible);
	EXPECT_EQ(photosphere.dots(), 0u);

	flares.determineVisibility(duringTheFirst, true, photosphere, 0.1, PI - 0.1);
	EXPECT_EQ(photosphere.dots(), 1u);
	flares.determineVisibility(duringTheFirst, false, photosphere, 0.1, PI - 0.1);		// F3 again
	EXPECT_FALSE(flares.arrow(0).drawOptions.visible);
	EXPECT_EQ(flares.dot(0), nullptr);
	EXPECT_EQ(photosphere.dots(), 0u);
}

TEST_F(Flares_, TheDotsFollowTheImagesLatitudes)
{
	FlareContainer &flares = read();
	Photosphere photosphere;

	flares.determineVisibility(duringTheFirst, true, photosphere, 0.1, PI - 0.1);
	const double before = flares.dot(0)->newRelPosY;
	flares.determineVisibility(duringTheFirst, true, photosphere, 0.3, PI - 0.3);	// another solution's grid
	ASSERT_NE(flares.dot(0), nullptr);
	EXPECT_EQ(flares.dot(0)->newRelPosY, FlareScribble(flares[0], photosphere.original, 0.3, PI - 0.3).newRelPosY);
	EXPECT_NE(flares.dot(0)->newRelPosY, before);
	EXPECT_EQ(photosphere.dots(), 1u);
}

TEST_F(Flares_, AFlareAddedLaterIsShownByDateToo)
{
	FlareContainer &flares = read();
	Photosphere photosphere;
	flares.addFlare(hcDate(2014, 6, 16, 12, 0, 0), hcDate(2014, 6, 16, 13, 0, 0), hcDate(2014, 6, 16, 12, 30, 0),
					Vec2D(270 * deg2rad, -10 * deg2rad), 'X', 50);
	sun.appendCompoundFragAtPos(flares, 20);

	flares.determineVisibility(hcDate(2014, 6, 16, 12, 30, 0), true, photosphere, 0.1, PI - 0.1);
	EXPECT_TRUE(flares.arrow(3).drawOptions.visible);
	EXPECT_FALSE(flares.arrow(0).drawOptions.visible);
	EXPECT_EQ(photosphere.dots(), 1u);
}

//------------------------------------------------------------------------------------------------------------
// a flare, its dot

TEST_F(Flares_, AFlareKeepsWhatItIsMadeOf)
{
	const Flare flare(hcDate(2014, 6, 7, 3, 42, 0), hcDate(2014, 6, 7, 3, 57, 0), hcDate(2014, 6, 7, 3, 53, 0),
					  Vec2D(1.0, 0.25), 'M', 65);
	EXPECT_EQ(flare.timeStart, hcDate(2014, 6, 7, 3, 42, 0));
	EXPECT_EQ(flare.timeStop, hcDate(2014, 6, 7, 3, 57, 0));
	EXPECT_EQ(flare.timeMax, hcDate(2014, 6, 7, 3, 53, 0));
	EXPECT_EQ(flare.pos[0], 1.0);
	EXPECT_EQ(flare.pos[1], 0.25);
	EXPECT_EQ(flare.type, 'M');
	EXPECT_EQ(flare.mag, 65u);

	const Flare copy(flare);
	EXPECT_EQ(copy.timeMax, flare.timeMax);
	EXPECT_EQ(copy.type, 'M');
}

TEST_F(Flares_, AFlaresDotStandsWhereItIsOnTheSynopticImage)
{
	hcMenuScribbleImage photosphere;
	photosphere.loadSingleColor(360, 180, char2RGBA8(100, 100, 100, 255));
	const Flare flare(hcDate(2014, 6, 7, 3, 42, 0), hcDate(2014, 6, 7, 3, 57, 0), hcDate(2014, 6, 7, 3, 53, 0),
					  Vec2D(PI / 2, 30 * deg2rad), 'C', 12);

	auto *dot = new FlareScribble(flare, photosphere.original, 0.1, PI - 0.1);
	EXPECT_NEAR(dot->newRelPosX, -0.5, 1E-6)							<< "90 degrees of 360, from -1 to 1";
	EXPECT_NEAR(dot->newRelPosY, posTransform(0.1, PI - 0.1, -1, 1, PI / 2 - 30 * deg2rad), 1E-6)
																		<< "colatitude within the image's";
	EXPECT_NEAR(dot->relWidth, 0.03, 1E-12);
	EXPECT_EQ(dot->original(0, 0), Flare::colorC)						<< "its class's colour";
	EXPECT_EQ(dot->canvas, &photosphere.original);
	EXPECT_EQ(static_cast<const Flare &>(*dot).timeMax, flare.timeMax)	<< "the flare it is";

	photosphere.appendScribble(*dot);
	ASSERT_EQ(photosphere.scribbles.numOccupiedSlots, 1u);
	EXPECT_TRUE(photosphere.removeScribble(*dot));						// destroyed
	EXPECT_EQ(photosphere.scribbles.numOccupiedSlots, 0u);
}

TEST_F(Flares_, DumpPrintsTheFlare)
{
	const Flare flare(hcDate(2014, 6, 7, 3, 42, 0), hcDate(2014, 6, 7, 3, 57, 0), hcDate(2014, 6, 7, 3, 53, 0),
					  Vec2D(1.0, 0.25), 'M', 65);
	testing::internal::CaptureStdout();
	flare.dump();
	std::fflush(stdout);
	const std::string out = testing::internal::GetCapturedStdout();
	EXPECT_NE(out.find("class:\t\tM"), std::string::npos)				<< out;
	EXPECT_NE(out.find("magnitude:\t65"), std::string::npos)			<< out;
}

//------------------------------------------------------------------------------------------------------------
// the contract, after the refactoring

static_assert(std::is_copy_constructible_v<Flare> && std::is_copy_assignable_v<Flare>,	"a flare is a plain value");
static_assert(!std::is_default_constructible_v<Flare>,									"no flare without its report");
static_assert(std::is_base_of_v<hcScribble, FlareScribble> && std::is_base_of_v<Flare, FlareScribble>,
			  "a flare's dot: a scribble, and the flare it marks");
static_assert(!std::is_copy_constructible_v<FlareContainer> && !std::is_move_constructible_v<FlareContainer>
			  && !std::is_copy_assignable_v<FlareContainer> && !std::is_move_assignable_v<FlareContainer>,
			  "the compound holds the container by address");
static_assert(std::is_base_of_v<hcDCompoundFragment3D, FlareContainer>,					"a part of the Sun's compound");

TEST(Flare_, TheColoursAreChar2RGBA8s)
{
	EXPECT_EQ(Flare::colorA, char2RGBA8(100, 100, 100, 255));
	EXPECT_EQ(Flare::colorB, char2RGBA8(200, 200, 200, 255));
	EXPECT_EQ(Flare::colorC, char2RGBA8(0, 200, 0, 255));
	EXPECT_EQ(Flare::colorM, char2RGBA8(0, 0, 200, 255));
	EXPECT_EQ(Flare::colorX, char2RGBA8(200, 0, 0, 255));
}

TEST(Flare_, InProgressBetweenItsStartAndItsEnd)
{
	const hcDate start(2014, 6, 7, 3, 42, 0), stop(2014, 6, 7, 3, 57, 0);
	const Flare flare(start, stop, hcDate(2014, 6, 7, 3, 53, 0), Vec2D(1.0, 0.25), 'C', 12);
	EXPECT_FALSE(flare.isInProgress(start))											<< "after the start";
	EXPECT_TRUE(flare.isInProgress(start + hcDate::facSec));
	EXPECT_TRUE(flare.isInProgress(stop - hcDate::facSec));
	EXPECT_FALSE(flare.isInProgress(stop))											<< "before the end";
}

TEST_F(Flares_, AFlareOutOfRangeThrows)
{
	FlareContainer &flares = read();
	EXPECT_THROW((void)flares[3], std::out_of_range);
	EXPECT_THROW((void)flares.arrow(3), std::out_of_range);
	EXPECT_THROW((void)flares.dot(3), std::out_of_range);
}

TEST_F(Flares_, TheStarSystemsReportIsRead)
{
	if (!std::filesystem::exists("../data/goes-xrs-report_2014.txt"))
		GTEST_SKIP() << "no ../data/goes-xrs-report_2014.txt";
	auto *flares = new FlareContainer("../data/goes-xrs-report_2014.txt", sun);		// as the star system makes it
	ASSERT_EQ(flares->size(), 3u);
	EXPECT_EQ((*flares)[2].type, 'M');
	EXPECT_EQ((*flares)[2].mag, 65u);
	EXPECT_NEAR((*flares)[2].pos[0], 162.15 * deg2rad, 0.01 * deg2rad);
}

TEST_F(Flares_, NoFlareIsAddedToAClearedPart)
{
	FlareContainer &flares = read();
	flares.clear();															// the part's: the object destroyed
	testing::internal::CaptureStderr();
	flares.addFlare(duringTheFirst, betweenThem, duringTheFirst, Vec2D(1.0, 0.0), 'C', 10);
	const std::string said = testing::internal::GetCapturedStderr();
	EXPECT_EQ(flares.size(), 3u);
	EXPECT_NE(said.find("not added"), std::string::npos)					<< said;
}

TEST_F(Flares_, TheDotsStayTheImagesWhenTheContainerGoes)
{
	Photosphere photosphere;
	{
		FlareContainer &flares = read();
		flares.determineVisibility(duringTheFirst, true, photosphere, 0.1, PI - 0.1);
		ASSERT_EQ(photosphere.dots(), 1u);
		ASSERT_TRUE(sun.removeCompoundFragFromPos(20));						// the container destroyed
	}
	EXPECT_EQ(photosphere.dots(), 1u)										<< "left on the image, which destroys it";
}
