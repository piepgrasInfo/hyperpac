// Tests for engine/math/hcHyperbolic — the hyperbolic plane in the hyperboloid model: points, distances, the
// Poincaré disc, isometries, geodesics and segments. Written with the unit. The expected values come from the
// formulas of the model, not from the code: a point at distance d from the origin is (sinh d, 0, cosh d) turned, it
// lies at tanh(d/2) in the disc, and an isometry keeps distances.

#include <gtest/gtest.h>

#include "engine/math/hcHyperbolic.h"
#include "engine/hcConstants.h"

#include <cmath>

namespace {

constexpr double tolerance = 1e-12;     // what double rounding leaves of these few products

void expectSamePoint(const hcHypPoint &a, const hcHypPoint &b, double eps = 1e-10)
{
	EXPECT_NEAR(a.x, b.x, eps);
	EXPECT_NEAR(a.y, b.y, eps);
	EXPECT_NEAR(a.t, b.t, eps);
}

void expectSameIsometry(const hcHypIsometry &a, const hcHypIsometry &b, double eps = 1e-10)
{
	for(std::size_t i = 0; i < 3; ++i)
		for(std::size_t j = 0; j < 3; ++j)
			EXPECT_NEAR(a.m[i][j], b.m[i][j], eps)											<< "entry " << i << ", " << j;
}

}	// namespace

TEST(hcHyperbolic, APointAtADistanceIsOnTheHyperboloidThatFar)
{
	const hcHypPoint origin;
	for(const double d : {0.0, 0.3, 1.0, 4.5})
	{
		const hcHypPoint p = hypPolar(0.7, d);
		EXPECT_NEAR(p.t * p.t - p.x * p.x - p.y * p.y, 1.0, 1e-9)							<< "on the hyperboloid";
		EXPECT_NEAR(p.x, std::sinh(d) * std::cos(0.7), tolerance * p.t);
		EXPECT_NEAR(p.t, std::cosh(d), tolerance * p.t);
		EXPECT_NEAR(hypDistance(origin, p), d, 1e-7)										<< "acosh near 1 loses half the digits";
	}
	EXPECT_NEAR(hypMinkowski(origin, hypPolar(0.0, 2.0)), std::cosh(2.0), tolerance);
}

TEST(hcHyperbolic, ThePoincareDiscPutsADistanceDAtTanhOfHalfOfIt)
{
	const auto uv = hypToPoincare(hypPolar(PI / 2.0, 1.2));
	EXPECT_NEAR(uv[0], 0.0, tolerance);
	EXPECT_NEAR(uv[1], std::tanh(0.6), tolerance);
	const double r2 = 0.3 * 0.3 + 0.4 * 0.4;
	expectSamePoint(hypFromPoincare(0.3, -0.4), hcHypPoint{0.6 / (1.0 - r2), -0.8 / (1.0 - r2), (1.0 + r2) / (1.0 - r2)});
	const hcHypPoint back = hypFromPoincare(uv[0], uv[1]);
	expectSamePoint(back, hypPolar(PI / 2.0, 1.2));
}

TEST(hcHyperbolic, SeenFromFartherDownTheHyperboloidWhatIsNearShrinksAndWhatIsFarGrows)
{
	const hcHypPoint p = hypPolar(0.0, 2.0);
	const auto poincare = hypToPoincare(p);
	EXPECT_EQ(hypProject(p, 1.0)[0], poincare[0])												<< "from (0, 0, -1): the Poincaré disc";
	EXPECT_NEAR(hypProject(p, 0.0)[0], std::tanh(2.0), tolerance)								<< "from the centre: the Klein disc";
	EXPECT_NEAR(hypProject(p, 4.0)[0], std::sinh(2.0) / (std::cosh(2.0) + 4.0), tolerance);

	// from s, the scale at the centre is 1 / (1 + s); far out every view tends to the unit circle
	EXPECT_NEAR(hypProject(hypPolar(0.0, 1e-6), 4.0)[0] / 1e-6, 1.0 / 5.0, 1e-9);
	EXPECT_LT(hypProject(hypPolar(0.0, 0.5), 4.0)[0], hypToPoincare(hypPolar(0.0, 0.5))[0]);
	EXPECT_GT(1.0 - hypProject(hypPolar(0.0, 20.0), 4.0)[0], 0.0);
	EXPECT_LT(1.0 - hypProject(hypPolar(0.0, 20.0), 4.0)[0], 1e-7);
}

TEST(hcHyperbolic, ATranslationCarriesTheOriginAlongItsDirectionAndKeepsDistances)
{
	const hcHypIsometry T = hcHypIsometry::translation(0.4, 1.5);
	expectSamePoint(T.origin(), hypPolar(0.4, 1.5));
	expectSamePoint(T(hcHypPoint{}), hypPolar(0.4, 1.5));
	expectSamePoint(T(hypPolar(0.4, 0.5)), hypPolar(0.4, 2.0));							// along its own geodesic

	const hcHypPoint a = hypPolar(1.0, 0.8), b = hypPolar(-2.0, 1.3);
	EXPECT_NEAR(hypDistance(T(a), T(b)), hypDistance(a, b), 1e-9);
	expectSameIsometry(T.inverse() * T, hcHypIsometry());
	expectSameIsometry(hcHypIsometry::translation(0.4, 0.5) * hcHypIsometry::translation(0.4, 1.0), T);	// two along one line add
}

TEST(hcHyperbolic, RotationsTurnAboutTheOriginAndTheHalfTurnIsOne)
{
	expectSamePoint(hcHypIsometry::rotation(PI / 2.0)(hypPolar(0.0, 1.0)), hypPolar(PI / 2.0, 1.0));
	expectSameIsometry(hcHypIsometry::halfTurn(), hcHypIsometry::rotation(PI));
	const hcHypPoint p = hcHypIsometry::halfTurn()(hcHypPoint{0.3, -0.2, std::sqrt(1.0 + 0.09 + 0.04)});
	EXPECT_DOUBLE_EQ(p.x, -0.3);
	EXPECT_DOUBLE_EQ(p.y, 0.2);
}

TEST(hcHyperbolic, TheTranslationToAPointCarriesTheOriginThere)
{
	const hcHypPoint p = hypPolar(2.5, 3.0);
	expectSamePoint(hcHypIsometry::translationTo(p).origin(), p, 1e-9);
	expectSameIsometry(hcHypIsometry::translationTo(hcHypPoint{}), hcHypIsometry());
}

TEST(hcHyperbolic, AroundASquareOfGeodesicsTheTurnDoesNotComeBack)
{
	// four steps, a quarter turn left after each: in the plane a closed square; here the angles of a square are
	// less than right angles, the walk does not close and comes back turned - the plane's curvature
	const hcHypIsometry step = hcHypIsometry::translation(0.0, 1.0) * hcHypIsometry::rotation(PI / 2.0);
	const hcHypIsometry walk = step * step * step * step;
	EXPECT_GT(hypDistance(walk.origin(), hcHypPoint{}), 0.5)								<< "not back where it started";
}

TEST(hcHyperbolic, TheMidpointIsHalfWayAlongTheGeodesic)
{
	const hcHypPoint a = hypPolar(0.3, 2.0), b = hypPolar(2.0, 1.0);
	const hcHypPoint m = hypLerp(a, b, 0.5);
	EXPECT_NEAR(hypDistance(a, m), hypDistance(a, b) / 2.0, 1e-9);
	EXPECT_NEAR(hypDistance(m, b), hypDistance(a, b) / 2.0, 1e-9);
	expectSamePoint(hypLerp(a, b, 0.0), a);
	expectSamePoint(hypLerp(a, b, 1.0), b, 1e-9);
}

TEST(hcHyperbolic, DirectionsAreAnglesInTheFrameAtTheFirstPoint)
{
	EXPECT_NEAR(hypDirection(hcHypIsometry(), hypPolar(0.7, 1.0)), 0.7, 1e-12);
	const hcHypIsometry turned = hcHypIsometry::rotation(0.2);
	EXPECT_NEAR(hypDirection(turned, hypPolar(0.7, 1.0)), 0.5, 1e-12)						<< "measured in the frame";

	const hcHypPoint from = hypPolar(1.0, 1.0), to = hypPolar(-1.0, 2.0);
	const hcHypIsometry frame = hypFrameTowards(from, to);
	expectSamePoint(frame.origin(), from);
	EXPECT_NEAR(hypDirection(frame, to), 0.0, 1e-9);
}

TEST(hcHyperbolic, ASegmentsDistanceIsThePerpendicularsOrTheNearerEnds)
{
	const hcHypSegment segment(hcHypPoint{}, hypPolar(0.0, 2.0));
	EXPECT_NEAR(segment.length, 2.0, 1e-9);

	// the perpendicular through the point at 1, a geodesic itself: 0.5 along it is 0.5 from the segment
	const hcHypPoint above = hcHypIsometry::translation(0.0, 1.0)(hypPolar(PI / 2.0, 0.5));
	int side = 0;
	EXPECT_NEAR(segment.distance(above, &side), 0.5, 1e-9);
	EXPECT_EQ(side, 1)																		<< "to the left";
	const hcHypPoint below = hcHypIsometry::translation(0.0, 1.0)(hypPolar(-PI / 2.0, 0.5));
	EXPECT_NEAR(segment.distance(below, &side), 0.5, 1e-9);
	EXPECT_EQ(side, -1);

	EXPECT_NEAR(segment.distance(hypPolar(0.0, 3.0)), 1.0, 1e-9)							<< "beyond the end";
	EXPECT_NEAR(segment.distance(hypPolar(PI, 0.25)), 0.25, 1e-9)							<< "before the start";

	const hcHypPoint off = segment.offsetPoint(0.25, -0.3);
	EXPECT_NEAR(segment.distance(off, &side), 0.3, 1e-9);
	EXPECT_EQ(side, -1);
}
