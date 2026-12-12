// Characterization tests for engine/hcQuaternion — rotations as unit quaternions (x, y, z, w; the scalar
// part w last, as in Bullet and Assimp), their spherical interpolation and their rotation matrix. They pin
// today's behaviour before the refactoring; the class had no tests.
//
// Worked by hand: the rotation by 90 degrees about z is (0, 0, sin 45, cos 45); its matrix turns x into y,
// [[0, -1, 0], [1, 0, 0], [0, 0, 1]], row-major in Matrix4x4::content. Halfway from the identity it is the
// rotation by 45 degrees, (0, 0, sin 22.5, cos 22.5).

#include <gtest/gtest.h>

#include <cmath>
#include <string>
#include <type_traits>

#include "engine/hcConstants.h"
#include "engine/hcQuaternion.h"
#include "engine/math/hcMatrix.h"
#include "engine/math/hcVec.h"

namespace {

::testing::AssertionResult near(const Vec4D &actual, const Vec4D &expected, double eps = 1E-12)
{
	for (uint i = 0; i < 4; ++i)
		if (!(std::fabs(actual[i] - expected[i]) <= eps))
			return ::testing::AssertionFailure() << "component " << i << ": " << actual[i] << " vs " << expected[i];
	return ::testing::AssertionSuccess();
}

Vec4D v4(double x, double y, double z, double w) { return Vec4D(x, y, z, w); }

// (1, 2, 3, 4) / sqrt(30): what normalize() makes of (1, 2, 3, 4)
Vec4D unitOf1234() { const double n = std::sqrt(30.0); return v4(1 / n, 2 / n, 3 / n, 4 / n); }

template<class F>
std::string stdoutOf(F &&f)
{
	testing::internal::CaptureStdout();
	f();
	return testing::internal::GetCapturedStdout();
}

const double s45 = std::sqrt(0.5);

}	// namespace

//____construction and copies_____________________________________________________________

TEST(hcQuaternion, FromComponents)
{
	const hcQuaternion q(1, 2, 3, 4);
	EXPECT_TRUE(near(q, v4(1, 2, 3, 4)))	<< "not normalised";
	EXPECT_EQ(q[3], 4.0)					<< "w, the scalar part, last";
}

TEST(hcQuaternion, TheDefaultIsTheIdentity)
{
	// Q2: the default was the null vector, which is no rotation at all — toMatrix() made it a zero rotation
	// block, and a skeleton node without rotation keys collapsed to a point
	const hcQuaternion q;
	EXPECT_TRUE(near(q, v4(0, 0, 0, 1)))	<< "was (0, 0, 0, 0)";

	Matrix4x4 m;
	q.toMatrix(m);
	for (uint i = 0; i < 16; ++i)
		EXPECT_EQ(m.content[i], i % 5 == 0 ? 1.0 : 0.0)	<< "content[" << i << "]";
}

TEST(hcQuaternion, ACopyIsACopy)
{
	// Q1: the copy constructor normalised, and assignment and set() did not — so a copy of a quaternion
	// that was not a unit one was not equal to it
	const hcQuaternion q(1, 2, 3, 4);
	const hcQuaternion copy(q);
	EXPECT_TRUE(near(copy, v4(1, 2, 3, 4)))	<< "was (1, 2, 3, 4) / sqrt(30)";

	hcQuaternion assigned;
	assigned = q;
	EXPECT_TRUE(near(assigned, v4(1, 2, 3, 4)));

	hcQuaternion set;
	set.set(q);
	EXPECT_TRUE(near(set, v4(1, 2, 3, 4)));
}

TEST(hcQuaternion, ACopyIsIndependent)
{
	const hcQuaternion q(1, 2, 3, 4);
	hcQuaternion copy(q);
	copy(0) = 9;
	EXPECT_EQ(q[0], 1.0);
	EXPECT_EQ(copy[0], 9.0);
}

TEST(hcQuaternion, CopyingTheNullQuaternionIsSilent)
{
	// the copy normalised the null vector, which Vec::normalize refused with a message
	const hcQuaternion q(0, 0, 0, 0);
	const std::string out = stdoutOf([&] { const hcQuaternion copy(q); EXPECT_TRUE(near(copy, v4(0, 0, 0, 0))); });
	EXPECT_EQ(out, "");
}

TEST(hcQuaternion, FromBullet)
{
	// normalised, like a copy
	const hcQuaternion q(btQuaternion(1, 2, 3, 4));
	EXPECT_TRUE(near(q, unitOf1234(), 1E-7))	<< "btScalar is float";
}

//____the free operators__________________________________________________________________

TEST(hcQuaternion, TheArithmeticOperators)
{
	// Q1: each operator takes its left operand by value and returns it by value, and each copy normalised —
	// so scaling a quaternion changed nothing, and a sum was normalise(normalise(q) + e)
	const hcQuaternion q(1, 2, 3, 4);
	EXPECT_TRUE(near(q * 2.0, v4(2, 4, 6, 8)))		<< "was q / |q|";
	EXPECT_TRUE(near(2.0 * q, v4(2, 4, 6, 8)));
	EXPECT_TRUE(near(q / 2.0, v4(0.5, 1, 1.5, 2)));

	const hcQuaternion e(0, 0, 0, 1);
	EXPECT_TRUE(near(q + e, v4(1, 2, 3, 5)));
	EXPECT_TRUE(near(q - e, v4(1, 2, 3, 3)));
	static_assert(std::is_same_v<decltype(q + e), hcQuaternion>, "a quaternion, not a Vec4D");
}

TEST(hcQuaternion, TheProductOfTwoIsTheirDotProduct)
{
	// not the Hamilton product
	EXPECT_EQ(hcQuaternion(1, 2, 3, 4) * hcQuaternion(1, 2, 3, 4), 30.0);
	EXPECT_EQ(hcQuaternion(1, 0, 0, 0) * hcQuaternion(0, 1, 0, 0), 0.0);
}

//____interpolation_______________________________________________________________________

TEST(hcQuaternion, SlerpHalfway)
{
	hcQuaternion q;
	q.interpolate(hcQuaternion(0, 0, 0, 1), hcQuaternion(0, 0, s45, s45), 0.5);
	EXPECT_TRUE(near(q, v4(0, 0, std::sin(PI / 8), std::cos(PI / 8)), 1E-12));

	q.interpolate(hcQuaternion(0, 0, 0, 1), hcQuaternion(0, 0, s45, s45), 0.0);
	EXPECT_TRUE(near(q, v4(0, 0, 0, 1)));
	q.interpolate(hcQuaternion(0, 0, 0, 1), hcQuaternion(0, 0, s45, s45), 1.0);
	EXPECT_TRUE(near(q, v4(0, 0, s45, s45)));
}

TEST(hcQuaternion, SlerpTakesTheShortWay)
{
	// q and -q are the same rotation: an end on the far side is flipped
	hcQuaternion q;
	q.interpolate(hcQuaternion(0, 0, 0, 1), hcQuaternion(0, 0, -s45, -s45), 0.5);
	EXPECT_TRUE(near(q, v4(0, 0, std::sin(PI / 8), std::cos(PI / 8)), 1E-12));
}

TEST(hcQuaternion, CloseEndsAreInterpolatedLinearly)
{
	// within 1 - cos < 1E-4 the weights are 1 - f and f, and the result is not normalised
	const double t = 1E-3;
	hcQuaternion q;
	q.interpolate(hcQuaternion(0, 0, 0, 1), hcQuaternion(0, 0, std::sin(t), std::cos(t)), 0.5);
	EXPECT_TRUE(near(q, v4(0, 0, std::sin(t) / 2, (1 + std::cos(t)) / 2)));
}

TEST(hcQuaternion, InterpolationNormalisesNeitherEnd)
{
	// Q1: the end was copied, and so normalised; the start was not
	hcQuaternion q;
	q.interpolate(hcQuaternion(0, 0, 0, 2), hcQuaternion(0, 0, 0, 2), 0.5);
	EXPECT_TRUE(near(q, v4(0, 0, 0, 2)))	<< "was (2 + 1) / 2";
}

//____the rotation matrix_________________________________________________________________

TEST(hcQuaternion, ToMatrix)
{
	Matrix4x4 m;
	hcQuaternion(0, 0, s45, s45).toMatrix(m);
	const double expected[16] = {0, -1, 0, 0,
								 1,  0, 0, 0,
								 0,  0, 1, 0,
								 0,  0, 0, 1};
	for (uint i = 0; i < 16; ++i)
		EXPECT_NEAR(m.content[i], expected[i], 1E-12)	<< "content[" << i << "]";

	hcQuaternion(0, 0, 0, 1).toMatrix(m);
	for (uint i = 0; i < 16; ++i)
		EXPECT_EQ(m.content[i], i % 5 == 0 ? 1.0 : 0.0)	<< "the identity; content[" << i << "]";
}

TEST(hcQuaternion, ToMatrixAssumesAUnitQuaternion)
{
	// the diagonal is written a^2 + b^2 - c^2 - d^2, which is 1 - 2(c^2 + d^2) only for a unit quaternion
	Matrix4x4 m;
	hcQuaternion(0, 0, 0, 2).toMatrix(m);
	EXPECT_EQ(m.content[0], 4.0);
	EXPECT_EQ(m.content[15], 1.0);

	hcQuaternion(0, 0, 0, 0).toMatrix(m);
	EXPECT_EQ(m.content[0], 0.0)	<< "the null quaternion: a rotation block of zeros";
	EXPECT_EQ(m.content[10], 0.0);
}

//____the contract after the structural pass______________________________________________

static_assert(std::is_trivially_copyable_v<hcQuaternion>, "rule of zero");
static_assert(sizeof(hcQuaternion) == sizeof(Vec4D), "four components, nothing else");
static_assert(!std::is_convertible_v<btQuaternion, hcQuaternion>, "explicit: from Bullet it normalises");

//____the documented contract______________________________________________________________

TEST(hcQuaternion, TheMatrixRotatesAsTheQuaternionDoes)
{
	// Rodrigues' formula for the axis and angle of q = (1, 2, 3, 4) / sqrt(30) — angle 2 acos(w), axis
	// the vector part — against the row-major matrix applied to a vector
	hcQuaternion q(1, 2, 3, 4);
	q.normalize();
	Matrix4x4 m;
	q.toMatrix(m);

	const double angle = 2 * std::acos(q[3]), s = std::sin(angle / 2);
	const double k[3] = {q[0] / s, q[1] / s, q[2] / s}, v[3] = {0.3, -0.2, 0.7};
	const double kv = k[0] * v[0] + k[1] * v[1] + k[2] * v[2];
	const double kxv[3] = {k[1] * v[2] - k[2] * v[1], k[2] * v[0] - k[0] * v[2], k[0] * v[1] - k[1] * v[0]};
	for (uint i = 0; i < 3; ++i)
	{
		const double rodrigues = v[i] * std::cos(angle) + kxv[i] * std::sin(angle) + k[i] * kv * (1 - std::cos(angle));
		const double matrix = m.content[4 * i] * v[0] + m.content[4 * i + 1] * v[1] + m.content[4 * i + 2] * v[2];
		EXPECT_NEAR(matrix, rodrigues, 1E-12)	<< "row " << i;
	}
}

TEST(hcQuaternion, ANonUnitQuaternionScalesTheMatrixByItsNormSquared)
{
	Matrix4x4 unit, twice;
	hcQuaternion(0, 0, s45, s45).toMatrix(unit);
	hcQuaternion(0, 0, 2 * s45, 2 * s45).toMatrix(twice);
	for (const uint i : {0u, 1u, 2u, 4u, 5u, 6u, 8u, 9u, 10u})
		EXPECT_NEAR(twice.content[i], 4 * unit.content[i], 1E-12)	<< "content[" << i << "]";
	EXPECT_EQ(twice.content[15], 1.0)	<< "the rest is the identity's";
}

TEST(hcQuaternion, SlerpExtrapolatesOutsideZeroToOne)
{
	// twice the way to the 45 degree rotation is the 90 degree one
	hcQuaternion q;
	q.interpolate(hcQuaternion(0, 0, 0, 1), hcQuaternion(0, 0, std::sin(PI / 8), std::cos(PI / 8)), 2.0);
	EXPECT_TRUE(near(q, v4(0, 0, s45, s45), 1E-12));
}

TEST(hcQuaternion, TheDotProductOfTwoRotationsIsTheCosineOfHalfTheirAngle)
{
	EXPECT_NEAR(hcQuaternion() * hcQuaternion(0, 0, s45, s45), std::cos(PI / 4), 1E-15)	<< "90 degrees apart";
	EXPECT_NEAR(hcQuaternion() * hcQuaternion(0, 0, -s45, -s45), -std::cos(PI / 4), 1E-15)	<< "the same rotation, negated";
}
