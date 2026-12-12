// Tests for engine/glDebug - GL's error check after GL calls, and the printer of a program's active uniforms (kept
// for debugging shaders). Both need a current GL context: the headless one of tests/support/headlessGL.h.

#include "tests/support/headlessGL.h"	// first: GLEW before GL

#include <gtest/gtest.h>

#include "engine/glDebug.h"

#include <stdexcept>
#include <string>

namespace {

class glDebug_ : public HeadlessGL {};

GLuint compiled(GLenum kind, const char *source)
{
	const GLuint shader = glCreateShader(kind);
	glShaderSource(shader, 1, &source, nullptr);
	glCompileShader(shader);
	return shader;
}

}	// namespace

TEST_F(glDebug_, NoErrorPassesQuietly)
{
	while(glGetError() != GL_NO_ERROR) {}
	EXPECT_NO_THROW(checkOGLError("nothing wrong"));
	EXPECT_NO_THROW(checkOGLError(nullptr));
}

TEST_F(glDebug_, AnErrorIsThrownWithItsNumberAndTheTag)
{
	while(glGetError() != GL_NO_ERROR) {}
	glEnable(0xFFFF);																// GL_INVALID_ENUM
	try
	{
		checkOGLError("the test's enable");
		FAIL() << "no exception";
	}
	catch(const std::runtime_error &e)
	{
		const std::string what = e.what();
		EXPECT_NE(what.find(std::to_string(GL_INVALID_ENUM)), std::string::npos)	<< what;
		EXPECT_NE(what.find("the test's enable"), std::string::npos)				<< what;
	}
	EXPECT_EQ(glGetError(), static_cast<GLenum>(GL_NO_ERROR))						<< "read, so cleared";
}

TEST_F(glDebug_, AnUntaggedErrorSaysSo)
{
	while(glGetError() != GL_NO_ERROR) {}
	glEnable(0xFFFF);
	try
	{
		checkOGLError(nullptr);
		FAIL() << "no exception";
	}
	catch(const std::runtime_error &e)
	{
		EXPECT_NE(std::string(e.what()).find("no tag"), std::string::npos)			<< e.what();
	}
}

TEST_F(glDebug_, AProgramsUniformsArePrintedWithTheirTypes)
{
	const GLuint vs = compiled(GL_VERTEX_SHADER, R"(#version 330 core
uniform mat4 transform;
uniform vec3 shift[2];
void main() { gl_Position = transform * vec4(shift[0] + shift[1], 1.0); }
)");
	const GLuint fs = compiled(GL_FRAGMENT_SHADER, R"(#version 330 core
uniform float brightness;
out vec4 colour;
void main() { colour = vec4(brightness); }
)");
	const GLuint program = glCreateProgram();
	glAttachShader(program, vs);
	glAttachShader(program, fs);
	glLinkProgram(program);

	testing::internal::CaptureStdout();
	printAllUniforms(program);
	const std::string printed = testing::internal::GetCapturedStdout();
	EXPECT_NE(printed.find("mat4"), std::string::npos)								<< printed;
	EXPECT_NE(printed.find("transform"), std::string::npos)							<< printed;
	EXPECT_NE(printed.find("float"), std::string::npos)								<< printed;
	EXPECT_NE(printed.find("brightness"), std::string::npos)						<< printed;
	EXPECT_NE(printed.find("<Size: 2>"), std::string::npos)							<< "an array's size: " << printed;

	glDeleteProgram(program);
	glDeleteShader(vs);
	glDeleteShader(fs);
}
