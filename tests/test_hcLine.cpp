// Characterization tests for engine/math/hcLine — lines in n dimensions and their intersections.
// They pin today's behaviour before the refactoring starts; the unit had no tests.
//
// A line is pos + lambda * dir. hcLine2D is built from a point and a direction, hcLine3D from two
// points (dir = p1 - p0). Expected intersections are solved by hand.

#include <gtest/gtest.h>

#include <cmath>
#include <string>
#include <type_traits>

#include "engine/math/hcLine.h"
#include "engine/math/hcPlane.h"
#include "engine/math/hcSphere.h"
#include "engine/math/hcVec.h"

namespace {

template<uint dim>
::testing::AssertionResult near(const Vec<dim, hcFloat> &actual, const Vec<dim, hcFloat> &expected, double eps = 1E-12)
{
	for (uint i = 0; i < dim; ++i)
		if (!(std::fabs(actual[i] - expected[i]) <= eps))
			return ::testing::AssertionFailure() << "component " << i << ": " << actual[i] << " vs " << expected[i];
	return ::testing::AssertionSuccess();
}

Vec<2, hcFloat> v2(double x, double y)				{ return Vec2D(x, y); }
Vec<3, hcFloat> v3(double x, double y, double z)	{ return Vec3D(x, y, z); }

// the constructors that print go through this, so the message does not litter the test output
template<class F>
std::string stdoutOf(F &&f)
{
	testing::internal::CaptureStdout();
	f();
	return testing::internal::GetCapturedStdout();
}

}	// namespace

//____construction_______________________________________________________________________

TEST(hcLine, PointAndDirection)
{
	const hcLine<3> l(v3(1, 2, 3), v3(0, 0, 2));
	EXPECT_TRUE(near(l.pos, v3(1, 2, 3)));
	EXPECT_TRUE(near(l.dir, v3(0, 0, 2)));
	EXPECT_TRUE(near(l.getPos(0.0), v3(1, 2, 3)));
	EXPECT_TRUE(near(l.getPos(1.5), v3(1, 2, 6)));
}

TEST(hcLine, TheDefaultConstructorIsSilent)
{
	// H1: the default constructor printed that it should not be used — while hcLine2D's own
	// constructors call it, so every 2D line printed the message
	const std::string out = stdoutOf([] { const hcLine<3> l; EXPECT_TRUE(near(l.dir, v3(0, 0, 0))); });
	EXPECT_EQ(out, "");

	const std::string out2D = stdoutOf([] { const hcLine2D l(1.0f, 2.0f, 3.0f, 4.0f); (void)l; });
	EXPECT_EQ(out2D, "");
}

TEST(hcLine, Line2DFromPointAndDirection)
{
	stdoutOf([] {
		const hcLine2D a(Vec2D(1.0, 2.0), Vec2D(3.0, 4.0));
		EXPECT_TRUE(near(a.pos, v2(1, 2)));
		EXPECT_TRUE(near(a.dir, v2(3, 4)));

		const hcLine2D b(1.0f, 2.0f, 3.0f, 4.0f);	// x1, y1, x2, y2 — but a point and a direction too
		EXPECT_TRUE(near(b.dir, v2(3, 4)));

		const hcLine2D c;
		EXPECT_TRUE(near(c.dir, v2(1, 1)));
	});
}

TEST(hcLine, Line3DFromTwoPoints)
{
	const hcLine3D l(Vec3D(1.0, 1.0, 1.0), Vec3D(4.0, 5.0, 1.0));
	EXPECT_TRUE(near(l.pos, v3(1, 1, 1)));
	EXPECT_TRUE(near(l.dir, v3(3, 4, 0)));
	EXPECT_TRUE(near(l.getPos(1.0), v3(4, 5, 1)))	<< "lambda 1 is the second point";

	const hcLine3D d;
	EXPECT_TRUE(near(d.dir, v3(1, 1, 1)));
}

TEST(hcLine, Setters)
{
	hcLine<2> l(v2(0, 0), v2(1, 0));
	l.set(v2(1, 1), v2(0, 1));
	EXPECT_TRUE(near(l.pos, v2(1, 1)));
	EXPECT_EQ(l.setV1(v2(5, 5)), 1);
	EXPECT_EQ(l.setV2(v2(2, 0)), 1);
	EXPECT_TRUE(near(l.getPos(1.0), v2(7, 5)));
}

TEST(hcLine, PointProjection)
{
	const hcLine<2> l(v2(1, 0), v2(2, 0));
	EXPECT_FLOAT_EQ(l.pointProjection(v2(5, 3)), 2.0f)	<< "(2,0).(4,3) / (2,0).(2,0)";
}

TEST(hcLine, PointOnLine)
{
	const hcLine<3> l(v3(1, 1, 0), v3(2, 0, 0));
	float lambda = -1;
	EXPECT_EQ(l.intersectsP(v3(5, 1, 0), lambda), 1);
	EXPECT_FLOAT_EQ(lambda, 2.0f);
	EXPECT_EQ(l.intersectsP(v3(5, 2, 0), lambda), 0)	<< "off the line";
}

//____two lines__________________________________________________________________________

TEST(hcLine, TwoLinesIn2D)
{
	const hcLine<2> a(v2(0, 0), v2(1, 0));
	Vec<2, hcFloat> x;
	EXPECT_EQ(a.intersectsL(hcLine<2>(v2(2, -1), v2(0, 1)), x), 1);
	EXPECT_TRUE(near(x, v2(2, 0)));

	EXPECT_EQ(a.intersectsL(hcLine<2>(v2(0, 1), v2(1, 0)), x), 0)	<< "parallel";

	EXPECT_EQ(a.intersectsL(hcLine<2>(v2(3, 0), v2(2, 0)), x), 2)	<< "the same line";
	EXPECT_TRUE(near(x, v2(0, 0)))									<< "answered with this line's point";
}

TEST(hcLine, TwoLinesIn3D)
{
	// H2: intersectsL built a 3x3 matrix that is not an augmented system, so in 3D two lines crossing
	// at the origin were reported identical (2), and two skew lines as crossing at pos (1). For dim > 2
	// it takes the closest points of the two lines now.
	const hcLine<3> a(v3(0, 0, 0), v3(1, 0, 0));
	Vec<3, hcFloat> x;
	EXPECT_EQ(a.intersectsL(hcLine<3>(v3(0, -1, 0), v3(0, 1, 0)), x), 1)	<< "crossing — was 2";
	EXPECT_TRUE(near(x, v3(0, 0, 0)));
	EXPECT_EQ(a.intersectsL(hcLine<3>(v3(0, -1, 1), v3(0, 1, 0)), x), 0)	<< "skew — was 1";
	EXPECT_EQ(a.intersectsL(hcLine<3>(v3(5, 0, 0), v3(-2, 0, 0)), x), 2)	<< "the same line";
	EXPECT_TRUE(near(x, v3(0, 0, 0)))										<< "answered with this line's point, as in 2D";
	EXPECT_EQ(a.intersectsL(hcLine<3>(v3(0, 1, 0), v3(3, 0, 0)), x), 0)	<< "parallel";

	// crossing away from the origin, with directions of different lengths
	const hcLine<3> b(v3(1, 2, 3), v3(1, 1, 0));
	EXPECT_EQ(b.intersectsL(hcLine<3>(v3(3, 3, 2), v3(0, 2, 2)), x), 1);
	EXPECT_TRUE(near(x, v3(3, 4, 3), 1E-12));
}

TEST(hcLine, TwoLinesIn4D)
{
	const hcLine<4> a(Vec4D(0.0, 0.0, 0.0, 1.0), Vec4D(1.0, 0.0, 0.0, 0.0));
	Vec<4, hcFloat> x;
	EXPECT_EQ(a.intersectsL(hcLine<4>(Vec4D(2.0, -1.0, 0.0, 1.0), Vec4D(0.0, 1.0, 0.0, 0.0)), x), 1);
	EXPECT_TRUE(near(x, Vec<4, hcFloat>(Vec4D(2.0, 0.0, 0.0, 1.0))));
	EXPECT_EQ(a.intersectsL(hcLine<4>(Vec4D(2.0, -1.0, 0.0, 0.0), Vec4D(0.0, 1.0, 0.0, 0.0)), x), 0)	<< "offset in w";
}

//____planes and spheres_________________________________________________________________

TEST(hcLine, ThroughAPlane)
{
	hcLine3D down(Vec3D(1.0, 2.0, 5.0), Vec3D(1.0, 2.0, 4.0));
	const hcPlane3D xy;
	uint result = 99;
	EXPECT_TRUE(near(down.intersectsPlane3D(xy, result), v3(1, 2, 0)));
	EXPECT_EQ(result, 1u);

	hcLine3D above(Vec3D(0.0, 0.0, 1.0), Vec3D(1.0, 0.0, 1.0));	// parallel, above
	(void)above.intersectsPlane3D(xy, result);
	EXPECT_EQ(result, 0u);

	hcLine3D inside(Vec3D(0.0, 0.0, 0.0), Vec3D(1.0, 1.0, 0.0));
	EXPECT_TRUE(near(inside.intersectsPlane3D(xy, result), v3(0, 0, 0)));
	EXPECT_EQ(result, 2u)	<< "lies in the plane";
}

TEST(hcLine, ParallelBelowAPlaneMissesIt)
{
	// H6: the in-plane test compared the signed distance with 1E-6, without fabs, so a line parallel to
	// the plane on its negative side was taken to lie in it
	hcLine3D below(Vec3D(0.0, 0.0, -1.0), Vec3D(1.0, 0.0, -1.0));
	uint result = 99;
	EXPECT_TRUE(near(below.intersectsPlane3D(hcPlane3D(), result), v3(0, 0, 0)));
	EXPECT_EQ(result, 0u)	<< "was 2";
}

TEST(hcLine, ThroughASphere)
{
	const hcSphere<3> sphere(v3(0, 0, 0), 2.0f);
	hcFloat l0 = 0, l1 = 0;

	hcLine3D through(Vec3D(-5.0, 0.0, 0.0), Vec3D(-4.0, 0.0, 0.0));
	EXPECT_EQ(through.intersectsSphere3D(sphere, l0, l1, false), 2);
	EXPECT_NEAR(l0, 3.0, 1E-6);
	EXPECT_NEAR(l1, 7.0, 1E-6);

	hcLine3D tangent(Vec3D(-5.0, 2.0, 0.0), Vec3D(-4.0, 2.0, 0.0));
	EXPECT_EQ(tangent.intersectsSphere3D(sphere, l0, l1, false), 1);
	EXPECT_NEAR(l0, 5.0, 1E-3);

	hcLine3D miss(Vec3D(-5.0, 3.0, 0.0), Vec3D(-4.0, 3.0, 0.0));
	EXPECT_EQ(miss.intersectsSphere3D(sphere, l0, l1, false), 0);
}

TEST(hcLine, TheSphereIntersectionComputesInFloat)
{
	// H4, left open by decision: the arithmetic is float. From 215 solar radii the discriminant is a
	// difference of terms near 46354 that leaves 0.77 — float keeps about seven digits of the terms,
	// so the chord comes out wrong in the fourth digit
	const hcSphere<3> sun(v3(0, 0, 0), 1.0f);
	const Vec3D p0(-215.3, 0.47, 0.11);
	hcLine3D ray(p0, p0 + Vec3D(1.0, 0.0, 0.0));
	hcFloat l0 = 0, l1 = 0;
	ASSERT_EQ(ray.intersectsSphere3D(sun, l0, l1, false), 2);

	const double c = 215.3, disc = 1.0 - 0.47 * 0.47 - 0.11 * 0.11;	// exact, in double
	EXPECT_GT(std::fabs(l0 - (c - std::sqrt(disc))), 1E-4)	<< "the float error is visible";
	EXPECT_NEAR(l0, c - std::sqrt(disc), 1E-2)				<< "but bounded";
}

TEST(hcLine, SpherePointsJustOutsideOrInside)
{
	const hcSphere<3> sphere(v3(0, 0, 0), 2.0f);
	hcLine3D through(Vec3D(-5.0, 0.0, 0.0), Vec3D(-4.0, 0.0, 0.0));
	Vec3D r0, r1;
	EXPECT_EQ(through.getIntersectionsWithSphere(sphere, r0, r1, false), 2);
	EXPECT_TRUE(near(Vec<3, hcFloat>(r0), v3(-2.000002, 0, 0), 1E-6))	<< "a relative 1E-6 outside";
	EXPECT_TRUE(near(Vec<3, hcFloat>(r1), v3(2.000002, 0, 0), 1E-6));

	EXPECT_EQ(through.getIntersectionsWithSphere(sphere, r0, r1, true), 2);
	EXPECT_TRUE(near(Vec<3, hcFloat>(r1), v3(1.999998, 0, 0), 1E-6))	<< "or inside";

	hcLine3D tangent(Vec3D(-5.0, 2.0, 0.0), Vec3D(-4.0, 2.0, 0.0));
	EXPECT_EQ(tangent.getIntersectionsWithSphere(sphere, r0, r1, false), 1);
	EXPECT_TRUE(near(Vec<3, hcFloat>(r0), v3(0, 2, 0), 1E-3));
	EXPECT_TRUE(near(Vec<3, hcFloat>(r1), v3(0, 0, 0)));
}

TEST(hcLine, SpherePointsAreTakenAboutTheSphere)
{
	// H5: the points were moved onto the sphere in spherical coordinates about the origin, not about
	// the sphere's centre — for a sphere at (10,0,0) both landed at radius 2 from the origin
	const hcSphere<3> sphere(v3(10, 0, 0), 2.0f);
	hcLine3D through(Vec3D(5.0, 0.0, 0.0), Vec3D(6.0, 0.0, 0.0));
	Vec3D r0, r1;
	EXPECT_EQ(through.getIntersectionsWithSphere(sphere, r0, r1, false), 2);
	EXPECT_TRUE(near(Vec<3, hcFloat>(r0), v3(7.999998, 0, 0), 1E-6))	<< "was (2.000002, 0, 0)";
	EXPECT_TRUE(near(Vec<3, hcFloat>(r1), v3(12.000002, 0, 0), 1E-6));

	EXPECT_EQ(through.getIntersectionsWithSphere(sphere, r0, r1, true), 2);
	EXPECT_TRUE(near(Vec<3, hcFloat>(r0), v3(8.000002, 0, 0), 1E-6))	<< "inside is inside";
}

TEST(hcLine, Dump)
{
	const std::string out = stdoutOf([] { hcLine<2>(v2(1, 2), v2(3, 4)).dump(); });
	EXPECT_NE(out.find("dim=2"), std::string::npos);
}

//____the contract after the structural pass______________________________________________

TEST(hcLine, CreateLineThroughPoints)
{
	// H3: it called Vec::minus, which does not exist, so the member template could not be
	// instantiated at all
	hcLine<3> l;
	EXPECT_EQ(l.createLineThroughPoints(v3(1, 1, 1), v3(3, 1, 1)), 1);
	EXPECT_TRUE(near(l.pos, v3(1, 1, 1)));
	EXPECT_TRUE(near(l.dir, v3(2, 0, 0)));

	const std::string out = stdoutOf([&] { EXPECT_EQ(l.createLineThroughPoints(v3(1, 1, 1), v3(1, 1, 1)), 0); });
	EXPECT_NE(out.find("identical"), std::string::npos);
	EXPECT_TRUE(near(l.dir, v3(2, 0, 0)))	<< "left as it was";
}

static_assert(std::is_trivially_copyable_v<hcLine<3>>, "rule of zero");
static_assert(std::is_trivially_copyable_v<hcLine2D>);
static_assert(std::is_trivially_copyable_v<hcLine3D>);
static_assert(!std::is_convertible_v<Vec2D, hcLine2D>, "explicit: a point is not a line");
static_assert(!std::is_convertible_v<Vec3D, hcLine3D>);

TEST(hcLine, Line3DInitIsTheConstructorAgain)
{
	hcLine3D l;
	l.init(Vec3D(2.0, 0.0, 0.0), Vec3D(2.0, 3.0, 4.0));
	EXPECT_TRUE(near(l.pos, v3(2, 0, 0)));
	EXPECT_TRUE(near(l.dir, v3(0, 3, 4)));
}

TEST(hcLine, ATangentPointIsNotNudged)
{
	// documented: only the two-point case is moved off the surface
	const hcSphere<3> sphere(v3(0, 0, 0), 2.0f);
	hcLine3D tangent(Vec3D(-5.0, 2.0, 0.0), Vec3D(-4.0, 2.0, 0.0));
	Vec3D inside, outside, unused;
	ASSERT_EQ(tangent.getIntersectionsWithSphere(sphere, inside, unused, true), 1);
	ASSERT_EQ(tangent.getIntersectionsWithSphere(sphere, outside, unused, false), 1);
	EXPECT_TRUE(near(Vec<3, hcFloat>(inside), Vec<3, hcFloat>(outside), 0.0));
}
