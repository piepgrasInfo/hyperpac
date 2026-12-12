// Characterization tests for engine/math/hcFunction — distances on a sphere, the haversine, factorial and
// binomial, polynomials, Legendre polynomials and the associated Legendre functions pfss builds its
// solutions from (src/pfss.cpp). They pin today's behaviour before the refactoring; the unit had no tests.
//
// Reference values are independent: Legendre polynomials written out (P2 = (3x^2 - 1)/2, ...), and the
// associated functions from the standard three-term recurrence in l, without the Condon-Shortley phase:
// P_m^m = (2m-1)!! (1-x^2)^(m/2), P_(m+1)^m = x (2m+1) P_m^m, (l-m) P_l^m = x (2l-1) P_(l-1)^m - (l+m-1) P_(l-2)^m.

#include <gtest/gtest.h>

#include <algorithm>
#include <cmath>
#include <limits>
#include <cstring>
#include <new>
#include <span>
#include <string>
#include <utility>
#include <type_traits>

#include "engine/hcConstants.h"
#include "engine/math/hcFunction.h"
#include "engine/math/hcVec.h"

namespace {

double referencePlm(int l, int m, double x)
{
	const double s = std::sqrt(1 - x * x);
	double pmm = 1;
	for (int i = 1; i <= m; ++i)
		pmm *= (2 * i - 1) * s;
	if (l == m)
		return pmm;
	double p0 = pmm, p1 = x * (2 * m + 1) * pmm;
	for (int k = m + 2; k <= l; ++k)
	{
		const double p2 = (x * (2 * k - 1) * p1 - (k + m - 1) * p0) / (k - m);
		p0 = p1;
		p1 = p2;
	}
	return p1;
}

// the largest error of P_l^m over (-1, 1), relative to the function's largest magnitude there, over all m
double worstRelativeError(int l)
{
	double worst = 0;
	for (int m = 0; m <= l; ++m)
	{
		AssocLegendrePoly a(l, m);
		double scale = 0;
		for (double x = -0.999; x <= 0.999; x += 0.003)
			scale = std::max(scale, std::fabs(referencePlm(l, m, x)));
		for (double x = -0.999; x <= 0.999; x += 0.003)
			worst = std::max(worst, std::fabs(a(x) - referencePlm(l, m, x)) / scale);
	}
	return worst;
}

Vec3D cartesian(const Vec3D &spherical)
{
	const double r = spherical[0], t = spherical[1], p = spherical[2];
	return Vec3D(r * std::sin(t) * std::cos(p), r * std::sin(t) * std::sin(p), r * std::cos(t));
}

template<class F>
std::string stdoutOf(F &&f)
{
	testing::internal::CaptureStdout();
	f();
	return testing::internal::GetCapturedStdout();
}

}	// namespace

//____free functions______________________________________________________________________

TEST(hcFunction, MinMax)
{
	EXPECT_EQ(max(1.0, 2.0), 2.0);
	EXPECT_EQ(min(1.0, 2.0), 1.0);
	EXPECT_EQ(max(3u, 4u), 4u);
	EXPECT_EQ(min(3u, 4u), 3u);
	EXPECT_EQ(max(1.0L, 2.0L), 2.0L);
	EXPECT_EQ(min(1.0L, 2.0L), 1.0L);
}

TEST(hcFunction, SmallFunctionsOfX)
{
	EXPECT_EQ(xsquared(3.0), 9.0);
	double params[] = {3.0, 2.0};
	EXPECT_EQ(xpown(2.0, params), 12.0)	<< "params[0] * x^params[1]";
	EXPECT_EQ(func_identity(5.0), 5.0);
}

TEST(hcFunction, Haversine)
{
	EXPECT_NEAR(haversin(0.0), 0.0, 1E-15);
	EXPECT_NEAR(haversin(PI / 2), 0.5, 1E-15);
	EXPECT_NEAR(haversin(PI), 1.0, 1E-15);
	EXPECT_NEAR(ahaversin(0.5), PI / 2, 1E-15);
	EXPECT_NEAR(ahaversin(1.0), PI, 1E-15);
}

TEST(hcFunction, DistanceOnTheUnitSphere)
{
	// spherical coordinates (r, theta, phi), theta from the pole
	EXPECT_NEAR(distOnUnitSphere(Vec3D(1.0, PI / 2, 0.0), Vec3D(1.0, PI / 2, PI / 2)), PI / 2, 1E-15);
	EXPECT_NEAR(distOnUnitSphere(Vec3D(1.0, 0.0, 0.0), Vec3D(1.0, PI / 2, 1.0)), PI / 2, 1E-15)	<< "pole to equator";
	EXPECT_NEAR(distOnUnitSphere(Vec3D(7.0, 0.3, 0.2), Vec3D(0.5, 0.3, 0.2)), 0.0, 1E-15)		<< "radii ignored";
	EXPECT_NEAR(distOnUnitSphere(Vec3D(1.0, 0.4, 0.1), Vec3D(1.0, PI - 0.4, 0.1 + PI)), PI, 1E-7)	<< "antipodes";
}

TEST(hcFunction, DistanceOnASphere)
{
	EXPECT_NEAR(distOnSphere(Vec3D(2.0, PI / 2, 0.0), Vec3D(2.0, PI / 2, PI / 2)), PI, 1E-15)	<< "the arc, r times the angle";
	EXPECT_NEAR(distOnSphere(Vec3D(2.0, PI / 2, 0.0), Vec3D(2.015, PI / 2, PI / 2)), PI, 1E-15)
		<< "radii within 1% are the same sphere; pos0's radius is used";
}

TEST(hcFunction, DistanceOnDifferentSpheresIsNaN)
{
	// it printed and called exit(1)
	testing::internal::CaptureStderr();
	EXPECT_TRUE(std::isnan(distOnSphere(Vec3D(2.0, PI / 2, 0.0), Vec3D(3.0, PI / 2, PI / 2))));
	EXPECT_NE(testing::internal::GetCapturedStderr().find("different spheres"), std::string::npos);
}

TEST(hcFunction, PositionOnAGreatArc)
{
	const Vec3D a(2.0, PI / 2, 0.0), b(2.0, PI / 4, PI / 2);
	for (const double f : {0.0, 0.25, 0.5, 1.0})
	{
		// the reference: slerp of the Cartesian vectors
		const Vec3D ca = cartesian(a), cb = cartesian(b);
		const double omega = std::acos(ca.sp(cb) / 4.0);
		const double wa = std::sin((1 - f) * omega) / std::sin(omega), wb = std::sin(f * omega) / std::sin(omega);
		Vec3D result;
		getPosOnGreatArc(a, b, static_cast<float>(f), result);
		const Vec3D cr = cartesian(result);
		for (uint i = 0; i < 3; ++i)
			EXPECT_NEAR(cr[i], wa * ca[i] + wb * cb[i], 1E-12)	<< "f " << f << ", component " << i;
	}
}

TEST(hcFunction, PositionOnAGreatArcOfDifferentSpheres)
{
	// reported (on stderr through PRINTERR since pass D), and result left as it was
	Vec3D result(9.0, 9.0, 9.0);
	testing::internal::CaptureStderr();
	getPosOnGreatArc(Vec3D(2.0, 1.0, 0.0), Vec3D(3.0, 1.0, 1.0), 0.5f, result);
	EXPECT_NE(testing::internal::GetCapturedStderr().find("lie on different spheres"), std::string::npos);
	EXPECT_EQ(result[0], 9.0);
}

TEST(hcFunction, FactorialAndBinomial)
{
	EXPECT_EQ(factorial(0), 1.0);
	EXPECT_EQ(factorial(1), 1.0);
	EXPECT_EQ(factorial(5), 120.0);
	EXPECT_EQ(factorial(20), 2432902008176640000.0);
	EXPECT_TRUE(std::isinf(factorial(171)))	<< "past double's range";

	EXPECT_NEAR(binomial(5.0, 2), 10.0, 1E-12);
	EXPECT_NEAR(binomial(5.0, 0), 1.0, 1E-15);
	EXPECT_NEAR(binomial(0.5, 2), -0.125, 1E-15)	<< "n need not be an integer";
}

//____Polynomial__________________________________________________________________________

TEST(hcFunction, APolynomial)
{
	double f[] = {1.0, 2.0, 3.0};
	Polynomial p(f);
	EXPECT_EQ(p.order(), 2u);
	EXPECT_EQ(p(2.0), 17.0)	<< "1 + 2 x + 3 x^2";

	const Polynomial zero(3);
	EXPECT_EQ(zero.order(), 3u);
	for (uint i = 0; i <= 3; ++i)
		EXPECT_EQ(zero.factor[i], 0.0);
}

TEST(hcFunction, DerivativeAndScale)
{
	double f[] = {1.0, 2.0, 3.0};
	Polynomial p(f);
	p.derivative(1);
	ASSERT_EQ(p.order(), 1u);
	EXPECT_EQ(p.factor[0], 2.0);
	EXPECT_EQ(p.factor[1], 6.0);

	p.derivative(1);
	ASSERT_EQ(p.order(), 0u);
	EXPECT_EQ(p.factor[0], 6.0);

	Polynomial q(f);
	q.derivative(5);
	ASSERT_EQ(q.order(), 0u)				<< "past the order: the zero polynomial";
	EXPECT_EQ(q.factor[0], 0.0);

	Polynomial r(f);
	r.derivative(0);
	EXPECT_EQ(r.order(), 2u)				<< "the 0th derivative changes nothing";
	r.scale(2.0);
	EXPECT_EQ(r.factor[2], 6.0);
}

TEST(hcFunction, PolynomialCopiesAreDeep)
{
	double f[] = {1.0, 2.0, 3.0};
	const Polynomial p(f);
	Polynomial copy(p);
	Polynomial assigned;
	assigned = p;
	copy.factor[0] = 9.0;
	assigned.factor[1] = 9.0;
	EXPECT_EQ(p.factor[0], 1.0);
	EXPECT_EQ(p.factor[1], 2.0);
	EXPECT_EQ(assigned.order(), 2u);
}

TEST(hcFunction, APolynomialOfNaNIsNaN)
{
	// a NaN coefficient or a NaN power of x printed and called exit(1): one NaN angle ended a pfss run
	double f[] = {1.0, 2.0};
	Polynomial p(f);
	testing::internal::CaptureStderr();
	EXPECT_TRUE(std::isnan(p(std::numeric_limits<double>::quiet_NaN())));
	EXPECT_NE(testing::internal::GetCapturedStderr().find("NaN in term 1"), std::string::npos);

	testing::internal::CaptureStderr();
	EXPECT_TRUE(std::isnan(AssocLegendrePoly_sun(3, 1)(std::numeric_limits<double>::quiet_NaN())))	<< "through pfss's path";
	testing::internal::GetCapturedStderr();
}

TEST(hcFunction, PolynomialDump)
{
	double f[] = {1.0, 2.0};
	Polynomial p(f);
	EXPECT_EQ(stdoutOf([&] { p.dump(); }),
			  "Dumping polynomial of order 1:\nP(x) = 1.000000E+00 * x^0 + 2.000000E+00 * x^1 + \n");
}

//____Legendre____________________________________________________________________________

TEST(hcFunction, LegendrePolynomials)
{
	const LegendrePoly p0(0), p2(2), p3(3);
	EXPECT_EQ(p0.order(), 0u);
	EXPECT_EQ(p0.factor[0], 1.0);
	EXPECT_EQ(p2.factor[0], -0.5);
	EXPECT_EQ(p2.factor[1], 0.0);
	EXPECT_EQ(p2.factor[2], 1.5);
	EXPECT_EQ(p3.factor[1], -1.5);
	EXPECT_EQ(p3.factor[3], 2.5);

	LegendrePoly copy(p3), assigned;
	assigned = p2;
	EXPECT_EQ(copy.factor[3], 2.5);
	EXPECT_EQ(assigned.factor[2], 1.5);
}

TEST(hcFunction, AssociatedLegendreFunctions)
{
	// no Condon-Shortley phase: P_1^1(x) = +sqrt(1 - x^2)
	EXPECT_NEAR(AssocLegendrePoly(1, 1)(0.6), 0.8, 1E-15);
	EXPECT_NEAR(AssocLegendrePoly(2, 1)(0.6), 0.8 * 3 * 0.6, 1E-15);
	EXPECT_NEAR(AssocLegendrePoly(2, 2)(0.6), 0.64 * 3, 1E-15);
	EXPECT_NEAR(AssocLegendrePoly(3, 0)(0.6), (5 * 0.216 - 3 * 0.6) / 2, 1E-15);

	// d/dtheta P_2^1(cos theta) = d/dtheta 3 sin cos = 3 cos 2 theta
	EXPECT_NEAR(AssocLegendrePoly(2, 1).getDeriv(PI / 3), -1.5, 1E-14);
	EXPECT_NEAR(AssocLegendrePoly(1, 0).getDeriv(0.3), -std::sin(0.3), 1E-15);
}

TEST(hcFunction, TheDerivativeAtThePoleIsNaNForMZero)
{
	// pinned: for m = 0 the first term is m cos sin^(m-1) P^(m) = 0 * 1/0 at theta = 0 — NaN, where
	// d/dtheta cos theta = -sin 0 = 0
	EXPECT_TRUE(std::isnan(AssocLegendrePoly(1, 0).getDeriv(0.0)));
	EXPECT_TRUE(std::isnan(AssocLegendrePoly_sun(3, 0).getDeriv(0.0)));
	EXPECT_NEAR(AssocLegendrePoly(1, 1).getDeriv(0.0), 1.0, 1E-15)	<< "m > 0 is fine: d/dtheta sin = cos";
}

TEST(hcFunction, AccuracyFallsWithTheOrder)
{
	// pinned: the functions are evaluated from P_l expanded in powers of x, whose alternating coefficients
	// grow like 2^l and cancel — fine at the order pfss's batches use (9), not at the 35 compareSHCorders
	// reaches (src/pfssSolution_batches.cpp:426)
	EXPECT_LT(worstRelativeError(9), 1E-12);
	EXPECT_GT(worstRelativeError(35), 1E-5)	<< "about 4.4E-4 of the function's size";
}

TEST(hcFunction, SchmidtSemiNormalised)
{
	// Xudong Sun's functions for WSO data: sqrt(q (l-m)! / (l+m)!) P_l^m, q = 1 for m = 0, else 2
	EXPECT_NEAR(AssocLegendrePoly_sun(2, 1)(0.6), std::sqrt(1.0 / 3) * 1.44, 1E-15);
	EXPECT_NEAR(AssocLegendrePoly_sun(3, 0)(0.6), AssocLegendrePoly(3, 0)(0.6), 1E-15);
	EXPECT_NEAR(AssocLegendrePoly_sun(2, 1).getDeriv(PI / 3), -1.5 / std::sqrt(3.0), 1E-14);
}

TEST(hcFunction, ThePfssPattern)
{
	// src/pfss.cpp:408-419: default-constructed rows, then each element assigned from a temporary
	AssocLegendrePoly_sun *row = new AssocLegendrePoly_sun[3];
	for (uint m = 0; m < 3; ++m)
	{
		const AssocLegendrePoly_sun temp(2, m);
		row[m] = temp;
	}
	EXPECT_EQ(row[1].l, 2u);
	EXPECT_EQ(row[1].m, 1u);
	EXPECT_NEAR(row[1](0.6), std::sqrt(1.0 / 3) * 1.44, 1E-15);
	EXPECT_NEAR(row[2].getDeriv(PI / 3), AssocLegendrePoly_sun(2, 2).getDeriv(PI / 3), 1E-15);
	delete[] row;

	AssocLegendrePoly_sun original(4, 3);
	AssocLegendrePoly_sun copy(original);
	EXPECT_EQ(copy(0.3), original(0.3));
}

//____the contract after the structural pass______________________________________________

static_assert(!std::is_convertible_v<uint, Polynomial>, "explicit: an order is not a polynomial");
static_assert(!std::is_convertible_v<uint, LegendrePoly>);
static_assert(!std::is_convertible_v<uint, AssocLegendrePoly>);
static_assert(std::has_virtual_destructor_v<AssocLegendrePoly>, "polymorphic: pfss could hold either");
static_assert(std::is_nothrow_move_constructible_v<Polynomial>);
static_assert(std::is_nothrow_move_constructible_v<AssocLegendrePoly_sun>);

TEST(hcFunction, ACopyOfAnAssociatedFunctionIsBuiltFromTheOriginal)
{
	// A1: the copy constructor built dm_1Pl from its own l, before anything had set it — an indeterminate
	// value that sized an allocation. Copied into dirtied storage, the copy now comes from the original
	alignas(AssocLegendrePoly) unsigned char storage[sizeof(AssocLegendrePoly)];
	std::memset(storage, 0xA5, sizeof(storage));
	AssocLegendrePoly original(5, 2);
	AssocLegendrePoly *copy = new (static_cast<void *>(storage)) AssocLegendrePoly(original);
	EXPECT_EQ(copy->l, 5u);
	EXPECT_EQ(copy->m, 2u);
	EXPECT_EQ((*copy)(0.3), original(0.3));
	EXPECT_EQ(copy->getDeriv(0.7), original.getDeriv(0.7));
	copy->~AssocLegendrePoly();
}

TEST(hcFunction, AnEmptySpanIsTheZeroPolynomial)
{
	Polynomial p{std::span<const double>{}};
	EXPECT_EQ(p.order(), 0u);
	EXPECT_EQ(p(3.0), 0.0);
}

//____the documented contract______________________________________________________________

TEST(hcFunction, ThroughTheBaseTheNormalisedFunctionAnswers)
{
	const AssocLegendrePoly_sun sun(2, 1);
	const AssocLegendrePoly &base = sun;
	EXPECT_NEAR(base(0.6), std::sqrt(1.0 / 3) * 1.44, 1E-15)	<< "virtual, and callable on a const object";
	EXPECT_NEAR(base.getDeriv(PI / 3), -1.5 / std::sqrt(3.0), 1E-14);
}

TEST(hcFunction, AMovedFromFunctionCanBeAssignedAgain)
{
	AssocLegendrePoly a(4, 2);
	const AssocLegendrePoly b(std::move(a));
	a = AssocLegendrePoly(3, 1);
	EXPECT_EQ(a(0.25), AssocLegendrePoly(3, 1)(0.25));
	EXPECT_EQ(b(0.25), AssocLegendrePoly(4, 2)(0.25));
}

TEST(hcFunction, AnOrderAboveTheDegreeIsTheZeroFunction)
{
	EXPECT_EQ(AssocLegendrePoly(2, 3)(0.5), 0.0);
	EXPECT_EQ(AssocLegendrePoly(2, 3).getDeriv(0.5), 0.0);
}

TEST(hcFunction, OutsideTheirDomains)
{
	EXPECT_TRUE(std::isnan(ahaversin(1.5)));
	EXPECT_TRUE(std::isnan(ahaversin(-0.5)));
}

TEST(hcFunction, TheGreatArcContinuesBeyondItsEnd)
{
	// twice the way from (1, 0, 0) to 45 degrees east along the equator is 90 degrees east
	Vec3D result;
	getPosOnGreatArc(Vec3D(1.0, PI / 2, 0.0), Vec3D(1.0, PI / 2, PI / 4), 2.0f, result);
	const Vec3D c = cartesian(result);
	EXPECT_NEAR(c[0], 0.0, 1E-12);
	EXPECT_NEAR(c[1], 1.0, 1E-12);
	EXPECT_NEAR(c[2], 0.0, 1E-12);
}
