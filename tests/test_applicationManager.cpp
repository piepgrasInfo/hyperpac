// Tests for engine/applicationManager — which applications are shown, how they stack, and which of them an
// event goes to. The applications are fakes: an Application needs no GL context until it draws.

#include <gtest/gtest.h>

#include "engine/application.h"		// first: it includes GLEW before GLFW
#include "engine/applicationManager.h"

#include <string>
#include <vector>

namespace {

// an application that binds one key and counts what reaches it
class FakeApp : public Application
{
public:

	int presses = 0;		// of its key
	int offered = 0;		// events of any kind

	explicit FakeApp(const char *title, int key = GLFW_KEY_UNKNOWN) :
		Application(title, 0, nullptr)
	{
		if (key != GLFW_KEY_UNKNOWN)
			keys.onPress(key, "count", [this]{ ++presses; });
	}

	void control(float, int128, double, double, bool) override {}

	bool handle(const InputEvent &event) override
	{
		++offered;
		return Application::handle(event);
	}
};

InputEvent press(int key)
{
	return InputEvent{.kind = InputEvent::Kind::key, .code = key, .action = GLFW_PRESS};
}

std::vector<std::string> titles(const std::vector<Application *> &apps)
{
	std::vector<std::string> names;
	for (const Application *app : apps)
		names.emplace_back(app->title);
	return names;
}

// four applications, as drawFunc() has: indices 0 to 3
class ApplicationManager_ : public ::testing::Test
{
protected:

	FakeApp flat{"2D"};
	FakeApp solid{"3D", GLFW_KEY_P};
	FakeApp sun{"Solar System", GLFW_KEY_P};
	FakeApp mesh{"Delaunay", GLFW_KEY_PAGE_UP};
	ApplicationManager apps;

	void SetUp() override
	{
		for (FakeApp *app : {&flat, &solid, &sun, &mesh})
			apps.add(*app);
	}
};

using Titles = std::vector<std::string>;

}	// namespace

TEST_F(ApplicationManager_, AddingNumbersFromZeroAndShowsNothing)
{
	EXPECT_EQ(apps.size(), 4u);
	EXPECT_EQ(&apps.at(2), &sun);
	EXPECT_THROW((void)apps.at(4), std::out_of_range);
	EXPECT_TRUE(apps.drawOrder().empty());
	EXPECT_FALSE(apps.isShown(0));
}

TEST_F(ApplicationManager_, TheLastShownIsDrawnOnTop)
{
	apps.show(2);
	apps.show(0);
	EXPECT_EQ(titles(apps.drawOrder()), (Titles{"Solar System", "2D"}))	<< "the 2D scene over the 3D one";

	apps.show(2);
	EXPECT_EQ(titles(apps.drawOrder()), (Titles{"2D", "Solar System"}))	<< "showing a shown one raises it";
}

TEST_F(ApplicationManager_, HidingKeepsTheOthersInOrder)
{
	apps.show(1);
	apps.show(2);
	apps.show(3);
	apps.hide(2);
	EXPECT_EQ(titles(apps.drawOrder()), (Titles{"3D", "Delaunay"}));
	EXPECT_FALSE(apps.isShown(2));
}

TEST_F(ApplicationManager_, ToggleShowsOnTopOrHides)
{
	apps.show(1);
	apps.toggle(0);
	EXPECT_EQ(titles(apps.drawOrder()), (Titles{"3D", "2D"}));
	apps.toggle(0);
	EXPECT_EQ(titles(apps.drawOrder()), (Titles{"3D"}));
}

TEST_F(ApplicationManager_, ShowOnlyHidesTheRest)
{
	apps.show(0);
	apps.show(1);
	apps.showOnly(3);
	EXPECT_EQ(titles(apps.drawOrder()), (Titles{"Delaunay"}));
}

TEST_F(ApplicationManager_, NextAndPreviousStepFromTheTopmostAndWrap)
{
	apps.showNext();
	EXPECT_EQ(titles(apps.drawOrder()), (Titles{"2D"}))				<< "none shown: the first";
	apps.showNext();
	EXPECT_EQ(titles(apps.drawOrder()), (Titles{"3D"}));

	apps.show(0);
	apps.show(3);														// the topmost
	apps.showNext();
	EXPECT_EQ(titles(apps.drawOrder()), (Titles{"2D"}))				<< "after the last, the first — alone";

	apps.showPrevious();
	EXPECT_EQ(titles(apps.drawOrder()), (Titles{"Delaunay"}))			<< "before the first, the last";

	apps.hide(3);
	apps.showPrevious();
	EXPECT_EQ(titles(apps.drawOrder()), (Titles{"Delaunay"}))			<< "none shown: the last";
}

TEST_F(ApplicationManager_, AnIndexWithoutAnApplicationChangesNothing)
{
	apps.show(1);
	apps.show(7);
	apps.toggle(7);
	apps.hide(7);
	apps.showOnly(7);
	EXPECT_EQ(titles(apps.drawOrder()), (Titles{"3D"}));
	EXPECT_FALSE(apps.isShown(7));
}

TEST_F(ApplicationManager_, AnEventGoesToTheTopmostThatTakesIt)
{
	apps.show(1);
	apps.show(3);
	apps.show(2);											// Solar System on top, then Delaunay, then 3D

	EXPECT_TRUE(apps.dispatch(press(GLFW_KEY_P)));
	EXPECT_EQ(sun.presses, 1);
	EXPECT_EQ(solid.presses, 0)							<< "taken above: 3D binds P too, and does not see it";

	EXPECT_TRUE(apps.dispatch(press(GLFW_KEY_PAGE_UP)));
	EXPECT_EQ(mesh.presses, 1)								<< "passed down to the first that binds it";
	EXPECT_EQ(sun.offered, 2);

	EXPECT_FALSE(apps.dispatch(press(GLFW_KEY_Q)))			<< "nobody's: offered to all, taken by none";
	EXPECT_EQ(sun.offered, 3);
	EXPECT_EQ(mesh.offered, 2);
	EXPECT_EQ(solid.offered, 1)							<< "the bottom one saw only Q";
	EXPECT_EQ(flat.offered, 0)								<< "a hidden application gets nothing";
}

TEST_F(ApplicationManager_, AFlagWrittenByACheckboxShowsOnTop)
{
	apps.show(2);
	bool *flag = apps.shownFlag(0);
	apps.add(*new FakeApp("added later"));				// the flag keeps its address
	*flag = true;
	apps.shownChanged(0);
	EXPECT_EQ(titles(apps.drawOrder()), (Titles{"Solar System", "2D"}));
	EXPECT_EQ(flag, apps.shownFlag(0));

	*flag = false;
	apps.shownChanged(0);
	EXPECT_EQ(titles(apps.drawOrder()), (Titles{"Solar System"}));
	EXPECT_THROW((void)apps.shownFlag(9), std::out_of_range);
	delete &apps.at(4);
}

static_assert(!std::is_copy_constructible_v<ApplicationManager> && !std::is_move_constructible_v<ApplicationManager>,
			  "the menu's checkboxes hold the addresses of its flags");
