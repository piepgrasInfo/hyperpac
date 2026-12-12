// Tests for engine/hcDFragment5D — 5D fragments, the penteract (the five-dimensional hypercube) and its projection
// into 4D, which hcDProjected4DObject projects into 3D in turn: the chain scene 1 shows next to the tesseract.
//
// The 5D and 4D fragments make no GL objects, but createFragmentByArrayTF() checks the GL error state, and the last
// link of the chain uploads a 3D fragment: the tests run in a context without a display
// (tests/support/headlessGL.h), and are skipped where there is none.

#include "tests/support/headlessGL.h"	// first: GLEW before GL

#include <gtest/gtest.h>

#include "engine/hcDFragment5D.h"
#include "engine/hcDFragment3D.h"
#include "engine/hcDObjectND.h"
#include "engine/hcTools.h"
#include "engine/hcConstants.h"
#include "engine/math/hcMatrix.h"

#include <bit>
#include <cmath>
#include <cstdio>
#include <string>
#include <type_traits>
#include <utility>
#include <vector>

namespace {

float coordinate(uint corner, uint axis)
{
	return ((corner >> axis) & 1u) ? 0.5f : -0.5f;
}

std::vector<uint> indicesOf(const hcDFragmentND<5, 8> &frag)
{
	return {frag.ibo_frag_data, frag.ibo_frag_data + frag.numIndices};
}

template<uint dim, uint vboDim>
uint colourOf(const hcDFragmentND<dim, vboDim> &frag, uint i)
{
	return std::bit_cast<uint>(frag.vbo_frag_data[i][vboDim - 1]);
}

// the projection of scene 1's penteract: x, y, z, w within -1 … 1, the depth along q from 1 to 100
hcPerspectiveProjection5D alongQ()
{
	return {-1, 1, -1, 1, -1, 1, -1, 1, 1, 100};
}

// where that projection puts a coordinate c of a point at depth q: c · 1 / (-(101 q + 200) / 99)
float projected(float c, float q)
{
	return static_cast<float>(-99.0 * c / (101.0 * q + 200.0));
}

template<class F>
std::string printedBy(const F &print)
{
	testing::internal::CaptureStdout();
	print();
	std::fflush(stdout);
	return testing::internal::GetCapturedStdout();
}

class hcDFragment5D_ : public HeadlessGL {};

}	// namespace

//------------------------------------------------------------------------------------------------------------
// the penteract

TEST_F(hcDFragment5D_, ThePenteractIsTheUnitFiveCube)
{
	const CubeSimple5D penteract(1.0);

	ASSERT_EQ(penteract.numVertices, 32u);
	for (uint i = 0; i < 32; ++i)
	{
		for (uint k = 0; k < 5; ++k)
			EXPECT_EQ(penteract.vbo_frag_data[i][k], coordinate(i, k))								<< "corner " << i << ", axis " << k;
		// red, green, blue for the first three axes' upper end; a third darker for each of the fourth's and fifth's
		const auto level = static_cast<unsigned char>(255 - 85 * (((i >> 3) & 1u) + ((i >> 4) & 1u)));
		const auto at = [level](bool upper) { return upper ? level : static_cast<unsigned char>(0); };
		EXPECT_EQ(colourOf(penteract, i), char2RGBA8(at(i & 1u), at(i & 2u), at(i & 4u), 30))		<< "corner " << i;
	}

	Vec<5, hcFloat> *cubeVertices = nullptr;
	uint *cubeIndices = nullptr;
	uint numVert = 0, numInd = 0;
	createSimpleNCube_new<5>(&cubeVertices, &cubeIndices, numVert, numInd);
	EXPECT_EQ(indicesOf(penteract), (std::vector<uint>(cubeIndices, cubeIndices + numInd)));
	EXPECT_EQ(penteract.numIndices, 480u)														<< "3 indices, 10 pairs of axes, 16 even corners";
	delete [] cubeVertices;
	delete [] cubeIndices;

	EXPECT_FALSE(penteract.drawOptions.backfaceCulling);
	EXPECT_FALSE(penteract.drawOptions.depthTest);
	EXPECT_FALSE(penteract.drawOptions.useTexColor);
	EXPECT_EQ(penteract.vao, 0u)																	<< "5D is projected, not uploaded";
}

TEST_F(hcDFragment5D_, ThePenteractsSideScalesEveryEntryOfItsTransformation)
{
	const CubeSimple5D penteract(2.0);
	for (uint i = 0; i < 6; ++i)
		for (uint j = 0; j < 6; ++j)
			EXPECT_EQ(penteract.TFfrag(i, j), i == j ? 2.0f : 0.0f)								<< "(" << i << ", " << j << ")";

	const std::string printed = printedBy([&penteract] { penteract.dump(); });
	EXPECT_EQ(printed.substr(0, printed.find('\n')), "Dumping CubeSimple5D: side 2.000000E+00");
}

//------------------------------------------------------------------------------------------------------------
// its projection into 4D

TEST_F(hcDFragment5D_, EveryCornerProjectsAlongTheFifthAxis)
{
	const CubeSimple5D penteract(1.0);
	const hcDProjected5DObject shadow(penteract, alongQ());

	ASSERT_EQ(shadow.numVertices, 32u);
	for (uint i = 0; i < 32; ++i)
	{
		const float q = coordinate(i, 4);
		for (uint k = 0; k < 4; ++k)
			EXPECT_NEAR(shadow.vbo_frag_data[i][k], projected(coordinate(i, k), q), 1e-6f)			<< "corner " << i << ", axis " << k;
		EXPECT_EQ(colourOf(shadow, i), colourOf(penteract, i))										<< "corner " << i;
	}
	EXPECT_EQ(std::vector<uint>(shadow.ibo_frag_data, shadow.ibo_frag_data + shadow.numIndices), indicesOf(penteract));
	EXPECT_FALSE(shadow.drawOptions.depthTest)													<< "the original's draw options";
	EXPECT_EQ(shadow.vao, 0u)																	<< "a 4D fragment";
}

TEST_F(hcDFragment5D_, TurningTheOriginalAndUpdatingProjectsItTurned)
{
	hcDProjected5DObject shadow(CubeSimple5D(1.0), alongQ());
	const VecVertexData4D *vertices = shadow.vbo_frag_data;

	shadow.original.TFfrag.rotatePlane(0, 4, static_cast<float>(PI / 2));						// x towards q
	shadow.update();
	EXPECT_EQ(shadow.vbo_frag_data, vertices)													<< "in place";
	for (uint i = 0; i < 32; ++i)
	{
		const float x = -coordinate(i, 4), q = coordinate(i, 0);								// x' = -q, q' = x
		EXPECT_NEAR(shadow.vbo_frag_data[i][0], projected(x, q), 1e-6f)								<< "corner " << i;
		EXPECT_NEAR(shadow.vbo_frag_data[i][1], projected(coordinate(i, 1), q), 1e-6f)				<< "corner " << i;
		EXPECT_EQ(shadow.vbo_GPU_data[i * 7], shadow.vbo_frag_data[i][0])						<< "the float copy follows";
	}
}

TEST_F(hcDFragment5D_, AnotherShapeIsProjectedAnew)
{
	hcDProjected5DObject shadow(CubeSimple5D(1.0), alongQ());

	auto *vertices = new VecVertexData5D[3];
	auto *indices = new uint[3]{0, 1, 2};
	for (uint i = 0; i < 3; ++i)
		vertices[i].setPos(static_cast<float>(i), 0.0f, 0.0f, 0.0f, 0.0f);
	testing::internal::CaptureStderr();
	shadow.original.createFragmentByArrayTF(vertices, indices, 3, 3, hcDrawOptions());
	shadow.update();
	testing::internal::GetCapturedStderr();

	ASSERT_EQ(shadow.numVertices, 3u);
	ASSERT_EQ(shadow.numIndices, 3u);
	EXPECT_NEAR(shadow.vbo_frag_data[2][0], projected(2.0f, 0.0f), 1e-6f);
}

TEST_F(hcDFragment5D_, TheChainEndsIn3DOnTheGPU)
{
	// 5D → 4D here, 4D → 3D by hcDProjected4DObject, as scene 1 does: the penteract's 32 corners and 480 indices
	// arrive as a 3D fragment with its own buffers
	const hcDProjected5DObject shadow(CubeSimple5D(1.0), alongQ());
	testing::internal::CaptureStderr();
	const hcDProjected4DObject inScene(shadow);
	testing::internal::GetCapturedStderr();

	ASSERT_EQ(inScene.numVertices, 32u);
	EXPECT_EQ(inScene.numIndices, 480u);
	EXPECT_NE(inScene.vao, 0u);
	EXPECT_NE(inScene.vbo, 0u);
	for (uint i = 0; i < 32; ++i)
		EXPECT_EQ(colourOf(inScene, i), colourOf(shadow, i))										<< "corner " << i;
}

TEST_F(hcDFragment5D_, ACopyCarriesTheOriginalAndTheProjection)
{
	const hcDProjected5DObject shadow(CubeSimple5D(1.0), alongQ());
	hcDProjected5DObject copy(shadow);
	EXPECT_EQ(copy.projection.qFar, 100.0f);
	EXPECT_EQ(copy.original.numVertices, 32u);
	EXPECT_NE(copy.vbo_frag_data, shadow.vbo_frag_data);
	copy.update();
	for (uint i = 0; i < 32; ++i)
		EXPECT_EQ(copy.vbo_frag_data[i][2], shadow.vbo_frag_data[i][2])							<< "corner " << i;
}

//------------------------------------------------------------------------------------------------------------
// turning in 5D

TEST(RotateFixingAxis, EachAxisIsFixedAndTheOtherFourTurnInPairs)
{
	const auto e = [](uint i) { Vec<6, hcFloat> v; v(i) = 1; return v; };
	const auto near = [](const Vec<6, hcFloat> &a, const Vec<6, hcFloat> &b)
	{
		for (uint i = 0; i < 6; ++i)
			if (std::fabs(a[i] - b[i]) > 1e-12)
				return false;
		return true;
	};
	for (uint axis = 0; axis < 5; ++axis)
	{
		MatrixNxN<6, hcFloat> tf;
		tf.loadIdentity();
		rotateFixingAxis(tf, axis, PI / 2);

		uint others[4], n = 0;
		for (uint k = 0; k < 5; ++k)
			if (k != axis)
				others[n++] = k;
		EXPECT_TRUE(near(tf * e(axis), e(axis)))													<< "axis " << axis << " fixed";
		EXPECT_TRUE(near(tf * e(5), e(5)))															<< "and the homogeneous one";
		EXPECT_TRUE(near(tf * e(others[0]), e(others[1])))										<< "axis " << axis;
		EXPECT_TRUE(near(tf * e(others[2]), e(others[3])))										<< "axis " << axis;
		EXPECT_NEAR(tf.det(), 1.0, 1e-12);
	}
}

TEST(RotateFixingAxis, ThereIsNoSixthAxis)
{
	MatrixNxN<6, hcFloat> tf;
	tf.loadIdentity();
	testing::internal::CaptureStderr();
	rotateFixingAxis(tf, 5, 1.0);
	EXPECT_NE(testing::internal::GetCapturedStderr().find("no axis 5"), std::string::npos);
	for (uint i = 0; i < 6; ++i)
		for (uint j = 0; j < 6; ++j)
			EXPECT_EQ(tf(i, j), i == j ? 1.0 : 0.0);
}

// no penteract made by accident from a number; no projection without its frustum
static_assert(!std::is_convertible_v<hcFloat, CubeSimple5D>);
static_assert(!std::is_default_constructible_v<hcDProjected5DObject>);
static_assert(std::is_nothrow_move_constructible_v<CubeSimple5D> && std::is_nothrow_move_assignable_v<CubeSimple5D>);
static_assert(std::is_copy_constructible_v<hcDProjected5DObject> && std::is_copy_assignable_v<hcDProjected5DObject>);
static_assert(std::is_same_v<decltype(hcDFragment5D::TFfrag), MatrixNxN<6, float>>);
