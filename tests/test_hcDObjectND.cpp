// Characterization tests for engine/hcDObjectND — a drawable object: the fragments it owns, the textures they are
// coloured by, its model transformation and its place in a scene; and the n-cube helpers of the same header, which
// make hcDFragment3D's cube and hcDFragment4D's hypercube. Written before the refactoring, against the code as it
// was (refactor/units/engine/hcDObjectND/plan.md). Where that behaviour was a bug, the test describes the correct
// behaviour and names the bug's id (OB1, OB2; the plan and refactor/BUGS.md): both fixed. The last tests pin the
// contract the refactoring gave the class.
//
// Objects make textures and hold uploaded fragments: the tests run in a GL context without a display
// (tests/support/headlessGL.h), and are skipped where there is none.

#include "tests/support/headlessGL.h"	// first: GLEW before GL

#include <gtest/gtest.h>

#include "engine/hcDObjectND.h"
#include "engine/hcDFragment2D.h"
#include "engine/hcTools.h"

#include <bit>
#include <cstdio>
#include <cstring>
#include <string>
#include <type_traits>
#include <typeinfo>
#include <utility>
#include <vector>

namespace {

using Object3D		= hcDObjectND<3, 9>;
using Fragment3D	= hcDFragmentND<3, 9>;

const uint orange	= char2RGBA8(255, 128, 0, 255);
const uint blue		= char2RGBA8(0, 0, 255, 255);

// a triangle, made as the fragment makers make theirs: from new[] arrays the fragment adopts, uploaded
Fragment3D *triangle(uint colour, float z = 0.0f)
{
	auto *vertices	= new VecVertexData3D[3];
	auto *indices	= new uint[3]{0, 1, 2};
	for (uint i = 0; i < 3; ++i)
	{
		vertices[i].setPos(static_cast<float>(i), 1.0f, z);
		vertices[i].setTex(0.5f, 0.5f);
		vertices[i].setNorm(0.0f, 0.0f, 1.0f);
	}
	hcDrawOptions draw;
	draw.color			= colour;
	draw.renderingMode	= GL_TRIANGLES;

	auto *fragment = new Fragment3D;
	fragment->createFragmentByArrayTF(vertices, indices, 3, 3, draw);
	return fragment;
}

// a fragment's vertices, float by float, as bits
template<uint dim, uint vboDim>
std::vector<uint> vertexBits(const hcDFragmentND<dim, vboDim> &frag)
{
	std::vector<uint> bits(frag.numVertices * vboDim);
	for (uint i = 0; i < frag.numVertices; ++i)
		std::memcpy(&bits[i * vboDim], frag.vbo_frag_data[i].content, vboDim * sizeof(float));
	return bits;
}

// a texture's first texel: a mono texture's colour
uint colourOf(const TextureContainer &textures, uint slot)
{
	return textures[slot].texture_data.at(0);
}

template<uint dim>
void expectIdentity(const MatrixNxN<dim, float> &m)
{
	for (uint i = 0; i < dim; ++i)
		for (uint j = 0; j < dim; ++j)
			EXPECT_EQ(m(i, j), i == j ? 1.0f : 0.0f)												<< "(" << i << ", " << j << ")";
}

// any scene address: the object only keeps it
hcSceneND<3, 9> *someScene()
{
	static int place = 0;
	return reinterpret_cast<hcSceneND<3, 9> *>(&place);
}

std::string firstLinesOf(const Object3D &object, uint lines)
{
	testing::internal::CaptureStdout();
	object.dump();
	std::fflush(stdout);
	const std::string all = testing::internal::GetCapturedStdout();
	size_t end = 0;
	for (uint i = 0; i < lines && end != std::string::npos; ++i)
		end = all.find('\n', end + (i > 0 ? 1 : 0));
	return all.substr(0, end);
}

class hcDObjectND_ : public HeadlessGL {};

}	// namespace

//------------------------------------------------------------------------------------------------------------
// making

TEST_F(hcDObjectND_, ADefaultObjectIsEmptyVisibleAndInNoScene)
{
	const Object3D object;
	EXPECT_EQ(object.numOccupiedSlots, 0u);
	EXPECT_EQ(object.texContainer.numOccupiedSlots, 0u);
	EXPECT_TRUE(object.visible);
	EXPECT_FALSE(object.actual)																	<< "to be uploaded by its scene";
	EXPECT_EQ(object.containingScene, nullptr);
	EXPECT_EQ(object.myIDInScene, 0u);
	expectIdentity(object.TFmodel);
}

TEST_F(hcDObjectND_, AnObjectFromAFragmentOwnsItAndMakesItsColourATexture)
{
	Fragment3D *fragment = triangle(orange);
	const Object3D object(*fragment);

	ASSERT_EQ(object.numOccupiedSlots, 1u);
	EXPECT_EQ(&object[0], fragment)																<< "taken over, not copied";
	EXPECT_EQ(object.numMaxSlots, 16u);
	ASSERT_EQ(object.texContainer.numOccupiedSlots, 1u);
	EXPECT_EQ(object.texContainer[0].width, 1u)													<< "a one-texel texture";
	EXPECT_EQ(colourOf(object.texContainer, 0), orange);
	EXPECT_NE(object.texContainer[0].glID, -1);
	EXPECT_EQ(fragment->texturePointer, 0u)														<< "coloured by it";
	EXPECT_TRUE(object.visible);
	expectIdentity(object.TFmodel);
}

TEST_F(hcDObjectND_, InitEmptiesTheObjectAndTakesItOutOfItsScene)
{
	Object3D object(*triangle(orange));
	object.visible			= false;
	object.TFmodel(0, 3)	= 2.0f;
	object.containingScene	= someScene();
	object.myIDInScene		= 4;

	object.init();
	EXPECT_EQ(object.numOccupiedSlots, 0u);
	EXPECT_EQ(object.numMaxSlots, 16u);
	EXPECT_EQ(object.texContainer.numOccupiedSlots, 0u);
	EXPECT_TRUE(object.visible);
	EXPECT_EQ(object.containingScene, nullptr)													<< "why DGrid saves it";
	EXPECT_EQ(object.myIDInScene, 0u);
	expectIdentity(object.TFmodel);

	object.init(5);
	EXPECT_EQ(object.numMaxSlots, 5u);
}

//------------------------------------------------------------------------------------------------------------
// fragments in and out

TEST_F(hcDObjectND_, AnAppendedFragmentIsHandedOver)
{
	Object3D object;
	object.init();
	Fragment3D *first = triangle(orange), *second = triangle(blue);
	const int slot0 = object.appendFragment(*first);
	const int slot1 = object.appendFragment(*second);
	ASSERT_EQ(slot0, 0);
	ASSERT_EQ(slot1, 1);
	EXPECT_EQ(&object[0], first);
	EXPECT_EQ(&object.fragmentAt(1), second);
	EXPECT_EQ(object.texContainer.numOccupiedSlots, 0u)											<< "no texture made";
}

TEST_F(hcDObjectND_, AFragmentFromAnotherObjectComesWithItsTexture)
{
	const Object3D source(*triangle(orange, 3.0f));
	Object3D object;
	object.init();
	ASSERT_EQ(object.texContainer.addMonoTexture(blue), 0);

	const int slot = object.appendFragment(source, 0);
	ASSERT_EQ(slot, 0);
	const Fragment3D &copy = object[0];
	EXPECT_NE(&copy, &source[0]);
	EXPECT_EQ(vertexBits(copy), vertexBits(source[0]));
	EXPECT_NE(copy.vao, source[0].vao)															<< "GL objects of its own";
	ASSERT_EQ(copy.texturePointer, 1u)															<< "the texture copied to a slot of its own";
	EXPECT_EQ(colourOf(object.texContainer, 1), orange);
	EXPECT_NE(object.texContainer[1].glID, source.texContainer[0].glID);

	EXPECT_EQ(object.appendFragment(source, 5), -1)												<< "an empty slot";
	EXPECT_EQ(object.numOccupiedSlots, 1u);
}

TEST_F(hcDObjectND_, AFragmentAppendedWithoutTextureKeepsItsSlotNumber)
{
	Object3D source(*triangle(orange));
	source[0].texturePointer = 3;
	Object3D object;
	object.init();

	const int slot = object.appendFragmentWithoutTexture(source, 0);
	ASSERT_EQ(slot, 0);
	EXPECT_EQ(object[0].texturePointer, 3u)														<< "now naming a slot of this object's";
	EXPECT_EQ(vertexBits(object[0]), vertexBits(source[0]));
	EXPECT_EQ(object.texContainer.numOccupiedSlots, 0u);
	EXPECT_EQ(object.appendFragmentWithoutTexture(source, 7), -1);
}

TEST_F(hcDObjectND_, AFragmentMadeFromVerticesCopiesThemIn3D)
{
	VecVertexData3D vertices[3];
	uint indices[3] = {2, 1, 0};
	for (uint i = 0; i < 3; ++i)
		vertices[i].setPos(1.0f, static_cast<float>(i), 0.0f);
	hcDrawOptions draw;
	draw.renderingMode = GL_LINES;

	Object3D object;
	object.init();
	const int slot = object.appendFragment(vertices, indices, 3, 3, draw);
	ASSERT_EQ(slot, 0);
	const Fragment3D &made = object[0];
	ASSERT_EQ(made.numVertices, 3u);
	EXPECT_NE(made.vbo_frag_data, vertices)														<< "copied: the arrays stay the caller's";
	EXPECT_EQ(made.vbo_frag_data[2][1], 2.0f);
	EXPECT_EQ(made.ibo_frag_data[0], 2u);
	EXPECT_EQ(made.drawOptions.renderingMode, static_cast<GLuint>(GL_LINES));
	EXPECT_NE(made.vao, 0u);
}

TEST_F(hcDObjectND_, ARemovedFragmentIsDestroyed)
{
	Object3D object(*triangle(orange));
	object.appendFragment(*triangle(blue));
	ASSERT_EQ(object.numOccupiedSlots, 2u);

	EXPECT_EQ(object.removeFragment(object[0]), 0);												// ASan sees the delete
	EXPECT_EQ(object.numOccupiedSlots, 1u);
	EXPECT_FALSE(object.isSlotOccupied(0));
	EXPECT_TRUE(object.isSlotOccupied(1));
}

TEST_F(hcDObjectND_, IsVisibleIsTheFlag)
{
	Object3D object;
	EXPECT_TRUE(object.isVisible());
	object.visible = false;
	EXPECT_FALSE(object.isVisible());
}

//------------------------------------------------------------------------------------------------------------
// copies

TEST_F(hcDObjectND_, ACopyHasFragmentsAndTexturesOfItsOwnAndNoScene)
{
	Object3D original(*triangle(orange));
	original.appendFragment(*triangle(blue, 1.0f));
	original.TFmodel(1, 3)		= 5.0f;
	original.containingScene	= someScene();
	original.myIDInScene		= 7;
	original.actual				= true;

	const Object3D copy(original);
	ASSERT_EQ(copy.numOccupiedSlots, 2u);
	for (uint i = 0; i < 2; ++i)
	{
		EXPECT_NE(&copy[i], &original[i])															<< "fragment " << i;
		EXPECT_EQ(vertexBits(copy[i]), vertexBits(original[i]))									<< "fragment " << i;
		EXPECT_NE(copy[i].vao, original[i].vao)													<< "fragment " << i;
	}
	ASSERT_EQ(copy.texContainer.numOccupiedSlots, 1u);
	EXPECT_EQ(colourOf(copy.texContainer, 0), orange);
	EXPECT_EQ(copy.TFmodel(1, 3), 5.0f);
	EXPECT_EQ(copy.containingScene, nullptr)													<< "a copy is in no scene";
	EXPECT_EQ(copy.myIDInScene, 0u);
	EXPECT_FALSE(copy.actual)																	<< "and still to be uploaded";

	Object3D assigned(*triangle(blue));
	assigned.containingScene	= someScene();
	assigned.myIDInScene		= 3;
	assigned = original;
	ASSERT_EQ(assigned.numOccupiedSlots, 2u);
	EXPECT_EQ(vertexBits(assigned[1]), vertexBits(original[1]));
	EXPECT_NE(assigned[1].vao, original[1].vao);
	EXPECT_EQ(assigned.TFmodel(1, 3), 5.0f);
	EXPECT_EQ(assigned.containingScene, nullptr)												<< "taken out of its scene";
	EXPECT_EQ(assigned.myIDInScene, 0u);
	EXPECT_FALSE(assigned.actual);
}

TEST_F(hcDObjectND_, ACopysFragmentsAreBaseFragments)
{
	// hcSetStorage copies each fragment as the element type: a copied object's fragments are hcDFragmentND, whatever
	// shapes the original held — the mesh is in the base, so they draw the same (and fragmentAt hands each out as
	// what it certainly is, an hcDFragmentND: O3D1, refactor/BUGS.md)
	const hcDObjectND<2, 5> original(*new hcDRectangle2D(1.5f, 0.5f));
	const hcDObjectND<2, 5> copy(original);
	EXPECT_EQ(typeid(original[0]), typeid(hcDRectangle2D));
	EXPECT_EQ(typeid(copy[0]), typeid(hcDFragmentND<2, 5>));
	EXPECT_EQ(vertexBits(copy[0]), vertexBits(original[0]));
}

//------------------------------------------------------------------------------------------------------------
// dump

TEST_F(hcDObjectND_, DumpCountsFragmentsAndTextures)
{
	Object3D object(*triangle(orange));
	object.appendFragment(*triangle(blue));
	EXPECT_EQ(firstLinesOf(object, 2), "# of fragments in hcSetStorage: 2\n# of textures in texContainer: 1");
}

//------------------------------------------------------------------------------------------------------------
// the n-cubes

TEST(NCube, TheParityOfItsBits)
{
	EXPECT_TRUE(numberOf1sEven(0));
	EXPECT_FALSE(numberOf1sEven(1));
	EXPECT_TRUE(numberOf1sEven(3));
	EXPECT_FALSE(numberOf1sEven(7));
	EXPECT_TRUE(numberOf1sEven(0xFFFFFFFFu));
	EXPECT_FALSE(numberOf1sEven(0x80000000u));
}

TEST(NCube, TheCubeIsTheBitsOfItsVertexNumbersAboutTheOrigin)
{
	Vec<3, hcFloat> vertices[8];
	uint indices[36];
	createSimpleNCube<3>(vertices, indices);

	for (uint i = 0; i < 8; ++i)
		for (uint k = 0; k < 3; ++k)
			EXPECT_EQ(vertices[i][k], ((i >> k) & 1u) ? 0.5 : -0.5)									<< "vertex " << i << ", " << k;

	// from each vertex with an even number of 1 bits — 0, 3, 5, 6 — a triangle to each pair of its neighbours
	const uint expected[36] = {0, 1, 2,  0, 1, 4,  0, 2, 4,
							   3, 2, 1,  3, 2, 7,  3, 1, 7,
							   5, 4, 7,  5, 4, 1,  5, 7, 1,
							   6, 7, 4,  6, 7, 2,  6, 4, 2};
	for (uint n = 0; n < 36; ++n)
		EXPECT_EQ(indices[n], expected[n])														<< "index " << n;
}

TEST(NCube, TheHypercubeIsMadeInArraysOfItsOwn)
{
	Vec<4, hcFloat> *vertices = nullptr;
	uint *indices = nullptr;
	uint numVert = 0, numInd = 0;
	createSimpleNCube_new<4>(&vertices, &indices, numVert, numInd);

	ASSERT_EQ(numVert, 16u);
	ASSERT_EQ(numInd, 3u * 6u * 8u)																<< "3 indices, 6 pairs, 8 even vertices";
	for (uint i = 0; i < 16; ++i)
		for (uint k = 0; k < 4; ++k)
			EXPECT_EQ(vertices[i][k], ((i >> k) & 1u) ? 0.5 : -0.5)									<< "vertex " << i << ", " << k;

	uint n = 0;
	for (uint i = 0; i < 16; ++i)
	{
		if (std::popcount(i) % 2 != 0)
			continue;
		for (uint j = 0; j < 3; ++j)
			for (uint k = j + 1; k < 4; ++k)
			{
				EXPECT_EQ(indices[n++], i);
				EXPECT_EQ(indices[n++], i ^ (1u << j))												<< "the neighbour across axis " << j;
				EXPECT_EQ(indices[n++], i ^ (1u << k))												<< "the neighbour across axis " << k;
			}
	}
	EXPECT_EQ(n, numInd);
	delete [] vertices;
	delete [] indices;
}

//------------------------------------------------------------------------------------------------------------
// the bugs

TEST_F(hcDObjectND_, ACopyIsAsVisibleAsItsOriginal)
{
	// OB1: the copy constructor made a copy invisible, the assignment visible — whatever the original
	Object3D shown(*triangle(orange));
	Object3D hidden(*triangle(blue));
	hidden.visible = false;

	EXPECT_TRUE(Object3D(shown).visible);
	EXPECT_FALSE(Object3D(hidden).visible);

	Object3D assigned;
	assigned = hidden;
	EXPECT_FALSE(assigned.visible);
	assigned = shown;
	EXPECT_TRUE(assigned.visible);
}

TEST_F(hcDObjectND_, VerticesAreNoFragmentOutside3D)
{
	// OB2: in 2D and 4D, createFragment made nothing, and an empty fragment was appended
	VecVertexData2D vertices[2];
	uint indices[2] = {0, 1};
	hcDObjectND<2, 5> flat;
	flat.init();
	EXPECT_EQ(flat.appendFragment(vertices, indices, 2, 2, hcDrawOptions()), -1);
	EXPECT_EQ(flat.numOccupiedSlots, 0u);
}

//------------------------------------------------------------------------------------------------------------
// the contract since the refactoring

TEST_F(hcDObjectND_, AMoveCopies)
{
	// with its copy operations declared, the object has no moves, and std::move copies - the original keeps what it
	// had. Left so while hcSetStorage's moves crashed (refactor/BUGS.md, hcSet; fixed in hcCore 1.2.1)
	Object3D original(*triangle(orange));
	const Fragment3D *held = &original[0];
	const Object3D moved(std::move(original));
	EXPECT_EQ(original.numOccupiedSlots, 1u);
	EXPECT_EQ(&original[0], held);
	ASSERT_EQ(moved.numOccupiedSlots, 1u);
	EXPECT_NE(&moved[0], held);
}

TEST_F(hcDObjectND_, EveryDimensionIsMadeWhereItIsUsed)
{
	// no explicit instantiations in the header any more: each dimension instantiates where it is used
	const hcDObjectND<2, 5> flat;
	const hcDObjectND<4, 7> deep;
	EXPECT_TRUE(flat.visible);
	EXPECT_EQ(deep.numOccupiedSlots, 0u);
}

// the constructor that takes a fragment over is explicit: no object made by accident from a fragment
static_assert(!std::is_convertible_v<Fragment3D &, Object3D>);
static_assert(std::is_copy_constructible_v<Object3D> && std::is_copy_assignable_v<Object3D>);
// a move is a copy, which can throw: flips deliberately when the object gets moves of its own
static_assert(std::is_move_constructible_v<Object3D> && !std::is_nothrow_move_constructible_v<Object3D>);
// polymorphic (update(), dump()), so deleting one through the base is safe: the destructor is virtual, hcSetStorage's
static_assert(std::has_virtual_destructor_v<Object3D>);
