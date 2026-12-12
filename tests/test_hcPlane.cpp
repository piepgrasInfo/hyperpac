// Characterization tests for engine/math/hcPlane — a plane as a point and a unit normal.
// They pin today's behaviour before the refactoring starts; the unit had no tests.
//
// Expected normals are cross products worked out by hand; the orientation is the right-hand rule,
// (p1 - p0) x (p2 - p0).

#include <gtest/gtest.h>

#include <cmath>
#include <string>
#include <type_traits>

#include "engine/math/hcPlane.h"
#include "engine/math/hcVec.h"

namespace {

::testing::AssertionResult near(const Vec<3, hcFloat> &actual, const Vec<3, hcFloat> &expected, double eps = 1E-12)
{
	for (uint i = 0; i < 3; ++i)
		if (!(std::fabs(actual[i] - expected[i]) <= eps))
			return ::testing::AssertionFailure() << "component " << i << ": " << actual[i] << " vs " << expected[i];
	return ::testing::AssertionSuccess();
}

}	// namespace

TEST(hcPlane, TheDefaultIsTheXYPlaneThroughTheOrigin)
{
	const hcPlane3D p;
	EXPECT_TRUE(near(p.pos, Vec3D()));
	EXPECT_TRUE(near(p.normal, Vec3D(0.0, 0.0, 1.0)));
}

TEST(hcPlane, APointAndANormalWhichIsNormalised)
{
	const hcPlane3D p(Vec3D(1.0, 2.0, 3.0), Vec3D(0.0, 3.0, 4.0));
	EXPECT_TRUE(near(p.pos, Vec3D(1.0, 2.0, 3.0)));
	EXPECT_TRUE(near(p.normal, Vec3D(0.0, 0.6, 0.8)));
}

TEST(hcPlane, ANullNormalIsRefused)
{
	hcPlane3D p;
	testing::internal::CaptureStderr();
	EXPECT_FALSE(p.init(Vec3D(1.0, 1.0, 1.0), Vec3D()));
	EXPECT_NE(testing::internal::GetCapturedStderr().find("null vector"), std::string::npos);
	EXPECT_TRUE(near(p.pos, Vec3D(1.0, 1.0, 1.0)))	<< "pinned: the point is taken all the same";
	EXPECT_TRUE(p.normal.isNullVector());
}

TEST(hcPlane, ThreePointsSpanAPlaneRightHanded)
{
	const hcPlane3D p(Vec3D(1.0, 1.0, 5.0), Vec3D(3.0, 1.0, 5.0), Vec3D(1.0, 4.0, 5.0));
	EXPECT_TRUE(near(p.pos, Vec3D(1.0, 1.0, 5.0)));
	EXPECT_TRUE(near(p.normal, Vec3D(0.0, 0.0, 1.0)))	<< "(2,0,0) x (0,3,0) = (0,0,6)";

	const hcPlane3D q(Vec3D(0.0, 0.0, 0.0), Vec3D(0.0, 1.0, 0.0), Vec3D(1.0, 0.0, 0.0));
	EXPECT_TRUE(near(q.normal, Vec3D(0.0, 0.0, -1.0)))	<< "the order decides the side";

	const hcPlane3D r(Vec3D(1.0, 0.0, 0.0), Vec3D(0.0, 1.0, 0.0), Vec3D(0.0, 0.0, 1.0));
	const double k = 1.0 / std::sqrt(3.0);
	EXPECT_TRUE(near(r.normal, Vec3D(k, k, k)));
}

TEST(hcPlane, CopyAndAssignment)
{
	const hcPlane3D p(Vec3D(1.0, 2.0, 3.0), Vec3D(1.0, 0.0, 0.0));
	const hcPlane3D copy(p);
	EXPECT_TRUE(near(copy.pos, p.pos));
	EXPECT_TRUE(near(copy.normal, p.normal));
	hcPlane3D assigned;
	assigned = p;
	EXPECT_TRUE(near(assigned.normal, Vec3D(1.0, 0.0, 0.0)));
}

TEST(hcPlane, DumpPrintsPointAndNormal)
{
	testing::internal::CaptureStdout();
	hcPlane3D().dump();
	const std::string out = testing::internal::GetCapturedStdout();
	EXPECT_NE(out.find("Position:"), std::string::npos);
	EXPECT_NE(out.find("Normal:"), std::string::npos);
}

//____pinned as found_____________________________________________________________________

TEST(hcPlane, CollinearPointsAreRefused)
{
	// P1: collinear points printed debug output and called exit(1) — a geometry helper ending the
	// program. They are reported now, and the plane is left as it was.
	hcPlane3D p(Vec3D(5.0, 5.0, 5.0), Vec3D(1.0, 0.0, 0.0));
	testing::internal::CaptureStderr();
	EXPECT_FALSE(p.init(Vec3D(0.0, 0.0, 0.0), Vec3D(1.0, 1.0, 1.0), Vec3D(2.0, 2.0, 2.0)));
	EXPECT_NE(testing::internal::GetCapturedStderr().find("collinear"), std::string::npos);
	EXPECT_TRUE(near(p.pos, Vec3D(5.0, 5.0, 5.0)));
	EXPECT_TRUE(near(p.normal, Vec3D(1.0, 0.0, 0.0)));
}

TEST(hcPlane, CoincidentPointsAreRefused)
{
	// P2: with p0 == p1 the collinearity test sees a line without direction and lets the points
	// through; the cross product was null, and init returned true with a null normal
	hcPlane3D p(Vec3D(5.0, 5.0, 5.0), Vec3D(1.0, 0.0, 0.0));
	testing::internal::CaptureStderr();
	EXPECT_FALSE(p.init(Vec3D(1.0, 1.0, 1.0), Vec3D(1.0, 1.0, 1.0), Vec3D(2.0, 0.0, 0.0)));
	EXPECT_NE(testing::internal::GetCapturedStderr().find("span no plane"), std::string::npos);
	EXPECT_TRUE(near(p.normal, Vec3D(1.0, 0.0, 0.0)))	<< "left as it was";
	EXPECT_TRUE(near(p.pos, Vec3D(5.0, 5.0, 5.0)));
}

TEST(hcPlane, ASmallButProperTriangleStillSpansAPlane)
{
	// the coincidence test uses normalize()'s threshold, not num_eps: edges of 1E-4 give a cross
	// product of 1E-8, below num_eps, and are a plane all the same
	const hcPlane3D p(Vec3D(1.0, 1.0, 1.0), Vec3D(1.0 + 1E-4, 1.0, 1.0), Vec3D(1.0, 1.0 + 1E-4, 1.0));
	EXPECT_TRUE(near(p.normal, Vec3D(0.0, 0.0, 1.0), 1E-9));
}

TEST(hcPlane, EqualityIsTheSamePlane)
{
	// P3: operator== printed "not implemented" and returned false, even for a plane and itself.
	// Two planes are the same when their normals are parallel, of either sign, and each one's point
	// lies in the other.
	const hcPlane3D p(Vec3D(0.0, 0.0, 2.0), Vec3D(0.0, 0.0, 1.0));
	EXPECT_TRUE(p == p);
	EXPECT_TRUE(p == hcPlane3D(Vec3D(0.0, 0.0, 2.0), Vec3D(0.0, 0.0, -3.0)))	<< "the other side";
	EXPECT_TRUE(p == hcPlane3D(Vec3D(7.0, -4.0, 2.0), Vec3D(0.0, 0.0, 1.0)))	<< "another point of it";
	EXPECT_FALSE(p == hcPlane3D(Vec3D(0.0, 0.0, 0.0), Vec3D(1.0, 0.0, 0.0), Vec3D(0.0, 1.0, 0.0)))
		<< "the xy plane through the origin is not z = 2";
	EXPECT_FALSE(p == hcPlane3D(Vec3D(0.0, 0.0, 2.5), Vec3D(0.0, 0.0, 1.0)))	<< "parallel, offset";
	EXPECT_FALSE(p == hcPlane3D(Vec3D(0.0, 0.0, 2.0), Vec3D(0.0, 1.0, 1.0)))	<< "through the point, tilted";
	EXPECT_TRUE(p != hcPlane3D(Vec3D(0.0, 0.0, 3.0), Vec3D(0.0, 0.0, 1.0)))	<< "!= is synthesised";

	const hcPlane3D q(Vec3D(1.0, 0.0, 0.0), Vec3D(0.0, 1.0, 0.0), Vec3D(0.0, 0.0, 1.0));
	EXPECT_TRUE(q == hcPlane3D(Vec3D(0.0, 1.0, 0.0), Vec3D(-2.0, -2.0, -2.0)))	<< "x + y + z = 1, spelled twice";
}

static_assert(std::is_same_v<decltype(std::declval<const hcPlane3D &>() == std::declval<const hcPlane3D &>()), bool>,
              "equality is const");

//____the contract after the structural pass______________________________________________

TEST(hcPlane, AFailedThreePointConstructionLeavesANullNormal)
{
	// the constructor cannot return false; a null normal is how a failed plane shows, as before
	testing::internal::CaptureStderr();
	const hcPlane3D p(Vec3D(0.0, 0.0, 0.0), Vec3D(1.0, 1.0, 1.0), Vec3D(2.0, 2.0, 2.0));
	testing::internal::GetCapturedStderr();
	EXPECT_TRUE(p.normal.isNullVector());
	EXPECT_TRUE(near(p.pos, Vec3D()));
}

static_assert(std::is_trivially_copyable_v<hcPlane3D>, "rule of zero");
static_assert(!std::is_convertible_v<Vec3D, hcPlane3D>, "explicit: a point is not a plane");
static_assert(std::is_constructible_v<hcPlane3D, Vec3D>);

TEST(hcPlane, APlaneWithANullNormalEqualsEveryPlaneThroughItsPoint)
{
	// documented, not designed: the cross product of a null normal with anything is null
	hcPlane3D failed;
	testing::internal::CaptureStderr();
	(void)failed.init(Vec3D(1.0, 2.0, 3.0), Vec3D());
	testing::internal::GetCapturedStderr();
	EXPECT_TRUE(failed == hcPlane3D(Vec3D(1.0, 2.0, 3.0), Vec3D(0.0, 1.0, 0.0)));
	EXPECT_TRUE(failed == hcPlane3D(Vec3D(1.0, 2.0, 3.0), Vec3D(1.0, 0.0, 0.0)));
}
