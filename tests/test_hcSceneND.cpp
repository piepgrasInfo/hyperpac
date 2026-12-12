// Characterization tests for engine/hcSceneND — the base of the 2D and 3D scenes: a set of objects it does not own,
// each with its instances (world transformations it is drawn at; raw arrays then, vectors since physicsWrapper's
// gate) and the light sources. Written before the refactoring, against the code as it was
// (refactor/units/engine/hcSceneND/plan.md). Where that behaviour was a bug, the test describes the correct behaviour
// and names the bug's id (SN1-SN4; the plan, refactor/BUGS.md).
//
// The scene is abstract (draw(), prepareDraw()): the tests draw nothing, through a scene of their own. Objects hold
// texture containers: the tests run in the GL context without a display (tests/support/headlessGL.h).

#include "tests/support/headlessGL.h"	// first: GLEW before GL

#include <gtest/gtest.h>

#include "engine/hcSceneND.h"
#include "engine/hcDObjectND.h"

#include <cstdio>
#include <memory>
#include <string>
#include <type_traits>
#include <vector>

namespace {

// a scene that draws nothing
template<uint dim, uint vboDim>
class Scene : public hcSceneND<dim, vboDim>{
public:
	void draw(GLuint) override {}
private:
	void prepareDraw() override {}
};

using Scene3D	= Scene<3, 9>;
using Object3D	= hcDObjectND<3, 9>;

MatrixNxN<4, float> moved(float x)
{
	MatrixNxN<4, float> tf;
	tf.loadIdentity();
	tf(0, 3) = x;
	return tf;
}

bool same(const MatrixNxN<4, float> &a, const MatrixNxN<4, float> &b)
{
	for (uint i = 0; i < 4; ++i)
		for (uint j = 0; j < 4; ++j)
			if (a(i, j) != b(i, j))
				return false;
	return true;
}

class hcSceneND_ : public HeadlessGL {};

}	// namespace

//------------------------------------------------------------------------------------------------------------
// the scene

TEST_F(hcSceneND_, AFreshSceneHasRoomForObjectsAndOneInstanceEach)
{
	const Scene3D scene;
	ASSERT_EQ(scene.numMaxSlots, 256u);
	for (uint i = 0; i < scene.numMaxSlots; i += 51)
	{
		EXPECT_EQ(scene.instances[i].size(), 1u)																<< "slot " << i;
		EXPECT_EQ(scene.numFreeInstances[i], 1u);
		EXPECT_EQ(scene.firstFreeInstance[i], 0u);
		EXPECT_FALSE(scene.instances[i][0].occupied);
	}
	EXPECT_EQ(scene.numLightsources, 0u);
	EXPECT_EQ(scene.lightsources[0], nullptr);
}

TEST_F(hcSceneND_, AnAppendedObjectIsPlacedByItsWorldTransformation)
{
	Scene3D scene;
	Object3D object;
	ASSERT_EQ(scene.appendObject(object, moved(2.0f)), 0);
	EXPECT_TRUE(same(scene.instances[0][0].transformation, moved(2.0f)));
	EXPECT_TRUE(scene.instances[0][0].occupied);
	EXPECT_EQ(scene.numFreeInstances[0], 0u);
	EXPECT_EQ(scene.firstFreeInstance[0], 1u);
	EXPECT_EQ(object.containingScene, &scene);
	EXPECT_EQ(object.myIDInScene, 0u);
	EXPECT_TRUE(scene.isAppended(object));
	EXPECT_EQ(&scene[0], &object)																		<< "held, not copied";

	Object3D another;
	EXPECT_FALSE(scene.isAppended(another));
	EXPECT_EQ(scene.appendObject(another), 1)															<< "placed by default";
	EXPECT_TRUE(same(scene.instances[1][0].transformation, moved(0.0f)))								<< "the identity - not "
																										   "identity3D, which is one "
																										   "once the engine has started";
}

TEST_F(hcSceneND_, AnotherInstanceMakesRoomForTenMore)
{
	Scene3D scene;
	Object3D object;
	scene.appendObject(object, moved(1.0f));
	EXPECT_EQ(scene.appendInstance(0, moved(3.0f)), 1);
	ASSERT_EQ(scene.instances[0].size(), 11u);
	EXPECT_TRUE(same(scene.instances[0][0].transformation, moved(1.0f)));
	EXPECT_TRUE(same(scene.instances[0][1].transformation, moved(3.0f)));
	EXPECT_TRUE(scene.instances[0][1].occupied);
	for (uint j = 2; j < 11; ++j)
	{
		EXPECT_FALSE(scene.instances[0][j].occupied)														<< "instance " << j;
		EXPECT_TRUE(same(scene.instances[0][j].transformation, moved(0.0f)))								<< "instance " << j;
	}
}

TEST_F(hcSceneND_, A2DSceneTakesThreeByThreeTransformations)
{
	Scene<2, 5> scene;
	hcDObjectND<2, 5> object;
	MatrixNxN<3, float> tf;
	tf.loadIdentity();
	tf(1, 2) = 0.5f;
	ASSERT_EQ(scene.appendObject(object, tf), 0);
	EXPECT_EQ(scene.instances[0][0].transformation(1, 2), 0.5f);
}

TEST_F(hcSceneND_, DumpCountsTheSlots)
{
	const Scene3D scene;
	testing::internal::CaptureStdout();
	scene.dump();
	std::fflush(stdout);
	const std::string printed = testing::internal::GetCapturedStdout();
	EXPECT_EQ(printed, "SceneND::dump:\nnumMaxSlots: 256, numFreeSlots: 256\n");
}

//------------------------------------------------------------------------------------------------------------
// the bugs

TEST_F(hcSceneND_, MoreRoomKeepsTheInstancesFlags)
{
	// SN1: createNewInstanceSlots copied a row pointer where it meant a flag - every old instance came out occupied
	Scene3D scene;
	Object3D object;
	scene.appendObject(object);
	scene.appendInstance(0, moved(3.0f));														// 11 instances, 2 occupied
	scene.createNewInstanceSlots(0, 5);
	ASSERT_EQ(scene.instances[0].size(), 16u);
	EXPECT_TRUE(scene.instances[0][0].occupied);
	EXPECT_TRUE(scene.instances[0][1].occupied);
	for (uint j = 2; j < 16; ++j)
		EXPECT_FALSE(scene.instances[0][j].occupied)														<< "instance " << j;
	EXPECT_TRUE(same(scene.instances[0][1].transformation, moved(3.0f)));
}

TEST_F(hcSceneND_, EachInstanceGetsASlotOfItsOwn)
{
	// SN2: the search for a free instance read rows, not flags, and the new room was not counted free: a second
	// instance overwrote the first
	Scene3D scene;
	Object3D object;
	scene.appendObject(object);
	EXPECT_EQ(scene.appendInstance(0, moved(1.0f)), 1);
	EXPECT_EQ(scene.appendInstance(0, moved(2.0f)), 2);
	EXPECT_TRUE(same(scene.instances[0][1].transformation, moved(1.0f)));
	EXPECT_TRUE(same(scene.instances[0][2].transformation, moved(2.0f)));
	for (uint k = 3; k < 15; ++k)
		EXPECT_EQ(scene.appendInstance(0, moved(static_cast<float>(k))), static_cast<int>(k))			<< "past the first room too";
}

TEST_F(hcSceneND_, MoreObjectsThanTheFirstRoomAreEachPlaced)
{
	// SN3: the instance arrays stayed sized for 256 objects when the set grew - the 257th wrote past them
	Scene3D scene;
	std::vector<std::unique_ptr<Object3D>> objects;
	for (uint i = 0; i < 300; ++i)
	{
		objects.push_back(std::make_unique<Object3D>());
		ASSERT_EQ(scene.appendObject(*objects.back(), moved(static_cast<float>(i))), static_cast<int>(i));
	}
	ASSERT_GE(scene.numMaxSlots, 300u);
	for (uint i = 0; i < 300; i += 7)
	{
		EXPECT_TRUE(same(scene.instances[i][0].transformation, moved(static_cast<float>(i))))			<< "object " << i;
		EXPECT_EQ(scene.instances[i].size(), 1u)															<< "object " << i;
	}
	EXPECT_EQ(scene.instances[scene.numMaxSlots - 1].size(), 1u)											<< "room for the next";
}

TEST_F(hcSceneND_, AnObjectInARemovedObjectsSlotStartsAfresh)
{
	// SN4: removing an object left its instances in its slot, for the next object there
	Scene3D scene;
	Object3D removed;
	scene.appendObject(removed, moved(1.0f));
	scene.appendInstance(0, moved(2.0f));
	EXPECT_GE(scene.removeElement(removed), 0);

	Object3D next;
	ASSERT_EQ(scene.appendObject(next, moved(5.0f)), 0)												<< "the same slot";
	EXPECT_EQ(scene.instances[0].size(), 1u);
	EXPECT_TRUE(scene.instances[0][0].occupied);
	EXPECT_TRUE(same(scene.instances[0][0].transformation, moved(5.0f)));
	EXPECT_EQ(scene.numFreeInstances[0], 0u)															<< "no underflow";
	EXPECT_EQ(scene.firstFreeInstance[0], 1u);
}

//------------------------------------------------------------------------------------------------------------
// the contract since the refactoring

TEST_F(hcSceneND_, AnObjectNotInTheSceneIsNotRemoved)
{
	Scene3D scene;
	Object3D inside, outside;
	scene.appendObject(inside, moved(1.0f));
	EXPECT_EQ(scene.removeElement(outside), -1);
	EXPECT_TRUE(scene.isAppended(inside));
	EXPECT_TRUE(same(scene.instances[0][0].transformation, moved(1.0f)))								<< "its instance untouched";
}

TEST_F(hcSceneND_, InitEmptiesAGrownScene)
{
	// ASan and LeakSanitizer watch the arrays freed: grown, then emptied, then the scene destroyed
	Scene3D scene;
	std::vector<std::unique_ptr<Object3D>> objects;
	for (uint i = 0; i < 260; ++i)
	{
		objects.push_back(std::make_unique<Object3D>());
		scene.appendObject(*objects.back());
	}
	scene.appendInstance(259, moved(2.0f));
	scene.init();
	EXPECT_EQ(scene.numMaxSlots, 256u);
	EXPECT_EQ(scene.numOccupiedSlots, 0u);
	EXPECT_EQ(scene.instances[255].size(), 1u);
}

// drawn by the derived scenes; not copyable; destroyed through the base
static_assert(std::is_abstract_v<hcSceneND<3, 9>>);
static_assert(!std::is_copy_constructible_v<Scene3D> && !std::is_copy_assignable_v<Scene3D>);
static_assert(std::has_virtual_destructor_v<hcSceneND<2, 5>>);
