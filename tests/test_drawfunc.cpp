// Tests for engine/drawfunc — the main loop's keys, the application menu's keys, and the menu's table.
//
// drawFunc() needs a window and an OpenGL context and is not run here. The keys arrive as events
// (engine/input.h); the tests make them. What the keys do to the mouse goes through glfwSetInputMode() and
// glfwSetCursorPos(): this binary defines both, and its definitions take the place of the shared library's
// for every call in it. menuControl() keeps its state between calls, so the menu's tests are one session, in
// order, each step a frame.

#include <gtest/gtest.h>

#include "engine/drawfunc.h"		// first: it includes GLEW before GLFW
#include "engine/hcMenu.h"

#include <algorithm>
#include <memory>
#include <set>
#include <string>
#include <vector>

namespace {

int cursorMode = -1;			// the last GLFW_CURSOR value set, -1 for none

}	// namespace

// the seam: these replace libglfw's for this binary
void glfwSetInputMode(GLFWwindow * /*window*/, int mode, int value)
{
	if (mode == GLFW_CURSOR)
		cursorMode = value;
}

void glfwSetCursorPos(GLFWwindow * /*window*/, double /*x*/, double /*y*/) {}

namespace {

class FakeApp : public Application
{
public:
	explicit FakeApp(const char *title) : Application(title, 0, nullptr) {}
	void control(float, int128, double, double, bool) override {}
};

// applications 0 to 9, for the ten digits
class TenApps
{
public:
	ApplicationManager apps;

	TenApps()
	{
		for (int i = 0; i < 10; ++i)
		{
			fakes.push_back(std::make_unique<FakeApp>(("app " + std::to_string(i)).c_str()));
			apps.add(*fakes.back());
		}
	}

private:
	std::vector<std::unique_ptr<FakeApp>> fakes;
};

InputEvent keyEvent(int key, int action, int mods = 0)
{
	return InputEvent{.kind = InputEvent::Kind::key, .code = key, .action = action, .mods = mods};
}

// the keyboard as it was at the last frame
std::set<int> keysDown;

// one frame of the menu with these keys down: the releases since the last frame, then the presses in the
// order listed, each an event; the events after one that closed the menu are not the menu's
bool frame(ApplicationManager &apps, std::initializer_list<int> down = {})
{
	std::vector<InputEvent> events;
	for (int key : keysDown)
		if (std::find(down.begin(), down.end(), key) == down.end())
			events.push_back(keyEvent(key, GLFW_RELEASE));
	for (int key : down)
		if (!keysDown.count(key))
			events.push_back(keyEvent(key, GLFW_PRESS));
	keysDown = down;

	for (const InputEvent &event : events)
		if (!menuControl(apps, event, nullptr))
			return false;
	return true;
}

}	// namespace

TEST(drawfunc, TheMenuKeys)
{
	TenApps ten;
	ApplicationManager &apps = ten.apps;

	SCOPED_TRACE("idle");
	EXPECT_TRUE(frame(apps))						<< "the menu stays open";
	EXPECT_EQ(cursorMode, -1);

	{
		SCOPED_TRACE("a digit picks an application, D toggles whether it is shown");
		EXPECT_TRUE(frame(apps, {GLFW_KEY_3}));		// acts on the press
		EXPECT_TRUE(frame(apps));
		EXPECT_FALSE(apps.isShown(3));
		EXPECT_TRUE(frame(apps, {GLFW_KEY_D}));
		EXPECT_TRUE(apps.isShown(3));
		EXPECT_TRUE(frame(apps, {GLFW_KEY_D}))		<< "held: once";
		EXPECT_TRUE(apps.isShown(3));
		EXPECT_TRUE(frame(apps));
		EXPECT_TRUE(frame(apps, {GLFW_KEY_D}));
		EXPECT_FALSE(apps.isShown(3))				<< "pressed again: off";
		EXPECT_TRUE(frame(apps));
	}
	{
		SCOPED_TRACE("Escape from an application's level goes back one level");
		// DF1: Escape there acted on the press — back to the top level — and the top level's Escape, which
		// acts on the release, then closed the whole menu. It acts on the release there too
		EXPECT_TRUE(frame(apps, {GLFW_KEY_ESCAPE}));
		EXPECT_TRUE(frame(apps))					<< "released: back at the top level, the menu open (it closed)";
		EXPECT_TRUE(frame(apps, {GLFW_KEY_5}));		// the top level: a digit picks again
		EXPECT_TRUE(frame(apps));
		EXPECT_TRUE(frame(apps, {GLFW_KEY_D}));
		EXPECT_TRUE(apps.isShown(5));
		EXPECT_TRUE(frame(apps));
		EXPECT_TRUE(frame(apps, {GLFW_KEY_ESCAPE}));
		EXPECT_TRUE(frame(apps));
		EXPECT_TRUE(frame(apps, {GLFW_KEY_ESCAPE}));
		EXPECT_FALSE(frame(apps))					<< "a second Escape, at the top level, closes the menu";
	}
	{
		SCOPED_TRACE("M toggles the mouse on the press");
		EXPECT_TRUE(frame(apps, {GLFW_KEY_M}));
		const int first = cursorMode;
		EXPECT_NE(first, -1);
		EXPECT_TRUE(frame(apps, {GLFW_KEY_M}))		<< "held: once";
		EXPECT_EQ(cursorMode, first);
		EXPECT_TRUE(frame(apps));
		EXPECT_TRUE(frame(apps, {GLFW_KEY_M}));
		EXPECT_NE(cursorMode, first)				<< "pressed again: the other way";
		EXPECT_TRUE(frame(apps));
	}
	{
		SCOPED_TRACE("two digits in one frame: the first pressed");
		// with the keys polled the highest won; as events they come one after the other, and the second
		// arrives at the first's level, where digits do nothing
		EXPECT_TRUE(frame(apps, {GLFW_KEY_2, GLFW_KEY_7}));
		EXPECT_TRUE(frame(apps));
		EXPECT_TRUE(frame(apps, {GLFW_KEY_D}));
		EXPECT_TRUE(apps.isShown(2));
		EXPECT_FALSE(apps.isShown(7));
		EXPECT_TRUE(frame(apps));
		EXPECT_TRUE(frame(apps, {GLFW_KEY_0}))		<< "another digit is ignored below the top level";
		EXPECT_TRUE(frame(apps));
		EXPECT_TRUE(frame(apps, {GLFW_KEY_D}));
		EXPECT_FALSE(apps.isShown(2))				<< "still application 2";
		EXPECT_FALSE(apps.isShown(0));
		EXPECT_TRUE(frame(apps));
	}
	{
		SCOPED_TRACE("F1 closes the menu on the release and captures the mouse");
		EXPECT_TRUE(frame(apps, {GLFW_KEY_F1}));
		EXPECT_FALSE(frame(apps));
		EXPECT_EQ(cursorMode, GLFW_CURSOR_DISABLED);
	}
	{
		SCOPED_TRACE("after F1 the menu starts at the top level again");
		EXPECT_TRUE(frame(apps, {GLFW_KEY_ESCAPE}));
		EXPECT_FALSE(frame(apps))					<< "Escape at the top level closes on the release";
	}
	{
		SCOPED_TRACE("digit 0, which the old code checked twice");
		EXPECT_TRUE(frame(apps, {GLFW_KEY_0}));
		EXPECT_TRUE(frame(apps));
		EXPECT_TRUE(frame(apps, {GLFW_KEY_D}));
		EXPECT_TRUE(apps.isShown(0));
		EXPECT_TRUE(frame(apps));
		EXPECT_TRUE(frame(apps, {GLFW_KEY_ESCAPE}));
		EXPECT_TRUE(frame(apps));
	}
	{
		SCOPED_TRACE("D shows the picked application on top of those shown");
		EXPECT_TRUE(frame(apps, {GLFW_KEY_4}));
		EXPECT_TRUE(frame(apps, {GLFW_KEY_D}));
		ASSERT_FALSE(apps.drawOrder().empty());
		EXPECT_EQ(apps.drawOrder().back(), &apps.at(4));
		EXPECT_TRUE(frame(apps, {GLFW_KEY_ESCAPE}));
		EXPECT_TRUE(frame(apps));
	}
}

TEST(drawfunc, ADigitWithoutAnApplicationIsIgnored)
{
	ApplicationManager few;
	FakeApp only("only");
	few.add(only);

	EXPECT_TRUE(menuControl(few, keyEvent(GLFW_KEY_6, GLFW_PRESS), nullptr));
	EXPECT_TRUE(menuControl(few, keyEvent(GLFW_KEY_D, GLFW_PRESS), nullptr));
	EXPECT_FALSE(menuControl(few, keyEvent(GLFW_KEY_ESCAPE, GLFW_RELEASE), nullptr))
													<< "still at the top level: Escape closes the menu";
}

//------------------------------------------------------------------------------------------------------------
// the loop's keys

class LoopKeys : public ::testing::Test
{
protected:
	TenApps ten;
	ApplicationManager &apps = ten.apps;
	LoopState state;
	KeyBindings keys = loopKeys(apps, state, nullptr);
};

TEST_F(LoopKeys, EscapeEndsTheLoopOnThePress)
{
	EXPECT_TRUE(keys.dispatch(keyEvent(GLFW_KEY_ESCAPE, GLFW_PRESS)));
	EXPECT_FALSE(state.running);
}

TEST_F(LoopKeys, F1OpensTheMenuOnTheReleaseAndFreesTheMouse)
{
	EXPECT_FALSE(keys.dispatch(keyEvent(GLFW_KEY_F1, GLFW_PRESS)))	<< "the press is not the loop's";
	EXPECT_FALSE(state.menuOpen);
	EXPECT_TRUE(keys.dispatch(keyEvent(GLFW_KEY_F1, GLFW_RELEASE)));
	EXPECT_TRUE(state.menuOpen);
	EXPECT_EQ(cursorMode, GLFW_CURSOR_NORMAL);
}

TEST_F(LoopKeys, TabTogglesTheMouseOnTheRelease)
{
	EXPECT_TRUE(keys.dispatch(keyEvent(GLFW_KEY_TAB, GLFW_RELEASE)));
	const int first = cursorMode;
	EXPECT_TRUE(keys.dispatch(keyEvent(GLFW_KEY_TAB, GLFW_RELEASE)));
	EXPECT_NE(cursorMode, first);
}

TEST_F(LoopKeys, F11MaximizesAndShiftF11GoesFullScreen)
{
	EXPECT_TRUE(keys.binds(GLFW_KEY_F11, GLFW_PRESS, 0));
	EXPECT_TRUE(keys.binds(GLFW_KEY_F11, GLFW_PRESS, GLFW_MOD_SHIFT));
	EXPECT_TRUE(keys.dispatch(keyEvent(GLFW_KEY_F11, GLFW_PRESS)))		<< "taken: without an engine it does nothing";
	EXPECT_TRUE(state.running);
	EXPECT_FALSE(state.menuOpen);
}

TEST_F(LoopKeys, AltAndADigitShowsThatApplicationAlone)
{
	apps.show(0);
	apps.show(1);
	EXPECT_TRUE(keys.dispatch(keyEvent(GLFW_KEY_3, GLFW_PRESS, GLFW_MOD_ALT)));
	EXPECT_EQ(apps.drawOrder(), std::vector<Application *>{&apps.at(3)});
}

TEST_F(LoopKeys, AltShiftAndADigitStacksOrHides)
{
	apps.show(2);
	EXPECT_TRUE(keys.dispatch(keyEvent(GLFW_KEY_0, GLFW_PRESS, GLFW_MOD_ALT | GLFW_MOD_SHIFT)));
	EXPECT_EQ(apps.drawOrder(), (std::vector<Application *>{&apps.at(2), &apps.at(0)}))	<< "the 2D over the 3D";
	EXPECT_TRUE(keys.dispatch(keyEvent(GLFW_KEY_0, GLFW_PRESS, GLFW_MOD_ALT | GLFW_MOD_SHIFT)));
	EXPECT_EQ(apps.drawOrder(), std::vector<Application *>{&apps.at(2)});
}

TEST_F(LoopKeys, AltAndPageDownOrUpStepsThroughTheApplications)
{
	apps.show(9);
	EXPECT_TRUE(keys.dispatch(keyEvent(GLFW_KEY_PAGE_DOWN, GLFW_PRESS, GLFW_MOD_ALT)));
	EXPECT_EQ(apps.drawOrder(), std::vector<Application *>{&apps.at(0)});
	EXPECT_TRUE(keys.dispatch(keyEvent(GLFW_KEY_PAGE_UP, GLFW_PRESS, GLFW_MOD_ALT)));
	EXPECT_EQ(apps.drawOrder(), std::vector<Application *>{&apps.at(9)});
}

TEST_F(LoopKeys, TheApplicationsKeysPassThrough)
{
	EXPECT_FALSE(keys.dispatch(keyEvent(GLFW_KEY_3, GLFW_PRESS)))			<< "a digit alone";
	EXPECT_FALSE(keys.dispatch(keyEvent(GLFW_KEY_PAGE_UP, GLFW_PRESS)))		<< "Delaunay's and the star system's";
	EXPECT_FALSE(keys.dispatch(keyEvent(GLFW_KEY_3, GLFW_PRESS, GLFW_MOD_CONTROL)));
	EXPECT_FALSE(keys.dispatch(keyEvent(GLFW_KEY_F2, GLFW_PRESS)));
	EXPECT_TRUE(apps.drawOrder().empty());
}

//------------------------------------------------------------------------------------------------------------
// the menu's table

TEST(drawfunc, TheApplicationTableListsTheApplications)
{
	static const bool once = (initLabelFont("../data/Roboto-Regular.ttf", 14), initCheckboxImages(), true);
	(void)once;										// as main() does before drawFunc()

	ApplicationManager apps;
	FakeApp flat("2D Test"), sun("Solar System");
	apps.add(flat);
	apps.add(sun);
	apps.show(1);

	const std::unique_ptr<hcTable> table = applicationTable(apps);
	ASSERT_EQ(table->numRows, 3u);
	ASSERT_EQ(table->numCols, 3u);

	const auto text = [&](uint row, uint column)
	{
		return std::string(dynamic_cast<hcMenuLabel &>(table->payloads.elementAt(row * 3 + column)).text);
	};
	EXPECT_EQ(text(0, 1), "application");
	EXPECT_EQ(text(1, 0), "0");
	EXPECT_EQ(text(1, 1), "2D Test");
	EXPECT_EQ(text(2, 1), "Solar System");

	auto &checkbox = dynamic_cast<hcCheckbox &>(table->payloads.elementAt(1 * 3 + 2));
	EXPECT_FALSE(*checkbox.checked);
	checkbox.action();								// what a click does
	EXPECT_TRUE(apps.isShown(0));
	EXPECT_EQ(apps.drawOrder(), (std::vector<Application *>{&sun, &flat}))	<< "clicked on: shown on top";
	EXPECT_TRUE(*dynamic_cast<hcCheckbox &>(table->payloads.elementAt(2 * 3 + 2)).checked)
																			<< "the checkbox is the shown flag";
}
