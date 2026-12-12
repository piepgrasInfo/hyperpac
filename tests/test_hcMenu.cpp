// Tests for engine/hcMenu — hcMenu2D::userInput(), the mouse on a menu: a click on a payload calls
// its action(), a click beside the menu does nothing, and a hidden menu takes no clicks; and hcMenu2D::draw(),
// which paints the menu's canvas again only when the menu has changed, into the same texture. Then the
// characterization of the unit's classes, written before its refactoring (refactor/units/engine/hcMenu/plan.md):
// sizes, payloads, labels, images, checkboxes, the loose collection's and the table's layout and hits. Where that
// behaviour was a bug, the test describes the correct behaviour, names the bug's id (the plan, refactor/BUGS.md) and
// is skipped until its own fix.
//
// hcMenu2D makes GL textures and buffers: the tests run in a context without a display
// (tests/support/headlessGL.h) and are skipped where there is none. The mouse is faked: this binary defines
// glfwGetMouseButton() and glfwGetCursorPos(), which take the place of libglfw's for every call in it — the
// seam tests/test_drawfunc.cpp uses for the keyboard.

#include "tests/support/headlessGL.h"	// first: GLEW before GL

#include <gtest/gtest.h>

#include "engine/hcMenu.h"
#include <GL/glew.h>
#include <GLFW/glfw3.h>
#include "engine/hcWindowState.h"
#include "engine/hcTools.h"
#include "engine/math/hcVec.h"

#include <algorithm>
#include <climits>
#include <functional>
#include <limits>
#include <memory>
#include <string>
#include <type_traits>
#include <vector>

namespace {

bool leftDown = false;			// the fake mouse's left button
double cursorX = 0.0;			// its position in window pixels, from the top left
double cursorY = 0.0;

}	// namespace

// the seam: these replace libglfw's for this binary
int glfwGetMouseButton(GLFWwindow * /*window*/, int button)
{
	return button == GLFW_MOUSE_BUTTON_LEFT && leftDown ? GLFW_PRESS : GLFW_RELEASE;
}

void glfwGetCursorPos(GLFWwindow * /*window*/, double *x, double *y)
{
	if (x != nullptr)	*x = cursorX;
	if (y != nullptr)	*y = cursorY;
}

namespace {

// a payload that counts its clicks: large enough that the menu's middle lies on it and not on the strips
// hcTable keeps for its scroll bars (50 pixels right and bottom)
class Probe : public hcMenuPayload
{
public:

	int clicks = 0;

	Probe()					{ size = hcMenuSizeStruct(0.3, 0.3, 1.0); }			// 0.3 of the half window: 153 pixels square
	void action() override	{ ++clicks; }

	uint *draw(uint width, uint height) override
	{
		imgDraw.init(width, height);
		return imgDraw.getData();
	}
};

// a menu of one Probe, in the middle of the window
class ProbeMenu
{
public:

	Probe *probe = new Probe;									// the table owns it

	ProbeMenu()
	{
		auto table = std::make_unique<hcTable>(0.01f, 1, 1);			// the menu's
		table->payloads.appendElementAtPos(*probe, 0);
		table->determineRequiredSize();
		table->draw(table->reqPixelWidth(), table->reqPixelHeight());	// as hcTable(bool) does: the payload
		table->determinePayloadPositions();								// positions for clicks

		menu = std::make_unique<hcMenu2D>(std::move(table), font, HeadlessGL::window(), 0.0, 0.0);
	}

	hcMenu2D &operator*() { return *menu; }

private:

	Fonthandler font{"../data/Roboto-Regular.ttf", 14};
	std::unique_ptr<hcMenu2D> menu;
};

// one frame with the button down at (x, y), one with it up
void click(hcMenu2D &menu, double x, double y)
{
	cursorX = x;
	cursorY = y;
	leftDown = true;
	menu.userInput();
	leftDown = false;
	menu.userInput();
}

void clickCentre(hcMenu2D &menu)
{
	click(menu, windowState().width / 2.0, windowState().height / 2.0);
}

class hcMenu2D_ : public HeadlessGL {};

const uint red	= char2RGBA8(255, 0, 0, 255);
const uint blue	= char2RGBA8(0, 0, 255, 255);

// a loose collection of one single-coloured image, as the star system's overlay is built, over the window
class ImageMenu
{
public:

	hcMenuImage *image = new hcMenuImage;						// the collection owns it

	ImageMenu()
	{
		image->loadSingleColor(8, 8, red);
		image->position			= Vec2D(0.0, 0.0);
		image->size.maxRelWidth	= 0.5;
		auto root = std::make_unique<hcMenuLooseCollection>();	// the menu's
		root->appendPayload(*image);
		menu = std::make_unique<hcMenu2D>(std::move(root), font, HeadlessGL::window(), 2.0, 2.0);
		menu->visible = false;			// draw() paints the canvas and skips drawing it, which needs the application's
	}									// shader program

	hcMenu2D &operator*() { return *menu; }

	// the canvas's texture as the GPU holds it, row by row
	GLuint canvasTexture() { return static_cast<GLuint>(menu->objectAt(menu->canvasID).texContainer[0].glID); }
	std::vector<uint> canvasOnGPU()
	{
		GLint width = 0, height = 0;
		glBindTexture(GL_TEXTURE_2D, canvasTexture());
		glGetTexLevelParameteriv(GL_TEXTURE_2D, 0, GL_TEXTURE_WIDTH, &width);
		glGetTexLevelParameteriv(GL_TEXTURE_2D, 0, GL_TEXTURE_HEIGHT, &height);
		std::vector<uint> texels(static_cast<size_t>(width * height));
		glGetTexImage(GL_TEXTURE_2D, 0, GL_RGBA, GL_UNSIGNED_BYTE, texels.data());
		glBindTexture(GL_TEXTURE_2D, 0);
		return texels;
	}
	// a mark on the canvas's GL texture object that a new texture would not carry (they are made GL_REPEAT);
	// names alone cannot tell, as GL hands a deleted texture's name to the next one made
	void markTexture()
	{
		glBindTexture(GL_TEXTURE_2D, canvasTexture());
		glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_MIRRORED_REPEAT);
		glBindTexture(GL_TEXTURE_2D, 0);
	}
	bool textureMarked()
	{
		GLint wrap = 0;
		glBindTexture(GL_TEXTURE_2D, canvasTexture());
		glGetTexParameteriv(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, &wrap);
		glBindTexture(GL_TEXTURE_2D, 0);
		return wrap == GL_MIRRORED_REPEAT;
	}
	std::vector<uint> rootImage()
	{
		const hcImageRGBA &img = menu->root->imgDraw;
		return {img.getData(), img.getData() + img.width * img.height};
	}

private:

	Fonthandler font{"../data/Roboto-Regular.ttf", 14};
	std::unique_ptr<hcMenu2D> menu;
};

}	// namespace

TEST_F(hcMenu2D_, TheCanvasShowsTheMenu)
{
	ImageMenu fixture;
	ASSERT_FALSE(fixture.rootImage().empty());
	EXPECT_EQ(fixture.canvasOnGPU(), fixture.rootImage());
	(*fixture).draw();
	EXPECT_EQ(fixture.canvasOnGPU(), fixture.rootImage());
}

TEST_F(hcMenu2D_, AFrameWithoutChangesPaintsNothing)
{
	// the star system draws its menu every frame: repainting an unchanged 1024 x 1024 canvas cost most of it
	ImageMenu fixture;
	(*fixture).draw();
	const std::vector<uint> painted = fixture.canvasOnGPU();

	(*fixture).root->imgDraw.setBackgroundColor(blue);		// behind the menu's back: nothing reports a change
	(*fixture).draw();
	EXPECT_EQ(fixture.canvasOnGPU(), painted)				<< "not painted again";
}

TEST_F(hcMenu2D_, AChangeIsPaintedIntoTheSameTexture)
{
	ImageMenu fixture;
	fixture.markTexture();

	fixture.image->loadSingleColor(8, 8, blue);				// the image reports the change
	(*fixture).draw();
	EXPECT_TRUE(fixture.textureMarked())					<< "updated in place, not made anew";
	EXPECT_EQ(fixture.canvasOnGPU(), fixture.rootImage());
	const std::vector<uint> canvas = fixture.rootImage();
	EXPECT_NE(std::find(canvas.begin(), canvas.end(), blue), canvas.end())	<< "the new colour is on it";

	hcImageRGBA other(4, 4, red);							// another size: a texture of its own
	(*fixture).paintCanvas((*fixture).canvasID, other);
	EXPECT_EQ(fixture.canvasOnGPU(), std::vector<uint>(16, red));
}

TEST_F(hcMenu2D_, AClickCallsThePayloadsAction)
{
	ProbeMenu fixture;
	ASSERT_TRUE((*fixture).visible)				<< "an Overlay starts visible";

	clickCentre(*fixture);
	EXPECT_EQ(fixture.probe->clicks, 1);
	clickCentre(*fixture);
	EXPECT_EQ(fixture.probe->clicks, 2);
}

TEST_F(hcMenu2D_, HoldingTheButtonIsOneClick)
{
	ProbeMenu fixture;
	cursorX = windowState().width / 2.0;
	cursorY = windowState().height / 2.0;

	leftDown = true;
	for (int frame = 0; frame < 3; ++frame)
		(*fixture).userInput();
	EXPECT_EQ(fixture.probe->clicks, 0)			<< "the action comes with the release";
	leftDown = false;
	(*fixture).userInput();
	EXPECT_EQ(fixture.probe->clicks, 1);
}

TEST_F(hcMenu2D_, AClickBesideTheMenuDoesNothing)
{
	ProbeMenu fixture;

	click(*fixture, 1.0, 1.0);					// the top left corner; the menu is 200 pixels in the middle
	EXPECT_EQ(fixture.probe->clicks, 0);
}

TEST_F(hcMenu2D_, AHiddenMenuTakesNoClicks)
{
	ProbeMenu fixture;
	(*fixture).visible = false;

	clickCentre(*fixture);						// where the captured mouse sits: engine/drawfunc.cpp pins it there
	EXPECT_EQ(fixture.probe->clicks, 0)			<< "the click went to a menu nobody sees";
}

TEST_F(hcMenu2D_, AMenuShownAgainTakesClicksAgain)
{
	ProbeMenu fixture;
	(*fixture).visible = false;
	clickCentre(*fixture);
	(*fixture).visible = true;

	clickCentre(*fixture);
	EXPECT_EQ(fixture.probe->clicks, 1);
}

TEST(hcMenuLooseCollection_, AnEmptyCollectionRequiresNoHeight)
{
	// the star system's overlay starts as one: its aspect ratio came out 0/0, and the height NaN converted to uint -
	// undefined, which check-asan reports since float-cast-overflow is among its flags
	hcMenuLooseCollection empty;
	empty.determineRequiredSize();
	EXPECT_EQ(empty.reqPixelWidth(), 0u);
	EXPECT_EQ(empty.reqPixelHeight(), 0u);
}

TEST(hcMenuLabel_, SettingTheTextSaysWhetherItChanged)
{
	// the star system sets its labels every frame: only a changed text may have the menu drawn anew
	hcMenuLabel label;
	EXPECT_TRUE(label.setText("CR #: 2100"));
	EXPECT_FALSE(label.setText("CR #: 2100"))				<< "the same text";
	EXPECT_TRUE(label.setText("CR #: 2101"));
}

TEST(hcMenuScribbleImage_, RemovingAScribbleRedrawsTheImage)
{
	hcMenuScribbleImage image;
	image.loadSingleColor(20, 10, char2RGBA8(100, 100, 100, 255));
	auto *dot = new hcScribbleDot(red, 0.2, 0.0, 0.0, &image.original);
	image.appendScribble(*dot);
	EXPECT_TRUE(image.hasToBeRedrawn(40, 20))				<< "drawn the first time";
	EXPECT_FALSE(image.hasToBeRedrawn(40, 20))				<< "nothing changed";

	ASSERT_TRUE(image.extractScribble(*dot));				// the pixels under the dot restored
	EXPECT_TRUE(image.hasToBeRedrawn(40, 20))				<< "the image changed";
	delete dot;
}

//------------------------------------------------------------------------------------------------------------
// characterization, before hcMenu's refactoring

namespace {

// the labels' font and the checkbox images as main() loads them
void globals()
{
	static const bool once = (initLabelFont("../data/Roboto-Regular.ttf", 14), initCheckboxImages(), true);
	(void)once;
}

const uint green	= char2RGBA8(0, 255, 0, 255);
const uint yellow	= char2RGBA8(255, 255, 0, 255);

// a payload of one colour that requires a size in pixels; widths and heights of whole ratios, so that the height the
// size gives back is exact
class Swatch : public hcMenuPayload
{
public:

	uint colour;

	Swatch(uint swatchColour, uint pixWidth, uint pixHeight) : colour(swatchColour)
	{
		size = hcMenuSizeStruct(windowState().relWidth(pixWidth), 0.0, static_cast<double>(pixWidth) / pixHeight);
	}

	uint *draw(uint width, uint height) override
	{
		imgDraw.init(width, height, colour);
		return imgDraw.getData();
	}
};

// a payload that draws nothing, as hcMenuPayload's own draw()
class Blank : public hcMenuPayload
{
public:

	Blank() { size = hcMenuSizeStruct(windowState().relWidth(20), 0.0, 1.0); }
};

// where a colour lies in an image, rows counted from the bottom
struct Box
{
	uint left = UINT_MAX, bottom = UINT_MAX, right = 0, top = 0;
	[[nodiscard]] bool empty() const { return right < left; }
};

Box boxOf(hcImageRGBA &image, uint colour)
{
	Box box;
	for (uint y = 0; y < image.height; ++y)
		for (uint x = 0; x < image.width; ++x)
			if (image(x, y) == colour)
			{
				box.left	= std::min(box.left, x);
				box.right	= std::max(box.right, x);
				box.bottom	= std::min(box.bottom, y);
				box.top		= std::max(box.top, y);
			}
	return box;
}

// where an image is not its background: a scroller, blended over its bar
Box boxBesides(hcImageRGBA &image, uint background)
{
	Box box;
	for (uint y = 0; y < image.height; ++y)
		for (uint x = 0; x < image.width; ++x)
			if (image(x, y) != background)
			{
				box.left	= std::min(box.left, x);
				box.right	= std::max(box.right, x);
				box.bottom	= std::min(box.bottom, y);
				box.top		= std::max(box.top, y);
			}
	return box;
}

const uint scrollBar = char2RGBA8(0, 0, 0, 20);

// a box's centre in the image's relative coordinates, as a click is given to the payloads
Vec2D centreOf(const Box &box, const hcImageRGBA &image)
{
	return Vec2D(-1.0 + (box.left + box.right + 1.0) / image.width, -1.0 + (box.bottom + box.top + 1.0) / image.height);
}

// a table of swatches, each its own colour
struct SwatchTable
{
	hcTable table;
	std::vector<Swatch *> swatches;

	SwatchTable(float padding, uint rows, uint columns, uint width, uint height) : table(padding, rows, columns)
	{
		globals();
		const uint colours[] = {red, green, blue, yellow};
		for (uint i = 0; i < rows * columns; ++i)
		{
			swatches.push_back(new Swatch(colours[i % 4], width, height));		// the table owns them
			table.payloads.appendElementAtPos(*swatches.back(), i);
		}
		table.determineRequiredSize();
	}

	hcMenuPayload *hitAt(const Vec2D &relPos)
	{
		Vec2D hit;
		bool vertical = false, horizontal = false;
		return table.clickHitPayload(relPos, hit, vertical, horizontal);
	}
};

// stdout and stderr together, while a function runs
std::string said(const std::function<void()> &run)
{
	testing::internal::CaptureStdout();
	testing::internal::CaptureStderr();
	run();
	return testing::internal::GetCapturedStdout() + testing::internal::GetCapturedStderr();
}

}	// namespace

TEST(hcMenuSizeStruct_, ByDefaultHalfTheWindowWideAndSquare)
{
	globals();
	hcMenuSizeStruct size;
	EXPECT_EQ(size.aspectRatio, 1.0);
	EXPECT_EQ(size.getMinPixWidth(), 512u)											<< "1 of the window's 2";
	EXPECT_EQ(size.getMinPixHeight(), 512u);
	hcMenuSizeStruct copy = size;
	EXPECT_EQ(copy.getMaxPixWidth(), 512u)											<< "a value";
}

TEST(hcMenuSizeStruct_, NoMaximumWidthIsUnbounded)
{
	globals();
	hcMenuSizeStruct size(0.1, 0.0, 2.0);
	EXPECT_EQ(size.getMinPixWidth(), 51u);
	EXPECT_EQ(size.getMinPixHeight(), 25u);
	EXPECT_EQ(size.getMaxPixWidth(), std::numeric_limits<uint>::max());
	EXPECT_EQ(size.getMaxPixHeight(), std::numeric_limits<uint>::max());
}

TEST(hcMenuPayload_, ItRequiresItsSizeInPixels)
{
	globals();
	Swatch swatch(red, 40, 20);
	EXPECT_EQ(swatch.reqPixelWidth(), 40u);
	EXPECT_EQ(swatch.reqPixelHeight(), 20u);
}

TEST(hcMenuPayload_, RelativeSizesAreOfItsImage)
{
	globals();
	Swatch swatch(red, 40, 20);
	EXPECT_FALSE(said([&]{ EXPECT_EQ(swatch.getRelWidth_act(10), 0.0f); }).empty())		<< "no image yet: reported";
	swatch.draw(80, 40);
	EXPECT_FLOAT_EQ(swatch.getRelWidth_act(20), 0.5f);
	EXPECT_FLOAT_EQ(swatch.getRelHeight_act(10), 0.5f);
}

TEST(hcMenuPayload_, TheSizeCheckTakesWhatIsRequired)
{
	globals();
	Swatch swatch(red, 40, 20);
	EXPECT_TRUE(swatch.checkSizes(40, 20));
	EXPECT_TRUE(swatch.checkSizes(80, 40));
	EXPECT_FALSE(said([&]{ EXPECT_FALSE(swatch.checkSizes(40, 19)); }).empty())			<< "reported";
}

TEST(hcMenuPayload_, TheSizeCheckComparesTheWidthWithTheWidth)
{
	// MN5: the width was compared with the required height
	globals();
	Swatch wide(red, 40, 20), tall(red, 20, 40);
	said([&]{ EXPECT_FALSE(wide.checkSizes(30, 20))									<< "narrower than required"; });
	EXPECT_TRUE(tall.checkSizes(20, 40))												<< "narrower than high, and wide enough";
}

TEST(hcMenuPayload_, AClickOnAPayloadHitsIt)
{
	globals();
	Swatch swatch(red, 40, 20);
	Vec2D hit;
	bool vertical = true, horizontal = true;
	EXPECT_EQ(swatch.clickHitPayload(Vec2D(0.25, -0.5), hit, vertical, horizontal), &swatch);
	EXPECT_EQ(hit[0], 0.25);
	EXPECT_EQ(hit[1], -0.5);
	EXPECT_FALSE(vertical);
	EXPECT_FALSE(horizontal);
}

TEST(hcSlider_, ASliderDrawsNothing)
{
	globals();
	hcSlider slider(0.5f);
	EXPECT_EQ(slider.pos, 0.5f);
	EXPECT_EQ(slider.draw(40, 20), nullptr)												<< "a stub";
}

TEST(hcMenuLabel_, ALabelRequiresItsTextsSize)
{
	globals();
	hcMenuLabel label("Label");
	uint width = 0, height = 0;
	hcMenuLabel::font.getImgDim("Label", 0, 0, width, height);
	EXPECT_EQ(label.reqPixelWidth(), width);
	EXPECT_NEAR(label.reqPixelHeight(), height, 1u);
	EXPECT_EQ(label.text, "Label");
}

TEST(hcMenuLabel_, ALabelIsItsTextOnItsBackground)
{
	globals();
	hcMenuLabel label("Label", blue, red);
	const uint *data = label.draw(label.reqPixelWidth(), label.reqPixelHeight());
	ASSERT_NE(data, nullptr);
	EXPECT_FALSE(boxOf(label.imgDraw, blue).empty())									<< "the background";
	EXPECT_FALSE(boxOf(label.imgDraw, red).empty())										<< "the text";
	EXPECT_FALSE(label.hasToBeRedrawn(label.reqPixelWidth(), label.reqPixelHeight()))	<< "drawn already";
}

TEST(hcMenuLabel_, AClickOnALabelPrintsNothing)
{
	// MN9: it printed "This is the action function from label ..."
	globals();
	hcMenuLabel label("Label");
	EXPECT_EQ(said([&]{ label.action(); }), "");
}

TEST(hcMenuImage_, AnImageIsDrawnScaledToTheSizeAsked)
{
	globals();
	hcMenuImage image;
	image.loadSingleColor(8, 4, red);
	EXPECT_DOUBLE_EQ(image.size.aspectRatio, 2.0);
	EXPECT_TRUE(image.hasToBeRedrawn(40, 20));
	EXPECT_FALSE(image.hasToBeRedrawn(40, 20));
	EXPECT_TRUE(image.hasToBeRedrawn(20, 10))											<< "another size";
	EXPECT_EQ(image.imgDraw.width, 20u);
	EXPECT_EQ(image.imgDraw(10, 5), red);
}

TEST(hcMenuImage_, AMissingFileIsNotLoaded)
{
	globals();
	hcMenuImage image;
	said([&]{ EXPECT_FALSE(image.loadFromFile("/nonexistent/menu.png")); });
}

TEST(hcCheckbox_, AClickTogglesTheFlagBetweenPrepareAndUpdate)
{
	globals();
	bool flag = false;
	std::vector<std::string> calls;
	std::function<void()> prepare = [&]{ calls.push_back(flag ? "prepare on" : "prepare off"); };
	std::function<void()> update = [&]{ calls.push_back(flag ? "update on" : "update off"); };
	hcCheckbox box(flag, prepare, update);
	box.action();
	EXPECT_TRUE(flag);
	EXPECT_EQ(calls, (std::vector<std::string>{"prepare off", "update on"}));
}

TEST(hcCheckbox_, AnInactiveCheckboxIsNotToggled)
{
	globals();
	bool flag = true;
	int calls = 0;
	std::function<void()> count = [&]{ ++calls; };
	hcCheckbox box(flag, count, count, false);
	box.action();
	EXPECT_TRUE(flag);
	EXPECT_EQ(calls, 0);
}

TEST(hcCheckbox_, AFlagChangedElsewhereRedrawsTheBox)
{
	globals();
	bool flag = false;
	std::function<void()> none = []{};
	hcCheckbox box(flag, none, none);
	ASSERT_NE(box.draw(20, 20), nullptr);
	EXPECT_FALSE(box.hasToBeRedrawn(20, 20));
	flag = true;
	EXPECT_TRUE(box.hasToBeRedrawn(20, 20));
	EXPECT_FALSE(box.hasToBeRedrawn(20, 20));
}

TEST(hcMenuLooseCollection_, ItRequiresRoomForEachPayloadAboutItsPosition)
{
	globals();
	hcMenuLooseCollection collection;
	auto *swatch = new Swatch(red, 40, 20);											// the collection owns it
	swatch->position = Vec2D(0.5, 0.0);
	collection.appendPayload(*swatch);
	collection.determineRequiredSize();
	EXPECT_EQ(collection.reqPixelWidth(), 81u)											<< "40 to the right of 0.5";
	EXPECT_NEAR(collection.reqPixelHeight(), 21u, 1u);
}

TEST(hcMenuLooseCollection_, EachPayloadIsDrawnAboutItsPosition)
{
	globals();
	hcMenuLooseCollection collection;
	auto *swatch = new Swatch(red, 20, 10);
	swatch->position = Vec2D(0.5, 0.5);
	collection.appendPayload(*swatch);
	collection.draw(200, 100);
	const Box box = boxOf(collection.imgDraw, red);										// all the room about (150, 75)
	EXPECT_EQ(box.left, 100u);
	EXPECT_EQ(box.right, 199u);
	EXPECT_EQ(box.bottom, 50u);
	EXPECT_EQ(box.top, 99u);
}

TEST(hcMenuLooseCollection_, APayloadOnTheEdgeIsLeftOut)
{
	globals();
	hcMenuLooseCollection collection;
	auto *swatch = new Swatch(red, 20, 10);
	swatch->position = Vec2D(1.0, 0.0);
	collection.appendPayload(*swatch);
	EXPECT_FALSE(said([&]{ collection.determineRequiredSize(); }).empty())				<< "reported";
	EXPECT_EQ(collection.reqPixelWidth(), 0u);
}

TEST(hcMenuLooseCollection_, APayloadThatDrawsNothingIsLeftOut)
{
	// MN6: the collection copied from the null image hcMenuPayload's draw() returns
	globals();
	hcMenuLooseCollection collection;
	auto *swatch = new Swatch(red, 20, 10);
	swatch->position = Vec2D(-0.5, 0.0);
	auto *blank = new Blank;
	blank->position = Vec2D(0.5, 0.0);
	collection.appendPayload(*swatch);
	collection.appendPayload(*blank);
	EXPECT_FALSE(said([&]{ collection.draw(200, 100); }).empty())							<< "reported";
	EXPECT_FALSE(boxOf(collection.imgDraw, red).empty());
}

TEST(hcMenuLooseCollection_, APayloadWithoutRoomIsLeftOut)
{
	// MN11: a payload whose least size did not fit its room ended the program, exit(1)
	globals();
	hcMenuLooseCollection collection;
	auto *fits = new Swatch(red, 20, 10), *misfit = new Swatch(blue, 40, 20);
	fits->position		= Vec2D(-0.5, 0.0);
	misfit->position	= Vec2D(0.9, 0.0);												// 10 pixels to the edge
	collection.appendPayload(*fits);
	collection.appendPayload(*misfit);
	EXPECT_FALSE(said([&]{ collection.draw(100, 100); }).empty())							<< "reported";
	EXPECT_FALSE(boxOf(collection.imgDraw, red).empty());
	EXPECT_TRUE(boxOf(collection.imgDraw, blue).empty());
}

TEST(hcMenuLooseCollection_, AClickHitsTheCollection)
{
	// its payloads are not hit-tested: deferred, a feature (the plan)
	globals();
	hcMenuLooseCollection collection;
	Vec2D hit;
	bool vertical = true, horizontal = true;
	EXPECT_EQ(collection.clickHitPayload(Vec2D(0.0, 0.0), hit, vertical, horizontal), &collection);
}

TEST(hcMenuLooseCollection_, AClickOnTheCollectionPrintsNothing)
{
	// MN9: it printed "Action from hcMenuLooseCollection"
	hcMenuLooseCollection collection;
	EXPECT_EQ(said([&]{ collection.action(); }), "");
}

TEST(hcTable_, RowsAreDrawnTopDownAndColumnsLeftToRight)
{
	SwatchTable fixture(0.0f, 2, 2, 40, 20);
	hcTable &table = fixture.table;
	table.draw(table.reqPixelWidth(), table.reqPixelHeight());
	const Box topLeft = boxOf(table.imgDraw, red), topRight = boxOf(table.imgDraw, green);
	const Box bottomLeft = boxOf(table.imgDraw, blue);
	ASSERT_FALSE(topLeft.empty() || topRight.empty() || bottomLeft.empty());
	EXPECT_LT(topLeft.right, topRight.left);
	EXPECT_GT(topLeft.bottom, bottomLeft.top);
	EXPECT_EQ(topLeft.right - topLeft.left + 1, 40u)									<< "each at its size";
	EXPECT_EQ(topLeft.top - topLeft.bottom + 1, 20u);
}

TEST(hcTable_, ItRequiresItsCellsAndPadding)
{
	// MN4: it reserved 50-pixel strips for scroll bars, right and top, whether or not it scrolled
	SwatchTable bare(0.0f, 2, 2, 40, 20), padded(0.01f, 2, 2, 40, 20);
	EXPECT_EQ(bare.table.reqPixelWidth(), 80u);
	EXPECT_EQ(bare.table.reqPixelHeight(), 40u);
	EXPECT_EQ(padded.table.reqPixelWidth(), 100u)										<< "5 pixels each side of a cell";
	EXPECT_EQ(padded.table.reqPixelHeight(), 60u);
}

TEST(hcTable_, AClickHitsTheCellDrawnThere)
{
	// MN4: the rows were drawn from the bottom and hit-tested from the top, the click stretched over the strips:
	// no row of a table drawn at its size could be clicked where it was drawn
	for (const uint scale : {1u, 2u})
	{
		SwatchTable fixture(0.01f, 2, 2, 40, 20);
		hcTable &table = fixture.table;
		table.draw(scale * table.reqPixelWidth(), scale * table.reqPixelHeight());
		for (Swatch *swatch : fixture.swatches)
		{
			const Box box = boxOf(table.imgDraw, swatch->colour);
			ASSERT_FALSE(box.empty());
			EXPECT_EQ(fixture.hitAt(centreOf(box, table.imgDraw)), swatch)				<< "scale " << scale;
		}
	}
}

TEST(hcTable_, ATableOfNarrowLabelsIsDrawn)
{
	// MN5: a one-character label failed the size check in a cell of its own size and drew nothing; the table then
	// copied from the null image (MN6)
	globals();
	hcTable table(0.0f, 3, 1);
	for (uint i = 0; i < 3; ++i)
		table.payloads.appendElementAtPos(*(new hcMenuLabel("x", blue, red)), i);
	table.determineRequiredSize();
	table.draw(table.reqPixelWidth(), table.reqPixelHeight());
	EXPECT_FALSE(boxOf(table.imgDraw, red).empty());
}

TEST(hcTable_, APayloadThatDrawsNothingIsLeftOut)
{
	// MN6: the table copied from the null image hcMenuPayload's draw() returns
	globals();
	hcTable table(0.0f, 1, 2);
	auto *swatch = new Swatch(red, 20, 20);
	table.payloads.appendElementAtPos(*swatch, 0);
	table.payloads.appendElementAtPos(*(new Blank), 1);
	table.determineRequiredSize();
	EXPECT_FALSE(said([&]{ table.draw(table.reqPixelWidth(), table.reqPixelHeight()); }).empty())	<< "reported";
	EXPECT_FALSE(boxOf(table.imgDraw, red).empty());
}

TEST(hcTable_, ATableLowerThanRequiredScrollsVertically)
{
	// MN8: the vertical scroll bar was decided, sized and stepped by the required width taken for the height
	SwatchTable fixture(0.0f, 3, 1, 20, 20);											// 20 wide, 60 high
	hcTable &table = fixture.table;
	table.draw(table.reqPixelWidth() + 50, table.reqPixelHeight() - 10);					// 70 x 50: room for the bar
	EXPECT_TRUE(table.scrollVert);
	EXPECT_FALSE(table.scrollHorz);

	const Box scroller = boxBesides(table.imgSBVert, scrollBar);
	ASSERT_FALSE(scroller.empty());
	EXPECT_NEAR(scroller.top - scroller.bottom + 1, 41u, 1u)							<< "50 of the 60 rows shown";
	EXPECT_EQ(scroller.top, 49u)														<< "the first rows shown";

	table.incrementVerticallScroll(9);													// the scroller's room below it
	EXPECT_FLOAT_EQ(table.relPosSBVert, 1.0f)											<< "the last rows shown";
}

TEST(hcTable_, ATableNarrowerThanRequiredScrollsHorizontally)
{
	// MN8, the same for the horizontal bar: it was sized as if the vertical one were always there
	SwatchTable fixture(0.0f, 1, 3, 20, 20);											// 60 wide, 20 high
	hcTable &table = fixture.table;
	table.draw(table.reqPixelWidth() - 10, table.reqPixelHeight() + 50);					// 50 x 70: room for the bar
	EXPECT_TRUE(table.scrollHorz);
	EXPECT_FALSE(table.scrollVert);

	const Box scroller = boxBesides(table.imgSBHor, scrollBar);
	ASSERT_FALSE(scroller.empty());
	EXPECT_NEAR(scroller.right - scroller.left + 1, 41u, 1u)							<< "50 of the 60 columns shown";
	EXPECT_EQ(scroller.left, 0u)														<< "the first columns shown";

	table.incrementHorizontalScroll(9);
	EXPECT_FLOAT_EQ(table.relPosSBHor, 1.0f)											<< "the last columns shown";
}

TEST(hcTable_, TheDemoTableHasTenRowsOfNine)
{
	globals();
	hcTable demo(true);
	EXPECT_EQ(demo.numRows, 10u);
	EXPECT_EQ(demo.numCols, 9u);
	EXPECT_EQ(demo.colspan[0][2], 3u);
	EXPECT_EQ(demo.rowspan[0][2], 2u);
}

TEST_F(hcMenu2D_, AMenuIsAsLargeAsItsRootRequires)
{
	ProbeMenu fixture;
	EXPECT_EQ((*fixture).pixWidthActual, (*fixture).root->reqPixelWidth());
	EXPECT_EQ((*fixture).pixHeightActual, (*fixture).root->reqPixelHeight());
}

TEST_F(hcMenu2D_, AClickPrintsNothing)
{
	// MN9: every release dumped the hit position
	ProbeMenu fixture;
	EXPECT_EQ(said([&]{ clickCentre(*fixture); }), "");
	EXPECT_EQ(fixture.probe->clicks, 1);
}

TEST_F(hcMenu2D_, AMenuOffTheMiddleTakesTheMouseWhereItIs)
{
	// MN3: the mouse's y was taken relative to relPosition[0]
	ProbeMenu fixture;
	(*fixture).relPosition.set(0.5, 0.25);
	cursorX = 0.75 * windowState().width;															// (0.5, 0.25) in the window
	cursorY = 0.375 * windowState().height;
	Vec2D relPos;
	(*fixture).getRelPosMouse(relPos);
	EXPECT_NEAR(relPos[0], 0.0, 1e-3);
	EXPECT_NEAR(relPos[1], 0.0, 1e-3)														<< "the menu's middle";
}

TEST_F(hcMenu2D_, EachMenuHasAClickOfItsOwn)
{
	// MN2: the click in progress was held in userInput's function statics, shared by every menu: the first menu
	// asked took the press, and the other never saw it
	ProbeMenu here, aside;
	(*aside).relPosition.set(-0.8, 0.0);												// the click in the middle misses it
	cursorX = windowState().width / 2.0;
	cursorY = windowState().height / 2.0;
	leftDown = true;
	(*aside).userInput();
	(*here).userInput();
	leftDown = false;
	(*aside).userInput();
	(*here).userInput();
	EXPECT_EQ(here.probe->clicks, 1);
}

//------------------------------------------------------------------------------------------------------------
// the contract, after the refactoring

static_assert(!std::is_copy_constructible_v<hcMenuPayload> && !std::is_move_constructible_v<hcMenuPayload>);
static_assert(std::has_virtual_destructor_v<hcMenuPayload>,							"held by pointer to the base");
static_assert(!std::is_copy_constructible_v<hcMenuLabel> && !std::is_copy_assignable_v<hcTable>,	"MN10");
static_assert(!std::is_copy_constructible_v<hcMenu> && !std::is_copy_constructible_v<hcMenu2D>);
static_assert(std::is_copy_constructible_v<hcMenuSizeStruct>,						"a value");
static_assert(!std::is_default_constructible_v<hcCheckbox> && !std::is_default_constructible_v<hcMenu2D>);
static_assert(!std::is_convertible_v<std::string, hcMenuLabel> && !std::is_convertible_v<float, hcSlider>);
static_assert(!std::is_convertible_v<uint, hcMenuLooseCollection> && !std::is_convertible_v<bool, hcTable>);
static_assert(!std::is_convertible_v<std::unique_ptr<hcMenuEntry>, hcMenu>,		"explicit");

TEST(hcMenu_, AMenuOwnsItsRoot)
{
	globals();
	auto root = std::make_unique<hcMenuLooseCollection>();
	hcMenuEntry *const address = root.get();
	const hcMenu menu(std::move(root));
	EXPECT_EQ(menu.root.get(), address);
	EXPECT_EQ(menu.activeCursor, address);
}

TEST(hcMenuLabel_, ANewTextIsMeasuredAndDrawnAnew)
{
	globals();
	hcMenuLabel label("x");
	label.draw(label.reqPixelWidth(), label.reqPixelHeight());
	const uint narrow = label.reqPixelWidth();
	ASSERT_TRUE(label.setText("a longer text"));
	EXPECT_GT(label.reqPixelWidth(), narrow);
	EXPECT_TRUE(label.hasToBeRedrawn(label.reqPixelWidth(), label.reqPixelHeight()))	<< "its image emptied";
}

TEST(hcMenuScribbleImage_, LoadingThroughTheImageRedrawsTheMarks)
{
	// loadSingleColor() is virtual: through an hcMenuImage the marks are drawn onto the new image too
	globals();
	hcMenuScribbleImage scribbled;
	scribbled.loadSingleColor(20, 10, char2RGBA8(100, 100, 100, 255));
	scribbled.appendScribble(*new hcScribbleDot(red, 0.2, 0.0, 0.0, &scribbled.original));
	hcMenuImage &image = scribbled;
	image.loadSingleColor(20, 10, blue);
	scribbled.hasToBeRedrawn(20, 10);
	EXPECT_FALSE(boxOf(scribbled.imgDraw, red).empty())									<< "the dot on the new image";
}

TEST(hcTable_, ASpanningCellIsDrawnAcrossItsColumnsAndHitOnBoth)
{
	SwatchTable fixture(0.0f, 2, 2, 40, 20);
	hcTable &table = fixture.table;
	table.colspan[0][0] = 2;																// red over both columns
	table.colspan[0][1] = 0;
	ASSERT_TRUE(table.payloads.extractElement(*fixture.swatches[1]));						// the spanned cell holds nothing
	delete fixture.swatches[1];
	table.determineRequiredSize();
	table.draw(table.reqPixelWidth(), table.reqPixelHeight());
	const Box spanning = boxOf(table.imgDraw, red);
	EXPECT_EQ(spanning.right - spanning.left + 1, 80u)									<< "both columns' width";
	const double y = centreOf(spanning, table.imgDraw)[1];
	EXPECT_EQ(fixture.hitAt(Vec2D(-0.5, y)), fixture.swatches[0]);
	EXPECT_EQ(fixture.hitAt(Vec2D(0.5, y)), fixture.swatches[0])						<< "over the spanned cell";
}

TEST_F(hcMenu2D_, AMenuAskedSmallerThanItsRootTakesTheRootsSize)
{
	globals();
	auto table = std::make_unique<hcTable>(0.0f, 1, 1);
	table->payloads.appendElementAtPos(*new Swatch(red, 40, 20), 0);
	Fonthandler font{"../data/Roboto-Regular.ttf", 14};
	std::unique_ptr<hcMenu2D> menu;
	EXPECT_FALSE(said([&]{ menu = std::make_unique<hcMenu2D>(std::move(table), font, HeadlessGL::window(), 0.01, 0.01); })
				 .empty())																	<< "reported";
	EXPECT_EQ(menu->pixWidthActual, 40u);
	EXPECT_EQ(menu->pixHeightActual, 20u);
}

TEST(hcMenuLooseCollection_, ARemovedPayloadIsDestroyed)
{
	globals();
	hcMenuLooseCollection collection;
	auto *swatch = new Swatch(red, 20, 10);
	const int slot = collection.appendPayload(*swatch);
	EXPECT_EQ(collection.removePayload(*swatch), slot);									// ASan: freed, not leaked
	Swatch foreign(blue, 20, 10);
	EXPECT_EQ(collection.removePayload(foreign), -1);
}
