// Characterization tests for engine/hcDObject4D — a drawable 4D object: hcDObjectND<4, 7> for the 4D fragments of
// hcDFragment4D.h. Parked: nothing uses it (refactor/NOTES.md); refactored as decided at hcDObject3D's gate. Written
// before the refactoring (refactor/units/engine/hcDObject4D/plan.md); the last tests pin the contract it was given.
//
// An object makes a texture of its fragment's colour: the tests run in a GL context without a display
// (tests/support/headlessGL.h), and are skipped where there is none.

#include "tests/support/headlessGL.h"	// first: GLEW before GL

#include <gtest/gtest.h>

#include "engine/hcDObject4D.h"
#include "engine/hcDFragment4D.h"

#include <cstdio>
#include <string>
#include <type_traits>

namespace {

void expectIdentity(const MatrixNxN<5, float> &m)
{
	for (uint i = 0; i < 5; ++i)
		for (uint j = 0; j < 5; ++j)
			EXPECT_EQ(m(i, j), i == j ? 1.0f : 0.0f)												<< "(" << i << ", " << j << ")";
}

class hcDObject4D_ : public HeadlessGL {};

}	// namespace

TEST_F(hcDObject4D_, ADefaultObjectIsEmpty)
{
	const hcDObject4D object;
	EXPECT_EQ(object.numOccupiedSlots, 0u);
	EXPECT_EQ(object.texContainer.numOccupiedSlots, 0u);
	expectIdentity(object.TFmodel);
}

TEST_F(hcDObject4D_, InitWithAFragmentTakesItAndItsColour)
{
	hcDObject4D object;
	auto *tesseract = new CubeSimple4D(1.0);
	testing::internal::CaptureStderr();
	object.init(*tesseract);
	testing::internal::GetCapturedStderr();
	ASSERT_EQ(object.numOccupiedSlots, 1u);
	EXPECT_EQ(&object[0], tesseract);
	EXPECT_EQ(object.texContainer.numOccupiedSlots, 1u);

	object.init();
	EXPECT_EQ(object.numOccupiedSlots, 0u);
}

TEST_F(hcDObject4D_, ACopyHasFragmentsOfItsOwn)
{
	hcDObject4D original;
	testing::internal::CaptureStderr();
	original.init(*new CubeSimple4D(1.0));
	original.TFmodel(0, 4) = 2.0f;
	const hcDObject4D copy(original);
	hcDObject4D assigned;
	assigned = original;
	testing::internal::GetCapturedStderr();
	ASSERT_EQ(copy.numOccupiedSlots, 1u);
	EXPECT_NE(&copy[0], &original[0]);
	EXPECT_EQ(copy[0].numVertices, 16u);
	EXPECT_EQ(copy.TFmodel(0, 4), 2.0f);
	ASSERT_EQ(assigned.numOccupiedSlots, 1u);
	EXPECT_EQ(assigned.TFmodel(0, 4), 2.0f);
}

TEST_F(hcDObject4D_, DumpNamesTheClass)
{
	const hcDObject4D object;
	testing::internal::CaptureStdout();
	object.dump();
	std::fflush(stdout);
	const std::string printed = testing::internal::GetCapturedStdout();
	EXPECT_EQ(printed.substr(0, printed.find('\n')), "Dumping hcDObject4D.");
}

//------------------------------------------------------------------------------------------------------------
// the contract since the refactoring

TEST_F(hcDObject4D_, AnObjectIsMadeFromAFragment)
{
	auto *tesseract = new CubeSimple4D(1.0);
	testing::internal::CaptureStderr();
	const hcDObject4D object(*tesseract);
	testing::internal::GetCapturedStderr();
	ASSERT_EQ(object.numOccupiedSlots, 1u);
	EXPECT_EQ(&object[0], tesseract);
}

// made from a fragment only on purpose; copies generated; no data of its own
static_assert(!std::is_convertible_v<hcDFragmentND<4, 7> &, hcDObject4D>);
static_assert(std::is_constructible_v<hcDObject4D, CubeSimple4D &>);
static_assert(std::is_copy_constructible_v<hcDObject4D> && std::is_copy_assignable_v<hcDObject4D>);
static_assert(std::has_virtual_destructor_v<hcDObject4D>);
static_assert(sizeof(hcDObject4D) == sizeof(hcDObjectND<4, 7>));
