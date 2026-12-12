// Tests for engine/input — events from GLFW, and tables of keys bound to actions.
//
// InputQueue talks to GLFW only through the callback setters and the window's user pointer: this binary
// defines those, and its definitions take the place of libglfw's for every call in it (the seam
// tests/test_drawfunc.cpp uses for the keyboard). The callbacks the queue installs are then called as GLFW
// would call them.

#include <gtest/gtest.h>

#include "engine/input.h"

#include <string>
#include <type_traits>
#include <utility>
#include <vector>

namespace {

void *userPointer          = nullptr;
GLFWkeyfun keyCallback     = nullptr;
GLFWmousebuttonfun buttonCallback = nullptr;
GLFWscrollfun scrollCallback = nullptr;

// a window pointer for the seam; GLFW never sees it
GLFWwindow *const fakeWindow = reinterpret_cast<GLFWwindow *>(0x1000);

}	// namespace

// the seam: these replace libglfw's for this binary
void glfwSetWindowUserPointer(GLFWwindow * /*window*/, void *pointer)	{ userPointer = pointer; }
void *glfwGetWindowUserPointer(GLFWwindow * /*window*/)				{ return userPointer; }

GLFWkeyfun glfwSetKeyCallback(GLFWwindow * /*window*/, GLFWkeyfun callback)
{
	return std::exchange(keyCallback, callback);
}

GLFWmousebuttonfun glfwSetMouseButtonCallback(GLFWwindow * /*window*/, GLFWmousebuttonfun callback)
{
	return std::exchange(buttonCallback, callback);
}

GLFWscrollfun glfwSetScrollCallback(GLFWwindow * /*window*/, GLFWscrollfun callback)
{
	return std::exchange(scrollCallback, callback);
}

namespace {

InputEvent key(int code, int action, int mods = 0)
{
	return InputEvent{.kind = InputEvent::Kind::key, .code = code, .action = action, .mods = mods};
}

void earlierScroll(GLFWwindow *, double, double) {}

}	// namespace

//------------------------------------------------------------------------------------------------------------
// InputEvent

TEST(InputEvent, PressedAndReleasedAreTheKeysEdges)
{
	EXPECT_TRUE (key(GLFW_KEY_A, GLFW_PRESS).pressed(GLFW_KEY_A));
	EXPECT_FALSE(key(GLFW_KEY_A, GLFW_REPEAT).pressed(GLFW_KEY_A))		<< "a held key's repeats are not presses";
	EXPECT_FALSE(key(GLFW_KEY_A, GLFW_RELEASE).pressed(GLFW_KEY_A));
	EXPECT_FALSE(key(GLFW_KEY_B, GLFW_PRESS).pressed(GLFW_KEY_A));
	EXPECT_TRUE (key(GLFW_KEY_A, GLFW_RELEASE).released(GLFW_KEY_A));
	EXPECT_FALSE(key(GLFW_KEY_A, GLFW_PRESS).released(GLFW_KEY_A));

	const InputEvent button{.kind = InputEvent::Kind::mouseButton, .code = GLFW_KEY_A, .action = GLFW_PRESS};
	EXPECT_FALSE(button.pressed(GLFW_KEY_A))								<< "a mouse button is not a key of the same number";
}

//------------------------------------------------------------------------------------------------------------
// InputQueue

TEST(InputQueue, CollectsTheWindowsEventsInOrder)
{
	InputQueue queue(fakeWindow);
	ASSERT_EQ(userPointer, &queue);
	ASSERT_NE(keyCallback, nullptr);
	ASSERT_NE(buttonCallback, nullptr);
	ASSERT_NE(scrollCallback, nullptr);

	keyCallback(fakeWindow, GLFW_KEY_F1, 59, GLFW_PRESS, GLFW_MOD_SHIFT);
	buttonCallback(fakeWindow, GLFW_MOUSE_BUTTON_LEFT, GLFW_RELEASE, 0);
	scrollCallback(fakeWindow, 0.5, -1.0);
	keyCallback(fakeWindow, GLFW_KEY_F1, 59, GLFW_RELEASE, 0);

	const std::vector<InputEvent> events = queue.take();
	ASSERT_EQ(events.size(), 4u);

	EXPECT_EQ(events[0].kind, InputEvent::Kind::key);
	EXPECT_EQ(events[0].code, GLFW_KEY_F1);
	EXPECT_EQ(events[0].action, GLFW_PRESS);
	EXPECT_EQ(events[0].mods, GLFW_MOD_SHIFT);
	EXPECT_EQ(events[0].window, fakeWindow);

	EXPECT_EQ(events[1].kind, InputEvent::Kind::mouseButton);
	EXPECT_EQ(events[1].code, GLFW_MOUSE_BUTTON_LEFT);
	EXPECT_EQ(events[1].action, GLFW_RELEASE);

	EXPECT_EQ(events[2].kind, InputEvent::Kind::scroll);
	EXPECT_DOUBLE_EQ(events[2].x, 0.5);
	EXPECT_DOUBLE_EQ(events[2].y, -1.0);

	EXPECT_TRUE(events[3].released(GLFW_KEY_F1));
}

TEST(InputQueue, TakeEmptiesIt)
{
	InputQueue queue(fakeWindow);
	queue.push(key(GLFW_KEY_A, GLFW_PRESS));

	EXPECT_EQ(queue.take().size(), 1u);
	EXPECT_TRUE(queue.take().empty())				<< "each event is taken once";
}

TEST(InputQueue, PutsTheEarlierCallbacksBack)
{
	scrollCallback = earlierScroll;
	keyCallback = nullptr;
	{
		InputQueue queue(fakeWindow);
		EXPECT_NE(scrollCallback, earlierScroll);
	}
	EXPECT_EQ(scrollCallback, earlierScroll);
	EXPECT_EQ(keyCallback, nullptr);
	EXPECT_EQ(userPointer, nullptr);
	scrollCallback = nullptr;
}

static_assert(!std::is_copy_constructible_v<InputQueue> && !std::is_move_constructible_v<InputQueue>,
			  "the window holds the queue's address");

//------------------------------------------------------------------------------------------------------------
// KeyBindings

TEST(KeyBindings, APressBindingActsOnThePressOnly)
{
	KeyBindings keys;
	int runs = 0;
	keys.onPress(GLFW_KEY_P, "count", [&]{ ++runs; });

	EXPECT_TRUE (keys.dispatch(key(GLFW_KEY_P, GLFW_PRESS)));
	EXPECT_FALSE(keys.dispatch(key(GLFW_KEY_P, GLFW_REPEAT)))	<< "held: once";
	EXPECT_FALSE(keys.dispatch(key(GLFW_KEY_P, GLFW_RELEASE)));
	EXPECT_FALSE(keys.dispatch(key(GLFW_KEY_O, GLFW_PRESS)))	<< "another key goes to the next layer";
	EXPECT_EQ(runs, 1);
}

TEST(KeyBindings, AReleaseBindingActsOnTheRelease)
{
	KeyBindings keys;
	int runs = 0;
	keys.onRelease(GLFW_KEY_F1, "count", [&]{ ++runs; });

	EXPECT_FALSE(keys.dispatch(key(GLFW_KEY_F1, GLFW_PRESS)));
	EXPECT_TRUE (keys.dispatch(key(GLFW_KEY_F1, GLFW_RELEASE)));
	EXPECT_EQ(runs, 1);
}

TEST(KeyBindings, ModifiersAreMatchedExactlyUnlessAnyAreAllowed)
{
	KeyBindings keys;
	std::string ran;
	keys.onPress(GLFW_KEY_2, "alt",       [&]{ ran = "alt"; },       GLFW_MOD_ALT);
	keys.onPress(GLFW_KEY_2, "alt+shift", [&]{ ran = "alt+shift"; }, GLFW_MOD_ALT | GLFW_MOD_SHIFT);
	keys.onPress(GLFW_KEY_3, "any",       [&]{ ran = "any"; });

	EXPECT_FALSE(keys.dispatch(key(GLFW_KEY_2, GLFW_PRESS)))							<< "Alt is required";
	EXPECT_TRUE (keys.dispatch(key(GLFW_KEY_2, GLFW_PRESS, GLFW_MOD_ALT)));
	EXPECT_EQ(ran, "alt");
	EXPECT_TRUE (keys.dispatch(key(GLFW_KEY_2, GLFW_PRESS, GLFW_MOD_ALT | GLFW_MOD_SHIFT)));
	EXPECT_EQ(ran, "alt+shift")															<< "exactly: Alt alone does not match Alt+Shift";
	EXPECT_FALSE(keys.dispatch(key(GLFW_KEY_2, GLFW_PRESS, GLFW_MOD_ALT | GLFW_MOD_CONTROL)));
	EXPECT_TRUE (keys.dispatch(key(GLFW_KEY_2, GLFW_PRESS, GLFW_MOD_ALT | GLFW_MOD_CAPS_LOCK)))
																						<< "the lock keys do not count";
	EXPECT_TRUE (keys.dispatch(key(GLFW_KEY_3, GLFW_PRESS, GLFW_MOD_CONTROL | GLFW_MOD_SHIFT)));
	EXPECT_EQ(ran, "any");
}

TEST(KeyBindings, TheFirstMatchingBindingRuns)
{
	KeyBindings keys;
	std::string ran;
	keys.onPress(GLFW_KEY_X, "first",  [&]{ ran += "first"; });
	keys.onPress(GLFW_KEY_X, "second", [&]{ ran += "second"; });

	EXPECT_TRUE(keys.dispatch(key(GLFW_KEY_X, GLFW_PRESS)));
	EXPECT_EQ(ran, "first");
}

TEST(KeyBindings, AnEventActionSeesTheEvent)
{
	KeyBindings keys;
	int modsSeen = -1;
	keys.onPress(GLFW_KEY_INSERT, "look", [&](const InputEvent &event) { modsSeen = event.mods; });

	EXPECT_TRUE(keys.dispatch(key(GLFW_KEY_INSERT, GLFW_PRESS, GLFW_MOD_SHIFT)));
	EXPECT_EQ(modsSeen, GLFW_MOD_SHIFT);
}

TEST(KeyBindings, OnlyKeyEventsMatch)
{
	KeyBindings keys;
	keys.onPress(GLFW_MOUSE_BUTTON_LEFT, "not a key", []{});

	const InputEvent button{.kind = InputEvent::Kind::mouseButton, .code = GLFW_MOUSE_BUTTON_LEFT, .action = GLFW_PRESS};
	EXPECT_FALSE(keys.dispatch(button));
	EXPECT_FALSE(keys.dispatch(InputEvent{.kind = InputEvent::Kind::scroll, .y = 1.0}));
}

TEST(KeyBindings, BindsAndListTellWhatIsBound)
{
	KeyBindings keys;
	keys.onPress(GLFW_KEY_F3, "flares", []{});
	keys.onRelease(GLFW_KEY_TAB, "mouse", []{}, 0);

	EXPECT_TRUE (keys.binds(GLFW_KEY_F3));
	EXPECT_TRUE (keys.binds(GLFW_KEY_F3, GLFW_PRESS, GLFW_MOD_SHIFT));
	EXPECT_FALSE(keys.binds(GLFW_KEY_F3, GLFW_RELEASE));
	EXPECT_TRUE (keys.binds(GLFW_KEY_TAB, GLFW_RELEASE));
	EXPECT_FALSE(keys.binds(GLFW_KEY_TAB, GLFW_RELEASE, GLFW_MOD_ALT));

	ASSERT_EQ(keys.list().size(), 2u);
	EXPECT_EQ(keys.list()[0].what, "flares");
	EXPECT_EQ(keys.list()[1].key, GLFW_KEY_TAB);
	EXPECT_EQ(keys.list()[1].action, GLFW_RELEASE);
}

TEST(KeyBindings, AMovedTableKeepsItsBindings)
{
	int runs = 0;
	KeyBindings made;
	made.onPress(GLFW_KEY_A, "count", [&]{ ++runs; });

	KeyBindings keys = std::move(made);
	EXPECT_TRUE(keys.dispatch(key(GLFW_KEY_A, GLFW_PRESS)));
	EXPECT_EQ(runs, 1);
}

static_assert(!std::is_copy_constructible_v<KeyBindings> && !std::is_copy_assignable_v<KeyBindings>,
			  "a copy's actions would act on the original's object");
static_assert(std::is_nothrow_move_constructible_v<KeyBindings> && std::is_nothrow_move_assignable_v<KeyBindings>);
