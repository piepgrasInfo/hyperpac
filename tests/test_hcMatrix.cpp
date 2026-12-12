// Characterization tests for engine/math/hcMatrix — the fixed-size matrices built on hcVec.
// They pin today's behaviour before the refactoring starts; the unit had no tests at all.
//
// Conventions under test: content[] is row-major, m(i, j) is row i, column j; a matrix acts on a
// column vector from the left; the rotations are right-handed (the same as Vec3D's, which
// tests/test_hcVec.cpp pins); transforms such as rotatex() and translate() *premultiply*.
//
// Expected values are computed by hand — the products, determinants and inverses of small integer
// matrices — or checked through an invariant where the code is its own reference: an inverse times
// its matrix is the identity, a rotation is orthonormal with determinant 1.

#include <gtest/gtest.h>

#include <cmath>
#include <cstring>
#include <new>
#include <string>
#include <type_traits>
#include <utility>

#include "engine/hcConstants.h"
#include "engine/hcQuaternion.h"
#include "engine/math/hcMatrix.h"
#include "engine/math/hcVec.h"

namespace {

constexpr double tol = 1E-12;

template<uint rows, uint cols, class T>
::testing::AssertionResult near(const Matrix<rows, cols, T> &actual, const Matrix<rows, cols, T> &expected,
                                double eps = tol)
{
	for (uint i = 0; i < rows * cols; ++i)
		if (!(std::fabs(actual[i] - expected[i]) <= eps))
			return ::testing::AssertionFailure() << "entry (" << i / cols << ", " << i % cols << "): "
			                                     << actual[i] << " vs expected " << expected[i];
	return ::testing::AssertionSuccess();
}

template<uint dim, class T>
::testing::AssertionResult near(const Vec<dim, T> &actual, const Vec<dim, T> &expected, double eps = tol)
{
	for (uint i = 0; i < dim; ++i)
		if (!(std::fabs(actual[i] - expected[i]) <= eps))
			return ::testing::AssertionFailure() << "component " << i << ": " << actual[i]
			                                     << " vs expected " << expected[i];
	return ::testing::AssertionSuccess();
}

// a matrix from its entries, row by row
template<uint rows, uint cols, class T = double>
Matrix<rows, cols, T> mat(std::initializer_list<std::type_identity_t<T>> entries)
{
	Matrix<rows, cols, T> m;
	uint k = 0;
	for (const T e : entries)	m.content[k++] = e;
	return m;
}

template<class M>
M identity()
{
	M m;
	m.loadIdentity();
	return m;
}

// a square matrix from its entries, row by row
template<uint dim, class T = double>
MatrixNxN<dim, T> sq(std::initializer_list<std::type_identity_t<T>> entries)
{
	MatrixNxN<dim, T> m;
	uint k = 0;
	for (const T e : entries)	m.content[k++] = e;
	return m;
}

}	// namespace

//____construction and access____________________________________________________________

TEST(hcMatrix, DefaultConstructionIsTheZeroMatrix)
{
	const Matrix<2, 3, double> m;
	for (uint i = 0; i < 6; ++i)	EXPECT_EQ(m[i], 0.0);
	const Matrix4x4 f;
	for (uint i = 0; i < 16; ++i)	EXPECT_EQ(f[i], 0.0);
}

TEST(hcMatrix, EntriesAreRowMajor)
{
	Matrix<2, 3, double> m = mat<2, 3>({1, 2, 3,
	                                    4, 5, 6});
	EXPECT_EQ(m(0, 2), 3.0);
	EXPECT_EQ(m(1, 0), 4.0);
	EXPECT_EQ(m.getElement(1, 2), 6.0);
	EXPECT_EQ(m[4], 5.0)	<< "operator[] indexes content directly";
	m(1, 1) = 9.0;
	EXPECT_EQ(m.content[4], 9.0);
}

TEST(hcMatrix, ColumnConstructors)
{
	const Vec<3, double> a = Vec3D(1, 2, 3), b = Vec3D(4, 5, 6), c = Vec3D(7, 8, 9);
	const Matrix<3, 2, double> two(a, b);
	EXPECT_TRUE(near(two, mat<3, 2>({1, 4,
	                                 2, 5,
	                                 3, 6})));
	const Matrix<3, 3, double> three(a, b, c);
	EXPECT_TRUE(near(three, mat<3, 3>({1, 4, 7,
	                                   2, 5, 8,
	                                   3, 6, 9})));
	const Matrix3x3 fromVec{Vec<3, double>(a), Vec<3, double>(b), Vec<3, double>(c)};
	EXPECT_EQ(fromVec.getElement(2, 1), 6.0);
}

TEST(hcMatrix, ConversionBetweenElementTypes)
{
	const Matrix<2, 2, double> d = mat<2, 2>({1.5, 2.5, 3.5, 4.5});
	const Matrix<2, 2, float> f(d);
	EXPECT_FLOAT_EQ(f[3], 4.5f);

	Matrix<2, 2, double> back;
	back = f;
	EXPECT_TRUE(near(back, d));

	Matrix4x4 m4 = identity<MatrixNxN<4, double>>();			// from MatrixNxN<4, S>, implicitly
	EXPECT_EQ(m4.getElement(3, 3), 1.0);
	Matrix4x4 copy(m4);
	copy(0, 0) = 5.0;
	EXPECT_EQ(m4.getElement(0, 0), 1.0)	<< "a copy, not a view";
}

//____arithmetic_________________________________________________________________________

TEST(hcMatrix, ArithmeticOperators)
{
	const Matrix<2, 2, double> a = mat<2, 2>({1, 2, 3, 4});
	const Matrix<2, 2, double> b = mat<2, 2>({5, 6, 7, 8});
	EXPECT_TRUE(near(a + b, mat<2, 2>({6, 8, 10, 12})));
	EXPECT_TRUE(near(b - a, mat<2, 2>({4, 4, 4, 4})));
	EXPECT_TRUE(near(a * 2.0, mat<2, 2>({2, 4, 6, 8})));
	EXPECT_TRUE(near(2.0 * a, mat<2, 2>({2, 4, 6, 8})));
	EXPECT_TRUE(near(a * 2.0f, mat<2, 2>({2, 4, 6, 8})));
	EXPECT_TRUE(near(a * 2.0L, mat<2, 2>({2, 4, 6, 8})));
	EXPECT_TRUE(near(a / 2.0, mat<2, 2>({0.5, 1, 1.5, 2})));
	EXPECT_TRUE(near(a / 2.0f, mat<2, 2>({0.5, 1, 1.5, 2})));

	Matrix<2, 2, double> c(a);
	c += b;		EXPECT_TRUE(near(c, mat<2, 2>({6, 8, 10, 12})));
	c -= a;		EXPECT_TRUE(near(c, b));
	c *= 0.5;	EXPECT_TRUE(near(c, mat<2, 2>({2.5, 3, 3.5, 4})));
	c /= 0.5;	EXPECT_TRUE(near(c, b));
	c.scale(3.0);	EXPECT_TRUE(near(c, mat<2, 2>({15, 18, 21, 24})));
}

TEST(hcMatrix, ScalarDividedByAMatrixIsTheMatrixDividedByTheScalar)
{
	// M6, pinned as found and kept by decision: `s / M` returns `M / s`
	const Matrix<2, 2, double> a = mat<2, 2>({2, 4, 6, 8});
	EXPECT_TRUE(near(2.0 / a, mat<2, 2>({1, 2, 3, 4})));
	EXPECT_TRUE(near(2.0f / a, mat<2, 2>({1, 2, 3, 4})));
}

TEST(hcMatrix, MatrixTimesVector)
{
	Matrix<2, 2, double> a = mat<2, 2>({1, 2, 3, 4});
	EXPECT_TRUE(near(a * Vec<2, double>(Vec2D(5, 6)), Vec<2, double>(Vec2D(17, 39))));

	Matrix<2, 3, double> r = mat<2, 3>({1, 0, 2,
	                                    0, 1, 3});
	EXPECT_TRUE(near(r * Vec<3, double>(Vec3D(1, 1, 1)), Vec<2, double>(Vec2D(3, 4))));
}

TEST(hcMatrix, MatrixTimesMatrix)
{
	const Matrix<2, 2, double> a = mat<2, 2>({1, 2, 3, 4});
	const Matrix<2, 2, double> b = mat<2, 2>({5, 6, 7, 8});
	EXPECT_TRUE(near(a * b, mat<2, 2>({19, 22, 43, 50})));
	EXPECT_TRUE(near(b * a, mat<2, 2>({23, 34, 31, 46}))	<< "not commutative");

	const Matrix<2, 3, double> c = mat<2, 3>({1, 2, 3, 4, 5, 6});
	const Matrix<3, 2, double> d = mat<3, 2>({7, 8, 9, 10, 11, 12});
	EXPECT_TRUE(near(c * d, mat<2, 2>({58, 64, 139, 154})));

	// square matrices of two element types: the result has the left one's
	MatrixNxN<2, float> f = sq<2, float>({1, 2, 3, 4});
	MatrixNxN<2, double> e = identity<MatrixNxN<2, double>>();
	const MatrixNxN<2, float> fe = f * e;
	EXPECT_FLOAT_EQ(fe[3], 4.0f);
}

TEST(hcMatrix, Transpose)
{
	Matrix<2, 3, double> m = mat<2, 3>({1, 2, 3, 4, 5, 6});
	EXPECT_TRUE(near(m.transpose(), mat<3, 2>({1, 4, 2, 5, 3, 6})));
}

TEST(hcMatrix, IdentityAndZeroes)
{
	MatrixNxN<3, double> m;
	m.loadIdentity();
	EXPECT_TRUE(near(m, mat<3, 3>({1, 0, 0, 0, 1, 0, 0, 0, 1})));
	m.loadZeroes();
	EXPECT_TRUE(near(m, Matrix<3, 3, double>()));

	Matrix<2, 3, double> r = mat<2, 3>({1, 2, 3, 4, 5, 6});
	testing::internal::CaptureStdout();
	r.loadIdentity();											// not square: reported, left alone
	EXPECT_NE(testing::internal::GetCapturedStdout().find("not equal"), std::string::npos);
	EXPECT_EQ(r[5], 6.0);
}

TEST(hcMatrix, RowOperations)
{
	Matrix<2, 3, double> m = mat<2, 3>({1, 2, 3, 4, 5, 6});
	m.switchRows(0, 1);		EXPECT_TRUE(near(m, mat<2, 3>({4, 5, 6, 1, 2, 3})));
	m.addRow(0, 1, -4.0);	EXPECT_TRUE(near(m, mat<2, 3>({0, -3, -6, 1, 2, 3})));
	m.scaleRow(1, 2.0);		EXPECT_TRUE(near(m, mat<2, 3>({0, -3, -6, 2, 4, 6})));

	testing::internal::CaptureStdout();
	m.scaleRow(2, 2.0);											// no such row: reported, nothing written
	EXPECT_NE(testing::internal::GetCapturedStdout().find("outside scope"), std::string::npos);
	EXPECT_TRUE(near(m, mat<2, 3>({0, -3, -6, 2, 4, 6})));
}

//____determinant and inverse____________________________________________________________

TEST(hcMatrix, Determinants)
{
	MatrixNxN<2, double> a = sq<2, double>({1, 2, 3, 4});
	EXPECT_DOUBLE_EQ(a.det(), -2.0);

	MatrixNxN<3, double> b = sq<3, double>({2, 0, 1,
	                                                         1, 3, 2,
	                                                         1, 1, 2});
	EXPECT_DOUBLE_EQ(b.det(), 6.0);								// 2(6-2) - 0 + 1(1-3)

	MatrixNxN<4, double> d = identity<MatrixNxN<4, double>>();
	d(0, 0) = 1; d(1, 1) = 2; d(2, 2) = 3; d(3, 3) = 4;
	EXPECT_DOUBLE_EQ(d.det(), 24.0);
	d.switchRows(0, 1);
	EXPECT_DOUBLE_EQ(d.det(), -24.0)	<< "a row swap flips the sign";

	Matrix5x5 e;
	e.loadIdentity();
	e.scaleAxis(4, 5.0);
	EXPECT_DOUBLE_EQ(e.det(), 5.0);
}

TEST(hcMatrix, InverseOfSmallMatrices)
{
	MatrixNxN<2, double> a = sq<2, double>({4, 7, 2, 6});
	EXPECT_EQ(a.invert(), 1);
	EXPECT_TRUE(near(a, mat<2, 2>({0.6, -0.7, -0.2, 0.4})));	// 1/10 (6 -7; -2 4)

	MatrixNxN<2, double> swap = sq<2, double>({0, 1, 1, 0});
	EXPECT_EQ(swap.invert(), 1)	<< "a zero pivot is swapped away";
	EXPECT_TRUE(near(swap, mat<2, 2>({0, 1, 1, 0})));

	const MatrixNxN<3, double> b = sq<3, double>({2, 0, 1, 1, 3, 2, 1, 1, 2});
	MatrixNxN<3, double> inv(b);
	ASSERT_EQ(inv.invert(), 1);
	EXPECT_TRUE(near(b * inv, identity<MatrixNxN<3, double>>(), 1E-12));
}

TEST(hcMatrix, InvertingASingularMatrixFailsAndLeavesItAlone)
{
	MatrixNxN<2, double> s = sq<2, double>({1, 2, 2, 4});
	testing::internal::CaptureStdout();
	EXPECT_EQ(s.invert(), 0);
	EXPECT_NE(testing::internal::GetCapturedStdout().find("No inverse"), std::string::npos);
	EXPECT_TRUE(near(s, mat<2, 2>({1, 2, 2, 4})));
}

//____systems of linear equations________________________________________________________

TEST(hcMatrix, SolveSLEWithAUniqueSolution)
{
	Matrix<2, 3, double> m = mat<2, 3>({1,  1, 3,				// x + y = 3
	                                    1, -1, 1});				// x - y = 1
	Vec<2, hcFloat> x;
	EXPECT_EQ(m.solveSLE(x), 1u);
	EXPECT_TRUE(near(x, Vec<2, hcFloat>(Vec2D(2, 1))));
	EXPECT_EQ(m[2], 3.0)	<< "the matrix is not altered";

	Matrix<3, 4, double> p = mat<3, 4>({0, 1, 1, 5,				// needs a row swap first
	                                    1, 0, 1, 4,
	                                    1, 1, 0, 3});
	Vec<3, hcFloat> y;
	EXPECT_EQ(p.solveSLE(y), 1u);
	EXPECT_TRUE(near(y, Vec<3, hcFloat>(Vec3D(1, 2, 3))));
}

TEST(hcMatrix, SolveSLEWithInfinitelyManySolutions)
{
	Matrix<2, 3, double> m = mat<2, 3>({1, 1, 2,
	                                    2, 2, 4});
	Vec<2, hcFloat> x;
	EXPECT_EQ(m.solveSLE(x), 2u);
}

TEST(hcMatrix, SolveSLEWithNoSolution)
{
	// after elimination the second row reads 0 = 1: inconsistent
	Matrix<2, 3, double> m = mat<2, 3>({1, 1, 2,
	                                    2, 2, 5});
	Vec<2, hcFloat> x;
	EXPECT_EQ(m.solveSLE(x), 0u);
}

TEST(hcMatrix, SolveSLEWithNoSolutionAndANegativeRightHandSide)
{
	// M1: the second row reads 0 = -1, as inconsistent as 0 = 1. The check was
	// `fabs(A(i, cols-1) < numeps)` — fabs of the comparison — so -1 < 1E-6 passed as "consistent"
	// and the system was reported as having infinitely many solutions (2)
	Matrix<2, 3, double> m = mat<2, 3>({1, 1, 2,
	                                    2, 2, 3});
	Vec<2, hcFloat> x;
	EXPECT_EQ(m.solveSLE(x), 0u);
}

TEST(hcMatrix, SolveSLEStillFindsInfinitelyManyWithATinyNegativeRightHandSide)
{
	// the other side of the same line: a degenerate row whose right-hand side is zero up to rounding
	// is consistent, whichever sign the rounding has
	Matrix<2, 3, double> m = mat<2, 3>({1, 1, 2,
	                                    2, 2, 4 - 1E-9});
	Vec<2, hcFloat> x;
	EXPECT_EQ(m.solveSLE(x), 2u);
}

//____square-matrix transforms___________________________________________________________

TEST(hcMatrix, ScaleAxisScalesARow)
{
	MatrixNxN<3, double> m = identity<MatrixNxN<3, double>>();
	m.scaleAxis(1, 4.0);
	EXPECT_TRUE(near(m, mat<3, 3>({1, 0, 0, 0, 4, 0, 0, 0, 1})));

	Matrix4x4 f = identity<Matrix4x4>();
	f.scale(2.0, 3.0, 4.0, 5.0);
	EXPECT_TRUE(near(f, Matrix<4, 4, hcFloat>(mat<4, 4>({2, 0, 0, 0, 0, 3, 0, 0, 0, 0, 4, 0, 0, 0, 0, 5}))));
	f.scalex(0.5); f.scaley(1.0 / 3); f.scalez(0.25); f.scalew(0.2);
	EXPECT_TRUE(near(f, identity<Matrix<4, 4, hcFloat>>()));

	Matrix2x2 g = identity<Matrix2x2>();
	g.scale(2.0, 3.0);	g.scalex(0.5);	g.scaley(2.0);
	EXPECT_TRUE(near(g, Matrix<2, 2, hcFloat>(mat<2, 2>({1, 0, 0, 6}))));

	Matrix3x3 h = identity<Matrix3x3>();
	h.scale(2.0, 3.0, 4.0);	h.scalez(0.25);
	EXPECT_EQ(h.getElement(2, 2), 1.0);
	EXPECT_EQ(h.getElement(1, 1), 3.0);
}

TEST(hcMatrix, ScaleAxisRefusesAnAxisThatDoesNotExist)
{
	// M4: the check was `n > dim`, so scaleAxis(dim, s) scaled a row past the end of the array —
	// here, the guard that follows the matrix in memory
	struct Guarded { MatrixNxN<2, double> m; double guard[2] = {7.0, 7.0}; } g;
	g.m.loadIdentity();
	testing::internal::CaptureStdout();
	g.m.scaleAxis(2, 3.0);
	EXPECT_NE(testing::internal::GetCapturedStdout().find("does not exist"), std::string::npos);
	EXPECT_EQ(g.guard[0], 7.0);
	EXPECT_EQ(g.guard[1], 7.0);
	EXPECT_TRUE(near(g.m, identity<MatrixNxN<2, double>>()));
}

TEST(hcMatrix, HomogeneousScalingAndTranslation)
{
	MatrixNxN<3, double> m = identity<MatrixNxN<3, double>>();
	m.scaleAllDim(2.0);											// all but the homogeneous coordinate
	EXPECT_TRUE(near(m, mat<3, 3>({2, 0, 0, 0, 2, 0, 0, 0, 1})));
	m.scaleHom(4.0);											// isotropic: divides the last entry
	EXPECT_EQ(m.getElement(2, 2), 0.25);

	MatrixNxN<3, double> t = identity<MatrixNxN<3, double>>();
	t.translate(Vec<2, double>(Vec2D(5, 6)));					// adds to the last column
	EXPECT_TRUE(near(t, mat<3, 3>({1, 0, 5, 0, 1, 6, 0, 0, 1})));

	Matrix<3, 3, double> l;
	l.loadTransMat(Vec<2, double>(Vec2D(5, 6)));
	EXPECT_TRUE(near(l, mat<3, 3>({1, 0, 5, 0, 1, 6, 0, 0, 1})));

	Matrix<3, 3, double> p = identity<MatrixNxN<3, double>>();
	EXPECT_EQ(p.translate(Vec<2, double>(Vec2D(5, 6))), 1);	// premultiplies a translation
	EXPECT_TRUE(near(p, mat<3, 3>({1, 0, 5, 0, 1, 6, 0, 0, 1})));
}

TEST(hcMatrix, TheTwoTranslationsAgreeOnAnAffineMatrix)
{
	Matrix4x4 a = identity<Matrix4x4>();
	a.rotatez(0.7);
	a.scalex(2.0);
	Matrix4x4 b(a);

	a.translate(1.0, 2.0, 3.0);									// premultiplies T
	b.MatrixNxN::translate(Vec<3, hcFloat>(Vec3D(1, 2, 3)));	// adds to the last column
	EXPECT_TRUE(near(a, b));
	EXPECT_TRUE(near(a * Vec<4, hcFloat>(Vec4D(0, 0, 0, 1)), Vec<4, hcFloat>(Vec4D(1, 2, 3, 1))));
}

//____rotations__________________________________________________________________________

TEST(hcMatrix, Matrix4x4RotationsMatchVec3D)
{
	// the same right-handed convention as Vec3D::rotateX/Y/Z, which build on these
	Matrix4x4 z = identity<Matrix4x4>();	z.rotatez(PI / 2);
	EXPECT_TRUE(near(z * Vec<4, hcFloat>(Vec4D(1, 0, 0, 1)), Vec<4, hcFloat>(Vec4D(0, 1, 0, 1))));
	Matrix4x4 x = identity<Matrix4x4>();	x.rotatex(PI / 2);
	EXPECT_TRUE(near(x * Vec<4, hcFloat>(Vec4D(0, 1, 0, 1)), Vec<4, hcFloat>(Vec4D(0, 0, 1, 1))));
	Matrix4x4 y = identity<Matrix4x4>();	y.rotatey(PI / 2);
	EXPECT_TRUE(near(y * Vec<4, hcFloat>(Vec4D(0, 0, 1, 1)), Vec<4, hcFloat>(Vec4D(1, 0, 0, 1))));

	Matrix4x4 xy = identity<Matrix4x4>();
	xy.rotatex(PI / 2);
	xy.rotatey(PI / 2);											// premultiplies: y after x
	EXPECT_TRUE(near(xy * Vec<4, hcFloat>(Vec4D(0, 1, 0, 1)), Vec<4, hcFloat>(Vec4D(1, 0, 0, 1))));
}

TEST(hcMatrix, Matrix3x3RotationsAxisAngleAndEuler)
{
	Matrix3x3 z;	z.loadRotationZ(PI / 2);
	EXPECT_TRUE(near(z * Vec<3, hcFloat>(Vec3D(1, 0, 0)), Vec<3, hcFloat>(Vec3D(0, 1, 0))));
	Matrix3x3 x;	x.loadRotationX(PI / 2);
	EXPECT_TRUE(near(x * Vec<3, hcFloat>(Vec3D(0, 1, 0)), Vec<3, hcFloat>(Vec3D(0, 0, 1))));
	Matrix3x3 y;	y.loadRotationY(PI / 2);
	EXPECT_TRUE(near(y * Vec<3, hcFloat>(Vec3D(0, 0, 1)), Vec<3, hcFloat>(Vec3D(1, 0, 0))));

	Matrix3x3 axis;
	axis.rotateAroundAxis(Vec3D(0, 0, 5), 0.3);					// the axis need not be unit length
	Matrix3x3 rz;	rz.loadRotationZ(0.3);
	EXPECT_TRUE(near(axis, rz));

	Matrix3x3 general;
	general.rotateAroundAxis(Vec3D(1, 2, 3), 1.1);
	EXPECT_NEAR((MatrixNxN<3, hcFloat>(general).det()), 1.0, 1E-12);
	EXPECT_TRUE(near(general * Vec<3, hcFloat>(Vec3D(1, 2, 3)), Vec<3, hcFloat>(Vec3D(1, 2, 3)), 1E-12))
		<< "the axis is fixed";

	// Euler with theta = 0 is one rotation about z by -(phi + omega)
	Matrix3x3 e;	e.loadEulerTransform(0.3, 0.0, 0.4);
	Matrix3x3 r;	r.loadRotationZ(-0.7);
	EXPECT_TRUE(near(e, r));
	Matrix3x3 g;	g.loadEulerTransform(0.3, 1.2, -0.4);
	EXPECT_NEAR((MatrixNxN<3, hcFloat>(g).det()), 1.0, 1E-12);
	EXPECT_TRUE(near(g * g.transpose(), identity<Matrix<3, 3, hcFloat>>(), 1E-12));
}

TEST(hcMatrix, RotateAtoBMapsOneDirectionOntoAnother)
{
	Matrix4x4 m;
	m.rotateAtoB(Vec3D(1, 0, 0), Vec3D(0, 2, 0));
	EXPECT_TRUE(near(m * Vec<4, hcFloat>(Vec4D(1, 0, 0, 1)), Vec<4, hcFloat>(Vec4D(0, 1, 0, 1))));

	const Vec3D a(1, 2, 3), b(-2.0, 0.5, 1.0);
	m.rotateAtoB(a, b);
	const Vec<4, hcFloat> img = m * Vec<4, hcFloat>(Vec4D(a));
	const Vec3D bn = b * (a.length() / b.length());
	EXPECT_TRUE(near(img, Vec<4, hcFloat>(Vec4D(bn)), 1E-12));

	m.rotateAtoB(a, 3.0 * a);
	EXPECT_TRUE(near(m, identity<Matrix<4, 4, hcFloat>>()))	<< "parallel: the identity";

	m.rotateAtoB(Vec3D(0, 0, 1), Vec3D(0, 0, -1));				// antiparallel along an axis
	EXPECT_TRUE(near(m * Vec<4, hcFloat>(Vec4D(0, 0, 1, 1)), Vec<4, hcFloat>(Vec4D(0, 0, -1, 1)), 1E-12));
}

TEST(hcMatrix, RotateAtoBForAntiparallelVectorsOffTheAxes)
{
	// M3: for b = -a the half-turn was taken about the coordinate axis along which a is smallest —
	// z here — which is not perpendicular to a, so (1,1,1) went to (-1,-1,1). The axis is now a
	// crossed with that coordinate axis, perpendicular by construction.
	for (const Vec3D a : {Vec3D(1, 1, 1), Vec3D(0.2, -3.0, 1.5), Vec3D(5.0, 0.1, 0.1), Vec3D(0, 0, 2)})
	{
		Matrix4x4 m;
		m.rotateAtoB(a, -1.0 * a);
		EXPECT_TRUE(near(m * Vec<4, hcFloat>(Vec4D(a)), Vec<4, hcFloat>(Vec4D(-1.0 * a)), 1E-12))
			<< a[0] << " " << a[1] << " " << a[2];
		EXPECT_NEAR((MatrixNxN<4, hcFloat>(m).det()), 1.0, 1E-12)	<< "a rotation, not a reflection";
	}
}

TEST(hcMatrix, Matrix5x5PlaneRotations)
{
	// each turns one plane of 4D space and fixes the other axes and the homogeneous one; the six do
	// not share one orientation, which is pinned here
	const auto e = [](uint i) { Vec<5, hcFloat> v; v(i) = 1; return v; };
	const struct { void (Matrix5x5::*rot)(double); uint from, to; double sign; } planes[] = {
		{&Matrix5x5::rotateXY<double>, 0, 1, -1},
		{&Matrix5x5::rotateXZ<double>, 0, 2, +1},
		{&Matrix5x5::rotateYZ<double>, 1, 2, -1},
		{&Matrix5x5::rotateXW<double>, 0, 3, -1},
		{&Matrix5x5::rotateYW<double>, 1, 3, +1},
		{&Matrix5x5::rotateZW<double>, 2, 3, +1},
	};
	for (const auto &p : planes)
	{
		Matrix5x5 m = identity<Matrix5x5>();
		(m.*p.rot)(PI / 2);
		Vec<5, hcFloat> expected = e(p.to);
		expected *= p.sign;
		EXPECT_TRUE(near(m * e(p.from), expected, 1E-12))	<< p.from << " -> " << p.to;
		EXPECT_TRUE(near(m * e(4), e(4)))					<< "the homogeneous axis is fixed";
		EXPECT_NEAR((MatrixNxN<5, hcFloat>(m).det()), 1.0, 1E-12);
	}
}

TEST(hcMatrix, RotatePlaneTurnsOneAxisTowardsAnother)
{
	// in any dimension and any plane: axis a onto axis b by a quarter turn, b onto -a, every other axis fixed
	const auto e = [](uint i) { Vec<6, hcFloat> v; v(i) = 1; return v; };
	for (uint a = 0; a < 6; ++a)
		for (uint b = 0; b < 6; ++b)
		{
			if (a == b)
				continue;
			MatrixNxN<6, hcFloat> m = identity<MatrixNxN<6, hcFloat>>();
			m.rotatePlane(a, b, PI / 2);
			Vec<6, hcFloat> minusA = e(a);
			minusA *= -1;
			EXPECT_TRUE(near(m * e(a), e(b)))													<< a << " -> " << b;
			EXPECT_TRUE(near(m * e(b), minusA))												<< a << " -> " << b;
			for (uint k = 0; k < 6; ++k)
				if (k != a && k != b)
					EXPECT_TRUE(near(m * e(k), e(k)))											<< "axis " << k << " fixed";
			EXPECT_NEAR(m.det(), 1.0, tol);
		}
}

TEST(hcMatrix, RotatePlaneIsWhatTheNamed5x5RotationsAre)
{
	// premultiplied, as they are: rotateZW turns z towards w, rotateXY turns y towards x
	Matrix5x5 named = identity<Matrix5x5>();
	named.rotateXY(0.3);
	named.rotateZW(0.7);
	named.rotateXY(-1.1);
	MatrixNxN<5, hcFloat> generic = identity<MatrixNxN<5, hcFloat>>();
	generic.rotatePlane(1, 0, 0.3);
	generic.rotatePlane(2, 3, 0.7);
	generic.rotatePlane(1, 0, -1.1);
	EXPECT_TRUE(near(generic, MatrixNxN<5, hcFloat>(named), 1E-15));
}

TEST(hcMatrix, RotatePlaneRefusesAPlaneThatDoesNotExist)
{
	for (const auto &[a, b] : {std::pair<uint, uint>{2, 2}, {0, 6}, {6, 1}})
	{
		MatrixNxN<6, hcFloat> m = identity<MatrixNxN<6, hcFloat>>();
		testing::internal::CaptureStdout();
		m.rotatePlane(a, b, 1.0);
		EXPECT_NE(testing::internal::GetCapturedStdout().find("does not exist"), std::string::npos)	<< a << ", " << b;
		EXPECT_TRUE(near(m, identity<MatrixNxN<6, hcFloat>>()));
	}
}

//____frames_____________________________________________________________________________

TEST(hcMatrix, TransformFromAFrame)
{
	Matrix4x4 m;
	m.loadTFMatrix(Vec3D(0, 1, 0), Vec3D(-1, 0, 0), Vec3D(0, 0, 1), Vec3D(5, 6, 7));
	EXPECT_TRUE(near(m, Matrix<4, 4, hcFloat>(mat<4, 4>({0, -1, 0, 5,
	                                                     1,  0, 0, 6,
	                                                     0,  0, 1, 7,
	                                                     0,  0, 0, 1}))));
}

TEST(hcMatrix, SphericalBasisMatricesAreEachOthersTranspose)
{
	const Vec3D pos(0.3, -1.2, 0.8);
	Matrix3x3 toCart, toSpher;
	toCart.convertSphericalToCartesian(pos);
	toSpher.convertCartesianToSpherical(pos);
	EXPECT_TRUE(near(toCart.transpose(), Matrix<3, 3, hcFloat>(toSpher)));
	EXPECT_TRUE(near(toCart * toSpher, identity<MatrixNxN<3, hcFloat>>(), 1E-12));

	// on the x axis the columns are e_r = x, e_theta = -z, e_phi = y
	Matrix3x3 onX;
	onX.convertSphericalToCartesian(Vec3D(2, 0, 0));
	EXPECT_TRUE(near(onX, Matrix<3, 3, hcFloat>(mat<3, 3>({1, 0, 0,
	                                                       0, 0, 1,
	                                                       0, -1, 0})), 1E-12));
}

TEST(hcMatrix, ScaleRotateTranslate)
{
	Matrix4x4 m;
	m.scaleRotTrans(Vec3D(2, 3, 4), hcQuaternion(0, 0, 0, 1), Vec3D(5, 6, 7));	// the identity rotation
	EXPECT_TRUE(near(m, Matrix<4, 4, hcFloat>(mat<4, 4>({2, 0, 0, 5,
	                                                     0, 3, 0, 6,
	                                                     0, 0, 4, 7,
	                                                     0, 0, 0, 1}))));
}

//____printing___________________________________________________________________________

TEST(hcMatrix, DumpsPrintTheEntries)
{
	testing::internal::CaptureStdout();
	mat<2, 2>({1, 2, 3, 4}).dump();
	const std::string out = testing::internal::GetCapturedStdout();
	EXPECT_NE(out.find("(2 x 2)"), std::string::npos)	<< out;
	EXPECT_NE(out.find("3.000000E+00\t4.000000E+00\t\n"), std::string::npos)	<< out;

	// subdump prints four columns at a time — a width that divides by four, since M2 (open) reads
	// past the array otherwise
	testing::internal::CaptureStdout();
	mat<2, 4>({1, 2, 3, 4, 5, 6, 7, 8}).subdump();
	const std::string sub = testing::internal::GetCapturedStdout();
	EXPECT_NE(sub.find("5.000000E+00\t6.000000E+00\t7.000000E+00\t8.000000E+00\t\n"), std::string::npos)	<< sub;
}

//____M8: the column constructors________________________________________________________

namespace {

// Constructs into storage filled with a pattern, so that entries a constructor leaves unset are
// visible rather than luck-of-the-stack.
template<class T, class... A>
T constructedInDirtiedStorage(const A &...args)
{
	alignas(T) unsigned char storage[sizeof(T)];
	std::memset(storage, 0xA5, sizeof(storage));
	T *p = new (static_cast<void *>(storage)) T(args...);
	T copy = *p;
	p->~T();
	return copy;
}

}	// namespace

TEST(hcMatrix, TheColumnConstructorsZeroFurtherColumns)
{
	// M8: Matrix(v1, v2, v3) on a 3x4 matrix wrote three columns and left the fourth as it found it —
	// visible here, where it finds a pattern. The entries are zero-initialised now, as the default
	// constructor's always were.
	const Vec<3, double> a = Vec3D(1, 2, 3);
	const auto m = constructedInDirtiedStorage<Matrix<3, 4, double>>(a, a, a);
	EXPECT_EQ(m.getElement(1, 2), 2.0);
	EXPECT_EQ(m.getElement(1, 3), 0.0)	<< "was the pattern";
}

TEST(hcMatrix, ScalarOperatorsTakeAnyArithmeticType)
{
	const Matrix<2, 2, double> a = mat<2, 2>({1, 2, 3, 4});
	EXPECT_TRUE(near(a * 2, mat<2, 2>({2, 4, 6, 8})))		<< "an int was ambiguous between float, double and long double";
	EXPECT_TRUE(near(3u * a, mat<2, 2>({3, 6, 9, 12})));
	EXPECT_TRUE(near(a / 2.0L, mat<2, 2>({0.5, 1, 1.5, 2})))	<< "declared before, and defined nowhere (M7)";
}

TEST(hcMatrix, Matrix4x4ScalezTakesADouble)
{
	// M10: scalez was instantiated for float only, so this did not link
	Matrix4x4 m = identity<Matrix4x4>();
	m.scalez(3.0);
	EXPECT_EQ(m.getElement(2, 2), 3.0);
}

//____second round: what the refactoring added or could have moved_______________________

TEST(hcMatrix, AConstMatrixCanBeReadTransposedAndApplied)
{
	const Matrix<2, 3, double> m = mat<2, 3>({1, 2, 3, 4, 5, 6});
	EXPECT_EQ(m(1, 2), 6.0)	<< "the const accessor";
	EXPECT_TRUE(near(m.transpose(), mat<3, 2>({1, 4, 2, 5, 3, 6})));
	EXPECT_TRUE(near(m * Vec<3, double>(Vec3D(1, 0, -1)), Vec<2, double>(Vec2D(-2, -2))));
	const MatrixNxN<2, double> sq2 = sq<2>({1, 2, 3, 4});
	EXPECT_DOUBLE_EQ(sq2.det(), -2.0);
}

TEST(hcMatrix, ABytewiseCopyIsACopy)
{
	// what cudaMemcpy and a binary read do — defined now that the type is trivially copyable
	Matrix4x4 a = identity<Matrix4x4>();
	a.rotatez(0.3);
	a.translate(1.0, 2.0, 3.0);
	Matrix4x4 b;
	std::memcpy(static_cast<void *>(&b), static_cast<const void *>(&a), sizeof(Matrix4x4));
	EXPECT_TRUE(near(b, a, 0.0));
}

TEST(hcMatrix, TheInverseOfARigidTransformUndoesIt)
{
	Matrix4x4 tf = identity<Matrix4x4>();
	tf.rotatex(0.4);
	tf.rotatez(-1.1);
	tf.translate(2.0, -1.0, 0.5);
	Matrix4x4 inv(tf);
	ASSERT_EQ(inv.invert(), 1);
	EXPECT_TRUE(near(inv * tf, identity<MatrixNxN<4, hcFloat>>(), 1E-12));

	const Vec<4, hcFloat> p = Vec4D(Vec3D(0.3, 0.7, -0.2));
	EXPECT_TRUE(near(inv * (tf * p), p, 1E-12));
}

TEST(hcMatrix, TheScalarTemplatesKeepTheOldConversions)
{
	// a float matrix times a double scalar converts the scalar to float, as operator*=(T) always did
	Matrix<2, 2, float> f = mat<2, 2, float>({1, 2, 3, 4});
	const Matrix<2, 2, float> g = f * 0.1;
	EXPECT_FLOAT_EQ(g[3], 4.0f * static_cast<float>(0.1));
}

static_assert(std::is_same_v<decltype(std::declval<const Matrix<2, 2, double> &>()(0, 0)), double>,
              "the const accessor answers by value");
static_assert(std::is_same_v<decltype(std::declval<Matrix<2, 2, double> &>()(0, 0)), double &>,
              "the other one by reference");

//____the contract_______________________________________________________________________

// the layout: nothing but the entries
static_assert(sizeof(Matrix<3, 4, float>) == 12 * sizeof(float));
static_assert(sizeof(Matrix4x4) == 16 * sizeof(hcFloat));
static_assert(std::is_standard_layout_v<Matrix4x4>);

// rule of zero: trivially copyable, so cudaMemcpy and a binary read are copies
static_assert(std::is_trivially_copyable_v<Matrix<3, 4, double>>);
static_assert(std::is_trivially_copyable_v<MatrixNxN<3, float>>);
static_assert(std::is_trivially_copyable_v<Matrix2x2>);
static_assert(std::is_trivially_copyable_v<Matrix3x3>);
static_assert(std::is_trivially_copyable_v<Matrix4x4>);
static_assert(std::is_trivially_copyable_v<Matrix5x5>);
static_assert(std::is_nothrow_move_constructible_v<Matrix4x4>);

// constexpr: the zero matrix and the conversions
static_assert(Matrix<2, 2, double>().content[3] == 0.0);
static_assert(Matrix<2, 2, float>(Matrix<2, 2, double>()).content[0] == 0.0f);
static_assert(Matrix3x3(Vec<3, double>(Vec3D(1, 2, 3)), Vec<3, double>(), Vec<3, double>()).content[3] == 2.0);

// the conversions from a square matrix of any element type are implicit on purpose: operator*
// of two square matrices returns MatrixNxN, and `Matrix4x4 m = a * b;` needs this
static_assert(std::is_convertible_v<MatrixNxN<4, float>, Matrix4x4>);
static_assert(std::is_convertible_v<MatrixNxN<3, hcFloat>, Matrix3x3>);
