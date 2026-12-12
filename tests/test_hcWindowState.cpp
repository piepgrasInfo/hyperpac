// Tests for engine/hcWindowState - the window's size, shape and pixel scales, one current state reached through
// windowState(): the engine's while one runs, otherwise the program's defaults. The pixel/relative conversions were
// engine/negotiator's free functions (getPixelWidth(), ...) over its globals; their tests moved here with them.

#include <gtest/gtest.h>

#include "engine/hcWindowState.h"

#include <type_traits>

namespace {

// the current state's pixel scales, set for a test and restored
class PixelScales : public ::testing::Test
{
protected:
	float savedWidth = 0, savedHeight = 0;

	void SetUp() override
	{
		savedWidth	= windowState().widthPixelScale;
		savedHeight	= windowState().heightPixelScale;
		windowState().widthPixelScale		= 800.0f;
		windowState().heightPixelScale	= 600.0f;
	}

	void TearDown() override
	{
		windowState().widthPixelScale		= savedWidth;
		windowState().heightPixelScale	= savedHeight;
	}
};

}	// namespace

TEST_F(PixelScales, RelativeToPixelAndBack)
{
	EXPECT_EQ(windowState().pixelWidth(0.5f),  400u);
	EXPECT_EQ(windowState().pixelHeight(0.5f), 300u);
	EXPECT_EQ(windowState().pixelWidth(1.0f),  800u);
	EXPECT_EQ(windowState().pixelHeight(0.0f),   0u);

	EXPECT_FLOAT_EQ(windowState().relWidth(400u),  0.5f);
	EXPECT_FLOAT_EQ(windowState().relHeight(300u), 0.5f);

	// a length is relative to the *larger* scale, so it is the smaller of the two fractions:
	// with an 800x600 window that is always the width ratio
	EXPECT_FLOAT_EQ(windowState().relLength(300u), windowState().relWidth(300u));     // 300/800 = 0.375, not 300/600
	EXPECT_LT(windowState().relLength(300u), windowState().relHeight(300u));
	EXPECT_FLOAT_EQ(windowState().relLength(400u), windowState().relWidth(400u));
	EXPECT_EQ(windowState().pixelLength(0.5f), windowState().pixelWidth(0.5f) < windowState().pixelHeight(0.5f)
	                              ? windowState().pixelWidth(0.5f) : windowState().pixelHeight(0.5f));
}

TEST_F(PixelScales, PixelPositionMapsToMinusOneToOne)
{
	EXPECT_FLOAT_EQ(pixPosToRelPos(0,   800), -1.0f);
	EXPECT_FLOAT_EQ(pixPosToRelPos(800, 800),  1.0f);
	EXPECT_FLOAT_EQ(pixPosToRelPos(400, 800),  0.0f);
}

TEST(hcWindowState, ItStartsAsTheProgramsWindow)
{
	// what initGlobals() set from the engine's 1024 x 1024 window, and the tests had only after calling it
	const hcWindowState &state = windowState();
	EXPECT_EQ(state.width, 1024);
	EXPECT_EQ(state.height, 1024);
	EXPECT_EQ(state.framebufferWidth, 1024);
	EXPECT_EQ(state.framebufferHeight, 1024);
	EXPECT_FLOAT_EQ(state.aspectRatio, 1.0f);
	EXPECT_FLOAT_EQ(state.viewAspectRatio, 1.0f);
	EXPECT_FLOAT_EQ(state.widthPixelScale, 512.0f)									<< "half the window: a relative 1";
	EXPECT_FLOAT_EQ(state.heightPixelScale, 512.0f);
}

TEST(hcWindowState, AnEnginesStateIsCurrentUntilItIsGivenBack)
{
	hcWindowState engines;
	engines.width = 640;
	makeWindowStateCurrent(&engines);
	EXPECT_EQ(&windowState(), &engines);
	EXPECT_EQ(windowState().width, 640);
	makeWindowStateCurrent(nullptr);
	EXPECT_NE(&windowState(), &engines);
	EXPECT_EQ(windowState().width, 1024)											<< "the defaults again";
}

static_assert(std::is_copy_constructible_v<hcWindowState> && std::is_trivially_copyable_v<hcWindowState>,
			  "a plain value type");
