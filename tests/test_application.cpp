// Tests for engine/application — so far the applications' keys: which application binds which.
//
// Every application is a singleton made by exemplar(), with a scene that makes GL objects: the tests run in
// a context without a display (tests/support/headlessGL.h). The star system's keys are tested with it,
// in tests/test_hcStarSystem.cpp.

#include "tests/support/headlessGL.h"	// first: GLEW before GL

#include <gtest/gtest.h>

#include "engine/application.h"

#include <cmath>
#include <string>
#include <type_traits>
#include <utility>

namespace {

class Application_ : public HeadlessGL {};

}	// namespace

TEST_F(Application_, DelaunayBindsPageUpAndDown)
{
	const Delaunay &delaunay = Delaunay::exemplar(0, HeadlessGL::window());

	EXPECT_TRUE(delaunay.keyBindings().binds(GLFW_KEY_PAGE_UP));
	EXPECT_TRUE(delaunay.keyBindings().binds(GLFW_KEY_PAGE_DOWN));
	EXPECT_EQ(delaunay.keyBindings().list().size(), 2u);
}

TEST_F(Application_, TheTestScenesBindNoMoreThanTheStartView)
{
	EXPECT_TRUE(test2Dapp::exemplar(0, HeadlessGL::window()).keyBindings().list().empty());
	const KeyBindings &keys = test3Dapp::exemplar(0, HeadlessGL::window()).keyBindings();
	EXPECT_TRUE(keys.binds(GLFW_KEY_HOME))							<< "Home: the start view";
	EXPECT_EQ(keys.list().size(), 1u)								<< "its camera's keys are held, and polled";
}

//------------------------------------------------------------------------------------------------------------
// characterization, before the unit's refactoring (refactor/units/engine/application/plan.md). The applications
// are singletons: what one test does to one, the next finds.

namespace {

// a linked program to draw with: the scenes check GL's errors, and program 0 has no uniforms to set. Its uniforms
// are none of the scenes', whose glUniform calls are then ignored, as GL ignores location -1
GLuint someProgram()
{
	static const GLuint program = []{
		const char *vertex = "#version 330 core\nlayout(location = 0) in vec4 position;\n"
							 "void main(){ gl_Position = position; }\n";
		const char *fragment = "#version 330 core\nout vec4 colour;\nvoid main(){ colour = vec4(1.0); }\n";
		const GLuint made = glCreateProgram();
		for (const auto &[kind, source] : {std::pair{GL_VERTEX_SHADER, vertex}, std::pair{GL_FRAGMENT_SHADER, fragment}})
		{
			const GLuint shader = glCreateShader(kind);
			glShaderSource(shader, 1, &source, nullptr);
			glCompileShader(shader);
			glAttachShader(made, shader);
			glDeleteShader(shader);
		}
		glLinkProgram(made);
		return made;
	}();
	return program;
}

// a 4 x 4 rotation in the plane of axes a and b, from rest, as test3Dapp turns its 3D cubes
Matrix4x4 planeTurn(uint a, uint b, hcFloat angle)
{
	MatrixNxN<4, hcFloat> turn;
	turn.loadIdentity();
	turn.rotatePlane(a, b, angle);
	Matrix4x4 result;
	for (uint i = 0; i < 4; ++i)
		for (uint j = 0; j < 4; ++j)
			result(i, j) = static_cast<float>(turn(i, j));
	return result;
}

}	// namespace

TEST_F(Application_, BeforeItsFirstFrameDelaunayCounts1300Points)
{
	// AP3: numPoints was set by init() only, and Page Up and Down are bound before it: from 0, the singleton's
	// zeroed storage, before the first frame
	EXPECT_EQ(Delaunay::exemplar(0, HeadlessGL::window()).numPoints, 1300u);
}

TEST_F(Application_, TheApplicationsHaveTheirTitles)
{
	EXPECT_EQ(std::string(test2Dapp::exemplar(0, HeadlessGL::window()).title), "2D Test");
	EXPECT_EQ(std::string(test3Dapp::exemplar(0, HeadlessGL::window()).title), "3D Test");
	EXPECT_EQ(std::string(Delaunay::exemplar(0, HeadlessGL::window()).title), "Delaunay");
}

TEST_F(Application_, TheTestSceneOf3DHasACubeTurningInEachBasicPlane)
{
	test3Dapp &app = test3Dapp::exemplar(0, HeadlessGL::window());
	app.programID = someProgram();
	testing::internal::CaptureStdout();
	app.drawFunc(0.25f);
	app.drawFunc(0.25f);
	testing::internal::GetCapturedStdout();
	EXPECT_TRUE(app.initialized);
	ASSERT_EQ(app.planeCubes3D.size(), 3u);
	EXPECT_EQ(app.planeCubes4D.size(), 6u);
	EXPECT_EQ(app.planeCubes5D.size(), 10u);
	EXPECT_EQ(app.scene.lastOccSlot(), 29u)													<< "30 objects";
	EXPECT_FLOAT_EQ(app.planeClock, 0.5f);
	for (const auto &cube : app.planeCubes3D)
	{
		const Matrix4x4 expected = planeTurn(cube.a, cube.b, 0.5);
		for (uint i = 0; i < 4; ++i)
			for (uint j = 0; j < 4; ++j)
				EXPECT_NEAR(cube.object->TFmodel(i, j), expected(i, j), 1e-6)				<< cube.a << cube.b;
	}
}

TEST_F(Application_, TheTestSceneOf2DIsMadeAnewEachFrame)
{
	test2Dapp &app = test2Dapp::exemplar(0, HeadlessGL::window());
	app.programID = someProgram();
	const Vec2D before = app.v2;
	app.drawFunc(0.5f);
	const uint objects = app.test.lastOccSlot();
	app.drawFunc(0.5f);
	EXPECT_EQ(app.test.lastOccSlot(), objects)												<< "the same objects, not more";
	EXPECT_EQ(objects, 9u)																	<< "10 objects";
	EXPECT_NEAR(app.v2.length(), before.length(), 1e-6)									<< "turned, one radian a second";
	EXPECT_NEAR(std::atan2(app.v2[1], app.v2[0]) - std::atan2(before[1], before[0]), 1.0, 1e-6);
}

TEST_F(Application_, DelaunayStartsFromSixSeedPoints)
{
	// SphericalDelaunyTriangulation::createTriangulation_proj() fell off its end without returning its bool: GCC
	// trapped there, SIGILL - the Delaunay application could not be shown (TS1, src/delaunayTriangulationSpherical)
	Delaunay &delaunay = Delaunay::exemplar(0, HeadlessGL::window());
	delaunay.init();
	EXPECT_EQ(delaunay.numPoints, 1300u);
	EXPECT_EQ(delaunay.dataStorage.numOccupiedSlots, 6u);
	EXPECT_TRUE(delaunay.initialized);
	EXPECT_EQ(delaunay.test3D.lastOccSlot(), 0u)											<< "the seeds, as points";
}

//------------------------------------------------------------------------------------------------------------
// the contract, after the refactoring

static_assert(!std::is_copy_constructible_v<Application> && !std::is_copy_assignable_v<Application>);
static_assert(!std::is_copy_constructible_v<test3Dapp> && !std::is_copy_constructible_v<Delaunay>, "singletons");
static_assert(std::has_virtual_destructor_v<Application>,							"held by pointer to the base");
static_assert(std::is_same_v<decltype(Application::title), std::string>,			"AP1");

TEST_F(Application_, The3DTestOwnsEveryObjectInItsScene)
{
	// AP2: each object the scene holds is one of the app's, and none twice
	test3Dapp &app = test3Dapp::exemplar(0, HeadlessGL::window());
	app.programID = someProgram();
	testing::internal::CaptureStdout();
	app.drawFunc(0.0f);
	testing::internal::GetCapturedStdout();
	ASSERT_EQ(app.objects.size(), app.scene.lastOccSlot() + 1u);
	for (uint slot = 0; slot <= app.scene.lastOccSlot(); ++slot)
		EXPECT_EQ(&app.scene.objectAt(slot), app.objects[slot].get())							<< "slot " << slot;
	EXPECT_EQ(app.tessi, app.objects[7].get())													<< "the tesseract's";
}

TEST_F(Application_, The3DTestsStartViewIsInFrontOfTheWallOfCubes)
{
	test3Dapp &app = test3Dapp::exemplar(0, HeadlessGL::window());
	app.programID = someProgram();
	testing::internal::CaptureStdout();
	app.drawFunc(0.0f);																			// started, if it was not
	testing::internal::GetCapturedStdout();
	// the wall: the 3D cubes' column at x = -14, the 5D ones' last at x = -3, rows from y = 1 to 7, at z = 0
	const auto inFrontOfTheWall = [&app]
	{
		EXPECT_FLOAT_EQ(app.scene.camera.pos[0], -8.55f)										<< "the wall's middle";
		EXPECT_FLOAT_EQ(app.scene.camera.pos[1], 4.0f);
		EXPECT_FLOAT_EQ(app.scene.camera.pos[2], 7.4f)											<< "so near that it fills the width";
	};
	inFrontOfTheWall();																			// where init() put it
	app.scene.camera.setPos(Vec3D(30.0, -2.0, 50.0));											// the user flew away
	app.startView();																			// Home
	inFrontOfTheWall();
}
