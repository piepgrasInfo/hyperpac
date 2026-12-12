// Characterization tests for engine/physicsWrapper — Bullet physics for hcScene3D: an object's physical properties
// and collision shapes (PhysicalObject, every hcDObject3D's physObj) and the world that simulates a scene's objects
// (PhysicalWorld, a scene's when made with physics). Written before the refactoring, against the code as it was
// (refactor/units/engine/physicsWrapper/plan.md). Physics had never worked in this tree — the first object appended
// stopped it (PW1, PW2) — so most tests describe the correct behaviour and name the bug's id (PW1-PW10: the plan and
// refactor/BUGS.md); each was shown failing before its fix. What a body is stays as it was (rigid-bodies.pdf).
//
// The objects make textures and the scene draws: the tests run in the GL context without a display
// (tests/support/headlessGL.h), and read where a scene draws an object back from its shader's uniforms.

#include "tests/support/headlessGL.h"	// first: GLEW before GL

#include <gtest/gtest.h>

#include "engine/physicsWrapper.h"
#include "engine/hcScene3D.h"
#include "engine/hcDObject3D.h"
#include "engine/hcDFragment3D.h"
#include "engine/math/hcVecConstants.h"

#include <array>
#include <cmath>
#include <memory>
#include <type_traits>
#include <utility>
#include <vector>

namespace {

// the uniforms the scene sets, each one used, so that none is optimised away
const char *vertexShader = R"(#version 330 core
layout(location = 0) in vec3 position;
uniform mat4 tf_ModelWorld;
uniform mat4 tf_MVP;
uniform mat4 tf_DepthBiasMVP;
out vec4 trace;
void main()
{
	gl_Position	= tf_MVP * vec4(position, 1.0);
	trace		= tf_ModelWorld * vec4(position, 1.0) + tf_DepthBiasMVP * vec4(position, 1.0);
}
)";

const char *fragmentShader = R"(#version 330 core
in vec4 trace;
out vec4 colour;
void main()
{
	colour = vec4(1.0) + 0.000001 * trace;
}
)";

GLuint program()
{
	const auto compiled = [](GLenum kind, const char *source)
	{
		const GLuint shader = glCreateShader(kind);
		glShaderSource(shader, 1, &source, nullptr);
		glCompileShader(shader);
		return shader;
	};
	const GLuint made = glCreateProgram();
	const GLuint vs = compiled(GL_VERTEX_SHADER, vertexShader), fs = compiled(GL_FRAGMENT_SHADER, fragmentShader);
	glAttachShader(made, vs);
	glAttachShader(made, fs);
	glLinkProgram(made);
	glDeleteShader(vs);
	glDeleteShader(fs);
	return made;
}

// a 64 x 64 framebuffer with depth and the program, bound while it lives
class Canvas
{
public:
	GLuint prog = program();

	Canvas()
	{
		glGenFramebuffers(1, &framebuffer);
		glGenRenderbuffers(2, buffers);
		glBindFramebuffer(GL_FRAMEBUFFER, framebuffer);
		glBindRenderbuffer(GL_RENDERBUFFER, buffers[0]);
		glRenderbufferStorage(GL_RENDERBUFFER, GL_RGBA8, 64, 64);
		glFramebufferRenderbuffer(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_RENDERBUFFER, buffers[0]);
		glBindRenderbuffer(GL_RENDERBUFFER, buffers[1]);
		glRenderbufferStorage(GL_RENDERBUFFER, GL_DEPTH24_STENCIL8, 64, 64);
		glFramebufferRenderbuffer(GL_FRAMEBUFFER, GL_DEPTH_STENCIL_ATTACHMENT, GL_RENDERBUFFER, buffers[1]);
		glViewport(0, 0, 64, 64);
	}
	~Canvas()
	{
		glBindFramebuffer(GL_FRAMEBUFFER, 0);
		glDeleteRenderbuffers(2, buffers);
		glDeleteFramebuffers(1, &framebuffer);
		glDeleteProgram(prog);
	}
	Canvas(const Canvas &) = delete;
	Canvas &operator=(const Canvas &) = delete;

	// the last fragment drawn's model-world transformation, row by row (the scene uploads with transpose)
	std::array<float, 16> modelWorld() const
	{
		std::array<float, 16> columns{}, rows{};
		glGetUniformfv(prog, glGetUniformLocation(prog, "tf_ModelWorld"), columns.data());
		for (uint i = 0; i < 4; ++i)
			for (uint j = 0; j < 4; ++j)
				rows[i * 4 + j] = columns[j * 4 + i];
		return rows;
	}

	// where the last object drawn has its origin - a fragment at the origin maps it to its instance's translation
	std::array<float, 3> origin() const
	{
		const std::array<float, 16> m = modelWorld();
		return {m[3] / m[15], m[7] / m[15], m[11] / m[15]};
	}

private:
	GLuint framebuffer = 0;
	GLuint buffers[2] = {};
};

MatrixNxN<4, float> placed(float x, float y, float z)
{
	MatrixNxN<4, float> tf;
	tf.loadIdentity();
	tf(0, 3) = x;
	tf(1, 3) = y;
	tf(2, 3) = z;
	return tf;
}

// a ball of radius 0.5 and mass 1, its one fragment at its origin; physical when given a shape
hcDObject3D *ball(bool shaped = true)
{
	auto *object = new hcDObject3D(*new hcDSphere3D(origin3D, 0.5f));
	if(shaped)
	{
		object->physObj.init(1);
		object->physObj.setSphereShape(0.5f);
		object->physObj.mass = 1.0f;
	}
	return object;
}

// a static floor whose top is at z = 0
hcDObject3D *floorBox()
{
	auto *object = new hcDObject3D(*new hcDOrthotope3D(20.0f, 20.0f, 1.0f));
	object->physObj.init(1);
	object->physObj.setBoxShape(20.0f, 20.0f, 1.0f);
	object->physObj.mass = 0.0f;
	return object;
}

void stepFor(hcScene3D &scene, float seconds)
{
	for(float t = 0.0f; t < seconds; t += 1.0f / 60)
		scene.stepPhysicalWorld(1.0f / 60);
}

class physicsWrapper_ : public HeadlessGL {};

}	// namespace

//------------------------------------------------------------------------------------------------------------
// an object's physical properties

TEST_F(physicsWrapper_, ADefaultObjectHasNoShapes)
{
	const PhysicalObject object;
	EXPECT_TRUE(object.collisionShapes.empty());
}

TEST_F(physicsWrapper_, AnObjectMadeForFragmentsHasEmptyShapesAndNoProperties)
{
	const PhysicalObject object(3);
	ASSERT_EQ(object.collisionShapes.size(), 3u);
	for(uint i=0; i<3; ++i)
		EXPECT_EQ(object.collisionShapes[i]->getShapeType(), EMPTY_SHAPE_PROXYTYPE)					<< "shape " << i;
	EXPECT_EQ(object.mass, 0.0f);
	EXPECT_EQ(object.restitution, 0.0f);
	EXPECT_EQ(object.friction, 0.0f);
	EXPECT_EQ(object.linDamping, 0.0f);
	EXPECT_EQ(object.angDamping, 0.0f);
}

TEST_F(physicsWrapper_, TheFirstShapeCanBeASphereOrABox)
{
	PhysicalObject object(1);
	object.setSphereShape(0.75f);
	ASSERT_EQ(object.collisionShapes[0]->getShapeType(), SPHERE_SHAPE_PROXYTYPE);
	EXPECT_FLOAT_EQ(static_cast<btSphereShape *>(object.collisionShapes[0].get())->getRadius(), 0.75f);

	object.setBoxShape(2.0f, 4.0f, 6.0f);
	ASSERT_EQ(object.collisionShapes[0]->getShapeType(), BOX_SHAPE_PROXYTYPE);
	const btVector3 half = static_cast<btBoxShape *>(object.collisionShapes[0].get())->getHalfExtentsWithMargin();
	EXPECT_FLOAT_EQ(half.x(), 1.0f);
	EXPECT_FLOAT_EQ(half.y(), 2.0f);
	EXPECT_FLOAT_EQ(half.z(), 3.0f);
}

TEST_F(physicsWrapper_, AFirstShapeKeepsTheProperties)
{
	// my own, from PW1/PW8's fix (cda5714): a shape given to an object without shapes went through init(1), which
	// set the properties back to 0
	PhysicalObject object;
	object.mass			= 2.0f;
	object.friction		= 0.5f;
	object.setSphereShape(1.0f);
	EXPECT_EQ(object.mass, 2.0f);
	EXPECT_EQ(object.friction, 0.5f);
}

//------------------------------------------------------------------------------------------------------------
// a scene's world

TEST_F(physicsWrapper_, ASceneWithoutPhysicsLeavesItsObjectsWhereTheyAre)
{
	Canvas canvas;
	const std::unique_ptr<hcDObject3D> object(ball());										// outlives the scene
	hcScene3D scene;
	scene.appendObject(*object, placed(1.0f, 2.0f, 5.0f));
	stepFor(scene, 1.0f);
	scene.draw(canvas.prog);
	EXPECT_EQ(canvas.origin(), (std::array<float, 3>{1.0f, 2.0f, 5.0f}));
}

TEST_F(physicsWrapper_, AnEmptyWorldStepsAndGoes)
{
	auto *scene = new hcScene3D(true);
	stepFor(*scene, 0.5f);
	delete scene;
}

//------------------------------------------------------------------------------------------------------------
// the bugs

TEST_F(physicsWrapper_, AnObjectWithoutShapesIsNotSimulated)
{
	// PW1: an object as constructed has no shapes, and appending it to a physics scene loaded through null
	Canvas canvas;
	const std::unique_ptr<hcDObject3D> object(ball(false));								// outlives the scene
	hcScene3D scene(true);
	scene.appendObject(*object, placed(1.0f, 2.0f, 5.0f));
	stepFor(scene, 1.0f);
	scene.draw(canvas.prog);
	EXPECT_EQ(canvas.origin(), (std::array<float, 3>{1.0f, 2.0f, 5.0f}))						<< "where it was put";
}

TEST_F(physicsWrapper_, SettingTheFirstShapeKeepsTheOthers)
{
	// PW8: the setters freed the shapes but the first, which leaked, and left garbage in their place
	PhysicalObject object(3);
	object.setSphereShape(0.5f);
	ASSERT_EQ(object.collisionShapes.size(), 3u);
	EXPECT_EQ(object.collisionShapes[0]->getShapeType(), SPHERE_SHAPE_PROXYTYPE);
	EXPECT_EQ(object.collisionShapes[1]->getShapeType(), EMPTY_SHAPE_PROXYTYPE);
	EXPECT_EQ(object.collisionShapes[2]->getShapeType(), EMPTY_SHAPE_PROXYTYPE);

	PhysicalObject none;
	none.setBoxShape(1.0f, 1.0f, 1.0f);
	ASSERT_EQ(none.collisionShapes.size(), 1u)																	<< "a first shape made";
	EXPECT_EQ(none.collisionShapes[0]->getShapeType(), BOX_SHAPE_PROXYTYPE);
	EXPECT_EQ(none.mass, 0.0f)																		<< "and defined properties";
}

TEST_F(physicsWrapper_, ABodyStartsWhereItIsPlaced)
{
	// PW2: the world read and wrote the scene's float transformations as Matrix4x4, doubles - a heap overflow
	Canvas canvas;
	auto *scene = new hcScene3D(true);
	hcDObject3D *object = ball();
	scene->appendObject(*object, placed(1.0f, 2.0f, 5.0f));
	scene->draw(canvas.prog);
	const std::array<float, 3> at = canvas.origin();
	EXPECT_NEAR(at[0], 1.0f, 1e-5f);
	EXPECT_NEAR(at[1], 2.0f, 1e-5f);
	EXPECT_NEAR(at[2], 5.0f, 1e-5f);
	delete scene;
	delete object;
}

TEST_F(physicsWrapper_, ABallFallsOntoTheFloorAndStays)
{
	Canvas canvas;
	auto *scene = new hcScene3D(true);
	hcDObject3D *ground = floorBox();
	hcDObject3D *object = ball();
	scene->appendObject(*ground, placed(0.0f, 0.0f, -0.5f));
	scene->appendObject(*object, placed(0.0f, 0.0f, 5.0f));
	stepFor(*scene, 0.5f);
	scene->draw(canvas.prog);
	const float falling = canvas.origin()[2];
	EXPECT_LT(falling, 5.0f)																		<< "it fell";
	EXPECT_GT(falling, 0.5f);
	stepFor(*scene, 4.0f);
	scene->draw(canvas.prog);
	EXPECT_NEAR(canvas.origin()[2], 0.5f, 0.05f)													<< "on the floor";
	EXPECT_NEAR(canvas.origin()[0], 0.0f, 0.05f);
	delete scene;
	delete object;
	delete ground;
}

TEST_F(physicsWrapper_, APhysicsSceneWithBodiesGoesCleanly)
{
	// PW3: the destructor deleted the dynamics world, then removed every body from it through the null pointer
	auto *scene = new hcScene3D(true);
	hcDObject3D *object = ball();
	scene->appendObject(*object, placed(0.0f, 0.0f, 5.0f));
	stepFor(*scene, 0.1f);
	delete scene;																					// LeakSanitizer watches the bodies go
	delete object;
}

TEST_F(physicsWrapper_, AnotherInstanceFallsToo)
{
	// PW5: an instance appended to a physics scene got no body, and the draw read its motion state
	Canvas canvas;
	auto *scene = new hcScene3D(true);
	hcDObject3D *ground = floorBox();
	hcDObject3D *object = ball();
	scene->appendObject(*ground, placed(0.0f, 0.0f, -0.5f));
	scene->appendObject(*object, placed(-2.0f, 0.0f, 5.0f));
	scene->appendInstance(object->myIDInScene, placed(2.0f, 0.0f, 3.0f));
	stepFor(*scene, 4.0f);
	scene->draw(canvas.prog);																		// the second instance is drawn last
	EXPECT_NEAR(canvas.origin()[0], 2.0f, 0.05f);
	EXPECT_NEAR(canvas.origin()[2], 0.5f, 0.05f);
	delete scene;
	delete object;
	delete ground;
}

TEST_F(physicsWrapper_, ARemovedObjectLeavesTheWorld)
{
	// PW6: removing an object left its bodies in the world, simulated, and never deleted
	Canvas canvas;
	auto *scene = new hcScene3D(true);
	hcDObject3D *first = ball(), *second = ball();
	scene->appendObject(*first, placed(0.0f, 0.0f, 5.0f));
	ASSERT_GE(scene->removeObject(*first), 0);
	scene->appendObject(*second, placed(3.0f, 0.0f, 5.0f));										// the same slot
	scene->draw(canvas.prog);
	EXPECT_NEAR(canvas.origin()[0], 3.0f, 1e-5f)													<< "its own body";
	delete scene;																					// LeakSanitizer: the first's bodies too
	delete first;
	delete second;
}

TEST_F(physicsWrapper_, MoreObjectsThanTheFirstRoomEachHaveABody)
{
	// PW7: the world took the scene's arrays once, sized for 256 objects
	Canvas canvas;
	auto *scene = new hcScene3D(true);
	std::vector<hcDObject3D *> balls;
	for(uint i=0; i<300; ++i)
	{
		balls.push_back(ball());
		scene->appendObject(*balls.back(), placed(static_cast<float>(i), 0.0f, 5.0f));
	}
	scene->draw(canvas.prog);																		// the last appended drawn last
	EXPECT_NEAR(canvas.origin()[0], 299.0f, 1e-3f);
	EXPECT_NEAR(canvas.origin()[2], 5.0f, 1e-5f);
	delete scene;
	for(hcDObject3D *b : balls)
		delete b;
}

TEST_F(physicsWrapper_, AHalfTurnIsPlacedAsSuch)
{
	// PW9: the placement's quaternion divided by sqrt(1 + trace) / 2, which is 0 for a half turn
	Canvas canvas;
	auto *scene = new hcScene3D(true);
	hcDObject3D *object = ball();
	object->physObj.mass = 0.0f;																	// static: it stays put
	MatrixNxN<4, float> halfTurn = placed(1.0f, 0.0f, 0.0f);
	halfTurn(1, 1) = -1.0f;																			// a half turn about x
	halfTurn(2, 2) = -1.0f;
	scene->appendObject(*object, halfTurn);
	scene->draw(canvas.prog);
	const std::array<float, 16> m = canvas.modelWorld();
	const MatrixNxN<4, float> expected = halfTurn * object->TFmodel * (*object)[0].TFfrag;			// as the scene draws
	for(uint k=0; k<16; ++k)
		EXPECT_NEAR(m[k], expected.content[k], 1e-5f)												<< "entry " << k;
	delete scene;
	delete object;
}

TEST_F(physicsWrapper_, AScaledPlacementKeepsItsRotation)
{
	// PW9: the quaternion read the scaled entries as a rotation's; a body has no scale, so the turn is what is kept
	Canvas canvas;
	auto *scene = new hcScene3D(true);
	hcDObject3D *object = ball();
	object->physObj.mass = 0.0f;
	MatrixNxN<4, float> scaledTurn = placed(0.0f, 3.0f, 0.0f);
	scaledTurn(0, 0) = 0.0f;	scaledTurn(0, 1) = -2.0f;										// a quarter turn about z, doubled
	scaledTurn(1, 0) = 2.0f;	scaledTurn(1, 1) = 0.0f;
	scaledTurn(2, 2) = 2.0f;
	scene->appendObject(*object, scaledTurn);
	scene->draw(canvas.prog);
	const std::array<float, 16> m = canvas.modelWorld();
	const float x = m[0] / m[15], y = m[4] / m[15];													// where x points
	EXPECT_NEAR(std::atan2(y, x), 1.5707963f, 1e-4f)												<< "a quarter turn";
	EXPECT_NEAR(m[7] / m[15], 3.0f, 1e-5f);
	delete scene;
	delete object;
}

//------------------------------------------------------------------------------------------------------------
// the contract since the refactoring: the world on its own

TEST_F(physicsWrapper_, ARayFindsABodyByItsIndices)
{
	// the commented-out bulletWorld app picks a body so, and pushes it
	PhysicalWorld world;
	world.init();
	PhysicalObject sphere;
	sphere.setSphereShape(1.0f);
	sphere.mass = 1.0f;
	world.appendRigidBodyInstance(3, 1, sphere, placed(0.0f, 0.0f, 5.0f));

	btCollisionWorld::ClosestRayResultCallback hit(btVector3(0, 0, 20), btVector3(0, 0, -20));
	world.dynamics()->rayTest(btVector3(0, 0, 20), btVector3(0, 0, -20), hit);
	ASSERT_TRUE(hit.hasHit());
	const auto *indices = static_cast<const ThreeUints *>(hit.m_collisionObject->getUserPointer());
	EXPECT_EQ(indices->i, 3u);
	EXPECT_EQ(indices->j, 1u);
	EXPECT_EQ(indices->k, 0u);
	EXPECT_EQ(hit.m_collisionObject, world.rigidBody(3, 1, 0));
	EXPECT_EQ(world.rigidBody(3, 1, 1), nullptr)													<< "one shape, one body";
	EXPECT_EQ(world.rigidBody(3, 0, 0), nullptr);
}

TEST_F(physicsWrapper_, APushedBodyMoves)
{
	PhysicalWorld world;
	world.init();
	PhysicalObject sphere;
	sphere.setSphereShape(1.0f);
	sphere.mass = 1.0f;
	world.appendRigidBodyInstance(0, 0, sphere, placed(0.0f, 0.0f, 0.0f));
	world.rigidBody(0, 0, 0)->applyCentralImpulse(btVector3(2, 0, 0));							// 2 m/s along x
	for(uint frame=0; frame<30; ++frame)															// half a second, a frame at a time
		world.stepSimulation(1.0f / 60);
	MatrixNxN<4, float> at = placed(0.0f, 0.0f, 0.0f);
	world.getWorldTransformation(0, 0, at);
	EXPECT_NEAR(at(0, 3), 1.0f, 2.0f / 60)															<< "half a second at 2 m/s, within a frame";
	EXPECT_LT(at(2, 3), 0.0f)																		<< "and falling";
}

TEST_F(physicsWrapper_, ALongStepAdvancesSevenSubstepsAtMost)
{
	// Bullet's step: at most 7 substeps of 1/60 s - the time beyond is not simulated
	PhysicalWorld world;
	world.init();
	PhysicalObject sphere;
	sphere.setSphereShape(1.0f);
	sphere.mass = 1.0f;
	world.appendRigidBodyInstance(0, 0, sphere, placed(0.0f, 0.0f, 0.0f));
	world.rigidBody(0, 0, 0)->applyCentralImpulse(btVector3(2, 0, 0));
	world.stepSimulation(0.5f);
	MatrixNxN<4, float> at = placed(0.0f, 0.0f, 0.0f);
	world.getWorldTransformation(0, 0, at);
	EXPECT_NEAR(at(0, 3), 2.0f * 7 / 60, 1e-3f);
}

TEST_F(physicsWrapper_, AnObjectsBodiesGoAndTheOthersStay)
{
	PhysicalWorld world;
	world.init();
	PhysicalObject sphere;
	sphere.setSphereShape(1.0f);
	world.appendRigidBodyInstance(0, 0, sphere, placed(0.0f, 0.0f, 0.0f));
	world.appendRigidBodyInstance(0, 4, sphere, placed(3.0f, 0.0f, 0.0f));
	world.appendRigidBodyInstance(1, 0, sphere, placed(6.0f, 0.0f, 0.0f));
	ASSERT_EQ(world.dynamics()->getNumCollisionObjects(), 3);
	world.removeRigidBodies(0);
	EXPECT_EQ(world.dynamics()->getNumCollisionObjects(), 1)										<< "both instances of slot 0";
	EXPECT_EQ(world.rigidBody(0, 4, 0), nullptr);
	EXPECT_NE(world.rigidBody(1, 0, 0), nullptr);
}

TEST_F(physicsWrapper_, AnInstancePlacedAgainStartsAfresh)
{
	PhysicalWorld world;
	world.init();
	PhysicalObject sphere;
	sphere.setSphereShape(1.0f);
	world.appendRigidBodyInstance(0, 0, sphere, placed(0.0f, 0.0f, 0.0f));
	world.appendRigidBodyInstance(0, 0, sphere, placed(5.0f, 0.0f, 0.0f));
	EXPECT_EQ(world.dynamics()->getNumCollisionObjects(), 1);
	MatrixNxN<4, float> at = placed(0.0f, 0.0f, 0.0f);
	world.getWorldTransformation(0, 0, at);
	EXPECT_FLOAT_EQ(at(0, 3), 5.0f);
}

TEST_F(physicsWrapper_, AWorldNotMadeSimulatesNothing)
{
	PhysicalWorld world;
	PhysicalObject sphere;
	sphere.setSphereShape(1.0f);
	world.appendRigidBodyInstance(0, 0, sphere, placed(1.0f, 0.0f, 0.0f));
	world.stepSimulation(1.0f);
	EXPECT_EQ(world.dynamics(), nullptr);
	EXPECT_EQ(world.rigidBody(0, 0, 0), nullptr);
	MatrixNxN<4, float> at = placed(1.0f, 2.0f, 3.0f);
	world.getWorldTransformation(0, 0, at);
	EXPECT_EQ(at(1, 3), 2.0f)																		<< "left as it is";

	world.init();
	world.clear();
	world.init();																					// again, cleanly
	world.appendRigidBodyInstance(0, 0, sphere, placed(1.0f, 0.0f, 0.0f));
	EXPECT_NE(world.rigidBody(0, 0, 0), nullptr);
}

TEST_F(physicsWrapper_, EachShapeIsABodyAndTheFirstPlacesTheInstance)
{
	// the model as it is, until rigid-bodies.pdf is decided
	PhysicalWorld world;
	world.init();
	PhysicalObject twoShapes(2);
	twoShapes.setBoxShape(1.0f, 1.0f, 1.0f);
	twoShapes.mass = 1.0f;
	world.appendRigidBodyInstance(0, 0, twoShapes, placed(0.0f, 0.0f, 0.0f));
	ASSERT_NE(world.rigidBody(0, 0, 1), nullptr);
	world.rigidBody(0, 0, 1)->applyCentralImpulse(btVector3(0, 5, 0));							// the second moves alone
	for(uint frame=0; frame<30; ++frame)
		world.stepSimulation(1.0f / 60);
	MatrixNxN<4, float> at = placed(0.0f, 0.0f, 0.0f);
	world.getWorldTransformation(0, 0, at);
	EXPECT_NEAR(at(1, 3), 0.0f, 1e-4f)																<< "placed by the first";
}

TEST_F(physicsWrapper_, AMovedObjectTakesItsShapes)
{
	PhysicalObject from(2);
	from.mass = 3.0f;
	const btCollisionShape *first = from.collisionShapes[0].get();
	const PhysicalObject to(std::move(from));
	ASSERT_EQ(to.collisionShapes.size(), 2u);
	EXPECT_EQ(to.collisionShapes[0].get(), first);
	EXPECT_EQ(to.mass, 3.0f);
}

// PW10: the implicit copy shared the shapes, and the second to go freed them again: not copyable
static_assert(!std::is_copy_constructible_v<PhysicalObject> && !std::is_copy_assignable_v<PhysicalObject>);
static_assert(std::is_nothrow_move_constructible_v<PhysicalObject> && std::is_nothrow_move_assignable_v<PhysicalObject>);
// Bullet holds the bodies by address: a world is neither copied nor moved
static_assert(!std::is_copy_constructible_v<PhysicalWorld> && !std::is_move_constructible_v<PhysicalWorld>);
static_assert(!std::is_convertible_v<uint, PhysicalObject>);										// explicit
