// Characterization tests for engine/hcDFragment4D — a 4D fragment, not drawn as such but projected into a 3D one by
// hcDProjected4DObject, and CubeSimple4D, the tesseract scene 1 shows. Written before the refactoring, against the
// code as it was (refactor/units/engine/hcDFragment4D/plan.md). Where that behaviour was a bug, the test describes the
// correct behaviour and names the bug's id (F4D1, F4D2; the plan and refactor/BUGS.md): both fixed. The last tests pin
// the contract the refactoring gave the classes.
//
// A 4D fragment makes no GL objects, but createFragmentByArrayTF() checks the GL error state: the tests run in a
// context without a display (tests/support/headlessGL.h), and are skipped where there is none.

#include "tests/support/headlessGL.h"	// first: GLEW before GL

#include <gtest/gtest.h>

#include "engine/hcDFragment4D.h"
#include "engine/hcDObjectND.h"
#include "engine/hcTools.h"

#if defined(__SANITIZE_ADDRESS__)
#include <sanitizer/lsan_interface.h>
#endif

#include <cstdio>
#include <cstring>
#include <string>
#include <type_traits>
#include <utility>
#include <vector>

namespace {

// a 4D vertex's slots: position, texture coordinates, the colour's bits
struct Vertex
{
	float x, y, z, w, u, v;
	uint colour;
};

Vertex vertexOf(const hcDFragmentND<4, 7> &frag, uint i)
{
	const VecVertexData4D &vertex = frag.vbo_frag_data[i];
	Vertex out{vertex[0], vertex[1], vertex[2], vertex[3], vertex[4], vertex[5], 0};
	std::memcpy(&out.colour, &vertex.content[6], sizeof out.colour);
	return out;
}

std::vector<uint> vertexBits(const hcDFragmentND<4, 7> &frag)
{
	std::vector<uint> bits(frag.numVertices * 7);
	for (uint i = 0; i < frag.numVertices; ++i)
		std::memcpy(&bits[i * 7], frag.vbo_frag_data[i].content, 7 * sizeof(float));
	return bits;
}

std::vector<uint> indicesOf(const hcDFragmentND<4, 7> &frag)
{
	return {frag.ibo_frag_data, frag.ibo_frag_data + frag.numIndices};
}

template<class F>
std::string printedBy(const F &print)
{
	testing::internal::CaptureStdout();
	print();
	std::fflush(stdout);
	return testing::internal::GetCapturedStdout();
}

// the tesseract's vertex colours, vertex by vertex, alpha 30
const uint colours[16] = {char2RGBA8(255, 0, 0, 30),     char2RGBA8(255, 0, 255, 30), char2RGBA8(255, 255, 0, 30),
						  char2RGBA8(255, 255, 255, 30), char2RGBA8(0, 0, 0, 30),     char2RGBA8(0, 0, 255, 30),
						  char2RGBA8(0, 255, 0, 30),     char2RGBA8(0, 255, 255, 30), char2RGBA8(0, 255, 255, 30),
						  char2RGBA8(0, 255, 0, 30),     char2RGBA8(0, 0, 255, 30),   char2RGBA8(0, 0, 0, 30),
						  char2RGBA8(255, 255, 255, 30), char2RGBA8(0, 0, 0, 30),     char2RGBA8(255, 0, 255, 30),
						  char2RGBA8(255, 0, 0, 30)};

class hcDFragment4D_ : public HeadlessGL {};

}	// namespace

TEST_F(hcDFragment4D_, TheTesseractIsTheUnitHypercube)
{
	const CubeSimple4D cube(1.0);

	// the hypercube of hcDObjectND.h: vertex i's coordinate k is bit k of i, about the origin
	ASSERT_EQ(cube.numVertices, 16u);
	for (uint i = 0; i < 16; ++i)
	{
		const Vertex v = vertexOf(cube, i);
		const float expected[4] = {((i >> 0) & 1u) ? 0.5f : -0.5f, ((i >> 1) & 1u) ? 0.5f : -0.5f,
								   ((i >> 2) & 1u) ? 0.5f : -0.5f, ((i >> 3) & 1u) ? 0.5f : -0.5f};
		EXPECT_EQ(v.x, expected[0])																<< "vertex " << i;
		EXPECT_EQ(v.y, expected[1])																<< "vertex " << i;
		EXPECT_EQ(v.z, expected[2])																<< "vertex " << i;
		EXPECT_EQ(v.w, expected[3])																<< "vertex " << i;
		EXPECT_EQ(v.u, 0.0f)																		<< "vertex " << i;
		EXPECT_EQ(v.v, 0.0f)																		<< "vertex " << i;
		EXPECT_EQ(v.colour, colours[i])															<< "vertex " << i;
	}

	// and its triangles: from each vertex with an even number of 1 bits, one to each pair of its neighbours
	Vec<4, hcFloat> *cubeVertices = nullptr;
	uint *cubeIndices = nullptr;
	uint numVert = 0, numInd = 0;
	createSimpleNCube_new<4>(&cubeVertices, &cubeIndices, numVert, numInd);
	EXPECT_EQ(indicesOf(cube), (std::vector<uint>(cubeIndices, cubeIndices + numInd)));
	EXPECT_EQ(cube.numIndices, 144u);
	delete [] cubeVertices;
	delete [] cubeIndices;

	EXPECT_FALSE(cube.drawOptions.backfaceCulling);
	EXPECT_FALSE(cube.drawOptions.depthTest);
	EXPECT_FALSE(cube.drawOptions.useTexColor);
	EXPECT_EQ(cube.drawOptions.color, char2RGBA8(233, 233, 233, 255));
	EXPECT_EQ(cube.drawOptions.renderingMode, static_cast<GLuint>(GL_TRIANGLES));
	EXPECT_EQ(cube.vao, 0u)																		<< "4D is projected, not uploaded";
}

TEST_F(hcDFragment4D_, TheTesseractsSideScalesItsTransformation)
{
	const CubeSimple4D cube(2.0);
	for (uint i = 0; i < 5; ++i)
		for (uint j = 0; j < 5; ++j)
			EXPECT_EQ(cube.TFfrag(i, j), i == j ? 2.0 : 0.0)										<< "(" << i << ", " << j << ")";
	// every entry, the homogeneous one too
}

TEST_F(hcDFragment4D_, ACopyIsTheSameTesseract)
{
	const CubeSimple4D cube(2.0);
	const CubeSimple4D copy(cube);
	EXPECT_EQ(vertexBits(copy), vertexBits(cube));
	EXPECT_EQ(indicesOf(copy), indicesOf(cube));
	EXPECT_EQ(copy.TFfrag(3, 3), 2.0);
	EXPECT_NE(copy.vbo_frag_data, cube.vbo_frag_data);

	CubeSimple4D assigned(1.0);
	assigned = cube;
	EXPECT_EQ(vertexBits(assigned), vertexBits(cube));
	EXPECT_EQ(assigned.TFfrag(0, 0), 2.0);

	const hcDFragment4D plain(cube);															// as the projection keeps it
	EXPECT_EQ(vertexBits(plain), vertexBits(cube));
	EXPECT_EQ(plain.TFfrag(1, 1), 2.0);
}

TEST_F(hcDFragment4D_, DumpNamesTheClass)
{
	const CubeSimple4D cube(1.0);
	const std::string printed = printedBy([&cube] { static_cast<const hcDFragment4D &>(cube).dump(); });
	EXPECT_EQ(printed.substr(0, printed.find('\n')), "Dumping hcDFragment4D:");
}

//------------------------------------------------------------------------------------------------------------
// the bugs

TEST_F(hcDFragment4D_, AFragmentHasOneTransformationTheIdentityByDefault)
{
	// F4D1: hcDFragment4D's own Matrix5x5 hid the base's; the default was zero and announced on stdout
	EXPECT_TRUE((std::is_same_v<decltype(hcDFragment4D::TFfrag), MatrixNxN<5, float>>))		<< "the base's";

	std::string printed = printedBy([] { const hcDFragment4D frag; });
	EXPECT_EQ(printed, "")																		<< "nothing announced";
	const hcDFragment4D frag;
	for (uint i = 0; i < 5; ++i)
		for (uint j = 0; j < 5; ++j)
			EXPECT_EQ(frag.TFfrag(i, j), i == j ? 1.0f : 0.0f)										<< "(" << i << ", " << j << ")";

	const CubeSimple4D cube(2.0);																// the one the base resets and dumps
	EXPECT_EQ((static_cast<const hcDFragmentND<4, 7> &>(cube).TFfrag(2, 2)), 2.0f);
}

TEST_F(hcDFragment4D_, ATesseractLeaksNothing)
{
	// F4D2: the vertex array createSimpleNCube_new makes for it was never freed
#if defined(__SANITIZE_ADDRESS__)
	ASSERT_EQ(__lsan_do_recoverable_leak_check(), 0)											<< "nothing leaked before";
	{
		const CubeSimple4D cube(1.0);
	}
	EXPECT_EQ(__lsan_do_recoverable_leak_check(), 0)											<< "nor by a tesseract";
#else
	GTEST_SKIP() << "needs LeakSanitizer: make check-asan";
#endif
}

//------------------------------------------------------------------------------------------------------------
// the contract since the refactoring

TEST_F(hcDFragment4D_, TheDefaultsAreEmptyAndTheCubeDumpsItsSide)
{
	const hcDFragment4D empty;
	EXPECT_EQ(empty.numVertices, 0u)															<< "no zero vertex any more";

	const CubeSimple4D cube(2.0);
	const std::string printed = printedBy([&cube] { cube.dump(); });							// declared, never defined before
	EXPECT_EQ(printed.substr(0, printed.find('\n')), "Dumping CubeSimple4D: side 2.000000E+00");
}

TEST_F(hcDFragment4D_, AMoveTakesTheTesseract)
{
	CubeSimple4D cube(2.0);
	const std::vector<uint> bits = vertexBits(cube);
	const VecVertexData4D *vertices = cube.vbo_frag_data;
	const CubeSimple4D moved(std::move(cube));
	EXPECT_EQ(moved.vbo_frag_data, vertices)													<< "taken, not copied";
	EXPECT_EQ(vertexBits(moved), bits);
	EXPECT_EQ(moved.TFfrag(0, 0), 2.0f);
	EXPECT_EQ(cube.numVertices, 0u);
}

// no tesseract made by accident from a number
static_assert(!std::is_convertible_v<hcFloat, CubeSimple4D>);
static_assert(std::is_copy_constructible_v<CubeSimple4D> && std::is_copy_assignable_v<CubeSimple4D>);
static_assert(std::is_nothrow_move_constructible_v<CubeSimple4D> && std::is_nothrow_move_assignable_v<CubeSimple4D>);
static_assert(std::is_nothrow_move_constructible_v<hcDFragment4D> && std::is_nothrow_move_assignable_v<hcDFragment4D>);
static_assert(std::is_same_v<decltype(hcDFragment4D::TFfrag), MatrixNxN<5, float>>);			// one transformation
