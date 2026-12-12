// Characterization tests for engine/hcScene3D — the 3D scene: hcSceneND for 3D objects, drawn through the 3D shader,
// with a parked shadow pass and parked physics. Written before the refactoring, against the code as it was
// (refactor/units/engine/hcScene3D/plan.md). Where a decision changed that behaviour, the test describes the decided
// behaviour and names it (the plan, refactor/BUGS.md).
//
// The scene draws: the tests run in the GL context without a display (tests/support/headlessGL.h), into a framebuffer
// of their own, with shaders of their own that have the 3D shaders' uniforms; what a draw computed is read back from
// the programs' uniforms.

#include "tests/support/headlessGL.h"	// first: GLEW before GL

#include <gtest/gtest.h>

#include "engine/hcScene3D.h"
#include "engine/hcWindowState.h"
#include "engine/hcDObject3D.h"
#include "engine/hcDFragment3D.h"

#include <array>
#include <cmath>
#include <cstdio>
#include <string>
#include <type_traits>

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

// the light's uniforms, as the 3D shader declares them, each one used
const char *litFragmentShader = R"(#version 330 core
in vec4 trace;
struct DirectionalLight { vec3 color; float ambientIntensity; vec3 direction; float diffuseIntensity; };
uniform DirectionalLight gDirectionalLight;
out vec4 colour;
void main()
{
	colour = vec4(gDirectionalLight.color + 0.000001 * gDirectionalLight.direction, 1.0)
			 * gDirectionalLight.ambientIntensity * gDirectionalLight.diffuseIntensity + 0.000001 * trace;
}
)";

const char *depthVertexShader = R"(#version 330 core
layout(location = 0) in vec3 position;
uniform mat4 tf_DepthMVP;
void main()
{
	gl_Position = tf_DepthMVP * vec4(position, 1.0);
}
)";

const char *depthFragmentShader = R"(#version 330 core
void main() {}
)";

GLuint program(const char *vertex, const char *fragment)
{
	const auto compiled = [](GLenum kind, const char *source)
	{
		const GLuint shader = glCreateShader(kind);
		glShaderSource(shader, 1, &source, nullptr);
		glCompileShader(shader);
		return shader;
	};
	const GLuint made = glCreateProgram(), vs = compiled(GL_VERTEX_SHADER, vertex), fs = compiled(GL_FRAGMENT_SHADER, fragment);
	glAttachShader(made, vs);
	glAttachShader(made, fs);
	glLinkProgram(made);
	glDeleteShader(vs);
	glDeleteShader(fs);
	return made;
}

// a 64 x 64 framebuffer with depth, bound while it lives
class Canvas
{
public:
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
	}
	Canvas(const Canvas &) = delete;
	Canvas &operator=(const Canvas &) = delete;

private:
	GLuint framebuffer = 0;
	GLuint buffers[2] = {};
};

// a matrix uniform, read back as the scene meant it (it uploads row by row, with transpose)
std::array<float, 16> uniform(GLuint prog, const char *name)
{
	std::array<float, 16> columns{}, rows{};
	glGetUniformfv(prog, glGetUniformLocation(prog, name), columns.data());
	for (uint i = 0; i < 4; ++i)
		for (uint j = 0; j < 4; ++j)
			rows[i * 4 + j] = columns[j * 4 + i];
	return rows;
}

std::array<float, 16> entries(const MatrixNxN<4, float> &m)
{
	std::array<float, 16> e{};
	for (uint k = 0; k < 16; ++k)
		e[k] = m.content[k];
	return e;
}

::testing::AssertionResult near(const std::array<float, 16> &a, const std::array<float, 16> &b)
{
	for (uint k = 0; k < 16; ++k)
		if (std::fabs(a[k] - b[k]) > 1e-5f * (1.0f + std::fabs(b[k])))
			return ::testing::AssertionFailure() << "entry " << k << ": " << a[k] << " vs " << b[k];
	return ::testing::AssertionSuccess();
}

Matrix4x4 translation(float x, float y, float z)
{
	Matrix4x4 m;
	m.loadIdentity();
	m.translate(x, y, z);
	return m;
}

MatrixNxN<4, float> quarterTurnAboutZ()
{
	MatrixNxN<4, float> m;
	m.loadIdentity();
	m(0, 0) = 0.0f;
	m(0, 1) = -1.0f;
	m(1, 0) = 1.0f;
	m(1, 1) = 0.0f;
	return m;
}

// an object of one fragment whose own transformation does not commute with a quarter turn: a 2 x 1 x 1 cuboid
hcDObject3D *cuboidTurned()
{
	auto *object = new hcDObject3D(*new hcDOrthotope3D(2.0f, 1.0f, 1.0f));
	object->TFmodel = quarterTurnAboutZ();
	return object;
}

class hcScene3D_ : public HeadlessGL {};

}	// namespace

//------------------------------------------------------------------------------------------------------------
// the scene

TEST_F(hcScene3D_, AFreshSceneIsEmpty)
{
	const hcScene3D scene;
	EXPECT_EQ(scene.lastOccSlot(), 0u);
	EXPECT_FALSE(scene.isOccupied(0));
}

TEST_F(hcScene3D_, EachSceneIsLitByALightOfItsOwn)
{
	// init() wrote the global stdLight and pointed the scene at it: a scene made later reset the light of every scene,
	// and a light set on one was everybody's (negotiator, round two). stdLight is gone.
	Canvas canvas;
	const GLuint prog = program(vertexShader, litFragmentShader);
	const auto lightColour = [prog]
	{
		std::array<float, 3> colour{};
		glGetUniformfv(prog, glGetUniformLocation(prog, "gDirectionalLight.color"), colour.data());
		return colour;
	};
	hcScene3D one;
	hcDObject3D object(*new hcDSphere3D(Vec3D(0.0, 0.0, 0.0), 0.5f));
	one.appendObject(object);
	one.draw(prog);
	EXPECT_EQ(lightColour(), (std::array<float, 3>{0.5f, 0.5f, 0.5f}))							<< "grey, its own";
	hcScene3D two;
	hcDirectionalLS red;
	red.setColor(1.0, 0.0, 0.0);
	two.setLight(red);
	one.draw(prog);
	EXPECT_EQ(lightColour(), (std::array<float, 3>{0.5f, 0.5f, 0.5f}))							<< "not another's";
	glDeleteProgram(prog);
}

TEST_F(hcScene3D_, AnAppendedObjectIsHandedOutAsA3DObject)
{
	hcScene3D scene;
	hcDObject3D object(*new hcDSphere3D(Vec3D(0.0, 0.0, 0.0), 0.5f));
	ASSERT_EQ(scene.appendObject(object, translation(1.0f, 0.0f, 0.0f)), 0);
	EXPECT_EQ(&scene[0], &object);
	EXPECT_EQ(&scene.objectAt(0), &object);
	EXPECT_TRUE(scene.isOccupied(0));
	EXPECT_TRUE(scene.isAppended(object));
	EXPECT_NE(object.containingScene, nullptr)															<< "recorded in the object";
}

TEST_F(hcScene3D_, ARemovedObjectIsOutOfTheScene)
{
	hcScene3D scene;
	hcDObject3D object(*new hcDSphere3D(Vec3D(0.0, 0.0, 0.0), 0.5f));
	scene.appendObject(object);
	testing::internal::CaptureStdout();
	EXPECT_EQ(scene.removeObject(object), 0);
	testing::internal::GetCapturedStdout();
	EXPECT_FALSE(scene.isAppended(object));
}

TEST_F(hcScene3D_, DumpNamesTheClass)
{
	const hcScene3D scene;
	testing::internal::CaptureStdout();
	scene.dump();
	std::fflush(stdout);
	const std::string printed = testing::internal::GetCapturedStdout();
	EXPECT_EQ(printed.substr(0, printed.find('\n')), "Dumping hcScene3D:");
}

//------------------------------------------------------------------------------------------------------------
// the decisions

TEST_F(hcScene3D_, AFragmentIsDrawnAtInstanceModelFragment)
{
	// the order decided at the gate: the object's model after the fragment's own, as bakeTF
	Canvas canvas;
	const GLuint prog = program(vertexShader, fragmentShader);
	hcScene3D scene;
	hcDObject3D *object = cuboidTurned();
	scene.appendObject(*object, translation(0.5f, 0.0f, 0.0f));
	scene.draw(prog);
	const MatrixNxN<4, float> expected = translation(0.5f, 0.0f, 0.0f) * object->TFmodel * (*object)[0].TFfrag;
	EXPECT_TRUE(near(uniform(prog, "tf_ModelWorld"), entries(expected)));
	glDeleteProgram(prog);
	delete object;
}

TEST_F(hcScene3D_, BothShadowPassesSeeTheSameModelWorld)
{
	// the parked shadows, fixed as decided: the depth pass left out TFmodel, the lookup TFfrag
	Canvas canvas;
	const GLuint prog = program(vertexShader, fragmentShader), depthProg = program(depthVertexShader, depthFragmentShader);
	hcScene3D scene;
	hcDirectionalLS light;
	light.setPos(Vec3D(2.0, 3.0, 4.0));
	light.shadowCam.lookat(Vec3D(0.0, 0.0, 0.0));
	light.shadowCam.update();
	scene.setLight(light);
	scene.enableShadows(depthProg);
	hcDObject3D *object = cuboidTurned();
	scene.appendObject(*object, translation(0.5f, 0.0f, 0.0f));
	scene.draw(prog);

	const MatrixNxN<4, float> modelWorld	= translation(0.5f, 0.0f, 0.0f) * object->TFmodel * (*object)[0].TFfrag;
	const MatrixNxN<4, float> depthMVP		= light.shadowCam.projection * light.shadowCam * modelWorld;
	MatrixNxN<4, float> bias;															// [0, 1] from [-1, 1]
	bias.loadZeroes();
	bias(0, 0) = bias(1, 1) = bias(2, 2) = 0.5f;
	bias(0, 3) = bias(1, 3) = bias(2, 3) = 0.5f;
	bias(3, 3) = 1.0f;
	EXPECT_TRUE(near(uniform(depthProg, "tf_DepthMVP"), entries(depthMVP)));
	EXPECT_TRUE(near(uniform(prog, "tf_DepthBiasMVP"), entries(bias * depthMVP)));
	glDeleteProgram(prog);
	glDeleteProgram(depthProg);
	delete object;
}

TEST_F(hcScene3D_, AScenesPhysicsStepsWhenAskedForAndIsQuietOtherwise)
{
	// the parked physics, fixed as decided: the constructor's flag was ignored, and stepping a scene without physics
	// dereferenced a null world
	hcScene3D still;
	still.stepPhysicalWorld(0.1f);																		// nothing to step
	hcScene3D moving(true);
	moving.stepPhysicalWorld(0.1f);
	SUCCEED();
}

//------------------------------------------------------------------------------------------------------------
// the contract since the refactoring

TEST_F(hcScene3D_, AnObjectAppendedWithoutTransformationIsAtTheIdentity)
{
	Canvas canvas;
	const GLuint prog = program(vertexShader, fragmentShader);
	hcScene3D scene;
	hcDObject3D *object = cuboidTurned();
	scene.appendObject(*object);
	scene.draw(prog);
	EXPECT_TRUE(near(uniform(prog, "tf_ModelWorld"), entries(object->TFmodel * (*object)[0].TFfrag)))	<< "not identity3D, "
																										   "zero before the engine";
	glDeleteProgram(prog);
	delete object;
}

TEST_F(hcScene3D_, AnotherInstanceIsDrawnWhereItWasPut)
{
	Canvas canvas;
	const GLuint prog = program(vertexShader, fragmentShader);
	hcScene3D scene;
	hcDObject3D *object = cuboidTurned();
	scene.appendObject(*object, translation(1.0f, 0.0f, 0.0f));
	EXPECT_EQ(scene.appendInstance(0, translation(0.0f, 2.0f, 0.0f)), 1);
	scene.draw(prog);																					// instance 1 drawn last
	EXPECT_TRUE(near(uniform(prog, "tf_ModelWorld"),
					 entries(translation(0.0f, 2.0f, 0.0f) * object->TFmodel * (*object)[0].TFfrag)));
	glDeleteProgram(prog);
	delete object;
}

TEST_F(hcScene3D_, ShadowsComeAndGoWithoutGLErrors)
{
	Canvas canvas;
	const GLuint prog = program(vertexShader, fragmentShader), depthProg = program(depthVertexShader, depthFragmentShader);
	while (glGetError() != GL_NO_ERROR) {}
	{
		hcScene3D scene;
		scene.enableShadows(depthProg);
		hcDObject3D object(*new hcDSphere3D(Vec3D(0.0, 0.0, 0.0), 0.5f));
		scene.appendObject(object);
		scene.draw(prog);
		scene.init();																					// the shadow map deleted
		scene.draw(prog);																				// and drawn without
	}
	EXPECT_EQ(glGetError(), static_cast<GLenum>(GL_NO_ERROR));
	glDeleteProgram(prog);
	glDeleteProgram(depthProg);
}

// physics only when asked for, explicitly; not copyable; destroyed through its base
static_assert(!std::is_convertible_v<bool, hcScene3D>);
static_assert(!std::is_copy_constructible_v<hcScene3D> && !std::is_copy_assignable_v<hcScene3D>);
static_assert(std::has_virtual_destructor_v<hcScene3D>);

//------------------------------------------------------------------------------------------------------------
// the view fitted to the window's shape: the engine's windowState().aspectRatio (as made) and windowState().viewAspectRatio (now)

namespace {

// the window's shape now, for one test
class WindowShape
{
public:
	explicit WindowShape(float now) : saved(windowState().viewAspectRatio) { windowState().viewAspectRatio = now; }
	~WindowShape() { windowState().viewAspectRatio = saved; }
	WindowShape(const WindowShape &) = delete;
	WindowShape &operator=(const WindowShape &) = delete;

private:
	float saved;
};

MatrixNxN<4, float> numbered()
{
	MatrixNxN<4, float> m;
	for (uint k = 0; k < 16; ++k)
		m.content[k] = static_cast<float>(k + 1);
	return m;
}

}	// namespace

TEST(fittedToWindow, TheShapeAsMadeChangesNothing)
{
	const WindowShape shape(windowState().aspectRatio);
	EXPECT_EQ(entries(fittedToWindow(numbered())), entries(numbered()))							<< "bit for bit";
}

TEST(fittedToWindow, ATwiceAsWideWindowHalvesX)
{
	const WindowShape shape(2.0f * windowState().aspectRatio);
	const std::array<float, 16> fitted = entries(fittedToWindow(numbered())), given = entries(numbered());
	for (uint k = 0; k < 16; ++k)
		EXPECT_FLOAT_EQ(fitted[k], k < 4 ? given[k] / 2 : given[k])									<< "entry " << k;
}

TEST(fittedToWindow, AnUnsetShapeChangesNothing)
{
	const WindowShape shape(0.0f);
	EXPECT_EQ(entries(fittedToWindow(numbered())), entries(numbered()));
}

TEST_F(hcScene3D_, AWiderWindowWidensTheView)
{
	Canvas canvas;
	const GLuint prog = program(vertexShader, fragmentShader);
	hcScene3D scene;
	hcDObject3D *object = cuboidTurned();
	scene.appendObject(*object);
	scene.draw(prog);
	const std::array<float, 16> asMade = uniform(prog, "tf_MVP");
	{
		const WindowShape shape(2.0f * windowState().aspectRatio);
		scene.draw(prog);
	}
	const std::array<float, 16> wider = uniform(prog, "tf_MVP");
	for (uint k = 0; k < 16; ++k)
		EXPECT_NEAR(wider[k], k < 4 ? asMade[k] / 2 : asMade[k], 1e-6f * (1.0f + std::fabs(asMade[k])))
			<< "entry " << k << ": x halved, the rest kept";
	glDeleteProgram(prog);
	delete object;
}
