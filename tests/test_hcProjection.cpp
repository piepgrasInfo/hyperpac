// Characterization tests for engine/hcProjection — the projection matrices every camera renders through:
// perspective frusta in 3D and 4D, the orthographic box, the sphere's stereographic projection. Written before
// the refactoring, against the code as it was (refactor/units/engine/hcProjection/plan.md). Where that
// behaviour was a bug, the test describes the correct behaviour and names the bug's id (PR1–PR5, the plan and
// refactor/BUGS.md): all fixed, with the stereographic projection's tangent point. The static_asserts pin
// the value-type contract.
//
// The matrices are compared with the OpenGL formulas (glFrustum, glOrtho), row by row: entry (i, j) is row i,
// column j, and a point is a column vector. The default constructors read the window state's aspect ratio
// (windowState(), engine/hcWindowState.h), which the fixture sets and restores.

#include <gtest/gtest.h>

#include "engine/hcProjection.h"
#include "engine/hcWindowState.h"
#include "engine/hcConstants.h"
#include "engine/math/hcMatrix.h"
#include "engine/math/hcVec.h"

#include <array>
#include <cmath>
#include <initializer_list>
#include <type_traits>

namespace {

constexpr float tolerance = 1e-6f;

// a matrix times the column vector (x, y, z, 1), divided by the result's last entry
template<uint n>
std::array<double, n - 1> projectPoint(const MatrixNxN<n, float> &m, const std::array<double, n - 1> &point)
{
	std::array<double, n> hom{};
	for (uint i = 0; i < n; ++i)
	{
		double sum = m(i, n - 1);
		for (uint j = 0; j + 1 < n; ++j)
			sum += m(i, j) * point[j];
		hom[i] = sum;
	}
	std::array<double, n - 1> out{};
	for (uint i = 0; i + 1 < n; ++i)
		out[i] = hom[i] / hom[n - 1];
	return out;
}

// every entry of a matrix
template<uint n>
void expectMatrix(const MatrixNxN<n, float> &m, const std::array<float, n * n> &expected)
{
	for (uint i = 0; i < n; ++i)
		for (uint j = 0; j < n; ++j)
			EXPECT_NEAR(m(i, j), expected[i * n + j], tolerance) << "entry (" << i << ", " << j << ")";
}

// the frustum's width and height at its near plane
float width(const hcPerspectiveProjection3D &p)		{ return p.planes[1] - p.planes[0]; }
float height(const hcPerspectiveProjection3D &p)	{ return p.planes[3] - p.planes[2]; }

const float degree = static_cast<float>(PI / 180.0);

// sets the global aspect ratio the default constructors and changeFOV read, and restores it
class hcProjectionAspect : public ::testing::Test
{
protected:
	float saved = windowState().aspectRatio;
	void TearDown() override { windowState().aspectRatio = saved; }
};

}	// namespace

//------------------------------------------------------------------------------------------------------------
// the contract: projections are values of floats — copied byte for byte, exactly (PR2)

static_assert(std::is_trivially_copyable_v<hcProjection<3>>);
static_assert(std::is_trivially_copyable_v<hcPerspectiveProjection3D>);
static_assert(std::is_trivially_copyable_v<hcPerspectiveProjection4D>);
static_assert(std::is_trivially_copyable_v<hcPerspectiveProjection5D>);
static_assert(!std::is_default_constructible_v<hcPerspectiveProjection5D>, "a 5D frustum needs its planes");
static_assert(std::is_trivially_copyable_v<hcOrthographicProjection3D>);
static_assert(std::is_trivially_copyable_v<hcProjectionStereo>);
static_assert(!std::is_default_constructible_v<hcOrthographicProjection3D>, "a box needs its planes");
static_assert(std::is_default_constructible_v<hcProjectionStereo>, "the Delaunay triangulation init()s one later");

//------------------------------------------------------------------------------------------------------------
// hcProjection<dim>

TEST(hcProjection, ADefaultProjectionIsZero)
{
	const hcProjection<3> p;
	for (uint i = 0; i < 4; ++i)
		for (uint j = 0; j < 4; ++j)
			EXPECT_EQ(p(i, j), 0.0f);
	for (uint i = 0; i < 6; ++i)
		EXPECT_EQ(p.planes[i], 0.0f);
}

//------------------------------------------------------------------------------------------------------------
// hcPerspectiveProjection3D

TEST(hcPerspectiveProjection3D, TheMatrixIsOpenGLsFrustum)
{
	// near 1, far 10, left -1, right 3, bottom -1, top 1: glFrustum(l, r, b, t, n, f)
	const hcPerspectiveProjection3D p(1, 10, -1, 3, -1, 1);
	expectMatrix<4>(p, {0.5f, 0,  0.5f,         0,
	                    0,    1,  0,            0,
	                    0,    0, -11.0f / 9, -20.0f / 9,
	                    0,    0, -1,            0});
	EXPECT_EQ(p.near, 1.0f);
	EXPECT_EQ(p.far, 10.0f);
	EXPECT_EQ(p.left, -1.0f);
	EXPECT_EQ(p.right, 3.0f);
	EXPECT_EQ(p.bottom, -1.0f);
	EXPECT_EQ(p.top, 1.0f);
	EXPECT_NEAR(p.fov, 2 * std::atan(2.0f), tolerance)	<< "horizontal: half the width over near";
}

TEST(hcPerspectiveProjection3D, TheNearPlanesCornersMapToTheClipCubesCorners)
{
	const hcPerspectiveProjection3D p(0.5f, 20, -2, 2, -1, 1);
	const auto corner = projectPoint<4>(p, {2, 1, -0.5});			// right, top, on the near plane (-z ahead)
	EXPECT_NEAR(corner[0], 1.0, 1e-6);
	EXPECT_NEAR(corner[1], 1.0, 1e-6);
	EXPECT_NEAR(corner[2], -1.0, 1e-6);
	const auto farCentre = projectPoint<4>(p, {0, 0, -20});
	EXPECT_NEAR(farCentre[2], 1.0, 1e-5);
}

TEST_F(hcProjectionAspect, TheDefaultFrustumFollowsTheAspectRatio)
{
	windowState().aspectRatio = 2.0f;
	const hcPerspectiveProjection3D p;
	EXPECT_NEAR(p.left, -0.2f, tolerance);
	EXPECT_NEAR(p.right, 0.2f, tolerance);
	EXPECT_NEAR(p.bottom, -0.1f, tolerance);
	EXPECT_NEAR(p.top, 0.1f, tolerance);
	EXPECT_NEAR(p.near, 0.1f, tolerance);
	EXPECT_NEAR(p.far, 100000.0f, 1e-2f);

	windowState().aspectRatio = 0.0f;
	const hcPerspectiveProjection3D unset;
	EXPECT_NEAR(unset.right, 0.1f * 4 / 3, tolerance)		<< "no aspect ratio yet: 4/3 assumed";
}

TEST_F(hcProjectionAspect, ChangingTheFieldOfViewOfASquareFrustumSetsIt)
{
	windowState().aspectRatio = 1.0f;
	hcPerspectiveProjection3D p;
	EXPECT_NEAR(p.fov, 90 * degree, 1e-6f);
	p.changeFOV(1.0f);
	EXPECT_NEAR(p.fov, 1.0f, 1e-5f);
	EXPECT_NEAR(width(p), height(p), 1e-6f);
	p.changeFOV(0.001f);
	EXPECT_NEAR(p.fov, 5 * degree, 1e-6f)				<< "at least 5 degrees";
	p.changeFOV(3.0f);
	EXPECT_NEAR(p.fov, 160 * degree, 1e-5f)				<< "at most 160 degrees";
}

TEST_F(hcProjectionAspect, ChangingTheFieldOfViewOfAWideFrustumSetsIt)
{
	// PR1: the width change was multiplied by the aspect ratio: it overshot, and turned the frustum inside out
	windowState().aspectRatio = 16.0f / 9;
	hcPerspectiveProjection3D p;
	p.changeFOV(0.001f);
	EXPECT_NEAR(p.fov, 5 * degree, 1e-6f);
	EXPECT_GT(width(p), 0.0f);
	EXPECT_GT(height(p), 0.0f);
	EXPECT_NEAR(width(p) / height(p), 16.0f / 9, 1e-4f)	<< "the frustum keeps its shape";
	p.changeFOV(1.0f);
	EXPECT_NEAR(p.fov, 1.0f, 1e-6f);
	p.changeFOV(p.fov + 0.02f);
	EXPECT_NEAR(p.fov, 1.02f, 1e-6f)					<< "a mouse-wheel step";
}

TEST(hcPerspectiveProjection3D, ACopyOfAFrustumIsTheFrustum)
{
	const hcPerspectiveProjection3D p(1, 10, -1, 3, -1, 1);
	const hcPerspectiveProjection3D copy(p);
	hcPerspectiveProjection3D assigned(2, 5, -1, 1, -1, 1);
	assigned = p;
	for (const hcPerspectiveProjection3D *q : std::initializer_list<const hcPerspectiveProjection3D *>{&copy, &assigned})
	{
		for (uint i = 0; i < 16; ++i)
			EXPECT_EQ(q->content[i], p.content[i]);
		EXPECT_EQ(q->right, 3.0f);
	}
}

TEST(hcPerspectiveProjection3D, ACopyIsExact)
{
	// PR2: the copy recomputed the matrix from the planes, the assignment left fov behind
	hcPerspectiveProjection3D p(1, 10, -1, 1, -1, 1);
	p.loadIdentity();
	const hcPerspectiveProjection3D copy(p);
	EXPECT_EQ(copy(0, 0), 1.0f);
	EXPECT_EQ(copy(3, 2), 0.0f);

	const hcPerspectiveProjection3D wide(1, 10, -3, 3, -1, 1);
	hcPerspectiveProjection3D assigned(1, 10, -1, 1, -1, 1);
	assigned = wide;
	EXPECT_EQ(assigned.fov, wide.fov);
}

//------------------------------------------------------------------------------------------------------------
// hcPerspectiveProjection4D

TEST(hcPerspectiveProjection4D, TheMatrixIsAFrustumAlongTheFourthAxis)
{
	// the identity projection's planes (identityCamera4D(), engine/hcCamera.cpp): x, y, z in -1 … 1, the fourth axis from ana 1 to kata 2
	const hcPerspectiveProjection4D p(-1, 1, -1, 1, -1, 1, 1, 2);
	expectMatrix<5>(p, {1, 0, 0,  0,  0,
	                    0, 1, 0,  0,  0,
	                    0, 0, 1,  0,  0,
	                    0, 0, 0, -3, -4,
	                    0, 0, 0, -1,  0});
	EXPECT_EQ(p.ana, 1.0f);
	EXPECT_EQ(p.kata, 2.0f);
	EXPECT_NEAR(p.fov, 90 * degree, 1e-6f);
}

TEST_F(hcProjectionAspect, TheDefault4DFrustumFollowsTheAspectRatio)
{
	windowState().aspectRatio = 1.5f;
	const hcPerspectiveProjection4D p;
	EXPECT_NEAR(p.right, 0.15f, tolerance);
	EXPECT_NEAR(p.top, 0.1f, tolerance);
	EXPECT_NEAR(p.far, 11000.0f, 1e-2f);
	EXPECT_NEAR(p.ana, -0.1f, tolerance);
	EXPECT_NEAR(p.kata, 0.1f, tolerance);
}

TEST(hcPerspectiveProjection4D, ChangingTheFieldOfViewSetsIt)
{
	// PR3: changeFOV changed the named members, which update() then overwrote from the planes
	hcPerspectiveProjection4D p(-1, 1, -1, 1, -1, 1, 1, 2);
	p.changeFOV(1.0f);
	EXPECT_NEAR(p.fov, 1.0f, 1e-6f);
}

TEST(hcPerspectiveProjection4D, ACopyOfTheIdentityIsTheIdentity)
{
	// PR2: the copy recomputed the matrix from the planes (identityCamera4D(), engine/hcCamera.cpp)
	hcPerspectiveProjection4D identity(-1, 1, -1, 1, -1, 1, 1, 2);
	identity.loadIdentity();
	hcPerspectiveProjection4D assigned;
	assigned = identity;
	const hcPerspectiveProjection4D copy(identity);
	for (const hcPerspectiveProjection4D *q : std::initializer_list<const hcPerspectiveProjection4D *>{&assigned, &copy})
		for (uint i = 0; i < 5; ++i)
			for (uint j = 0; j < 5; ++j)
				EXPECT_EQ((*q)(i, j), i == j ? 1.0f : 0.0f)	<< "(" << i << ", " << j << ")";
}

//------------------------------------------------------------------------------------------------------------
// hcPerspectiveProjection5D

TEST(hcPerspectiveProjection5D, TheMatrixIsAFrustumAlongTheFifthAxis)
{
	// the 4D identity projection's planes, one range more: x, y, z, w in -1 … 1, the fifth axis from 1 to 2
	const hcPerspectiveProjection5D p(-1, 1, -1, 1, -1, 1, -1, 1, 1, 2);
	expectMatrix<6>(p, {1, 0, 0, 0,  0,  0,
	                    0, 1, 0, 0,  0,  0,
	                    0, 0, 1, 0,  0,  0,
	                    0, 0, 0, 1,  0,  0,
	                    0, 0, 0, 0, -3, -4,
	                    0, 0, 0, 0, -1,  0});
	EXPECT_EQ(p.ana, -1.0f);
	EXPECT_EQ(p.qNear, 1.0f);
	EXPECT_EQ(p.qFar, 2.0f);
	EXPECT_NEAR(p.fov, 90 * degree, 1e-6f);
}

TEST(hcPerspectiveProjection5D, AnOffCentreFrustumShiftsByTheDepth)
{
	// each bounded range's scale 2 qNear / width and its centre's shift, in the depth column, as in 4D
	const hcPerspectiveProjection5D p(0, 2, -1, 3, -2, 0, 1, 2, 0.5f, 10);
	const float expected[4][2] = {{2 * 0.5f / 4, 2.0f / 4}, {2 * 0.5f / 2, -2.0f / 2},	// x from -1 to 3, y from -2 to 0,
	                              {2 * 0.5f / 2, 2.0f / 2}, {2 * 0.5f / 1, 3.0f / 1}};	// z from 0 to 2, w from 1 to 2
	for (uint k = 0; k < 4; ++k)
	{
		EXPECT_NEAR(p(k, k), expected[k][0], tolerance)										<< "row " << k;
		EXPECT_NEAR(p(k, 4), expected[k][1], tolerance)										<< "row " << k;
	}
	EXPECT_NEAR(p(4, 4), -10.5f / 9.5f, tolerance);
	EXPECT_NEAR(p(4, 5), -10.0f / 9.5f, tolerance);
}

//------------------------------------------------------------------------------------------------------------
// hcOrthographicProjection3D

TEST(hcOrthographicProjection3D, TheMatrixIsOpenGLsBox)
{
	// PR4: the constructor was defined (left, right, bottom, top, near, far), declared (near, far, left, …)
	// near 1, far 10, left -2, right 2, bottom -1, top 3, as declared
	const hcOrthographicProjection3D p(1, 10, -2, 2, -1, 3);
	expectMatrix<4>(p, {0.5f, 0,     0,           0,
	                    0,    0.5f,  0,          -0.5f,
	                    0,    0,    -2.0f / 9, -11.0f / 9,
	                    0,    0,     0,           1});
	EXPECT_EQ(p.near, 1.0f);
	EXPECT_EQ(p.left, -2.0f);
}

//------------------------------------------------------------------------------------------------------------
// hcProjectionStereo

TEST(hcProjectionStereo, ADefaultProjectionIsZeroUntilInitialised)
{
	hcProjectionStereo p;
	for (uint i = 0; i < 16; ++i)
		EXPECT_EQ(p.content[i], 0.0f);
	EXPECT_EQ(p.sphereRadius, 0.0);
	p.init(Vec2D(0.0, 0.0), Vec3D(0.0, 0.0, 0.0), 1.0);
	Vec2D out;
	p.project(Vec3D(1.0, 0.0, 0.0), out);
	EXPECT_NEAR(std::hypot(out[0], out[1]), 2.0, 1e-6)		<< "the equator, a quarter round";
}

TEST(hcProjectionStereo, TheTangentPointIsTheOrigin)
{
	// the unit sphere at the origin, touched at the north pole (theta 0), projected from the south pole
	const hcProjectionStereo p(Vec2D(0.0, 0.0), Vec3D(0.0, 0.0, 0.0), 1.0);
	hcProjectionStereo q(p);
	Vec2D out;
	q.project(Vec3D(0.0, 0.0, 1.0), out);
	EXPECT_NEAR(out[0], 0.0, 1e-6);
	EXPECT_NEAR(out[1], 0.0, 1e-6);
}

TEST(hcProjectionStereo, APointAtPolarAngleThetaLandsAtTwiceTheTangentOfHalfIt)
{
	hcProjectionStereo p(Vec2D(0.0, 0.0), Vec3D(0.0, 0.0, 0.0), 1.0);
	for (double theta : {0.3, PI / 2, 2.0})
		for (double phi : {0.0, 1.0, 4.0})
		{
			const Vec3D point(std::sin(theta) * std::cos(phi), std::sin(theta) * std::sin(phi), std::cos(theta));
			Vec2D out;
			p.project(point, out);
			EXPECT_NEAR(std::hypot(out[0], out[1]), 2 * std::tan(theta / 2), 1e-5)
				<< "theta " << theta << ", phi " << phi;
		}
}

TEST(hcProjectionStereo, AnotherTangentPointIsTheOriginToo)
{
	hcProjectionStereo p(Vec2D(1.0, 2.0), Vec3D(0.0, 0.0, 0.0), 2.0);
	const Vec3D tangent = Vec3D(2.0, 1.0, 2.0).convCoordSpher2Cart();
	Vec2D out;
	p.project(tangent, out);
	EXPECT_NEAR(out[0], 0.0, 1e-5);
	EXPECT_NEAR(out[1], 0.0, 1e-5);
}

TEST(hcProjectionStereo, ASphereAwayFromTheOriginProjectsFromItsAntipode)
{
	// PR5: the projection's centre was centre - tangent point, the antipode only for a sphere at the origin
	const Vec3D centre(1.0, -2.0, 0.5);
	const double radius = 2.0;
	hcProjectionStereo p(Vec2D(0.7, 1.2), centre, radius);
	Vec3D tangent = Vec3D(radius, 0.7, 1.2).convCoordSpher2Cart();
	tangent += centre;

	Vec2D out;
	p.project(tangent, out);
	EXPECT_NEAR(out[0], 0.0, 1e-5);
	EXPECT_NEAR(out[1], 0.0, 1e-5);

	// a point theta away from the tangent point, along a great circle through it
	const double n[3] = {(tangent[0] - centre[0]) / radius, (tangent[1] - centre[1]) / radius, (tangent[2] - centre[2]) / radius};
	double a[3] = {n[1], -n[0], 0.0};						// n x (0, 0, 1)
	const double norm = std::hypot(a[0], a[1]);
	a[0] /= norm;
	a[1] /= norm;
	for (double theta : {0.5, 1.5})
	{
		const Vec3D point(centre[0] + radius * (std::cos(theta) * n[0] + std::sin(theta) * a[0]),
		                  centre[1] + radius * (std::cos(theta) * n[1] + std::sin(theta) * a[1]),
		                  centre[2] + radius * (std::cos(theta) * n[2] + std::sin(theta) * a[2]));
		p.project(point, out);
		EXPECT_NEAR(std::hypot(out[0], out[1]), 2 * radius * std::tan(theta / 2), 1e-4)	<< "theta " << theta;
	}
}

TEST(hcProjectionStereo, TheTangentPointIsKept)
{
	// found while documenting: init() computed the tangent point and kept it only locally
	const Vec3D centre(1.0, -2.0, 0.5);
	const hcProjectionStereo p(Vec2D(0.7, 1.2), centre, 2.0);
	Vec3D expected = Vec3D(2.0, 0.7, 1.2).convCoordSpher2Cart();
	expected += centre;
	for (uint i = 0; i < 3; ++i)
		EXPECT_NEAR(p.tangentPoint[i], expected[i], 1e-12);
	EXPECT_EQ(p.sphereRadius, 2.0);
	EXPECT_EQ(p.sphereCenter[1], -2.0);
}
