// Characterization tests for engine/math/hcHline — geodesics of the Poincaré disc: circular arcs
// orthogonal to the unit circle, or diameters. They pin today's behaviour before the refactoring.
//
// Worked by hand: the geodesic through (0.5, 0) and (0, 0.5) is, by symmetry, a circle centred at
// (k, k); orthogonality to the unit circle gives |c|^2 = r^2 + 1, and passing through (0.5, 0) gives
// (0.5 - k)^2 + k^2 = r^2 — so k = 1.25, r^2 = 2.125. It meets the unit circle where x + y = 0.8, at
// angles (seen from the centre) 3.32572 and 4.52825.

#include <gtest/gtest.h>

#include <algorithm>
#include <cmath>
#include <cstring>
#include <new>
#include <string>
#include <type_traits>
#include <utility>

#include "engine/hcConstants.h"
#include "engine/math/hcHline.h"
#include "engine/math/hcVec.h"

namespace {

template<class F>
std::string stdoutOf(F &&f)
{
	testing::internal::CaptureStdout();
	f();
	return testing::internal::GetCapturedStdout();
}

template<class F>
std::string stderrOf(F &&f)
{
	testing::internal::CaptureStderr();
	f();
	return testing::internal::GetCapturedStderr();
}

}	// namespace

TEST(hcHline, AnArcThroughTwoPoints)
{
	hcHLineFlat l;
	EXPECT_EQ(l.init(Vec2D(0.5, 0.0), Vec2D(0.0, 0.5)), 1);
	EXPECT_NEAR(l.pos[0], 1.25, 1E-6);
	EXPECT_NEAR(l.pos[1], 1.25, 1E-6);
	EXPECT_NEAR(l.radius, std::sqrt(2.125), 1E-6);
	EXPECT_NEAR(l.phi_i, 3.32572, 1E-5)	<< "the counterclockwise arc from phi_i to phi_f is the one inside";
	EXPECT_NEAR(l.phi_f, 4.52825, 1E-5);
}

TEST(hcHline, TheDefaultIsThatArc)
{
	const hcHLineFlat l;
	EXPECT_NEAR(l.radius, std::sqrt(2.125), 1E-6);
}

TEST(hcHline, TheArcIsOrthogonalToTheUnitCircle)
{
	hcHLineFlat l;
	ASSERT_EQ(l.init(Vec2D(0.3, -0.4), Vec2D(-0.1, 0.6)), 1);
	const double c2 = l.pos[0] * l.pos[0] + l.pos[1] * l.pos[1];
	EXPECT_NEAR(c2, double(l.radius) * l.radius + 1.0, 1E-5)	<< "|c|^2 = r^2 + 1";
	for (const double a : {l.phi_i, l.phi_f})
	{
		const double x = l.pos[0] + l.radius * std::cos(a), y = l.pos[1] + l.radius * std::sin(a);
		EXPECT_NEAR(x * x + y * y, 1.0, 1E-5)	<< "the ends lie on the unit circle";
	}
}

TEST(hcHline, TheAnglesAreExactNearZero)
{
	// L3: the angles came from acos(x / (radius + num_eps)); the + num_eps, a guard against acos of more
	// than 1, biased them where acos is steep, near 0 and pi. The circle about (-0.5, 1) with radius 0.5
	// is orthogonal to the unit circle and ends at (0, 1), due east of its centre: it came out
	// 2 pi - 6.9E-4. atan2 needs no guard.
	const auto onArc = [](double t) { return Vec2D(-0.5 + 0.5 * std::cos(t), 1.0 + 0.5 * std::sin(t)); };
	hcHLineFlat l;
	ASSERT_EQ(l.init(onArc(5.0), onArc(5.8)), 1);
	EXPECT_NEAR(l.phi_i, std::atan2(-0.4, -0.3) + 2 * PI, 1E-5)	<< "the other end, (-0.8, 0.6)";
	EXPECT_LT(std::min<double>(l.phi_f, 2 * PI - l.phi_f), 1E-5)	<< "0 or 2 pi, within float rounding; was 6.9E-4 off";
}

TEST(hcHline, ADiameterIsAStraightLine)
{
	// two points in line with the origin: the geodesic is a diameter, signalled by radius 0; phi_i and
	// phi_f hold the line parameters of its ends, not angles
	hcHLineFlat l;
	EXPECT_EQ(l.init(Vec2D(0.5, 0.0), Vec2D(-0.25, 0.0)), 2);
	EXPECT_EQ(l.radius, 0.0f);
	EXPECT_NEAR(l.pos[0], 0.5, 1E-12)	<< "the point, on the line pos + t pos";
	EXPECT_NEAR(l.phi_i, 1.0, 1E-6)		<< "(1, 0) = 0.5 + 1 * 0.5";
	EXPECT_NEAR(l.phi_f, -3.0, 1E-6)	<< "(-1, 0) = 0.5 - 3 * 0.5";
}

TEST(hcHline, APointOutsideTheDiscIsRefused)
{
	hcHLineFlat l;
	const std::string err = stderrOf([&] { EXPECT_EQ(l.init(Vec2D(1.5, 0.0), Vec2D(0.0, 0.5)), 0); });
	EXPECT_NE(err.find("outside of the unit circle"), std::string::npos)	<< "on stderr, through PRINTERR";
}

TEST(hcHline, ThroughTheOrigin)
{
	// L1: with a point at the origin the straight-line test divided by |a||b| = 0; the NaN failed the
	// test, and the general construction ran with a null vector — an "arc" (1) of radius 0 at the origin
	// with both ends at pi/2. It is a diameter, and the branch written for it now handles it.
	hcHLineFlat l;
	int result = -1;
	stderrOf([&] { result = l.init(Vec2D(0.0, 0.0), Vec2D(0.5, 0.0)); });
	EXPECT_EQ(result, 2)			<< "was 1";
	EXPECT_EQ(l.radius, 0.0f);
	EXPECT_NEAR(l.pos[0], 0.5, 1E-12)	<< "the other point, on the line pos + t pos";
	EXPECT_NEAR(l.phi_i, 1.0, 1E-6);
	EXPECT_NEAR(l.phi_f, -3.0, 1E-6);

	stderrOf([&] { result = l.init(Vec2D(0.0, 0.3), Vec2D(0.0, 0.0)); });
	EXPECT_EQ(result, 2)			<< "either point";

	const std::string err = stderrOf([&] { result = l.init(Vec2D(0.0, 0.0), Vec2D(0.0, 0.0)); });
	EXPECT_EQ(result, 0)			<< "both at the origin: no line";
	EXPECT_NE(err.find("determine no line"), std::string::npos);
}

TEST(hcHline, ARefusedPairLeavesTheLineAsItWas)
{
	// both points at the origin reach the diameter branch since L1's fix, which set radius and phi_f to 0
	// before refusing the pair: a refused init left an arc half turned into a diameter
	hcHLineFlat l;
	ASSERT_EQ(l.init(Vec2D(0.3, -0.4), Vec2D(-0.1, 0.6)), 1);
	const hcHLineFlat before = l;
	stderrOf([&] { EXPECT_EQ(l.init(Vec2D(0.0, 0.0), Vec2D(0.0, 0.0)), 0); });
	EXPECT_EQ(l.radius, before.radius)	<< "was 0";
	EXPECT_EQ(l.phi_i, before.phi_i);
	EXPECT_EQ(l.phi_f, before.phi_f)	<< "was 0";
	EXPECT_EQ(l.pos[0], before.pos[0]);

	stderrOf([&] { EXPECT_EQ(l.init(Vec2D(1.5, 0.0), Vec2D(0.0, 0.0)), 0); });
	EXPECT_EQ(l.radius, before.radius)	<< "outside the disc: refused before anything is set";
}

TEST(hcHline, CopyAndAssignment)
{
	hcHLineFlat a;
	ASSERT_EQ(a.init(Vec2D(0.3, -0.4), Vec2D(-0.1, 0.6)), 1);
	const hcHLineFlat copy(a);
	hcHLineFlat assigned;
	assigned = a;
	EXPECT_EQ(copy.phi_i, a.phi_i);
	EXPECT_EQ(assigned.phi_f, a.phi_f);
	EXPECT_EQ(assigned.radius, a.radius);
}

TEST(hcHline, OrderPhiPutsTheShortCounterclockwiseArcFirst)
{
	hcHLineFlat l;
	l.phi_i = 2.0f;	l.phi_f = 1.0f;
	l.orderPhi();
	EXPECT_EQ(l.phi_i, 1.0f);
	EXPECT_EQ(l.phi_f, 2.0f);

	l.phi_i = 6.0f;	l.phi_f = 0.5f;				// across 2 pi: 6 -> 0.5 counterclockwise is short
	l.orderPhi();
	EXPECT_EQ(l.phi_i, 6.0f);
	EXPECT_EQ(l.phi_f, 0.5f);
}

TEST(hcHline, Dump)
{
	const std::string out = stdoutOf([] { hcHLineFlat().dump(); });
	EXPECT_NE(out.find("Phi_i:"), std::string::npos);
}

//____the contract after the structural pass______________________________________________

TEST(hcHline, ARefusedConstructionLeavesTheEndsAtZero)
{
	// L2: phi_i and phi_f had no initialiser, and init returns before setting them when a point lies
	// outside the disc — so they kept whatever the storage held. Constructed into a pattern here.
	alignas(hcHLineFlat) unsigned char storage[sizeof(hcHLineFlat)];
	std::memset(storage, 0xA5, sizeof(storage));
	testing::internal::CaptureStderr();
	const hcHLineFlat *l = new (static_cast<void *>(storage)) hcHLineFlat(Vec2D(2.0, 0.0), Vec2D(0.0, 0.5));
	testing::internal::GetCapturedStderr();
	EXPECT_EQ(l->phi_i, 0.0f);
	EXPECT_EQ(l->phi_f, 0.0f);
	EXPECT_EQ(l->radius, 1.0f)	<< "the unit circle, hcCircleFlat's default";
	l->~hcHLineFlat();
}

static_assert(std::is_trivially_copyable_v<hcHLineFlat>, "rule of zero");
static_assert(!std::is_convertible_v<Vec2D, hcHLineFlat>, "explicit: a point is not a line");

//____the documented contract______________________________________________________________

TEST(hcHline, TheCounterclockwiseArcFromPhiIToPhiFIsTheOneInside)
{
	// what the class doc promises of an arc, for pairs in all four quadrants and in both orders: the
	// counterclockwise sweep from phi_i to phi_f is less than pi, its middle lies inside the disc, and
	// both points lie on it
	const std::pair<Vec2D, Vec2D> pairs[] = {
		{Vec2D(0.5, 0.0), Vec2D(0.0, 0.5)},		{Vec2D(0.3, -0.4), Vec2D(-0.1, 0.6)},
		{Vec2D(-0.7, 0.2), Vec2D(0.1, -0.9)},	{Vec2D(0.9, 0.1), Vec2D(0.85, -0.2)}};
	const auto ccw = [](double from, double to) { const double d = to - from; return d < 0 ? d + 2 * PI : d; };

	for (const auto &[p, q] : pairs)
		for (const bool swapped : {false, true})
		{
			const Vec2D &a = swapped ? q : p, &b = swapped ? p : q;
			hcHLineFlat l;
			ASSERT_EQ(l.init(a, b), 1);
			const double sweep = ccw(l.phi_i, l.phi_f);
			EXPECT_LT(sweep, PI);

			const double mid = l.phi_i + sweep / 2;
			const double mx = l.pos[0] + l.radius * std::cos(mid), my = l.pos[1] + l.radius * std::sin(mid);
			EXPECT_LT(mx * mx + my * my, 1.0)	<< "the middle of the arc is inside the disc";

			for (const Vec2D &point : {a, b})
			{
				const double dx = point[0] - l.pos[0], dy = point[1] - l.pos[1];
				EXPECT_NEAR(std::hypot(dx, dy), l.radius, 1E-5)			<< "on the circle";
				EXPECT_LE(ccw(l.phi_i, std::atan2(dy, dx)), sweep + 1E-6)	<< "and within the arc";
			}
		}
}

TEST(hcHline, ThePointsOrderDoesNotChangeTheArc)
{
	hcHLineFlat ab, ba;
	ASSERT_EQ(ab.init(Vec2D(-0.7, 0.2), Vec2D(0.1, -0.9)), 1);
	ASSERT_EQ(ba.init(Vec2D(0.1, -0.9), Vec2D(-0.7, 0.2)), 1);
	EXPECT_NEAR(ab.pos[0], ba.pos[0], 1E-6);
	EXPECT_NEAR(ab.pos[1], ba.pos[1], 1E-6);
	EXPECT_NEAR(ab.phi_i, ba.phi_i, 1E-5);
	EXPECT_NEAR(ab.phi_f, ba.phi_f, 1E-5);
}

TEST(hcHline, TheEndsOfADiameterAreOnTheUnitCircle)
{
	// pos + t pos with |pos| = 0.3: |1 + t| 0.3 = 1, t = 7/3 or -13/3
	hcHLineFlat l;
	ASSERT_EQ(l.init(Vec2D(0.0, 0.3), Vec2D(0.0, -0.6)), 2);
	EXPECT_NEAR(std::max(l.phi_i, l.phi_f), 7.0 / 3, 1E-5);
	EXPECT_NEAR(std::min(l.phi_i, l.phi_f), -13.0 / 3, 1E-5);
}
