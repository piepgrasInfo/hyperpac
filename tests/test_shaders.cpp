// Tests for engine/shaders — LoadShaders, which reads, compiles and links the programs the main loop and the
// overlay draw with. Written before the refactoring, against the code as it was
// (refactor/units/engine/shaders/plan.md). Where that behaviour was a bug, the test describes the correct
// behaviour and names the bug's id (SH1–SH3; the plan and refactor/BUGS.md): all fixed.
//
// It needs a GL context: the tests run in one without a display (tests/support/headlessGL.h), and are skipped
// where there is none. The project's own shaders are read from ../engine/shaders, as the program does — the
// tests run in bin/.

#include "tests/support/headlessGL.h"	// first: GLEW before GL

#include <gtest/gtest.h>

#include "engine/shaders.h"

#include <filesystem>
#include <fstream>
#include <string>
#include <unistd.h>

namespace {

const char *const vertexSource = R"(#version 330
layout (location = 0) in vec3 position;
out vec3 colour;
void main() { colour = position; gl_Position = vec4(position, 1.0); }
)";

const char *const fragmentSource = R"(#version 330
in vec3 colour;
out vec4 result;
void main() { result = vec4(colour, 1.0); }
)";

class LoadShaders_ : public HeadlessGL
{
protected:

	std::filesystem::path dir = std::filesystem::temp_directory_path()
								/ ("hyperpac_test_shaders_" + std::to_string(getpid()));

	void SetUp() override
	{
		HeadlessGL::SetUp();
		std::filesystem::create_directories(dir);
	}

	void TearDown() override { std::filesystem::remove_all(dir); }

	// a file in the test's directory with the given text
	std::string file(const std::string &name, const std::string &text) const
	{
		const auto path = dir / name;
		std::ofstream(path) << text;
		return path.string();
	}

	std::string missing(const std::string &name) const { return (dir / name).string(); }

	static bool linked(GLuint program)
	{
		GLint status = GL_FALSE;
		glGetProgramiv(program, GL_LINK_STATUS, &status);
		return status == GL_TRUE;
	}
};

}	// namespace

TEST_F(LoadShaders_, AValidPairIsLinkedIntoAProgram)
{
	const GLuint program = LoadShaders(file("a.vs", vertexSource), file("a.fs", fragmentSource));
	ASSERT_NE(program, 0u);
	EXPECT_TRUE(glIsProgram(program));
	EXPECT_TRUE(linked(program));
	glDeleteProgram(program);
}

TEST_F(LoadShaders_, TheLinkedShadersGoWithTheProgram)
{
	// the contract: the shaders are deleted once linked — flagged, kept alive only by the program
	const GLuint program = LoadShaders(file("h.vs", vertexSource), file("h.fs", fragmentSource));
	ASSERT_NE(program, 0u);
	GLuint shaders[2] = {0, 0};
	GLsizei count = 0;
	glGetAttachedShaders(program, 2, &count, shaders);
	ASSERT_EQ(count, 2);
	for (GLuint shader : shaders)
	{
		GLint deleted = GL_FALSE;
		glGetShaderiv(shader, GL_DELETE_STATUS, &deleted);
		EXPECT_EQ(deleted, GL_TRUE)	<< "shader " << shader;
	}
	glDeleteProgram(program);
}

TEST_F(LoadShaders_, TheProjectsShadersLink)
{
	const std::filesystem::path shaders = "../engine/shaders";
	if (!std::filesystem::exists(shaders / "3DShader.vs"))
		GTEST_SKIP() << "run from bin/, as make check does: ../engine/shaders not found";
	for (const std::string name : {"SimpleVertexShader.vs:SimpleFragmentShader.fs", "TextureShader.vs:TextureShader.fs",
	                               "3DShader.vs:3DShader.fs", "3DShader_seam.vs:3DShader_seam.fs",
	                               "ShadowShader.vs:ShadowShader.fs"})
	{
		const auto colon = name.find(':');
		const GLuint program = LoadShaders((shaders / name.substr(0, colon)).string(), (shaders / name.substr(colon + 1)).string());
		EXPECT_NE(program, 0u)			<< name;
		EXPECT_TRUE(linked(program))	<< name;
		glDeleteProgram(program);
	}
}

TEST_F(LoadShaders_, AMissingVertexFileGivesNoProgram)
{
	EXPECT_EQ(LoadShaders(missing("none.vs"), file("b.fs", fragmentSource)), 0u);
}

TEST_F(LoadShaders_, AMissingVertexFileLeavesNoShaderBehind)
{
	// SH1: the two shader objects created first were not deleted on the early return
	// GL names are handed out in order here: the ones LoadShaders created lie between these two
	const GLuint before = glCreateShader(GL_VERTEX_SHADER);
	EXPECT_EQ(LoadShaders(missing("none.vs"), file("c.fs", fragmentSource)), 0u);
	const GLuint after = glCreateShader(GL_VERTEX_SHADER);
	for (GLuint name = before + 1; name < after; ++name)
		EXPECT_FALSE(glIsShader(name))	<< "shader " << name << " left behind";
	glDeleteShader(before);
	glDeleteShader(after);
}

TEST_F(LoadShaders_, AMissingFragmentFileGivesNoProgram)
{
	// SH2: a missing fragment file was not noticed; an empty shader was compiled, and the link failed
	testing::internal::CaptureStderr();
	EXPECT_EQ(LoadShaders(file("d.vs", vertexSource), missing("none.fs")), 0u);
	EXPECT_NE(testing::internal::GetCapturedStderr().find("none.fs' could not be opened"), std::string::npos)
		<< "the reason: the file, not a link error";
}

TEST_F(LoadShaders_, AShaderThatDoesNotCompileGivesNoProgram)
{
	// SH3: the compile status was never checked
	EXPECT_EQ(LoadShaders(file("e.vs", "#version 330\nvoid main() { gl_Position = nonsense; }\n"), file("e.fs", fragmentSource)), 0u);
	EXPECT_EQ(LoadShaders(file("f.vs", vertexSource), file("f.fs", "#version 330\nout vec4 r; void main() { r = ; }\n")), 0u);
}

TEST_F(LoadShaders_, AProgramThatDoesNotLinkGivesNoProgram)
{
	// SH3: the link status was never checked
	// a vertex shader without main() compiles, and cannot be linked
	EXPECT_EQ(LoadShaders(file("g.vs", "#version 330\nvoid helper() { gl_Position = vec4(0.0); }\n"), file("g.fs", fragmentSource)), 0u);
}
