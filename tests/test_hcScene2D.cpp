// Characterization tests for engine/hcScene2D — the 2D scene: hcSceneND for 2D objects, drawn through the 2D
// shader's "transformation". Written before the refactoring, against the code as it was
// (refactor/units/engine/hcScene2D/plan.md). Where that behaviour was a bug, the test describes the correct behaviour
// and names it (the plan, refactor/BUGS.md).
//
// The scene draws: the tests run in the GL context without a display (tests/support/headlessGL.h), into a
// framebuffer of their own, with a shader of their own that has the 2D shader's uniforms. What a draw computed is
// read back from the program's "transformation" uniform, and what it drew from the framebuffer's pixels.

#include "tests/support/headlessGL.h"	// first: GLEW before GL

#include <gtest/gtest.h>

#include "engine/hcScene2D.h"
#include "engine/hcDObject2D.h"
#include "engine/hcDFragment2D.h"

#include <array>
#include <cmath>
#include <cstdio>
#include <string>
#include <type_traits>

namespace {

const char *vertexShader = R"(#version 330 core
layout(location = 0) in vec2 position;
layout(location = 1) in vec2 texCoord;
uniform mat3 transformation;
out vec2 uv;
void main()
{
	vec3 p		= transformation * vec3(position, 1.0);
	gl_Position	= vec4(p.xy, 0.0, 1.0);
	uv			= texCoord;
}
)";

const char *fragmentShader = R"(#version 330 core
in vec2 uv;
uniform sampler2D tex;
uniform float monoColorTexture;
out vec4 colour;
void main()
{
	colour = texture(tex, uv) + vec4(0.0 * monoColorTexture);
}
)";

GLuint compiled(GLenum kind, const char *source)
{
	const GLuint shader = glCreateShader(kind);
	glShaderSource(shader, 1, &source, nullptr);
	glCompileShader(shader);
	return shader;
}

// a program with the 2D shader's uniforms, and a 64 x 64 framebuffer to draw into
class Canvas
{
public:
	GLuint program = 0;

	Canvas()
	{
		program = glCreateProgram();
		const GLuint vs = compiled(GL_VERTEX_SHADER, vertexShader), fs = compiled(GL_FRAGMENT_SHADER, fragmentShader);
		glAttachShader(program, vs);
		glAttachShader(program, fs);
		glLinkProgram(program);
		glDeleteShader(vs);
		glDeleteShader(fs);

		glGenFramebuffers(1, &framebuffer);
		glGenRenderbuffers(1, &colour);
		glBindFramebuffer(GL_FRAMEBUFFER, framebuffer);
		glBindRenderbuffer(GL_RENDERBUFFER, colour);
		glRenderbufferStorage(GL_RENDERBUFFER, GL_RGBA8, 64, 64);
		glFramebufferRenderbuffer(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_RENDERBUFFER, colour);
		glViewport(0, 0, 64, 64);
		glClearColor(0.0f, 0.0f, 0.0f, 1.0f);
		glClear(GL_COLOR_BUFFER_BIT);
	}

	~Canvas()
	{
		glBindFramebuffer(GL_FRAMEBUFFER, 0);
		glDeleteRenderbuffers(1, &colour);
		glDeleteFramebuffers(1, &framebuffer);
		glDeleteProgram(program);
	}

	Canvas(const Canvas &) = delete;
	Canvas &operator=(const Canvas &) = delete;

	bool linked() const
	{
		GLint ok = 0;
		glGetProgramiv(program, GL_LINK_STATUS, &ok);
		return ok == GL_TRUE;
	}

	// the transformation the last draw set, row by row
	std::array<float, 9> transformation() const
	{
		std::array<float, 9> m{};
		glGetUniformfv(program, glGetUniformLocation(program, "transformation"), m.data());
		// GL stores the uniform column-major; the scene uploads with transpose: read it back as the scene meant it
		std::array<float, 9> rows{};
		for (uint i = 0; i < 3; ++i)
			for (uint j = 0; j < 3; ++j)
				rows[i * 3 + j] = m[j * 3 + i];
		return rows;
	}

	// the red of the pixel at the canvas's centre
	unsigned char centre() const
	{
		std::array<unsigned char, 4> pixel{};
		glBindFramebuffer(GL_FRAMEBUFFER, framebuffer);
		glReadPixels(32, 32, 1, 1, GL_RGBA, GL_UNSIGNED_BYTE, pixel.data());
		return pixel[0];
	}

private:
	GLuint framebuffer = 0;
	GLuint colour = 0;
};

Matrix3x3 translation(float x, float y)
{
	Matrix3x3 m;
	m.loadIdentity();
	m(0, 2) = x;
	m(1, 2) = y;
	return m;
}

Matrix3x3 quarterTurn()
{
	Matrix3x3 m;
	m.loadIdentity();
	m(0, 0) = 0.0f;
	m(0, 1) = -1.0f;
	m(1, 0) = 1.0f;
	m(1, 1) = 0.0f;
	return m;
}

std::array<float, 9> entries(const MatrixNxN<3, float> &m)
{
	std::array<float, 9> e{};
	for (uint k = 0; k < 9; ++k)
		e[k] = m.content[k];
	return e;
}

hcDRectangle2D *rectangle(float w, float h)
{
	auto *fragment = new hcDRectangle2D(w, h);
	fragment->drawOptions.color = char2RGBA8(255, 255, 255, 255);
	return fragment;
}

class hcScene2D_ : public HeadlessGL {};

}	// namespace

//------------------------------------------------------------------------------------------------------------
// the scene

TEST_F(hcScene2D_, AnAppendedObjectIsHandedOutAsA2DObject)
{
	hcScene2D scene;
	hcDObject2D object(*rectangle(1.0f, 1.0f));
	ASSERT_EQ(scene.appendObject(object, translation(0.25f, 0.0f)), 0);
	EXPECT_EQ(&scene[0], &object);
	EXPECT_EQ(&scene.objectAt(0), &object);
	EXPECT_TRUE(scene.isOccupied(0));
	EXPECT_FALSE(scene.isOccupied(1));
	EXPECT_EQ(scene.lastOccSlot(), 0u);
}

TEST_F(hcScene2D_, DrawingPutsAnObjectOnTheCanvas)
{
	Canvas canvas;
	ASSERT_TRUE(canvas.linked());
	hcScene2D scene;
	hcDObject2D object(*rectangle(0.5f, 0.5f));
	scene.appendObject(object, translation(0.0f, 0.0f));
	EXPECT_EQ(canvas.centre(), 0);
	scene.draw(canvas.program);
	EXPECT_EQ(canvas.centre(), 255)																	<< "the white square over the centre";
	EXPECT_EQ(glGetError(), static_cast<GLenum>(GL_NO_ERROR));
}

TEST_F(hcScene2D_, AHiddenObjectIsNotDrawn)
{
	Canvas canvas;
	hcScene2D scene;
	hcDObject2D object(*rectangle(0.5f, 0.5f));
	object.visible = false;
	scene.appendObject(object, translation(0.0f, 0.0f));
	scene.draw(canvas.program);
	EXPECT_EQ(canvas.centre(), 0);
}

TEST_F(hcScene2D_, AClickOnAShapeWithoutAreaIsNoHit)
{
	// the object at the zero matrix (identity2D before the engine has started): its triangles have no area
	hcScene2D scene;
	hcDObject2D object(*rectangle(0.5f, 0.5f));
	MatrixNxN<3, float> zero;
	scene.appendObject(object, zero);
	hcDObject2D *hit = &object;
	uint objectID = 7, instanceID = 7;
	EXPECT_FALSE(scene.objectClicked(Vec2D(0.9, 0.9), hit, objectID, instanceID));
	EXPECT_EQ(hit, nullptr);
	EXPECT_EQ(objectID, 7u)																			<< "untouched without a hit";
}

TEST_F(hcScene2D_, DumpNamesTheClass)
{
	const hcScene2D scene;
	testing::internal::CaptureStdout();
	scene.dump();
	std::fflush(stdout);
	const std::string printed = testing::internal::GetCapturedStdout();
	EXPECT_EQ(printed.substr(0, printed.find('\n')), "Dumping hcScene2D:");
}

//------------------------------------------------------------------------------------------------------------
// the decisions

TEST_F(hcScene2D_, AFragmentIsDrawnAtInstanceModelFragment)
{
	// the order decided at the gate: the object's model after the fragment's own, as bakeTF
	Canvas canvas;
	hcScene2D scene;
	hcDObject2D object(*rectangle(2.0f, 1.0f));
	object.TFmodel = quarterTurn();
	scene.appendObject(object, translation(0.5f, 0.0f));
	scene.draw(canvas.program);
	const MatrixNxN<3, float> expected = translation(0.5f, 0.0f) * object.TFmodel * object[0].TFfrag;
	EXPECT_EQ(canvas.transformation(), entries(expected));
}

TEST_F(hcScene2D_, AHiddenFragmentIsNotDrawn)
{
	// decided: a fragment whose drawOptions.visible is false is skipped, as in 3D
	Canvas canvas;
	hcScene2D scene;
	hcDObject2D object(*rectangle(0.5f, 0.5f));
	object[0].drawOptions.visible = false;
	scene.appendObject(object, translation(0.0f, 0.0f));							// not the default: identity2D is zero
	scene.draw(canvas.program);														// until the engine has started
	EXPECT_EQ(canvas.centre(), 0);
}

TEST_F(hcScene2D_, AClickFindsTheObjectAndInstanceItHits)
{
	// the parked objectClicked, refactored as decided: the hit computed
	hcScene2D scene;
	hcDObject2D first(*rectangle(0.2f, 0.2f)), second(*rectangle(0.2f, 0.2f));
	scene.appendObject(first, translation(-0.5f, 0.0f));
	scene.appendObject(second, translation(0.5f, 0.5f));
	hcDObject2D *hit = nullptr;
	uint objectID = 0, instanceID = 7;
	ASSERT_TRUE(scene.objectClicked(Vec2D(0.52, 0.48), hit, objectID, instanceID));
	EXPECT_EQ(hit, &second);
	EXPECT_EQ(objectID, 1u);
	EXPECT_EQ(instanceID, 0u);
	EXPECT_FALSE(scene.objectClicked(Vec2D(0.0, 0.0), hit, objectID, instanceID))					<< "between them";
	EXPECT_EQ(hit, nullptr);
}

//------------------------------------------------------------------------------------------------------------
// the contract since the refactoring

TEST_F(hcScene2D_, AnObjectAppendedWithoutTransformationIsAtTheIdentity)
{
	// the default transformation, the identity (it was a global identity2D once, zero until the engine started)
	Canvas canvas;
	hcScene2D scene;
	hcDObject2D object(*rectangle(0.5f, 0.5f));
	scene.appendObject(object);
	scene.draw(canvas.program);
	EXPECT_EQ(canvas.centre(), 255);
}

TEST_F(hcScene2D_, AClickHitsTheTopmostObject)
{
	hcScene2D scene;
	hcDObject2D below(*rectangle(0.5f, 0.5f)), above(*rectangle(0.5f, 0.5f));
	scene.appendObject(below);
	scene.appendObject(above);
	hcDObject2D *hit = nullptr;
	uint slot = 9, instance = 9;
	ASSERT_TRUE(scene.objectClicked(Vec2D(0.1, 0.1), hit, slot, instance));
	EXPECT_EQ(hit, &above)																			<< "drawn last, on top";
	EXPECT_EQ(slot, 1u);
	above.visible = false;
	ASSERT_TRUE(scene.objectClicked(Vec2D(0.1, 0.1), hit, slot, instance));
	EXPECT_EQ(hit, &below)																			<< "a hidden one is not hit";
}

// not copyable; destroyed through its base
static_assert(!std::is_copy_constructible_v<hcScene2D> && !std::is_copy_assignable_v<hcScene2D>);
static_assert(std::has_virtual_destructor_v<hcScene2D>);
