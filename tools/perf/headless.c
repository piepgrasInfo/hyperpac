// LD_PRELOAD shim: runs an unmodified hyperpac without a display.
// GLFW's null platform with an EGL context (as tests/support/headlessGL.h), glewInit's missing-GLX error accepted.
// HYPERPAC_SHOTS="5 15 25" (seconds after the first frame) and HYPERPAC_SHOT_DIR: the framebuffer then, as PPM files.
// The null platform's default framebuffer is never drawn into: with shots asked for, the program's framebuffer 0 is
// one of the shim's, of the window's size - through glXGetProcAddressARB, where GLEW finds glBindFramebuffer.
// HYPERPAC_FPS=1: the frames swapped in each second, printed to stderr as "shim: <n> fps" (the program shows its
// frame rate in the window only, since 0.7).
#define _GNU_SOURCE
#include <dlfcn.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <GLFW/glfw3.h>

static void *next_sym(const char *name)
{
	void *f = dlsym(RTLD_NEXT, name);
	if (!f) { fprintf(stderr, "shim: no %s\n", name); abort(); }
	return f;
}

int glfwInit(void)
{
	((void (*)(int, int))next_sym("glfwInitHint"))(GLFW_PLATFORM, GLFW_PLATFORM_NULL);
	int ok = ((int (*)(void))next_sym("glfwInit"))();
	fprintf(stderr, "shim: glfwInit on the null platform: %d\n", ok);
	return ok;
}

GLFWwindow *glfwCreateWindow(int w, int h, const char *title, GLFWmonitor *m, GLFWwindow *share)
{
	void (*hint)(int, int) = next_sym("glfwWindowHint");
	hint(GLFW_CONTEXT_CREATION_API, GLFW_EGL_CONTEXT_API);
	GLFWwindow *win = ((GLFWwindow *(*)(int, int, const char *, GLFWmonitor *, GLFWwindow *))next_sym("glfwCreateWindow"))(w, h, title, m, share);
	if (!win) { const char *d = NULL; glfwGetError(&d); fprintf(stderr, "shim: glfwCreateWindow failed: %s\n", d ? d : "?"); }
	return win;
}

typedef void (*bindFramebuffer_t)(unsigned int, unsigned int);
static bindFramebuffer_t realBindFramebuffer = 0;
static unsigned int shimFramebuffer = 0;

static void *realProc(const char *name)
{
	void *(*get)(const unsigned char *) = next_sym("glXGetProcAddressARB");
	return get((const unsigned char *)name);
}

static void shimBindFramebuffer(unsigned int target, unsigned int framebuffer)
{
	realBindFramebuffer(target, framebuffer == 0 ? shimFramebuffer : framebuffer);
}

void *glXGetProcAddressARB(const unsigned char *name)
{
	if (getenv("HYPERPAC_SHOTS") && strcmp((const char *)name, "glBindFramebuffer") == 0)
	{
		realBindFramebuffer = (bindFramebuffer_t)realProc("glBindFramebuffer");
		return (void *)shimBindFramebuffer;
	}
	return realProc((const char *)name);
}

// a framebuffer of the window's size, colour and depth, bound for the program as its framebuffer 0
static void makeShimFramebuffer(void)
{
	int w = 0, h = 0;
	glfwGetFramebufferSize(glfwGetCurrentContext(), &w, &h);
	void (*genFramebuffers)(int, unsigned int *) = realProc("glGenFramebuffers");
	void (*genRenderbuffers)(int, unsigned int *) = realProc("glGenRenderbuffers");
	void (*bindRenderbuffer)(unsigned int, unsigned int) = realProc("glBindRenderbuffer");
	void (*renderbufferStorage)(unsigned int, unsigned int, int, int) = realProc("glRenderbufferStorage");
	void (*framebufferRenderbuffer)(unsigned int, unsigned int, unsigned int, unsigned int) = realProc("glFramebufferRenderbuffer");
	unsigned int (*checkStatus)(unsigned int) = realProc("glCheckFramebufferStatus");
	if (!realBindFramebuffer)
		realBindFramebuffer = (bindFramebuffer_t)realProc("glBindFramebuffer");
	unsigned int buffers[2];
	genFramebuffers(1, &shimFramebuffer);
	genRenderbuffers(2, buffers);
	realBindFramebuffer(0x8D40, shimFramebuffer);										// GL_FRAMEBUFFER
	bindRenderbuffer(0x8D41, buffers[0]);												// GL_RENDERBUFFER
	renderbufferStorage(0x8D41, 0x8058, w, h);											// GL_RGBA8
	framebufferRenderbuffer(0x8D40, 0x8CE0, 0x8D41, buffers[0]);						// GL_COLOR_ATTACHMENT0
	bindRenderbuffer(0x8D41, buffers[1]);
	renderbufferStorage(0x8D41, 0x88F0, w, h);											// GL_DEPTH24_STENCIL8
	framebufferRenderbuffer(0x8D40, 0x821A, 0x8D41, buffers[1]);						// GL_DEPTH_STENCIL_ATTACHMENT
	fprintf(stderr, "shim: framebuffer %u, %d x %d, status 0x%X\n", shimFramebuffer, w, h, checkStatus(0x8D40));
}

unsigned int glewInit(void)
{
	unsigned int r = ((unsigned int (*)(void))next_sym("glewInit"))();
	const unsigned char *(*getString)(unsigned int) = dlsym(RTLD_DEFAULT, "glGetString");
	if (getString)
		fprintf(stderr, "shim: renderer %s\n", (const char *)getString(0x1F01));	// GL_RENDERER
	if (getenv("HYPERPAC_SHOTS"))
		makeShimFramebuffer();
	return r == 4 ? 0 : r;		// GLEW_ERROR_NO_GLX_DISPLAY: accepted
}

// HYPERPAC_FPS: the frames counted, each second's printed - the seconds follow each other from the first frame
static void countFrame(double now)
{
	static int enabled = -1, frames = 0;
	static double secondStart = -1;
	if (enabled < 0) enabled = getenv("HYPERPAC_FPS") != 0;
	if (!enabled) return;
	if (secondStart < 0) secondStart = now;
	++frames;
	if (now - secondStart >= 1.0)
	{
		fprintf(stderr, "shim: %d fps\n", frames);
		frames = 0;
		secondStart += 1.0;
	}
}

// the frames asked for, read back before the swap
void glfwSwapBuffers(GLFWwindow *win)
{
	static double first = -1;
	static double shots[32];
	static int numShots = -1, next = 0;
	if (numShots < 0)
	{
		numShots = 0;
		const char *list = getenv("HYPERPAC_SHOTS");
		for (char *end; list && *list && numShots < 32; list = end)
		{
			double t = strtod(list, &end);
			if (end == list) break;
			shots[numShots++] = t;
		}
	}
	const double now = glfwGetTime();
	countFrame(now);
	if (first < 0) first = now;
	if (next < numShots && now - first >= shots[next])
	{
		int w = 0, h = 0;
		glfwGetFramebufferSize(win, &w, &h);
		void (*readPixels)(int, int, int, int, unsigned int, unsigned int, void *) = dlsym(RTLD_DEFAULT, "glReadPixels");
		unsigned int (*getError)(void) = dlsym(RTLD_DEFAULT, "glGetError");
		unsigned char *pixels = malloc((size_t)w * h * 3);
		if (realBindFramebuffer)
			realBindFramebuffer(0x8CA8, shimFramebuffer);	// GL_READ_FRAMEBUFFER
		void (*pixelStore)(unsigned int, int) = dlsym(RTLD_DEFAULT, "glPixelStorei");
		pixelStore(0x0D05, 1);								// GL_PACK_ALIGNMENT
		readPixels(0, 0, w, h, 0x1907, 0x1401, pixels);		// GL_RGB, GL_UNSIGNED_BYTE
		char path[512];
		const char *dir = getenv("HYPERPAC_SHOT_DIR");
		snprintf(path, sizeof path, "%s/shot_%02d_%05.1fs.ppm", dir ? dir : ".", next, now - first);
		FILE *f = fopen(path, "wb");
		if (f)
		{
			fprintf(f, "P6 %d %d 255\n", w, h);
			for (int y = h - 1; y >= 0; --y)				// GL's rows go up
				fwrite(pixels + (size_t)y * w * 3, 1, (size_t)w * 3, f);
			fclose(f);
		}
		fprintf(stderr, "shim: shot %s (GL error %u)\n", path, getError());
		free(pixels);
		++next;
	}
	((void (*)(GLFWwindow *))next_sym("glfwSwapBuffers"))(win);
}

// HYPERPAC_QUIT_AFTER=N: N seconds after the first polled events, Escape is pressed and released through the
// program's key callback, as a user would end it - so that main() returns and the static destructors run
static GLFWkeyfun appKeyCallback = 0;
static GLFWwindow *appKeyWindow = 0;

GLFWkeyfun glfwSetKeyCallback(GLFWwindow *win, GLFWkeyfun callback)
{
	if (callback) { appKeyCallback = callback; appKeyWindow = win; }
	return ((GLFWkeyfun (*)(GLFWwindow *, GLFWkeyfun))next_sym("glfwSetKeyCallback"))(win, callback);
}

// HYPERPAC_KEYS="3:73 20:73": at each time (seconds after the first polled events) the key (a GLFW key code, here 73,
// I) is pressed through the program's key callback, and released at the next poll - up to 16 of them
static void pressKeys(void)
{
	static int parsed = 0, count = 0, stage[16];
	static double at[16];
	static int key[16];
	static double first = -1.0;
	const char *list = getenv("HYPERPAC_KEYS");
	if (!list || !appKeyCallback)
		return;
	if (!parsed)
	{
		const char *p = list;
		double t; int k, n;
		while (count < 16 && sscanf(p, " %lf:%d%n", &t, &k, &n) == 2) { at[count] = t; key[count] = k; stage[count] = 0; ++count; p += n; }
		parsed = 1;
	}
	const double now = glfwGetTime();
	if (first < 0) first = now;
	for (int i = 0; i < count; ++i)
		if (stage[i] < 2 && now - first >= at[i])
		{
			appKeyCallback(appKeyWindow, key[i], 0, stage[i] == 0 ? GLFW_PRESS : GLFW_RELEASE, 0);
			fprintf(stderr, "shim: key %d %s at %.1f s\n", key[i], stage[i] == 0 ? "pressed" : "released", now - first);
			++stage[i];
			return;									// one event per poll
		}
}

void glfwPollEvents(void)
{
	((void (*)(void))next_sym("glfwPollEvents"))();
	pressKeys();
	const char *quit = getenv("HYPERPAC_QUIT_AFTER");
	static double first = -1.0;
	static int stage = 0;
	if (!quit || !appKeyCallback || stage >= 2)
		return;
	const double now = glfwGetTime();
	if (first < 0) first = now;
	if (now - first < atof(quit))
		return;
	appKeyCallback(appKeyWindow, GLFW_KEY_ESCAPE, 0, stage == 0 ? GLFW_PRESS : GLFW_RELEASE, 0);
	fprintf(stderr, "shim: Escape %s\n", stage == 0 ? "pressed" : "released");
	++stage;
}
