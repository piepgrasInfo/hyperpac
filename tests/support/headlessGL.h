// An OpenGL context without a display, for tests of classes that create GL objects (textures, buffers).
//
// GLFW 3.4 and later have a "null" platform: windows that exist only in memory. With an EGL context on it,
// Mesa renders offscreen (surfaceless). GLEW's glewInit() then loads the GL functions and fails only on its
// GLX half ("No GLX display"), which is accepted here. Where none of this is available — an older GLFW, no
// EGL driver — the tests that use the fixture are skipped, like the SPICE tests without their kernels.
//
//     class hcMenu2D_ : public HeadlessGL {};
//     TEST_F(hcMenu2D_, ...) { ... }          // the context is current; window() is its window
//
// One context for the whole binary, made on first use and released at exit.

#ifndef TESTS_SUPPORT_HEADLESSGL_H
#define TESTS_SUPPORT_HEADLESSGL_H

#include <GL/glew.h>
#include <GLFW/glfw3.h>

#include <gtest/gtest.h>

#include <cstdlib>
#include <string>

class HeadlessGL : public ::testing::Test
{
public:

    // the window whose context is current, or nullptr when there is none
    static GLFWwindow *window()
    {
        static GLFWwindow *const made = make();
        return made;
    }

protected:

    void SetUp() override
    {
        if (window() == nullptr)
            GTEST_SKIP() << "no OpenGL context without a display: " << failure();
    }

private:

    static std::string &failure()
    {
        static std::string why;
        return why;
    }

    static GLFWwindow *make()
    {
#if GLFW_VERSION_MAJOR > 3 || (GLFW_VERSION_MAJOR == 3 && GLFW_VERSION_MINOR >= 4)
        glfwInitHint(GLFW_PLATFORM, GLFW_PLATFORM_NULL);
        if (!glfwInit())
            return fail("glfwInit() on the null platform");

        glfwWindowHint(GLFW_CONTEXT_CREATION_API, GLFW_EGL_CONTEXT_API);
        glfwWindowHint(GLFW_VISIBLE, GLFW_FALSE);
        GLFWwindow *made = glfwCreateWindow(1024, 1024, "test", nullptr, nullptr);
        if (made == nullptr)
            return fail("glfwCreateWindow() with an EGL context");

        glfwMakeContextCurrent(made);
        glewExperimental = GL_TRUE;
        const GLenum glew = glewInit();
        if (glew != GLEW_OK && glew != GLEW_ERROR_NO_GLX_DISPLAY)
            return fail(std::string("glewInit(): ") + reinterpret_cast<const char *>(glewGetErrorString(glew)));

        std::atexit(glfwTerminate);
        return made;
#else
        return fail("GLFW older than 3.4 has no null platform");
#endif
    }

    static GLFWwindow *fail(const std::string &what)
    {
        const char *description = nullptr;
        glfwGetError(&description);
        failure() = what + (description != nullptr ? std::string(": ") + description : std::string());
        return nullptr;
    }
};

#endif // TESTS_SUPPORT_HEADLESSGL_H
