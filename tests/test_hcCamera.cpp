// Characterization tests for engine/hcCamera — the cameras every 3D scene and the 4D→3D projection view through:
// the view matrix (the inverse of the camera's orientation: position and frame), lookat, moving and turning in
// the camera's own frame, and control(), the mouse and keyboard steering. Written before the refactoring,
// against the code as it was (refactor/units/engine/hcCamera/plan.md). Where that behaviour was a bug, the test
// describes the correct behaviour and names the bug's id (CA1, CA3; the plan and refactor/BUGS.md): both fixed.
// The static_asserts pin the value-type contract the refactoring gave the cameras.
//
// No GL: control() reads GLFW's input, and this binary defines the three calls it makes — the seam of
// tests/test_drawfunc.cpp — so the tests hold keys and buttons and place the cursor.

#include <gtest/gtest.h>

#include "engine/hcCamera.h"
#include <GL/glew.h>
#include <GLFW/glfw3.h>
#include "engine/hcWindowState.h"
#include "engine/hcProjection.h"
#include "engine/math/hcMatrix.h"
#include "engine/math/hcVec.h"

#include <array>
#include <cmath>
#include <initializer_list>
#include <set>
#include <type_traits>

namespace {

std::set<int> keysDown;					// what the fake keyboard reports as held
std::set<int> buttonsDown;				// the fake mouse's held buttons
double cursorX = 0, cursorY = 0;		// the fake cursor

}	// namespace

// the seam: these replace libglfw's for this binary
int glfwGetKey(GLFWwindow * /*window*/, int key)
{
	return keysDown.count(key) ? GLFW_PRESS : GLFW_RELEASE;
}

int glfwGetMouseButton(GLFWwindow * /*window*/, int button)
{
	return buttonsDown.count(button) ? GLFW_PRESS : GLFW_RELEASE;
}

void glfwGetCursorPos(GLFWwindow * /*window*/, double *x, double *y)
{
	*x = cursorX;
	*y = cursorY;
}

namespace {

constexpr double tolerance = 1e-5;

// the camera's matrix applied to a point: its coordinates in the camera's frame
template<uint dim>
std::array<double, dim> view(const MatrixNxN<dim + 1, float> &m, const std::array<double, dim> &p)
{
	std::array<double, dim> out{};
	for (uint i = 0; i < dim; ++i)
	{
		double sum = m(i, dim);
		for (uint j = 0; j < dim; ++j)
			sum += m(i, j) * p[j];
		out[i] = sum;
	}
	return out;
}

void expectVec(const Vec3D &v, double x, double y, double z, const char *what)
{
	EXPECT_NEAR(v[0], x, tolerance) << what;
	EXPECT_NEAR(v[1], y, tolerance) << what;
	EXPECT_NEAR(v[2], z, tolerance) << what;
}

double dot(const Vec3D &a, const Vec3D &b)	{ return a[0] * b[0] + a[1] * b[1] + a[2] * b[2]; }
double length(const Vec3D &a)				{ return std::sqrt(dot(a, a)); }

// the input seam and the globals control() reads, reset for every test
class hcCamera3DControl : public ::testing::Test
{
protected:
	void SetUp() override
	{
		keysDown.clear();
		buttonsDown.clear();
		cursorX = windowState().width / 2.0;				// the centre: no mouse movement
		cursorY = windowState().height / 2.0;
	}
};

}	// namespace

//------------------------------------------------------------------------------------------------------------
// the contract: cameras are values — matrices, vectors and a projection, copied and assigned by the compiler
// (zoomSensitivity, once a const member that forbade the assignment, is static constexpr); a projection does
// not turn into a camera by itself

static_assert(std::is_trivially_copyable_v<hcCamera3D>);
static_assert(std::is_trivially_copyable_v<hcCamera4D>);
static_assert(std::is_copy_assignable_v<hcCamera3D> && std::is_copy_assignable_v<hcCamera4D>);
static_assert(!std::is_convertible_v<hcPerspectiveProjection3D, hcCamera3D>);
static_assert(!std::is_convertible_v<hcPerspectiveProjection4D, hcCamera4D>);
static_assert(hcCamera3D::zoomSensitivity == -0.02);

//------------------------------------------------------------------------------------------------------------
// hcCameraND

TEST(hcCameraND, ADefaultCameraIsTheIdentity)
{
	const hcCameraND<3> cam;
	for (uint i = 0; i < 4; ++i)
		for (uint j = 0; j < 4; ++j)
		{
			const float identity = i == j ? 1.0f : 0.0f;
			EXPECT_EQ(cam(i, j), identity);
			EXPECT_EQ(cam.orientation(i, j), identity);
			EXPECT_EQ(cam.inv_orientation(i, j), identity);
		}
	for (uint i = 0; i < 3; ++i)
		EXPECT_EQ(cam.pos[i], 0.0f);
}

TEST(hcCameraND, SettingThePositionLeavesTheMatrixForUpdate)
{
	hcCamera3D cam;
	cam.setPos(Vec3D(1.0, 2.0, 3.0));
	EXPECT_EQ(cam.pos[2], 3.0f);
	EXPECT_EQ(cam(2, 3), 0.0f)								<< "not moved until update()";
	cam.update();
	EXPECT_EQ(cam(2, 3), -3.0f);
}

//------------------------------------------------------------------------------------------------------------
// hcCamera3D

TEST(hcCamera3D, ADefaultCameraAtTheOriginLooksDownMinusZ)
{
	const hcCamera3D cam;
	expectVec(cam.up, 0, 1, 0, "up");
	expectVec(cam.right, 1, 0, 0, "right");
	for (uint i = 0; i < 4; ++i)
		for (uint j = 0; j < 4; ++j)
			EXPECT_EQ(cam(i, j), i == j ? 1.0f : 0.0f);
	const hcPerspectiveProjection3D defaultProjection;
	EXPECT_EQ(cam.projection.right, defaultProjection.right);
}

TEST(hcCamera3D, TheViewMatrixMovesTheWorldToTheCamera)
{
	const hcCamera3D cam(hcPerspectiveProjection3D(), Vec3D(1.0, 2.0, 3.0));
	const auto atCamera = view<3>(cam, {1, 2, 3});
	const auto ahead = view<3>(cam, {1, 2, 2});
	for (uint i = 0; i < 3; ++i)
		EXPECT_NEAR(atCamera[i], 0.0, tolerance);
	EXPECT_NEAR(ahead[2], -1.0, tolerance)					<< "one unit ahead: -z";
}

TEST(hcCamera3D, LookatPutsTheTargetStraightAhead)
{
	for (const auto &[from, to] : {std::pair{Vec3D(0.0, 0.0, 5.0), Vec3D(0.0, 0.0, 0.0)},		// along the default up
	                               std::pair{Vec3D(5.0, 0.0, 0.0), Vec3D(0.0, 0.0, 0.0)},
	                               std::pair{Vec3D(1.0, -2.0, 3.0), Vec3D(-4.0, 0.5, 2.0)},
	                               std::pair{Vec3D(80.0, 0.0, 0.0), Vec3D(0.0, 0.0, 0.0)}})
	{
		hcCamera3D cam;
		cam.setPos(from);
		cam.lookat(to);
		const auto target = view<3>(cam, {to[0], to[1], to[2]});
		const double distance = std::hypot(to[0] - from[0], to[1] - from[1], to[2] - from[2]);
		EXPECT_NEAR(target[0], 0.0, 1e-4);
		EXPECT_NEAR(target[1], 0.0, 1e-4);
		EXPECT_NEAR(target[2], -distance, 1e-4);
		EXPECT_NEAR(dot(cam.up, cam.right), 0.0, tolerance);
		EXPECT_NEAR(length(cam.up), 1.0, tolerance);
		EXPECT_NEAR(length(cam.right), 1.0, tolerance);
	}
}

TEST(hcCamera3D, LookatKeepsTheWorldsUpDirectionUp)
{
	hcCamera3D cam;
	cam.setPos(Vec3D(5.0, 0.0, 0.0));
	cam.lookat(Vec3D(0.0, 0.0, 0.0));						// the default up direction: +z
	expectVec(cam.up, 0, 0, 1, "up");
	expectVec(cam.right, 0, 1, 0, "right");
}

TEST(hcCamera3D, TranslatingMovesInTheCamerasFrame)
{
	hcCamera3D cam;
	cam.setPos(Vec3D(5.0, 0.0, 0.0));
	cam.lookat(Vec3D(0.0, 0.0, 0.0));						// right +y, up +z, looking along -x
	cam.translate(0, 0, -1);
	expectVec(Vec3D(cam.pos[0], cam.pos[1], cam.pos[2]), 4, 0, 0, "forward");
	cam.translate(1, 0, 0);
	expectVec(Vec3D(cam.pos[0], cam.pos[1], cam.pos[2]), 4, 1, 0, "right");
	cam.translate(0, 1, 0);
	expectVec(Vec3D(cam.pos[0], cam.pos[1], cam.pos[2]), 4, 1, 1, "up");
}

TEST(hcCamera3D, YawPitchAndRollTurnTheFrame)
{
	const double c = std::cos(0.3), s = std::sin(0.3);
	hcCamera3D yawed, pitched, rolled;
	yawed.yaw(0.3f);										// turns right: right swings back
	expectVec(yawed.right, c, 0, s, "yaw: right");
	expectVec(yawed.up, 0, 1, 0, "yaw: up");
	pitched.pitch(0.3f);									// looks down: up leans forward
	expectVec(pitched.right, 1, 0, 0, "pitch: right");
	expectVec(pitched.up, 0, c, -s, "pitch: up");
	rolled.roll(0.3f);
	expectVec(rolled.right, c, -s, 0, "roll: right");
	expectVec(rolled.up, s, c, 0, "roll: up");
}

TEST(hcCamera3D, UpdateMakesTheFrameOrthonormal)
{
	hcCamera3D cam;
	cam.right = Vec3D(1.0, 0.0, 0.0);
	cam.up = Vec3D(0.5, 2.0, 0.0);							// neither perpendicular nor unit
	cam.update();
	EXPECT_NEAR(dot(cam.up, cam.right), 0.0, tolerance);
	EXPECT_NEAR(length(cam.up), 1.0, tolerance);
	expectVec(cam.up, 0, 1, 0, "up, straightened");
}

TEST(hcCamera3D, ACopyIsTheSameCamera)
{
	hcCamera3D cam(hcPerspectiveProjection3D(1, 10, -1, 1, -1, 1), Vec3D(1.0, 2.0, 3.0));
	cam.yaw(0.4f);
	const hcCamera3D copy(cam);
	hcCamera3D assigned;
	assigned = cam;
	for (const hcCamera3D *c : std::initializer_list<const hcCamera3D *>{&copy, &assigned})
	{
		for (uint i = 0; i < 16; ++i)
		{
			EXPECT_EQ(c->content[i], cam.content[i]);
			EXPECT_EQ(c->projection.content[i], cam.projection.content[i]);
		}
		EXPECT_EQ(c->right[2], cam.right[2]);
		EXPECT_EQ(c->pos[1], cam.pos[1]);
	}
}

//------------------------------------------------------------------------------------------------------------
// hcCamera3D::control — the steering, through the input seam

TEST_F(hcCamera3DControl, TheKeysMoveAndRoll)
{
	hcCamera3D cam;
	keysDown = {GLFW_KEY_W};
	cam.control(0.5f, 0.1f, 0, 0, nullptr);
	expectVec(Vec3D(cam.pos[0], cam.pos[1], cam.pos[2]), 0, 0, -0.5, "W: forward");
	keysDown = {GLFW_KEY_D, GLFW_KEY_SPACE};
	cam.control(0.5f, 0.1f, 0, 0, nullptr);
	expectVec(Vec3D(cam.pos[0], cam.pos[1], cam.pos[2]), 0.5, 0.5, -0.5, "D and space: right and up");
	keysDown = {GLFW_KEY_E};
	cam.control(0.5f, 0.3f, 0, 0, nullptr);
	expectVec(cam.right, std::cos(0.3), -std::sin(0.3), 0, "E: roll");
}

TEST_F(hcCamera3DControl, TheMouseTurnsTheCamera)
{
	hcCamera3D cam;
	cursorX += 100;											// 100 px right: yaw by 100 * 0.001
	cam.control(0.5f, 0.1f, 0, 0, nullptr);
	expectVec(cam.right, std::cos(0.1), 0, std::sin(0.1), "yawed");
}

TEST_F(hcCamera3DControl, TheWheelZooms)
{
	hcCamera3D cam;
	const float fov = cam.projection.fov;
	cam.control(0.5f, 0.1f, 0, 1, nullptr);
	EXPECT_NEAR(cam.projection.fov, fov - 0.02f, 1e-5)		<< "up: narrower";
	cam.control(0.5f, 0.1f, 0, -1, nullptr);
	EXPECT_NEAR(cam.projection.fov, fov, 1e-5)				<< "down: back";
}

TEST_F(hcCamera3DControl, TheLeftButtonPansInsteadOfTurning)
{
	hcCamera3D cam;
	buttonsDown = {GLFW_MOUSE_BUTTON_LEFT};
	cursorX += 10;
	cursorY += 20;
	const double pan = (cam.projection.top - cam.projection.bottom) * 1000;
	cam.control(0.5f, 0.1f, 0, 0, nullptr);
	expectVec(cam.right, 1, 0, 0, "not turned");
	expectVec(Vec3D(cam.pos[0], cam.pos[1], cam.pos[2]), -10 * 0.001 * pan, 20 * 0.001 * pan, 0, "panned");
}

TEST_F(hcCamera3DControl, TheRightButtonPansToo)
{
	// CA3: the pan tested the left button twice
	hcCamera3D cam;
	buttonsDown = {GLFW_MOUSE_BUTTON_RIGHT};
	cursorX += 10;
	cam.control(0.5f, 0.1f, 0, 0, nullptr);
	expectVec(cam.right, 1, 0, 0, "not turned");
	EXPECT_LT(cam.pos[0], 0.0f)								<< "panned left";
}

//------------------------------------------------------------------------------------------------------------
// hcCamera4D

TEST(hcCamera4D, ADefaultCameraIsTheIdentityUntilUpdated)
{
	hcCamera4D cam;
	for (uint i = 0; i < 5; ++i)
		for (uint j = 0; j < 5; ++j)
			EXPECT_EQ(cam(i, j), i == j ? 1.0f : 0.0f);
	EXPECT_EQ(cam.over[3], 1.0);
	cam.setPos(Vec<4, float>(Vec4D(1.0, 2.0, 3.0, 4.0)));
	cam.update();
	const auto atCamera = view<4>(cam, {1, 2, 3, 4});
	for (uint i = 0; i < 4; ++i)
		EXPECT_NEAR(atCamera[i], 0.0, tolerance);
}

TEST(hcCamera4D, ACopyIsTheSameCamera)
{
	hcCamera4D cam;
	cam.setPos(Vec<4, float>(Vec4D(1.0, 2.0, 3.0, 4.0)));
	cam.update();
	const hcCamera4D copy(cam);
	hcCamera4D assigned;
	assigned = cam;
	for (const hcCamera4D *c : std::initializer_list<const hcCamera4D *>{&copy, &assigned})
		for (uint i = 0; i < 25; ++i)
			EXPECT_EQ(c->content[i], cam.content[i]);
}

TEST(hcCamera4D, CopyTakesTheWholeCamera)
{
	// CA1: copy() took the projection and the matrices, not up, right, over
	hcCamera4D source, target;
	source.right = Vec4D(0.0, 1.0, 0.0, 0.0);
	source.up = Vec4D(-1.0, 0.0, 0.0, 0.0);
	source.over = Vec4D(0.0, 0.0, 0.0, -1.0);
	target.copy(source);
	EXPECT_EQ(target.right[1], 1.0);
	EXPECT_EQ(target.up[0], -1.0);
	EXPECT_EQ(target.over[3], -1.0);
}

//------------------------------------------------------------------------------------------------------------
// the defaults that were engine/negotiator's: the standard camera, the identity camera, the sensitivities

TEST(hcCamera3D, ADefaultCameraHasTheWindowsAspect)
{
	// the standard camera was a default camera made during static initialisation, with aspect 1 (the run logs)
	const hcCamera3D camera;
	EXPECT_FLOAT_EQ(camera.projection.planes[0], -0.1f);
	EXPECT_FLOAT_EQ(camera.projection.planes[1],  0.1f);
	EXPECT_FLOAT_EQ(camera.projection.planes[2], -0.1f);
	EXPECT_FLOAT_EQ(camera.projection.planes[3],  0.1f);
	EXPECT_FLOAT_EQ(camera.projection.planes[4],  0.1f);
	EXPECT_FLOAT_EQ(camera.projection.planes[5],  100000.0f);
}

TEST(hcCamera3D, TheSensitivitiesAreConstants)
{
	static_assert(hcCamera3D::mouseSensitivity == 0.001f);		// initGlobals() set it; 0 before, in the tests
	EXPECT_DOUBLE_EQ(hcCamera3D::zoomSensitivity, -0.02);
}

TEST(hcCamera4D, TheIdentityCameraLeavesPointsAsTheyAre)
{
	const hcCamera4D identity = identityCamera4D();
	for(uint i = 0; i < 5; ++i)
		for(uint j = 0; j < 5; ++j)
		{
			EXPECT_EQ(identity(i, j), i == j ? 1.0f : 0.0f)						<< i << ", " << j;
			EXPECT_EQ(identity.projection(i, j), i == j ? 1.0f : 0.0f)				<< i << ", " << j;
		}
	EXPECT_FLOAT_EQ(identity.projection.planes[0], -1.0f)						<< "the planes as made";
	EXPECT_FLOAT_EQ(identity.projection.planes[1],  1.0f);
}
