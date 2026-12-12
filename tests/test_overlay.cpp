// Characterization tests for engine/overlay — a 2D scene in front of the view that owns its objects: frames,
// canvases, text and animation screens (Overlay). hcMenu2D derives from it: scene 2's menu. Written before the
// refactoring, against the code as it was (refactor/units/engine/overlay/plan.md). Where that behaviour was a bug, the
// test describes the correct behaviour, names the bug's id (the plan, refactor/BUGS.md) and is skipped until its own
// fix.
//
// The overlay draws: the tests run in the GL context without a display (tests/support/headlessGL.h), into a
// framebuffer of their own, with a shader of their own that has the 2D shader's uniforms. The texts are measured
// with the project's font, ../data/Roboto-Regular.ttf, as the overlay loads it: the tests run in bin/.

#include "tests/support/headlessGL.h"	// first: GLEW before GL

#include <gtest/gtest.h>

#include "engine/overlay.h"
#include <GL/glew.h>
#include "engine/hcWindowState.h"
#include "engine/hcTools.h"
#include "engine/math/hcVec.h"

#include <array>
#include <stdexcept>
#include <string>
#include <type_traits>
#include <vector>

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
class Canvas{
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

const std::string fontFile = "../data/Roboto-Regular.ttf";

// a text's size in pixels in the font the overlay prints it in
struct Size{ uint width = 0, height = 0; };
Size measured(const std::string &text, uint charSize)
{
	const Fonthandler font(fontFile.c_str(), charSize);
	Size size;
	font.getImgDim(text, 0, 0, size.width, size.height);
	return size;
}

// the texels of a texture, read back from GL
std::vector<uint> texels(const hcTextureStruct &texture)
{
	GLint width = 0, height = 0;
	glBindTexture(GL_TEXTURE_2D, static_cast<GLuint>(texture.glID));
	glGetTexLevelParameteriv(GL_TEXTURE_2D, 0, GL_TEXTURE_WIDTH, &width);
	glGetTexLevelParameteriv(GL_TEXTURE_2D, 0, GL_TEXTURE_HEIGHT, &height);
	std::vector<uint> result(static_cast<size_t>(width * height));
	glGetTexImage(GL_TEXTURE_2D, 0, GL_RGBA, GL_UNSIGNED_BYTE, result.data());
	glBindTexture(GL_TEXTURE_2D, 0);
	return result;
}

// whether a class declares createTextLabel: false, not an error, when it does not
template<class T> constexpr bool declaresTextLabel = requires { &T::createTextLabel; };

bool hasWhite(const std::vector<uint> &image)
{
	for(const uint texel : image)
		if(texel == char2RGBA8(255, 255, 255, 255))
			return true;
	return false;
}

// the pixel scale as main() sets it, for a 1024 x 1024 window; a test may change it, and gets it back afterwards
class Overlay_ : public HeadlessGL{
protected:
	void SetUp() override
	{
		HeadlessGL::SetUp();
		width	= windowState().widthPixelScale;
		height	= windowState().heightPixelScale;
	}

	void TearDown() override
	{
		windowState().widthPixelScale		= width;
		windowState().heightPixelScale	= height;
	}

	// the window in pixels, as the window state's scale has it: half of each across the relative coordinates' unit
	static void pixelWindow(float pixelWidth, float pixelHeight)
	{
		windowState().widthPixelScale		= pixelWidth / 2.0f;
		windowState().heightPixelScale	= pixelHeight / 2.0f;
	}

private:
	float width		= 0.0f;
	float height	= 0.0f;
};

}	// namespace

//------------------------------------------------------------------------------------------------------------
// the overlay and its objects

TEST_F(Overlay_, ANewOverlayIsVisibleAndEmpty)
{
	Overlay overlay;
	EXPECT_TRUE(overlay.visible);
	EXPECT_FALSE(overlay.isOccupied(0));
}

TEST_F(Overlay_, ACanvasIsARectangleAboutItsPositionWithRoomForOneTexture)
{
	Overlay overlay;
	const int id = overlay.createCanvas(Vec2D(0.5, 0.25), 0.4, 0.2);
	ASSERT_EQ(id, 0);
	hcDObject2D &canvas = overlay.objectAt(0);
	EXPECT_FALSE(canvas.texContainer.isSlotOccupied(0))										<< "nothing painted yet";
	EXPECT_FALSE(canvas.fragmentAt(0).drawOptions.depthTest);

	hcDObject2D *hit = nullptr;
	uint slot = 9, instance = 9;
	EXPECT_TRUE(overlay.objectClicked(Vec2D(0.68, 0.33), hit, slot, instance))					<< "inside, near a corner";
	EXPECT_EQ(hit, &canvas);
	EXPECT_EQ(slot, 0u);
	EXPECT_FALSE(overlay.objectClicked(Vec2D(0.72, 0.25), hit, slot, instance))				<< "outside";
}

TEST_F(Overlay_, AFrameIsABorderAboutItsPosition)
{
	Overlay overlay;
	ASSERT_EQ(overlay.createCanvas(Vec2D(0.0, 0.0), 0.2, 0.2), 0);
	const int id = overlay.createFrame(Vec2D(0.0, 0.0), 1.0, 0.5);
	ASSERT_EQ(id, 1);
	EXPECT_TRUE(overlay.objectAt(1).texContainer.isSlotOccupied(0))							<< "its colour";
	EXPECT_FALSE(overlay.objectAt(1).fragmentAt(0).drawOptions.depthTest);

	hcDObject2D *hit = nullptr;
	uint slot = 9, instance = 9;
	EXPECT_TRUE(overlay.objectClicked(Vec2D(0.498, 0.0), hit, slot, instance))					<< "on its right edge";
	EXPECT_EQ(slot, 1u);
	EXPECT_FALSE(overlay.objectClicked(Vec2D(0.3, 0.0), hit, slot, instance))					<< "inside: no area";
}

TEST_F(Overlay_, ScreensHaveRoomForTheirTextures)
{
	Overlay overlay;
	const int text = overlay.createTextScreen(Vec2D(0.0, 0.0), 0.5, 0.1);
	const int animation = overlay.createAnimationScreen(Vec2D(0.0, 0.5), 0.5, 0.1, 5);
	ASSERT_EQ(text, 0);
	ASSERT_EQ(animation, 1);
	EXPECT_EQ(overlay.objectAt(0).texContainer.numMaxSlots, 1u);
	EXPECT_EQ(overlay.objectAt(1).texContainer.numMaxSlots, 5u)								<< "one per frame";
	EXPECT_FALSE(overlay.objectAt(1).texContainer.isSlotOccupied(0));
}

TEST_F(Overlay_, InitEmptiesTheOverlay)
{
	Overlay overlay;
	overlay.createCanvas(Vec2D(0.0, 0.0), 0.5, 0.5);
	overlay.createFrame(Vec2D(0.0, 0.0), 0.5, 0.5);
	overlay.init();
	EXPECT_FALSE(overlay.isOccupied(0));
	EXPECT_FALSE(overlay.isOccupied(1));
	EXPECT_EQ(overlay.createCanvas(Vec2D(0.0, 0.0), 0.5, 0.5), 0)								<< "from the first slot again";
}

//------------------------------------------------------------------------------------------------------------
// painting and drawing

TEST_F(Overlay_, APaintedCanvasShowsItsImage)
{
	Canvas target;
	Overlay::gl_programID = target.program;
	Overlay overlay;
	const int id = overlay.createCanvas(Vec2D(0.0, 0.0), 0.5, 0.5);
	hcImageRGBA red(4, 4);
	red.setBackgroundColor(char2RGBA8(255, 0, 0, 255));
	EXPECT_EQ(overlay.paintCanvas(static_cast<uint>(id), red), 1);

	const hcTextureStruct &texture = overlay.objectAt(0).texContainer[0];
	EXPECT_EQ(texture.width, 4u);
	EXPECT_EQ(texture.height, 4u);
	overlay.draw();
	EXPECT_EQ(target.centre(), 255);
	EXPECT_EQ(glGetError(), static_cast<GLenum>(GL_NO_ERROR));
}

TEST_F(Overlay_, AHiddenOverlayIsNotDrawn)
{
	Canvas target;
	Overlay::gl_programID = target.program;
	Overlay overlay;
	overlay.createCanvas(Vec2D(0.0, 0.0), 0.5, 0.5);
	hcImageRGBA red(4, 4);
	red.setBackgroundColor(char2RGBA8(255, 0, 0, 255));
	overlay.paintCanvas(0, red);
	overlay.visible = false;
	overlay.draw();
	EXPECT_EQ(target.centre(), 0);
}

TEST_F(Overlay_, PaintingNoCanvasIsRefused)
{
	Overlay overlay;
	hcImageRGBA image(4, 4);
	testing::internal::CaptureStdout();
	testing::internal::CaptureStderr();
	EXPECT_EQ(overlay.paintCanvas(3, image), -1);
	const std::string said = testing::internal::GetCapturedStdout() + testing::internal::GetCapturedStderr();
	EXPECT_NE(said.find("3"), std::string::npos)												<< "reported: " << said;
}

//------------------------------------------------------------------------------------------------------------
// text

TEST_F(Overlay_, ATextTextureIsTheTextOnTheScreen)
{
	Overlay overlay;
	const Size text = measured("numR: 40", 14);
	const float relWidth = 2.0f * text.width / windowState().widthPixelScale, relHeight = 2.0f * text.height / windowState().heightPixelScale;
	const int id = overlay.createTextScreen(Vec2D(0.0, 0.0), relWidth, relHeight);
	EXPECT_EQ(overlay.addTextTexture("numR: 40", relHeight, relWidth, static_cast<uint>(id)), 1);

	ASSERT_TRUE(overlay.objectAt(0).texContainer.isSlotOccupied(0));
	const hcTextureStruct &texture = overlay.objectAt(0).texContainer[0];
	EXPECT_EQ(texture.width, static_cast<uint>(relWidth * windowState().widthPixelScale))					<< "the screen's size";
	EXPECT_EQ(texture.height, static_cast<uint>(relHeight * windowState().heightPixelScale));
	EXPECT_TRUE(hasWhite(texels(texture)))														<< "the text, in white";
}

TEST_F(Overlay_, ATextTooHighOrTooWideForItsScreenIsRefused)
{
	Overlay overlay;
	const Size text = measured("numR: 40", 14);
	const float relWidth = 2.0f * text.width / windowState().widthPixelScale, relHeight = 2.0f * text.height / windowState().heightPixelScale;
	const int id = overlay.createTextScreen(Vec2D(0.0, 0.0), relWidth, relHeight);

	testing::internal::CaptureStdout();
	testing::internal::CaptureStderr();
	EXPECT_EQ(overlay.addTextTexture("numR: 40", relHeight / 4.0f, relWidth, static_cast<uint>(id)), 0)	<< "too high";
	EXPECT_EQ(overlay.addTextTexture("numR: 40", relHeight, relWidth / 4.0f, static_cast<uint>(id)), 0)	<< "too wide";
	const std::string said = testing::internal::GetCapturedStdout() + testing::internal::GetCapturedStderr();
	EXPECT_FALSE(said.empty())																	<< "reported";
	EXPECT_FALSE(overlay.objectAt(0).texContainer.isSlotOccupied(0));
}

TEST_F(Overlay_, OnAWideWindowATextThatFitsIsTaken)
{
	// OV2: the text's width was compared in the height's scale: on a window four times wider than high, a text
	// that fits its screen was refused
	pixelWindow(2048, 512);
	Overlay overlay;
	const Size text = measured("numR: 40", 14);
	const float relWidth = 1.5f * text.width / windowState().widthPixelScale, relHeight = 2.0f * text.height / windowState().heightPixelScale;
	const int id = overlay.createTextScreen(Vec2D(0.0, 0.0), relWidth, relHeight);
	EXPECT_EQ(overlay.addTextTexture("numR: 40", relHeight, relWidth, static_cast<uint>(id)), 1);
}

TEST_F(Overlay_, OnATallWindowATextTooWideIsRefused)
{
	// OV2: the other way round, a window four times higher than wide drew a text half again its screen's width
	pixelWindow(512, 2048);
	Overlay overlay;
	const Size text = measured("numR: 40", 14);
	const float relWidth = 0.5f * text.width / windowState().widthPixelScale, relHeight = 2.0f * text.height / windowState().heightPixelScale;
	const int id = overlay.createTextScreen(Vec2D(0.0, 0.0), relWidth, relHeight);
	testing::internal::CaptureStdout();
	testing::internal::CaptureStderr();
	EXPECT_EQ(overlay.addTextTexture("numR: 40", relHeight, relWidth, static_cast<uint>(id)), 0);
	testing::internal::GetCapturedStdout();
	testing::internal::GetCapturedStderr();
}

TEST_F(Overlay_, AnAnimationScreenTakesATextPerFrame)
{
	Overlay overlay;
	char first[] = "frame 1", second[] = "frame 2";
	const Size text = measured(first, 20);
	const float relWidth = 2.0f * text.width / windowState().widthPixelScale, relHeight = 2.0f * text.height / windowState().heightPixelScale;
	const int id = overlay.createAnimationScreen(Vec2D(0.0, 0.0), relWidth, relHeight, 2);
	EXPECT_EQ(overlay.addTextToAnimationScreen(static_cast<uint>(id), relWidth, relHeight, first), 0);
	EXPECT_EQ(overlay.addTextToAnimationScreen(static_cast<uint>(id), relWidth, relHeight, second), 1);
	EXPECT_TRUE(hasWhite(texels(overlay.objectAt(0).texContainer[1])));
}

TEST_F(Overlay_, AnAnimationScreenReportsATextTooLargeAndTakesItClipped)
{
	Overlay overlay;
	char text[] = "frame 1";
	const Size size = measured(text, 20);
	const float relWidth = 0.5f * size.width / windowState().widthPixelScale, relHeight = 2.0f * size.height / windowState().heightPixelScale;
	const int id = overlay.createAnimationScreen(Vec2D(0.0, 0.0), relWidth, relHeight, 1);
	testing::internal::CaptureStdout();
	testing::internal::CaptureStderr();
	EXPECT_EQ(overlay.addTextToAnimationScreen(static_cast<uint>(id), relWidth, relHeight, text), 0);
	const std::string said = testing::internal::GetCapturedStdout() + testing::internal::GetCapturedStderr();
	EXPECT_FALSE(said.empty())																	<< "reported";
}

TEST_F(Overlay_, OnAWideWindowAnAnimationScreenDoesNotReportATextThatFits)
{
	// OV2, in the animation screen's check
	pixelWindow(2048, 512);
	Overlay overlay;
	char text[] = "frame 1";
	const Size size = measured(text, 20);
	const float relWidth = 1.5f * size.width / windowState().widthPixelScale, relHeight = 2.0f * size.height / windowState().heightPixelScale;
	const int id = overlay.createAnimationScreen(Vec2D(0.0, 0.0), relWidth, relHeight, 1);
	testing::internal::CaptureStdout();
	testing::internal::CaptureStderr();
	EXPECT_EQ(overlay.addTextToAnimationScreen(static_cast<uint>(id), relWidth, relHeight, text), 0);
	const std::string said = testing::internal::GetCapturedStdout() + testing::internal::GetCapturedStderr();
	EXPECT_TRUE(said.empty())																	<< said;
}

//------------------------------------------------------------------------------------------------------------
// what is not there

TEST(Overlay, AnOverlayIsNotCopied)
{
	// OV3: the copies printed and called exit(1)
	EXPECT_FALSE(std::is_copy_constructible_v<Overlay>);
	EXPECT_FALSE(std::is_copy_assignable_v<Overlay>);
}

TEST(Overlay, ThereIsNoTextLabel)
{
	// OV1: createTextLabel was declared and never defined; a free stub of that name returned 0
	EXPECT_FALSE(declaresTextLabel<Overlay>);
}

//------------------------------------------------------------------------------------------------------------
// the contract, after the refactoring

static_assert(!std::is_copy_constructible_v<Overlay> && !std::is_copy_assignable_v<Overlay>);
static_assert(!std::is_move_constructible_v<Overlay> && !std::is_move_assignable_v<Overlay>,	"its objects held by address");
static_assert(std::is_default_constructible_v<Overlay> && std::has_virtual_destructor_v<Overlay>);

TEST_F(Overlay_, ACanvasPaintedAtAnotherSizeTakesTheNewSize)
{
	Overlay overlay;
	const int id = overlay.createCanvas(Vec2D(0.0, 0.0), 0.5, 0.5);
	hcImageRGBA square(4, 4), wide(8, 2);
	ASSERT_EQ(overlay.paintCanvas(static_cast<uint>(id), square), 1);
	ASSERT_EQ(overlay.paintCanvas(static_cast<uint>(id), wide), 1);
	const hcTextureStruct &texture = overlay.objectAt(0).texContainer[0];
	EXPECT_EQ(texture.width, 8u);
	EXPECT_EQ(texture.height, 2u);
	EXPECT_FALSE(overlay.objectAt(0).texContainer.isSlotOccupied(1))							<< "replaced, not added";
}

TEST_F(Overlay_, AnAnimationScreenTakesMoreTextsThanItsFrames)
{
	Overlay overlay;
	const Size text = measured("frame 1", 20);
	const float relWidth = 2.0f * text.width / windowState().widthPixelScale, relHeight = 2.0f * text.height / windowState().heightPixelScale;
	const int id = overlay.createAnimationScreen(Vec2D(0.0, 0.0), relWidth, relHeight, 1);
	for(const int frame : {0, 1, 2})
		EXPECT_EQ(overlay.addTextToAnimationScreen(static_cast<uint>(id), relWidth, relHeight, "frame 1"), frame);
}

TEST_F(Overlay_, ATextForAnEmptySlotThrows)
{
	Overlay overlay;
	EXPECT_THROW(overlay.addTextTexture("numR: 40", 0.5f, 0.5f, 4), std::out_of_range);
	EXPECT_THROW(overlay.addTextToAnimationScreen(4, 0.5f, 0.5f, "frame 1"), std::out_of_range);
}

TEST_F(Overlay_, ErrorsGoToStderr)
{
	// OV4: they went to stdout, naming firstNumLaplace::loadAnimation and LaplaceSolver::init
	Overlay overlay;
	const int id = overlay.createTextScreen(Vec2D(0.0, 0.0), 0.01f, 0.01f);
	hcImageRGBA image(4, 4);
	testing::internal::CaptureStdout();
	testing::internal::CaptureStderr();
	overlay.addTextTexture("numR: 40", 0.01f, 0.01f, static_cast<uint>(id));
	overlay.paintCanvas(7, image);
	const std::string out = testing::internal::GetCapturedStdout(), err = testing::internal::GetCapturedStderr();
	EXPECT_TRUE(out.empty())																	<< out;
	EXPECT_NE(err.find("not drawn"), std::string::npos)											<< err;
	EXPECT_NE(err.find("no canvas in slot 7"), std::string::npos)								<< err;
	EXPECT_EQ(err.find("LaplaceSolver"), std::string::npos);
}
