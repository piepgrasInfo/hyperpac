// Characterization tests for engine/hcEngine — the engine main.cpp's global starts: GLFW, the window at its size,
// GLEW, the GL state, the data path. Written before the refactoring, against the code as it was
// (refactor/units/engine/hcEngine/plan.md). Where that behaviour was a bug, the test describes the correct behaviour,
// names the bug's id (the plan, refactor/BUGS.md) and is skipped until its own fix.
//
// The engine opens a window of its own: the tests start GLFW first on its "null" platform, windows in memory only,
// with an EGL context (as tests/support/headlessGL.h does), so that the engine's glfwInit() finds it started and its
// window takes those hints. Two functions are replaced for this binary, the seams test_hcMenu uses for the mouse:
// glewInit() accepts GLEW's missing GLX display, as the program's headless shim does, and glGetError() can be made
// to report an error after GLEW is loaded.

#include "engine/hcEngine.h"	// first: GLEW before GL

#include <gtest/gtest.h>

#include <dlfcn.h>
#include <unistd.h>

#include <array>
#include <cstdlib>
#include <filesystem>
#include <functional>
#include <string>
#include <type_traits>

namespace fs = std::filesystem;

namespace {

bool glewLoaded = false;		// glewInit() has run, in this test
bool anyContext = false;		// glewInit() has run since GLFW was started: a window with its context was made
bool terminateRegistered = false;	// glfwTerminate() is to run at exit, after Mesa's handler
bool failGL = false;			// glGetError() reports an error once GLEW is loaded

// stdout and stderr together, while a function runs
std::string said(const std::function<void()> &run)
{
	testing::internal::CaptureStdout();
	testing::internal::CaptureStderr();
	run();
	return testing::internal::GetCapturedStdout() + testing::internal::GetCapturedStderr();
}

}	// namespace

// the seams: these replace GLEW's and GL's for this binary
GLenum GLEWAPIENTRY glewInit(void)
{
	using Init = GLenum (GLEWAPIENTRY *)();
	static const auto real = reinterpret_cast<Init>(dlsym(RTLD_NEXT, "glewInit"));
	const GLenum result = real();
	glewLoaded = true;
	anyContext = true;
	return result == GLEW_ERROR_NO_GLX_DISPLAY ? GLenum(GLEW_OK) : result;	// GL is loaded; only GLX is missing
}

GLenum GLAPIENTRY glGetError(void)
{
	using Get = GLenum (GLAPIENTRY *)();
	static const auto real = reinterpret_cast<Get>(dlsym(RTLD_NEXT, "glGetError"));
	if (failGL && glewLoaded)
		return GL_INVALID_OPERATION;
	return real();
}

namespace {

// GLFW started on the null platform, windows made with an EGL context: the engine's own glfwInit() then does nothing
// and its window takes these hints
class hcEngine_ : public ::testing::Test
{
protected:

	void SetUp() override
	{
		// started once; again after an engine that failed terminated GLFW
		static std::string unavailable = start();
		if (unavailable.empty() && !started())
			unavailable = start();
		if (!unavailable.empty())
			GTEST_SKIP() << "no window without a display: " << unavailable;
		glfwWindowHint(GLFW_CONTEXT_CREATION_API, GLFW_EGL_CONTEXT_API);
		glfwWindowHint(GLFW_VISIBLE, GLFW_FALSE);
		failGL = false;
		glewLoaded = false;
	}

	void TearDown() override
	{
		failGL = false;
		// GLFW terminates at exit, before Mesa's own exit handler, which the first window since GLFW started
		// registers: registered after it, as tests/support/headlessGL.h does - registered before, Mesa unloads its
		// driver first and LeakSanitizer finds the driver's allocations lost
		if (!terminateRegistered && anyContext)
			terminateRegistered = std::atexit(glfwTerminate) == 0;
	}

	// a directory of its own for a test, removed afterwards
	static fs::path directory(const std::string &name)
	{
		const fs::path made = fs::temp_directory_path() / (name + "_" + std::to_string(getpid()));
		fs::create_directories(made);
		return made;
	}

private:

	static bool started()
	{
#if GLFW_VERSION_MAJOR > 3 || (GLFW_VERSION_MAJOR == 3 && GLFW_VERSION_MINOR >= 4)
		const bool platform = glfwGetPlatform() != 0;
		glfwGetError(nullptr);																// "not initialized", read
		return platform;
#else
		return false;
#endif
	}

	static std::string start()
	{
#if GLFW_VERSION_MAJOR > 3 || (GLFW_VERSION_MAJOR == 3 && GLFW_VERSION_MINOR >= 4)
		glfwInitHint(GLFW_PLATFORM, GLFW_PLATFORM_NULL);
		if (!glfwInit())
			return "glfwInit() on the null platform";
		anyContext			= false;										// Mesa's handler registered anew
		terminateRegistered	= false;

		// a context has to be possible as well: without a working EGL driver every window failed, and with it the tests
		glfwWindowHint(GLFW_CONTEXT_CREATION_API, GLFW_EGL_CONTEXT_API);
		glfwWindowHint(GLFW_VISIBLE, GLFW_FALSE);
		if (GLFWwindow *probe = glfwCreateWindow(16, 16, "probe", nullptr, nullptr))
		{
			glfwDestroyWindow(probe);
			anyContext = true;								// Mesa's handler is registered: glfwTerminate() goes after it
			return "";
		}
		const char *why = nullptr;
		glfwGetError(&why);
		return std::string("no OpenGL context on the null platform: ") + (why != nullptr ? why : "unknown");
#else
		return "GLFW older than 3.4 has no null platform";
#endif
	}
};

}	// namespace

//------------------------------------------------------------------------------------------------------------
// starting

TEST_F(hcEngine_, AnEngineOpensItsWindowAtItsSize)
{
	hcEngine engine(640, 480, "../");
	ASSERT_NE(engine.window, nullptr);
	EXPECT_TRUE(engine.ignited());
	EXPECT_EQ(engine.state.width, 640);
	EXPECT_EQ(engine.state.height, 480);
	EXPECT_FLOAT_EQ(engine.state.aspectRatio, 640.0f / 480.0f);
	EXPECT_EQ(engine.path, "../");
	EXPECT_EQ(glfwGetCurrentContext(), engine.window)										<< "its context current";
	glfwDestroyWindow(engine.window);
}

TEST_F(hcEngine_, TheEngineSetsUpGL)
{
	hcEngine engine(320, 320, "../");
	ASSERT_NE(engine.window, nullptr);
	std::array<GLfloat, 4> clear{};
	glGetFloatv(GL_COLOR_CLEAR_VALUE, clear.data());
#ifdef PRESENTATION
	EXPECT_EQ(clear, (std::array<GLfloat, 4>{1.0f, 1.0f, 1.0f, 1.0f}));
#else
	EXPECT_EQ(clear, (std::array<GLfloat, 4>{0.2f, 0.2f, 0.2f, 1.0f}));
#endif
	GLfloat pointSize = 0.0f;
	glGetFloatv(GL_POINT_SIZE, &pointSize);
	EXPECT_EQ(pointSize, 3.0f);
	EXPECT_EQ(glfwGetInputMode(engine.window, GLFW_CURSOR), GLFW_CURSOR_DISABLED)			<< "the mouse captured";
	glfwDestroyWindow(engine.window);
}

TEST_F(hcEngine_, WithoutItsPathThereIsNoWindow)
{
	const std::string missing = (fs::temp_directory_path() / "hcEngine_no_such_directory").string();
	std::string reported;
	reported = said([&]{
		const hcEngine engine(640, 480, missing);
		EXPECT_EQ(engine.window, nullptr);
		EXPECT_FALSE(engine.ignited());
	});
	EXPECT_NE(reported.find(missing), std::string::npos)									<< "reported: " << reported;
}

TEST_F(hcEngine_, ThePathIsKeptAsGiven)
{
	// HE1: the path was its own format string: "%%" became "%"
	const fs::path odd = directory("hcEngine_100%%");
	const std::string given = odd.string() + "/";
	hcEngine engine(320, 320, given);
	EXPECT_EQ(engine.path, given);
	if (engine.window != nullptr)
		glfwDestroyWindow(engine.window);
	fs::remove_all(odd);
}

TEST_F(hcEngine_, AWindowThatCannotBeMadeIsReported)
{
	// HE2: the window's size was asked before it was known to exist - a null dereference
	glfwWindowHint(GLFW_CONTEXT_CREATION_API, GLFW_NATIVE_CONTEXT_API);						// none on the null platform
	std::string reported;
	reported = said([&]{
		const hcEngine engine(320, 320, "../");
		EXPECT_EQ(engine.window, nullptr);
		EXPECT_FALSE(engine.ignited());
	});
	EXPECT_FALSE(reported.empty());
}

TEST_F(hcEngine_, AGLErrorAtTheEndIsAFailedStart)
{
	// HE3: ignite() ended the program, exit(1), for a GL error at the end of the start
	failGL = true;
	std::string reported;
	reported = said([&]{
		hcEngine engine(320, 320, "../");
		EXPECT_FALSE(engine.ignited())															<< "for main() to see";
		if (engine.window != nullptr)
			glfwDestroyWindow(engine.window);
	});
	EXPECT_FALSE(reported.empty())																<< "reported, the program goes on";
}

TEST_F(hcEngine_, TheDumpSaysTheWindowsSize)
{
	hcEngine engine(640, 480, "../");
	ASSERT_NE(engine.window, nullptr);
	testing::internal::CaptureStdout();
	engine.dump();
	const std::string dumped = testing::internal::GetCapturedStdout();
	EXPECT_NE(dumped.find("640"), std::string::npos)											<< dumped;
	EXPECT_NE(dumped.find("480"), std::string::npos);
	glfwDestroyWindow(engine.window);
}

//------------------------------------------------------------------------------------------------------------
// the contract, after the refactoring

static_assert(!std::is_default_constructible_v<hcEngine>,							"a window's size and a path");
static_assert(!std::is_copy_constructible_v<hcEngine> && !std::is_copy_assignable_v<hcEngine>,	"one engine");
static_assert(!std::is_move_constructible_v<hcEngine>,							"its state is current by address");

TEST_F(hcEngine_, AnEngineThatDidNotStartSaysSo)
{
	const std::string missing = (fs::temp_directory_path() / "hcEngine_no_such_directory").string();
	testing::internal::CaptureStderr();
	const hcEngine engine(640, 480, missing);
	testing::internal::GetCapturedStderr();												// the reason, reported
	testing::internal::CaptureStdout();
	engine.dump();
	const std::string dumped = testing::internal::GetCapturedStdout();
	EXPECT_NE(dumped.find("not ignited"), std::string::npos)									<< dumped;
}

TEST_F(hcEngine_, ThePathIsKeptWhateverItsLength)
{
	// HE1's other half: the char[1000] it was copied into
	const fs::path deep = directory("hcEngine_" + std::string(200, 'd')) / std::string(200, 'e') / std::string(200, 'f')
						  / std::string(200, 'g') / std::string(200, 'h');
	fs::create_directories(deep);
	const std::string given = deep.string() + "/";
	ASSERT_GT(given.size(), 1000u);
	hcEngine engine(320, 320, given);
	EXPECT_EQ(engine.path, given);
	if (engine.window != nullptr)
		glfwDestroyWindow(engine.window);
	fs::remove_all(directory("hcEngine_" + std::string(200, 'd')));
}

//------------------------------------------------------------------------------------------------------------
// resizing: the window's edges and corners, maximize(), fullScreen()

TEST_F(hcEngine_, TheWindowIsResizable)
{
	hcEngine engine(640, 480, "../");
	ASSERT_NE(engine.window, nullptr);
	EXPECT_EQ(glfwGetWindowAttrib(engine.window, GLFW_RESIZABLE), GLFW_TRUE);
	EXPECT_EQ(engine.state.framebufferWidth, 640);
	EXPECT_EQ(engine.state.framebufferHeight, 480);
	EXPECT_FLOAT_EQ(engine.state.viewAspectRatio, engine.state.aspectRatio)						<< "no correction at the start";
	glfwDestroyWindow(engine.window);
}

TEST_F(hcEngine_, AnEngineIsFoundByItsWindow)
{
	hcEngine engine(320, 320, "../");
	ASSERT_NE(engine.window, nullptr);
	EXPECT_EQ(hcEngine::of(engine.window), &engine);
	EXPECT_EQ(hcEngine::of(nullptr), nullptr);
	{
		hcEngine later(320, 320, "../");
		ASSERT_NE(later.window, nullptr);
		EXPECT_EQ(hcEngine::of(later.window), &later)								<< "the last one started";
		EXPECT_EQ(hcEngine::of(engine.window), nullptr);
		glfwDestroyWindow(later.window);
	}
	EXPECT_EQ(hcEngine::of(engine.window), nullptr)								<< "the later one is gone: none";
	glfwDestroyWindow(engine.window);
}

TEST_F(hcEngine_, ANewSizeIsFollowed)
{
	hcEngine engine(640, 480, "../");
	ASSERT_NE(engine.window, nullptr);
	glfwSetWindowSize(engine.window, 800, 400);										// as a drag at an edge
	glfwPollEvents();
	EXPECT_EQ(engine.state.width, 800);
	EXPECT_EQ(engine.state.height, 400);
	EXPECT_EQ(engine.state.framebufferWidth, 800);
	EXPECT_EQ(engine.state.framebufferHeight, 400);
	EXPECT_FLOAT_EQ(engine.state.viewAspectRatio, 2.0f);
	EXPECT_FLOAT_EQ(engine.state.aspectRatio, 640.0f / 480.0f)								<< "the projections' shape stays";
	std::array<GLint, 4> viewport{};
	glGetIntegerv(GL_VIEWPORT, viewport.data());
	EXPECT_EQ(viewport, (std::array<GLint, 4>{0, 0, 800, 400}));
	glfwDestroyWindow(engine.window);
}

TEST_F(hcEngine_, AMinimizedWindowChangesNothing)
{
	hcEngine engine(640, 480, "../");
	ASSERT_NE(engine.window, nullptr);
	engine.resized(0, 0);
	EXPECT_EQ(engine.state.framebufferWidth, 640);
	EXPECT_EQ(engine.state.framebufferHeight, 480);
	EXPECT_FLOAT_EQ(engine.state.viewAspectRatio, 640.0f / 480.0f)							<< "no division by zero";
	glfwDestroyWindow(engine.window);
}

TEST_F(hcEngine_, MaximizeMaximizesAndRestores)
{
	hcEngine engine(640, 480, "../");
	ASSERT_NE(engine.window, nullptr);
	engine.maximize();
	glfwPollEvents();
	EXPECT_EQ(glfwGetWindowAttrib(engine.window, GLFW_MAXIMIZED), GLFW_TRUE);
	// the size GLFW reports, followed: the null platform keeps it, a desktop's is its work area
	int width = 0, height = 0;
	glfwGetFramebufferSize(engine.window, &width, &height);
	EXPECT_EQ(engine.state.framebufferWidth, width);
	EXPECT_EQ(engine.state.framebufferHeight, height);
	engine.maximize();
	glfwPollEvents();
	EXPECT_EQ(glfwGetWindowAttrib(engine.window, GLFW_MAXIMIZED), GLFW_FALSE);
	EXPECT_EQ(engine.state.framebufferWidth, 640);
	EXPECT_EQ(engine.state.framebufferHeight, 480);
	glfwDestroyWindow(engine.window);
}

TEST_F(hcEngine_, FullScreenFillsTheMonitorAndGoesBack)
{
	hcEngine engine(640, 480, "../");
	ASSERT_NE(engine.window, nullptr);
	GLFWmonitor *monitor = glfwGetPrimaryMonitor();
	if (monitor == nullptr)
		GTEST_SKIP() << "the null platform has no monitor here";
	const GLFWvidmode *mode = glfwGetVideoMode(monitor);
	ASSERT_NE(mode, nullptr);

	EXPECT_TRUE(engine.fullScreen());
	glfwPollEvents();
	EXPECT_NE(glfwGetWindowMonitor(engine.window), nullptr);
	EXPECT_EQ(engine.state.framebufferWidth, mode->width);
	EXPECT_EQ(engine.state.framebufferHeight, mode->height);

	EXPECT_FALSE(engine.fullScreen());
	glfwPollEvents();
	EXPECT_EQ(glfwGetWindowMonitor(engine.window), nullptr);
	EXPECT_EQ(engine.state.framebufferWidth, 640);
	EXPECT_EQ(engine.state.framebufferHeight, 480);
	glfwDestroyWindow(engine.window);
}
