// Characterization tests for engine/fonthandler — the FreeType font every menu, label and overlay measures its
// texts with and prints them into RGBA images through. Written before the refactoring, against the code as it
// was (refactor/units/engine/fonthandler/plan.md). Where that behaviour was a bug, the test describes the
// correct behaviour and names the bug's id (FO1–FO9; the plan and refactor/BUGS.md): all fixed. The last tests
// pin the ownership the refactoring gave the class.
//
// The font is the project's own, ../data/Roboto-Regular.ttf, read as the program reads it: the tests run in
// bin/ (make check); elsewhere they are skipped. The measured sizes are the current ones, pinned.

#include <gtest/gtest.h>

#include "engine/fonthandler.h"

#include <filesystem>
#include <string>
#include <type_traits>
#include <utility>

namespace {

const std::string fontFile = "../data/Roboto-Regular.ttf";

class Fonthandler_ : public ::testing::Test
{
protected:
	void SetUp() override
	{
		if (!std::filesystem::exists(fontFile))
			GTEST_SKIP() << "run from bin/, as make check does: " << fontFile << " not found";
	}

	static std::pair<uint, uint> measure(const Fonthandler &font, const std::string &text, uint x = 0, uint y = 0)
	{
		uint width = 0, height = 0;
		font.getImgDim(text, x, y, width, height);
		return {width, height};
	}

	// the pixels a text sets in an image of its measured size
	static uint drawn(Fonthandler &font, const std::string &text)
	{
		const auto [width, height] = measure(font, text);
		hcImageRGBA image(width, height, 0u);
		font.printTextToImage(text, 0xffffffffu, 0, 0, width, height, image);
		uint count = 0;
		for (uint i = 0; i < width * height; ++i)
			count += image.getData()[i] != 0u;
		return count;
	}
};

}	// namespace

TEST_F(Fonthandler_, ALoadedFontKnowsItsFileAndSize)
{
	const Fonthandler font(fontFile.c_str(), 14);
	EXPECT_EQ(font.filename, fontFile);
	EXPECT_EQ(font.size, 14u);
}

TEST_F(Fonthandler_, TextsAreMeasured)
{
	const Fonthandler font(fontFile.c_str(), 14);
	EXPECT_EQ(measure(font, "Hello"), (std::pair{45u, 24u}));
	EXPECT_EQ(measure(font, "f"), (std::pair{7u, 24u}));
	EXPECT_EQ(measure(font, "Hello, world!"), (std::pair{107u, 24u}));
	EXPECT_EQ(measure(font, ""), (std::pair{1u, 1u}))						<< "the empty text";
	EXPECT_EQ(measure(font, "Hello", 3, 0), (std::pair{48u, 24u}))			<< "a start column widens it";
}

TEST_F(Fonthandler_, TheCharacterSizeScalesTheText)
{
	Fonthandler font(fontFile.c_str(), 14);
	font.setCharSize(28);
	EXPECT_EQ(font.size, 28u);
	EXPECT_EQ(measure(font, "Hello"), (std::pair{90u, 40u}));
}

TEST_F(Fonthandler_, PrintingSetsTheTextsPixels)
{
	Fonthandler font(fontFile.c_str(), 14);
	EXPECT_EQ(drawn(font, "Hello"), 313u);
	EXPECT_EQ(drawn(font, "Hello"), 313u)									<< "the same again";
}

TEST_F(Fonthandler_, ACopyLoadsTheSameFont)
{
	const Fonthandler font(fontFile.c_str(), 14);
	Fonthandler copy(font);
	EXPECT_EQ(copy.filename, fontFile);
	EXPECT_EQ(copy.size, 14u);
	EXPECT_EQ(measure(copy, "Hello"), (std::pair{45u, 24u}));
	EXPECT_EQ(drawn(copy, "Hello"), 313u);
}

TEST_F(Fonthandler_, ClearingBeforeTheEndFreesNothingTwice)
{
	// FO1: clear() kept the freed handles, and the destructor freed them again
	Fonthandler font(fontFile.c_str(), 14);
	font.clear();
}

TEST_F(Fonthandler_, AnAssignedFontIsItsOwn)
{
	// FO2: the implicit assignment shared the handles, and both destructors freed them
	const Fonthandler font(fontFile.c_str(), 14);
	{
		Fonthandler assigned;
		assigned = font;
		EXPECT_EQ(measure(assigned, "Hello"), (std::pair{45u, 24u}));
	}
	EXPECT_EQ(measure(font, "Hello"), (std::pair{45u, 24u}))				<< "the original's face still there";
}

TEST_F(Fonthandler_, AMissingFontLeavesItUnloaded)
{
	// FO3: a missing font file ended the program with exit(1)
	testing::internal::CaptureStderr();
	Fonthandler font((std::filesystem::temp_directory_path() / "no_such_font.ttf").c_str(), 14);
	EXPECT_NE(testing::internal::GetCapturedStderr().find("no_such_font.ttf"), std::string::npos)	<< "reported";
	EXPECT_EQ(measure(font, "Hello"), (std::pair{1u, 1u}))					<< "every text measures as the empty one";
	hcImageRGBA image(10, 10, 0u);
	font.printTextToImage("Hello", 0xffffffffu, 0, 0, 10, 10, image);
	for (uint i = 0; i < 100; ++i)
		EXPECT_EQ(image.getData()[i], 0u)									<< "nothing drawn";
}

TEST_F(Fonthandler_, ACopyOfAnUnloadedFontIsUnloaded)
{
	// FO9: the copy reloaded the empty file name, and init() called exit(1)
	const Fonthandler unloaded;
	testing::internal::CaptureStderr();
	const Fonthandler copy(unloaded);
	EXPECT_EQ(testing::internal::GetCapturedStderr(), "")					<< "nothing to load, nothing to report";
	EXPECT_EQ(copy.filename, "");
	EXPECT_EQ(measure(copy, "Hello"), (std::pair{1u, 1u}));
}

// the contract: the font owns its FreeType handles; moves take them and cannot throw
static_assert(std::is_nothrow_move_constructible_v<Fonthandler>);
static_assert(std::is_nothrow_move_assignable_v<Fonthandler>);
static_assert(std::is_copy_constructible_v<Fonthandler> && std::is_copy_assignable_v<Fonthandler>);

TEST_F(Fonthandler_, AMoveTakesTheFace)
{
	Fonthandler font(fontFile.c_str(), 14);
	Fonthandler moved(std::move(font));
	EXPECT_EQ(measure(moved, "Hello"), (std::pair{45u, 24u}));
	EXPECT_EQ(measure(font, "Hello"), (std::pair{1u, 1u}))				<< "the source unloaded";	// NOLINT(bugprone-use-after-move)

	Fonthandler assigned;
	assigned = std::move(moved);
	EXPECT_EQ(drawn(assigned, "Hello"), 313u);
}

TEST_F(Fonthandler_, AStartRowAddsItsPixels)
{
	// FO5: getImgDim added the start row in 1/64 pixel to heights in pixels
	const Fonthandler font(fontFile.c_str(), 14);
	EXPECT_EQ(measure(font, "Hello", 0, 5), (std::pair{45u, 29u}));
}

TEST_F(Fonthandler_, ALongTextIsDrawnWhole)
{
	// each glyph was rendered at the pen's whole position: some 25 characters into a line FreeType 2.14's rasterizer
	// overflowed (error 98, Raster_Overflow), the rest was not drawn, and drawing it read a glyph slot that held no
	// glyph - a crash. The glyph is rendered at the pen's fraction of a pixel now, and placed by its whole pixels
	Fonthandler font(fontFile.c_str(), 14);
	const std::string first		= "computes the PFSS solution, in the ";
	const std::string second	= "background, while the program goes on";
	EXPECT_EQ(drawn(font, first + second), drawn(font, first) + drawn(font, second));
	EXPECT_EQ(measure(font, first + second).first, measure(font, first).first + measure(font, second).first - 1);
}
