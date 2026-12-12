// Characterization tests for engine/math/hcCircle — circles (and, through hcSphere, spheres) and the
// flat 2D circle with its line and circle intersections, which hcHline's hyperbolic lines build on.
// They pin today's behaviour before the refactoring starts; the unit had no tests.
//
// Intersections are solved by hand: a circle of radius 2 at the origin meets y = 1 at x = +-sqrt(3);
// two circles of radius 2 whose centres are 3 apart meet on x = 1.5 at y = +-sqrt(1.75).

#include <gtest/gtest.h>

#include <cmath>
#include <string>
#include <type_traits>

#include "engine/math/hcCircle.h"
#include "engine/math/hcLine.h"
#include "engine/math/hcVec.h"

namespace {

::testing::AssertionResult near(const Vec<2, hcFloat> &actual, const Vec<2, hcFloat> &expected, double eps = 1E-6)
{
	for (uint i = 0; i < 2; ++i)
		if (!(std::fabs(actual[i] - expected[i]) <= eps))
			return ::testing::AssertionFailure() << "component " << i << ": " << actual[i] << " vs " << expected[i];
	return ::testing::AssertionSuccess();
}

Vec<2, hcFloat> v2(double x, double y) { return Vec2D(x, y); }

hcCircleFlat<2> flat(double x, double y, float r) { return hcCircleFlat<2>(Vec2D(x, y), r); }

}	// namespace

//____hcCircle___________________________________________________________________________

TEST(hcCircle, CentreAndRadius)
{
	const hcCircle<3> none;
	EXPECT_EQ(none.radius, 0.0f);

	const hcCircle<3> c(Vec3D(1.0, 2.0, 3.0), 4.5);
	EXPECT_EQ(c.pos[2], 3.0);
	EXPECT_EQ(c.radius, 4.5f);

	hcCircle<3> d;
	d = c;
	EXPECT_EQ(d.radius, 4.5f);
	d.init(Vec3D(), 2.0);
	EXPECT_EQ(d.radius, 2.0f);
	EXPECT_EQ(c.radius, 4.5f)	<< "a copy";
}

TEST(hcCircle, TheRadiusIsAFloat)
{
	// pinned: the radius is stored as float whatever hcFloat is — the solar radius in metres loses its
	// last digits (part of H4 in refactor/BUGS.md, left open)
	const hcCircle<3> sun(Vec3D(), 6.955E8);
	EXPECT_EQ(sun.radius, 6.955E8f);
	EXPECT_NE(static_cast<double>(sun.radius), 6.955E8);
}

TEST(hcCircle, Dump)
{
	testing::internal::CaptureStdout();
	hcCircle<2>(Vec2D(1.0, 1.0), 3.0).dump();
	EXPECT_NE(testing::internal::GetCapturedStdout().find("Radius: 3.000000E+00"), std::string::npos);
}

//____hcCircleFlat: construction__________________________________________________________

TEST(hcCircleFlat, ConstructionAndSetters)
{
	const hcCircleFlat<2> unit;
	EXPECT_TRUE(near(unit.pos, v2(0, 0)));
	EXPECT_EQ(unit.radius, 1.0f);

	hcCircleFlat<2> c = flat(1, 2, 3.0f);
	c.set(Vec2D(4.0, 5.0), 6.0f);
	EXPECT_TRUE(near(c.pos, v2(4, 5)));
	c.init(Vec2D(7.0, 8.0), 9.0f);
	EXPECT_EQ(c.radius, 9.0f);

	hcCircleFlat<2> copy(c);
	hcCircleFlat<2> assigned;
	assigned = c;
	EXPECT_TRUE(near(copy.pos, v2(7, 8)));
	EXPECT_EQ(assigned.radius, 9.0f);
}

//____with a line_________________________________________________________________________

TEST(hcCircleFlat, ALineThroughTheCircle)
{
	// note the return codes: 1 for two points, 2 for a tangent — the other way round from hcLine3D's
	Vec2D r0, r1;
	EXPECT_EQ(flat(0, 0, 2.0f).intersectsL2D(hcLine2D(Vec2D(-5.0, 1.0), Vec2D(1.0, 0.0)), r0, r1), 1);
	EXPECT_TRUE(near(r0, v2(std::sqrt(3.0), 1)));
	EXPECT_TRUE(near(r1, v2(-std::sqrt(3.0), 1)));
}

TEST(hcCircleFlat, ALineMissingOrTouchingTheCircle)
{
	Vec2D r0, r1;
	EXPECT_EQ(flat(0, 0, 2.0f).intersectsL2D(hcLine2D(Vec2D(-5.0, 3.0), Vec2D(1.0, 0.0)), r0, r1), 0);

	EXPECT_EQ(flat(0, 0, 2.0f).intersectsL2D(hcLine2D(Vec2D(-5.0, 2.0), Vec2D(1.0, 0.0)), r0, r1), 2)
		<< "a tangent — decided by exact float equality, which these round numbers happen to meet";
	EXPECT_TRUE(near(r0, v2(0, 2)));
}

//____with another circle_________________________________________________________________

TEST(hcCircleFlat, TwoCirclesCrossing)
{
	Vec2D r0, r1;
	hcLine2D chord;
	EXPECT_EQ(flat(0, 0, 2.0f).intersectsC2D(flat(3, 0, 2.0f), r0, r1, chord), 1);
	EXPECT_TRUE(near(r0, v2(1.5, std::sqrt(1.75))));
	EXPECT_TRUE(near(r1, v2(1.5, -std::sqrt(1.75))));
	EXPECT_TRUE(near(chord.pos, v2(1.5, 0)))	<< "the chord's midpoint";
}

TEST(hcCircleFlat, TwoCirclesApartOrOneInsideTheOther)
{
	Vec2D r0, r1;
	hcLine2D chord;
	EXPECT_EQ(flat(0, 0, 2.0f).intersectsC2D(flat(5, 0, 2.0f), r0, r1, chord), 0)	<< "apart";
	EXPECT_EQ(flat(0, 0, 1.0f).intersectsC2D(flat(0.3, 0, 0.6f), r0, r1, chord), 0)
		<< "inside: |r1 - r2| = 0.4 > 0.3 — which abs() of a float must not truncate to 0";
}

TEST(hcCircleFlat, TwoCirclesTouching)
{
	Vec2D r0, r1;
	hcLine2D chord;
	EXPECT_EQ(flat(0, 0, 2.0f).intersectsC2D(flat(4, 0, 2.0f), r0, r1, chord), 2)	<< "from outside";
	EXPECT_TRUE(near(r0, v2(2, 0)));

	EXPECT_EQ(flat(0, 0, 2.0f).intersectsC2D(flat(1, 0, 1.0f), r0, r1, chord), 2)	<< "the other inside, touching";
	EXPECT_TRUE(near(r0, v2(2, 0)));
}

TEST(hcCircleFlat, TouchingFromInsideAsTheSmallerCircle)
{
	// C2: this circle (radius 1 at the origin) touches the inside of one of radius 2 at (1,0); they meet
	// at (-1,0), and the point was placed on the other side, towards the larger circle's centre
	Vec2D r0, r1;
	hcLine2D chord;
	EXPECT_EQ(flat(0, 0, 1.0f).intersectsC2D(flat(1, 0, 2.0f), r0, r1, chord), 2);
	EXPECT_TRUE(near(r0, v2(-1, 0)))	<< "was (1, 0)";

	// the same pair asked the other way round was always right
	EXPECT_EQ(flat(1, 0, 2.0f).intersectsC2D(flat(0, 0, 1.0f), r0, r1, chord), 2);
	EXPECT_TRUE(near(r0, v2(-1, 0)));
}

TEST(hcCircleFlat, TangentVector)
{
	Vec2D t;
	EXPECT_EQ(flat(0, 0, 2.0f).getTangentVecForced(Vec2D(2.0, 0.0), t), 1);
	EXPECT_TRUE(near(t, v2(0, 2)))	<< "the radius vector turned a quarter counterclockwise";
	EXPECT_EQ(flat(1, 1, 1.0f).getTangentVecForced(Vec2D(1.0, 2.0), t), 1);
	EXPECT_TRUE(near(t, v2(-1, 0)));
}

//____the contract after the structural pass______________________________________________

static_assert(std::is_trivially_copyable_v<hcCircle<3>>, "rule of zero");
static_assert(std::is_trivially_copyable_v<hcCircleFlat<2>>);
static_assert(!std::is_convertible_v<Vec2D, hcCircleFlat<2>>, "explicit: a point is not a circle");

TEST(hcCircleFlat, ATangentLeavesTheSecondPointAlone)
{
	// documented: only result0 is written for a tangent
	Vec2D r0, r1(Vec2D(7.0, 7.0));
	ASSERT_EQ(flat(0, 0, 2.0f).intersectsL2D(hcLine2D(Vec2D(-5.0, 2.0), Vec2D(1.0, 0.0)), r0, r1), 2);
	EXPECT_TRUE(near(r1, v2(7, 7)));
}
