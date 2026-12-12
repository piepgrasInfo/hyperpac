// Characterization tests for engine/hcDObject2D — a drawable 2D object: hcDObjectND<2, 5> for the 2D fragments, what
// scene 0 and the overlays hold. Written before the refactoring, against the code as it was
// (refactor/units/engine/hcDObject2D/plan.md); the last tests pin the contract the refactoring gave the class.
//
// Objects make textures and hold uploaded fragments: the tests run in a GL context without a display
// (tests/support/headlessGL.h), and are skipped where there is none.

#include "tests/support/headlessGL.h"	// first: GLEW before GL

#include <gtest/gtest.h>

#include "engine/hcDObject2D.h"
#include "engine/hcDFragment2D.h"
#include "engine/hcTools.h"

#include <cstdio>
#include <cstring>
#include <string>
#include <type_traits>
#include <vector>

namespace {

const uint orange = char2RGBA8(255, 128, 0, 255);

hcDRectangle2D *rectangle(uint colour)
{
	auto *fragment = new hcDRectangle2D(1.5f, 0.5f);
	fragment->drawOptions.color = colour;
	return fragment;
}

std::vector<uint> vertexBits(const hcDFragmentND<2, 5> &frag)
{
	std::vector<uint> bits(frag.numVertices * 5);
	for (uint i = 0; i < frag.numVertices; ++i)
		std::memcpy(&bits[i * 5], frag.vbo_frag_data[i].content, 5 * sizeof(float));
	return bits;
}

void expectIdentity(const MatrixNxN<3, float> &m)
{
	for (uint i = 0; i < 3; ++i)
		for (uint j = 0; j < 3; ++j)
			EXPECT_EQ(m(i, j), i == j ? 1.0f : 0.0f)												<< "(" << i << ", " << j << ")";
}

class hcDObject2D_ : public HeadlessGL {};

}	// namespace

TEST_F(hcDObject2D_, ADefaultObjectIsEmpty)
{
	const hcDObject2D object;
	EXPECT_EQ(object.numOccupiedSlots, 0u);
	EXPECT_EQ(object.texContainer.numOccupiedSlots, 0u);
	EXPECT_TRUE(object.visible);
	expectIdentity(object.TFmodel);
}

TEST_F(hcDObject2D_, AnObjectFromAFragmentOwnsItAndMakesItsColourATexture)
{
	hcDRectangle2D *fragment = rectangle(orange);
	const hcDObject2D object(*fragment);
	ASSERT_EQ(object.numOccupiedSlots, 1u);
	EXPECT_EQ(&object[0], fragment)																<< "taken over, not copied";
	ASSERT_EQ(object.texContainer.numOccupiedSlots, 1u);
	EXPECT_EQ(object.texContainer[0].texture_data.at(0), orange);
	EXPECT_EQ(fragment->texturePointer, 0u);
	expectIdentity(object.TFmodel);
}

TEST_F(hcDObject2D_, InitWithAFragmentEmptiesItAndTakesTheFragment)
{
	hcDObject2D object(*rectangle(orange));
	object.TFmodel(0, 2) = 3.0f;
	auto *point = new hcDPoint2D(Vec2D(0.25, 0.5));
	object.init(*point);																		// as scene 0's objects are filled
	ASSERT_EQ(object.numOccupiedSlots, 1u);
	EXPECT_EQ(&object[0], point);
	expectIdentity(object.TFmodel);

	object.init();
	EXPECT_EQ(object.numOccupiedSlots, 0u);
}

TEST_F(hcDObject2D_, ACopyHasFragmentsOfItsOwn)
{
	hcDObject2D original(*rectangle(orange));
	original.TFmodel(1, 2) = 0.5f;
	const hcDObject2D copy(original);
	ASSERT_EQ(copy.numOccupiedSlots, 1u);
	EXPECT_NE(&copy[0], &original[0]);
	EXPECT_EQ(vertexBits(copy[0]), vertexBits(original[0]));
	EXPECT_EQ(copy.TFmodel(1, 2), 0.5f);

	hcDObject2D assigned;
	assigned = original;
	ASSERT_EQ(assigned.numOccupiedSlots, 1u);
	EXPECT_NE(assigned[0].vao, original[0].vao);
	EXPECT_EQ(assigned.TFmodel(1, 2), 0.5f);
}

TEST_F(hcDObject2D_, DumpNamesTheClass)
{
	const hcDObject2D object(*rectangle(orange));
	testing::internal::CaptureStdout();
	object.dump();
	std::fflush(stdout);
	const std::string printed = testing::internal::GetCapturedStdout();
	EXPECT_EQ(printed.substr(0, printed.find('\n')), "Dumping hcDObject2D:");
}

//------------------------------------------------------------------------------------------------------------
// the contract since the refactoring

TEST_F(hcDObject2D_, AnObjectHeldInASetIsOwnedByIt)
{
	// overlay.h keeps its objects in an hcSetStorage<hcDObject2D>, which takes them over and destroys them with
	// their fragments and textures (LeakSanitizer and ASan watch the delete under check-asan)
	hcSetStorage<hcDObject2D> objects;
	objects.init(2);
	auto *object = new hcDObject2D(*rectangle(orange));
	ASSERT_EQ(objects.appendElement(*object), 0);
	EXPECT_EQ(&objects[0], object)																<< "its address, not a copy";
	EXPECT_EQ(objects[0].numOccupiedSlots, 1u);
	objects.clear();
	EXPECT_EQ(objects.numOccupiedSlots, 0u);
}

// made from a fragment only on purpose; copies generated; no data of its own, so hcScene2D's cast of its base
// elements reads nothing they lack
static_assert(!std::is_convertible_v<hcDFragment2D &, hcDObject2D>);
static_assert(!std::is_convertible_v<hcDFragmentND<2, 5> &, hcDObject2D>);
static_assert(std::is_constructible_v<hcDObject2D, hcDRectangle2D &>);
static_assert(std::is_copy_constructible_v<hcDObject2D> && std::is_copy_assignable_v<hcDObject2D>);
static_assert(std::has_virtual_destructor_v<hcDObject2D>);
static_assert(sizeof(hcDObject2D) == sizeof(hcDObjectND<2, 5>));
