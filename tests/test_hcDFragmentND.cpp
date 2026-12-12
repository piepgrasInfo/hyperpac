// Characterization tests for engine/hcDFragmentND — a fragment: a mesh of vertices and indices, on the GPU as a vertex
// array, vertex and index buffer, which every drawable object is made of. Written before the refactoring, against the
// code as it was (refactor/units/engine/hcDFragmentND/plan.md). Where that behaviour was a bug, the test describes the
// correct behaviour and names the bug's id (FN1, FN2; the plan and refactor/BUGS.md): both fixed. The last tests pin
// the ownership the refactoring gave the class.
//
// Fragments make GL objects: the tests run in a context without a display (tests/support/headlessGL.h), read every
// buffer back from the GPU, and are skipped where there is none.

#include "tests/support/headlessGL.h"	// first: GLEW before GL

#include <gtest/gtest.h>

#include "engine/hcDFragmentND.h"
#include "engine/hcTools.h"

#include <cstdio>
#include <cstring>
#include <string>
#include <type_traits>
#include <utility>
#include <vector>

namespace {

// a buffer's content as the GPU holds it
template<class T>
std::vector<T> fromGPU(GLenum target, GLuint buffer, size_t count)
{
	std::vector<T> content(count);
	glBindBuffer(target, buffer);
	glGetBufferSubData(target, 0, static_cast<GLsizeiptr>(count * sizeof(T)), content.data());
	glBindBuffer(target, 0);
	return content;
}

// a vertex's floats as bits, so that a colour slot compares exactly
template<uint n>
std::vector<uint> bitsOf(const Vec<n, float> &v)
{
	std::vector<uint> bits(n);
	std::memcpy(bits.data(), v.content, n * sizeof(float));
	return bits;
}

std::vector<uint> bitsOf(const std::vector<float> &floats)
{
	std::vector<uint> bits(floats.size());
	std::memcpy(bits.data(), floats.data(), floats.size() * sizeof(float));
	return bits;
}

const uint green = char2RGBA8(0, 255, 0, 255);

// a triangle of 3D vertices and its indices, made as the fragment makers make them: with new[], to be adopted
void triangle3D(VecVertexData3D *&vertices, uint *&indices)
{
	vertices = new VecVertexData3D[3];
	indices  = new uint[3]{0, 1, 2};
	for (uint i = 0; i < 3; ++i)
	{
		vertices[i].setPos(static_cast<float>(i), 1.0f, 2.0f);
		vertices[i].setTex(0.5f, 0.25f);
		vertices[i].setNorm(0.0f, 0.0f, 1.0f);
		vertices[i].setColor(char2RGBA8(10, 20, 30, 255));
	}
}

// all of a fragment's vertices, float by float in order
template<uint dim, uint vboDim>
std::vector<uint> vertexBits(const hcDFragmentND<dim, vboDim> &frag)
{
	std::vector<uint> bits;
	for (uint i = 0; i < frag.numVertices; ++i)
		for (uint b : bitsOf<vboDim>(frag.vbo_frag_data[i]))
			bits.push_back(b);
	return bits;
}

hcDrawOptions linesOfBlue()
{
	hcDrawOptions draw;
	draw.renderingMode	= GL_LINES;
	draw.color			= char2RGBA8(0, 0, 255, 255);
	return draw;
}

class hcDFragmentND_ : public HeadlessGL {};

}	// namespace

TEST_F(hcDFragmentND_, A3DFragmentTakesItsArraysAndUploadsThem)
{
	VecVertexData3D *vertices = nullptr;
	uint *indices = nullptr;
	triangle3D(vertices, indices);
	const std::vector<uint> made = bitsOf<9>(vertices[0]);

	hcDFragmentND<3, 9> frag;
	ASSERT_TRUE(frag.createFragmentByArrayTF(vertices, indices, 3, 3, linesOfBlue()));	// the fragment owns them now
	EXPECT_EQ(frag.numVertices, 3u);
	EXPECT_EQ(frag.numIndices, 3u);
	EXPECT_EQ(frag.drawOptions.renderingMode, static_cast<GLuint>(GL_LINES));
	EXPECT_EQ(frag.texturePointer, 0u);
	ASSERT_NE(frag.vao, 0u);
	ASSERT_NE(frag.vbo, 0u);
	ASSERT_NE(frag.ibo, 0u);

	EXPECT_EQ(bitsOf<9>(frag.vbo_frag_data[0]), made);
	EXPECT_EQ(bitsOf(fromGPU<float>(GL_ARRAY_BUFFER, frag.vbo, 27)), vertexBits(frag))		<< "the vertices, float by float";
	EXPECT_EQ(fromGPU<uint>(GL_ELEMENT_ARRAY_BUFFER, frag.ibo, 3), (std::vector<uint>{0, 1, 2}));
}

TEST_F(hcDFragmentND_, A2DFragmentUploadsItsFiveFloats)
{
	auto *vertices = new VecVertexData2D[2];
	auto *indices  = new uint[2]{1, 0};
	vertices[0] = VecVertexData2D(1.0f, 2.0f, 0.0f, 1.0f);
	vertices[1] = VecVertexData2D(3.0f, 4.0f, 1.0f, 0.0f);

	hcDFragmentND<2, 5> frag;
	ASSERT_TRUE(frag.createFragmentByArrayTF(vertices, indices, 2, 2, hcDrawOptions()));
	ASSERT_NE(frag.vao, 0u);
	EXPECT_EQ(bitsOf(fromGPU<float>(GL_ARRAY_BUFFER, frag.vbo, 10)), vertexBits(frag));
	EXPECT_EQ(fromGPU<uint>(GL_ELEMENT_ARRAY_BUFFER, frag.ibo, 2), (std::vector<uint>{1, 0}));
}

TEST_F(hcDFragmentND_, A4DFragmentKeepsItsVerticesOffTheGPU)
{
	auto *vertices = new VecVertexData4D[1];
	auto *indices  = new uint[1]{0};
	vertices[0].setPos(1.0f, 2.0f, 3.0f, 4.0f);

	hcDFragmentND<4, 7> frag;
	testing::internal::CaptureStderr();
	EXPECT_TRUE(frag.createFragmentByArrayTF(vertices, indices, 1, 1, hcDrawOptions()));
	testing::internal::GetCapturedStderr();
	EXPECT_EQ(frag.vao, 0u)																	<< "4D is projected, not uploaded";
	EXPECT_EQ(frag.numVertices, 1u);
	EXPECT_EQ(frag.vbo_frag_data[0][3], 4.0f);
}

TEST_F(hcDFragmentND_, A5DFragmentKeepsItsVerticesOffTheGPUToo)
{
	auto *vertices = new VecVertexData5D[1];
	auto *indices  = new uint[1]{0};
	vertices[0].setPos(1.0f, 2.0f, 3.0f, 4.0f, 5.0f);

	hcDFragmentND<5, 8> frag;
	testing::internal::CaptureStderr();
	EXPECT_TRUE(frag.createFragmentByArrayTF(vertices, indices, 1, 1, hcDrawOptions()));
	const std::string reported = testing::internal::GetCapturedStderr();
	EXPECT_NE(reported.find("dimension 5: projected into 4D fragments, not uploaded"), std::string::npos);
	EXPECT_EQ(frag.vao, 0u)																	<< "5D is projected, not uploaded";
	EXPECT_EQ(frag.vbo_frag_data[0][4], 5.0f);
	EXPECT_EQ(frag.vbo_GPU_data[4], 5.0f)														<< "eight floats a vertex";

	const hcDFragmentND<5, 8> copy(frag);
	EXPECT_EQ(copy.vbo_frag_data[0][4], 5.0f);
	EXPECT_EQ(copy.vao, 0u);
}

TEST_F(hcDFragmentND_, NoVerticesNoFragment)
{
	auto *vertices = new VecVertexData3D[1];
	auto *indices  = new uint[1]{0};
	hcDFragmentND<3, 9> frag;
	EXPECT_FALSE(frag.createFragmentByArrayTF(vertices, indices, 0, 1, hcDrawOptions()));
	EXPECT_EQ(frag.vao, 0u);
	delete[] vertices;																		// refused: still the caller's
	delete[] indices;
}

TEST_F(hcDFragmentND_, ACopyHasItsOwnBuffersWithTheSameContent)
{
	VecVertexData3D *vertices = nullptr;
	uint *indices = nullptr;
	triangle3D(vertices, indices);
	hcDFragmentND<3, 9> frag;
	ASSERT_TRUE(frag.createFragmentByArrayTF(vertices, indices, 3, 3, linesOfBlue()));

	const hcDFragmentND<3, 9> copy(frag);
	hcDFragmentND<3, 9> assigned;
	assigned = frag;
	for (const hcDFragmentND<3, 9> *c : {&copy, static_cast<const hcDFragmentND<3, 9> *>(&assigned)})
	{
		ASSERT_NE(c->vao, 0u);
		EXPECT_NE(c->vao, frag.vao)															<< "GL objects of its own";
		EXPECT_NE(c->vbo, frag.vbo);
		EXPECT_EQ(c->drawOptions.renderingMode, static_cast<GLuint>(GL_LINES));
		EXPECT_EQ(vertexBits(*c), vertexBits(frag));
		EXPECT_EQ(bitsOf(fromGPU<float>(GL_ARRAY_BUFFER, c->vbo, 27)), vertexBits(frag));
		EXPECT_EQ(fromGPU<uint>(GL_ELEMENT_ARRAY_BUFFER, c->ibo, 3), (std::vector<uint>{0, 1, 2}));
	}

	const hcDFragmentND<3, 9> empty;
	const hcDFragmentND<3, 9> copyOfEmpty(empty);
	EXPECT_EQ(copyOfEmpty.vao, 0u)																<< "no GL objects to copy";
}

TEST_F(hcDFragmentND_, ClearingDeletesItsGLObjects)
{
	VecVertexData3D *vertices = nullptr;
	uint *indices = nullptr;
	triangle3D(vertices, indices);
	hcDFragmentND<3, 9> frag;
	ASSERT_TRUE(frag.createFragmentByArrayTF(vertices, indices, 3, 3, hcDrawOptions()));
	const GLuint vao = frag.vao, vbo = frag.vbo;

	frag.clear();
	EXPECT_EQ(frag.vao, 0u);
	EXPECT_EQ(frag.numVertices, 0u);
	EXPECT_EQ(frag.numIndices, 0u);
	EXPECT_FALSE(glIsVertexArray(vao));
	EXPECT_FALSE(glIsBuffer(vbo));
}

TEST_F(hcDFragmentND_, TheCopyingCreateFragmentLeavesTheCallersArrays)
{
	VecVertexData3D *vertices = nullptr;
	uint *indices = nullptr;
	triangle3D(vertices, indices);
	hcDFragmentND<3, 9> frag;
	ASSERT_TRUE(frag.createFragment(vertices, indices, 3, 3, linesOfBlue()));
	EXPECT_EQ(bitsOf<9>(frag.vbo_frag_data[2]), bitsOf<9>(vertices[2]));
	EXPECT_EQ(fromGPU<uint>(GL_ELEMENT_ARRAY_BUFFER, frag.ibo, 3), (std::vector<uint>{0, 1, 2}));
	delete[] vertices;																		// copied: still the caller's
	delete[] indices;

	auto *v2 = new VecVertexData2D[1];
	auto *i2 = new uint[1]{0};
	hcDFragmentND<2, 5> flat;
	testing::internal::CaptureStderr();
	EXPECT_FALSE(flat.createFragment(v2, i2, 1, 1, hcDrawOptions()))						<< "3D only";
	testing::internal::GetCapturedStderr();
	delete[] v2;
	delete[] i2;
}

TEST_F(hcDFragmentND_, SetColorColoursEveryVertex)
{
	// FN1: setColor set only drawOptions.color and uploaded the vertices unchanged
	VecVertexData3D *vertices = nullptr;
	uint *indices = nullptr;
	triangle3D(vertices, indices);
	hcDFragmentND<3, 9> frag;
	ASSERT_TRUE(frag.createFragmentByArrayTF(vertices, indices, 3, 3, hcDrawOptions()));

	frag.setColor(green);
	EXPECT_EQ(frag.drawOptions.color, green);
	const std::vector<uint> gpu = bitsOf(fromGPU<float>(GL_ARRAY_BUFFER, frag.vbo, 27));
	for (uint i = 0; i < 3; ++i)
	{
		EXPECT_EQ(bitsOf<9>(frag.vbo_frag_data[i])[8], green)								<< "vertex " << i;
		EXPECT_EQ(gpu[i * 9 + 8], green)														<< "vertex " << i << " on the GPU";
		EXPECT_EQ(frag.vbo_frag_data[i][0], static_cast<float>(i))							<< "its position untouched";
	}

	auto *v2 = new VecVertexData2D[2];
	auto *i2 = new uint[2]{0, 1};
	hcDFragmentND<2, 5> flat;
	ASSERT_TRUE(flat.createFragmentByArrayTF(v2, i2, 2, 2, hcDrawOptions()));
	flat.setColor(green);
	const std::vector<uint> gpu2 = bitsOf(fromGPU<float>(GL_ARRAY_BUFFER, flat.vbo, 10));
	EXPECT_EQ(gpu2[4], green)																	<< "2D alike";
	EXPECT_EQ(gpu2[9], green);
}

TEST_F(hcDFragmentND_, DumpPrintsTheSizes)
{
	VecVertexData3D *vertices = nullptr;
	uint *indices = nullptr;
	triangle3D(vertices, indices);
	hcDFragmentND<3, 9> frag;
	ASSERT_TRUE(frag.createFragmentByArrayTF(vertices, indices, 3, 3, hcDrawOptions()));
	testing::internal::CaptureStdout();
	frag.dump();
	std::fflush(stdout);
	const std::string out = testing::internal::GetCapturedStdout();
	EXPECT_EQ(out.rfind("--- Dumping hcDFragmentND<3>", 0), 0u);
	EXPECT_NE(out.find("vboLength:\t\t3\niboLength:\t\t3\nTexturePointer:\t0\nTFfrag:\n"), std::string::npos);
}

// FN2: a fragment holds its vertices as its dimension's own type — the type the fragment makers allocate the arrays
// it adopts with, and so the type it frees them with (a base-type pointer made that delete[] undefined)
static_assert(std::is_same_v<decltype(hcDFragmentND<2, 5>::vbo_frag_data), VecVertexData2D *>);
static_assert(std::is_same_v<decltype(hcDFragmentND<3, 9>::vbo_frag_data), VecVertexData3D *>);
static_assert(std::is_same_v<decltype(hcDFragmentND<4, 7>::vbo_frag_data), VecVertexData4D *>);
static_assert(std::is_same_v<decltype(hcDFragmentND<5, 8>::vbo_frag_data), VecVertexData5D *>);

// the contract: a fragment owns its arrays and GL objects; moves take them and cannot throw; the class is a base
static_assert(std::is_nothrow_move_constructible_v<hcDFragmentND<3, 9>> && std::is_nothrow_move_assignable_v<hcDFragmentND<3, 9>>);
static_assert(std::is_copy_constructible_v<hcDFragmentND<3, 9>> && std::is_copy_assignable_v<hcDFragmentND<3, 9>>);
static_assert(std::has_virtual_destructor_v<hcDFragmentND<2, 5>> && std::has_virtual_destructor_v<hcDFragmentND<3, 9>>);
static_assert(hcDFragmentND<2, 5>::numFloatsPerVertex == 5 && hcDFragmentND<3, 9>::numFloatsPerVertex == 9
			  && hcDFragmentND<4, 7>::numFloatsPerVertex == 7 && hcDFragmentND<5, 8>::numFloatsPerVertex == 8);

TEST_F(hcDFragmentND_, AMoveTakesTheGLObjectsAndTheArrays)
{
	VecVertexData3D *vertices = nullptr;
	uint *indices = nullptr;
	triangle3D(vertices, indices);
	hcDFragmentND<3, 9> frag;
	ASSERT_TRUE(frag.createFragmentByArrayTF(vertices, indices, 3, 3, linesOfBlue()));
	const GLuint vao = frag.vao, vbo = frag.vbo;
	{
		hcDFragmentND<3, 9> moved(std::move(frag));
		EXPECT_EQ(moved.vao, vao);
		EXPECT_EQ(moved.vbo_frag_data, vertices);
		EXPECT_EQ(moved.numVertices, 3u);
		EXPECT_EQ(frag.vao, 0u)																<< "the source empty";	// NOLINT(bugprone-use-after-move)
		EXPECT_EQ(frag.vbo_frag_data, nullptr);
		EXPECT_EQ(frag.numVertices, 0u);

		hcDFragmentND<3, 9> assigned;
		assigned = std::move(moved);
		EXPECT_EQ(assigned.vao, vao);
		EXPECT_TRUE(glIsBuffer(vbo));
	}
	EXPECT_FALSE(glIsVertexArray(vao))															<< "deleted with the fragment that took them";
	EXPECT_FALSE(glIsBuffer(vbo));
}

TEST_F(hcDFragmentND_, TheVerticesAreAlreadyTheUploadedFloats)
{
	// why vbo_GPU_data is redundant (refactor/units/engine/hcDFragmentND/storage-proposal.pdf): the vertex array holds
	// the same bytes, in the same order, as the float array made from it for the GPU
	VecVertexData3D *vertices = nullptr;
	uint *indices = nullptr;
	triangle3D(vertices, indices);
	hcDFragmentND<3, 9> frag;
	ASSERT_TRUE(frag.createFragmentByArrayTF(vertices, indices, 3, 3, hcDrawOptions()));
	EXPECT_EQ(std::memcmp(frag.vbo_frag_data, frag.vbo_GPU_data, 3 * 9 * sizeof(float)), 0);
}
