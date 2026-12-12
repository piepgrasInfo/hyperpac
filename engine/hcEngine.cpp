#include "engine/hcEngine.h"
#include "engine/hcTools.h"

#include <string>

namespace {

hcEngine *windowsEngine = nullptr;     // the last engine started: its window's resizes and keys reach it

void onFramebufferSize(GLFWwindow *window, int width, int height)
{
    if(hcEngine *engine = hcEngine::of(window))
        engine->resized(width, height);
}

// the monitor under the window's middle; the primary one when it is on none
GLFWmonitor *monitorOf(GLFWwindow *window)
{
    int x = 0, y = 0, width = 0, height = 0;
    glfwGetWindowPos(window, &x, &y);
    glfwGetWindowSize(window, &width, &height);
    const int middleX = x + width / 2;
    const int middleY = y + height / 2;

    int count = 0;
    GLFWmonitor **monitors = glfwGetMonitors(&count);
    for(int i = 0; i < count; ++i)
    {
        int left = 0, top = 0;
        glfwGetMonitorPos(monitors[i], &left, &top);
        const GLFWvidmode *mode = glfwGetVideoMode(monitors[i]);
        if(mode != nullptr && middleX >= left && middleX < left + mode->width
                           && middleY >= top  && middleY < top + mode->height)
            return monitors[i];
    }
    return glfwGetPrimaryMonitor();
}

}   // namespace

hcEngine::hcEngine(uint width, uint height, const std::string &dataPath) :
    started(ignite(static_cast<int>(width), static_cast<int>(height), dataPath))
{}

hcEngine::~hcEngine()
{
    if(windowsEngine == this)
        windowsEngine = nullptr;
    if(&windowState() == &state)
        makeWindowStateCurrent(nullptr);
}

hcEngine *hcEngine::of(const GLFWwindow *window)
{
    return windowsEngine != nullptr && window != nullptr && windowsEngine->window == window ? windowsEngine : nullptr;
}

bool hcEngine::ignite(int width, int height, const std::string &dataPath){

    // ------------------------------------------------
    // ---      Initialize GLFW
    // ------------------------------------------------
#if GLFW_VERSION_MAJOR > 3 || (GLFW_VERSION_MAJOR == 3 && GLFW_VERSION_MINOR >= 4)
    if(glfwPlatformSupported(GLFW_PLATFORM_X11))      // GLEW is GLX-only: a Wayland/EGL context fails glewInit()
        glfwInitHint(GLFW_PLATFORM, GLFW_PLATFORM_X11);
#endif
    if(!glfwInit())
    {
        PRINTERR("GLFW could not be initialized");
        return false;
    }

    path = dataPath;

    if(!directoryExists(dataPath))
    {
    	PRINTERR("the data path '" + dataPath + "' does not exist");
    	return false;
    }

    glfwWindowHint(GLFW_SAMPLES, 4);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 3);
    glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);
    glfwWindowHint(GLFW_RESIZABLE, GLFW_TRUE);         // by its edges and corners

    window 	= glfwCreateWindow(width, height, "HyperpaC", nullptr, nullptr);

    if(window == nullptr)                          // before the window is asked anything
    {
        PRINTERR("the window could not be made");
        glfwTerminate();
        return false;
    }

    glfwGetWindowSize(window, &state.width, &state.height);

	// a window the window manager made of another size is moved and sized again: the place is the author's monitors'
	if(state.width != width || state.height != height)
	{
		PRINTMSG(1, "the window is " + std::to_string(state.width) + " x " + std::to_string(state.height)
		         + ", not as asked: moved and sized again");
		glfwSetWindowPos(window, 1080, 1000);
		glfwSetWindowSize(window, width, height);
		glfwGetWindowSize(window, &state.width, &state.height);

		if(state.width != width || state.height != height)
			PRINTERR("the window is " + std::to_string(state.width) + " x " + std::to_string(state.height) + ", not "
			         + std::to_string(width) + " x " + std::to_string(height) + " as asked");
	}

	state.aspectRatio = static_cast<float>(state.width) / static_cast<float>(state.height);
	state.viewAspectRatio = state.aspectRatio;                     // the same shape: no correction until a resize
	glfwGetFramebufferSize(window, &state.framebufferWidth, &state.framebufferHeight);
	state.widthPixelScale	= static_cast<float>(state.width / 2.0);		// half the window as made: a relative 1
	state.heightPixelScale	= static_cast<float>(state.height / 2.0);
	makeWindowStateCurrent(&state);

    glfwMakeContextCurrent(window);
    windowsEngine = this;
    glfwSetFramebufferSizeCallback(window, onFramebufferSize);

    // ------------------------------------------------
    // ---      Initialize GLEW
    // ------------------------------------------------
    glewExperimental = GL_TRUE;

    GLenum error = glGetError();
    if(error)
    {
        PRINTERR("GL reported error " + std::to_string(error) + " before GLEW was loaded");
        return false;
    }

    const GLenum glewStatus = glewInit();
    if (glewStatus != GLEW_OK)
    {
        PRINTERR(std::string("GLEW could not be loaded: ")
                 + reinterpret_cast<const char *>(glewGetErrorString(glewStatus)));
        return false;
    }

    error = glGetError();
    if(error)                                   // glewInit() may leave one behind: no failure
        PRINTMSG(1, "GL reported error " + std::to_string(error) + " after GLEW was loaded, as it may");

    glfwSetInputMode(window, GLFW_STICKY_KEYS, GL_TRUE);
    glfwSetInputMode(window, GLFW_CURSOR, GLFW_CURSOR_DISABLED);
    glfwSetCursorPos(window, 0, 0);

    glPointSize(3);
    glLineWidth(10);
#ifdef PRESENTATION
    glClearColor(1.0f, 1.0f, 1.0f, 1.0f);
#else
    glClearColor(0.2f, 0.2f, 0.2f, 1.0f);
#endif

    PRINTMSG(1, "engine started: a window of " + std::to_string(state.width) + " x " + std::to_string(state.height)
             + ", GL " + reinterpret_cast<const char *>(glGetString(GL_VERSION)));

    error = glGetError();
    if(error)
    {
        PRINTERR("GL reported error " + std::to_string(error) + " at the end of the start");
        return false;                           // a failed start, as the others: main() reports it
    }

    return true;
}

void hcEngine::dump() const{

    printf("HyperpaC Engine:\n");
    if(window == nullptr)
    {
        printf("Engine not ignited!\n");
        return;
    }

    printf("WindowWidth: %d, WindowHeight: %d, Aspect ratio: %E\n", state.width, state.height,
           static_cast<double>(state.aspectRatio));
    printf("OpenGL-version: %s\n", reinterpret_cast<const char *>(glGetString(GL_VERSION)));
}

void hcEngine::resized(int width, int height)
{
    if(width <= 0 || height <= 0)                   // minimized: nothing to draw into
        return;

    state.framebufferWidth    = width;
    state.framebufferHeight   = height;
    glfwGetWindowSize(window, &state.width, &state.height);
    state.viewAspectRatio     = static_cast<float>(width) / static_cast<float>(height);
    glViewport(0, 0, width, height);

    PRINTMSG(2, "the window is " + std::to_string(state.width) + " x " + std::to_string(state.height)
             + ", its framebuffer " + std::to_string(width) + " x " + std::to_string(height));
}

void hcEngine::followFramebuffer()
{
    int width = 0, height = 0;
    glfwGetFramebufferSize(window, &width, &height);
    if(width != state.framebufferWidth || height != state.framebufferHeight)
        resized(width, height);
}

void hcEngine::maximize()
{
    if(glfwGetWindowAttrib(window, GLFW_MAXIMIZED) == GLFW_TRUE)
        glfwRestoreWindow(window);
    else
        glfwMaximizeWindow(window);
    followFramebuffer();
}

bool hcEngine::fullScreen()
{
    if(glfwGetWindowMonitor(window) != nullptr)     // full screen: back to where it was
    {
        glfwSetWindowMonitor(window, nullptr, restoreX, restoreY, restoreWidth, restoreHeight, GLFW_DONT_CARE);
        followFramebuffer();
        return false;
    }

    GLFWmonitor *monitor    = monitorOf(window);
    const GLFWvidmode *mode = monitor != nullptr ? glfwGetVideoMode(monitor) : nullptr;
    if(mode == nullptr)
    {
        PRINTERR("no monitor to fill");
        return false;
    }

    glfwGetWindowPos(window, &restoreX, &restoreY);
    glfwGetWindowSize(window, &restoreWidth, &restoreHeight);
    glfwSetWindowMonitor(window, monitor, 0, 0, mode->width, mode->height, mode->refreshRate);
    followFramebuffer();
    return glfwGetWindowMonitor(window) != nullptr;
}

/*! \mainpage
 *
 *  An engine for rendering
 *  2D, 3D and 4D fancy objects like M.C. Eschers circle limit drawing-like interactive animations,
 *  the sun, emanating magnetic field lines and particle flows for my PhD studies, really
 *  nice projections from 4D space and hopefully many more. Some of which are actually working....
 */
