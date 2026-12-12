// Characterization tests for engine/hcImage — the image classes (a template over the pixel type and five
// instances), the scribbles drawn into RGBA images, and the free image functions. Written before the
// refactoring, against the code as it was (refactor/units/engine/hcImage/plan.md). Where that behaviour was a
// bug, the test describes the correct behaviour and names the bug's id (IM1–IM14, the plan and
// refactor/BUGS.md); all of them are fixed. The last hcImage tests pin the value-type contract the
// refactoring gave the classes.
//
// No GL context is needed: the images are plain memory, saving goes through FreeImage and loading through
// SOIL (the test build defines GUI, which is where hcImageRGBA::load lives).

#include <gtest/gtest.h>

#include "engine/hcImage.h"

#include "FreeImage.h"

#include <cmath>
#include <cstdio>
#include <filesystem>
#include <string>
#include <type_traits>
#include <unistd.h>
#include <utility>
#include <vector>

namespace {

// the four channels of a packed RGBA8 colour
struct Channels
{
	int r, g, b, a;
	bool operator==(const Channels &) const = default;
};

Channels channels(uint color)
{
	unsigned char r, g, b, a;
	RGBA82char(color, r, g, b, a);
	return {r, g, b, a};
}

const uint black	= char2RGBA8(0, 0, 0, 255);
const uint white	= char2RGBA8(255, 255, 255, 255);
const uint red		= char2RGBA8(255, 0, 0, 255);
const uint blue		= char2RGBA8(0, 0, 255, 255);

// a w×h float image whose pixel (x, y) is x + 10 y
hcImageFloat ramp(uint w, uint h)
{
	hcImageFloat img(w, h);
	for (uint x = 0; x < w; ++x)
		for (uint y = 0; y < h; ++y)
			img(x, y) = x + 10.0 * y;
	return img;
}

std::filesystem::path tempFile(const std::string &name)
{
	return std::filesystem::temp_directory_path() / ("hyperpac_test_hcImage_" + std::to_string(getpid()) + "_" + name);
}

}	// namespace

//------------------------------------------------------------------------------------------------------------
// hcImage<T>: the buffer, indexing, copying, resizing

TEST(hcImage, ADefaultImageIsEmpty)
{
	hcImage<int> img;
	EXPECT_EQ(img.width, 0u);
	EXPECT_EQ(img.height, 0u);
	EXPECT_EQ(img.getData(), nullptr);
}

TEST(hcImage, ASizedImageIsZeroedAndRowMajor)
{
	hcImage<int> img(3, 2);
	ASSERT_EQ(img.width, 3u);
	ASSERT_EQ(img.height, 2u);
	for (uint i = 0; i < 6; ++i)
		EXPECT_EQ(img.getData()[i], 0);

	img(2, 1) = 7;
	EXPECT_EQ(img.getData()[1 * 3 + 2], 7)				<< "row-major: y * width + x";
	EXPECT_EQ(img.content(2, 1), 7);
}

TEST(hcImage, CopiesAreDeep)
{
	hcImage<int> original(2, 2);
	original(1, 1) = 5;

	hcImage<int> copy(original);
	hcImage<int> assigned;
	assigned = original;
	original(1, 1) = 9;

	EXPECT_EQ(copy.content(1, 1), 5);
	EXPECT_EQ(assigned.content(1, 1), 5);
	EXPECT_EQ(assigned.width, 2u);

	assigned = assigned;
	EXPECT_EQ(assigned.content(1, 1), 5)				<< "self-assignment";
}

TEST(hcImage, InitReallocatesZeroedAndClearEmpties)
{
	hcImage<int> img(2, 2);
	img(0, 0) = 3;
	img.init(4, 3);
	EXPECT_EQ(img.width, 4u);
	EXPECT_EQ(img.height, 3u);
	EXPECT_EQ(img.content(0, 0), 0);

	img.clear();
	EXPECT_EQ(img.width, 0u);
	EXPECT_EQ(img.height, 0u);
	EXPECT_EQ(img.getData(), nullptr);
}

TEST(hcImage, AnIndexOutsideTheImageThrows)
{
	// IM8: it printed and returned pixel 0 — through a null pointer on an empty image
	hcImage<int> img(3, 2);
	EXPECT_THROW(img(3, 0), std::out_of_range);
	EXPECT_THROW((void)img.content(0, 2), std::out_of_range);
	EXPECT_NO_THROW(img(2, 1));

	hcImage<int> empty;
	EXPECT_THROW(empty(0, 0), std::out_of_range);
	try { (void)img.content(5, 7); }
	catch (const std::out_of_range &e) { EXPECT_STREQ(e.what(), "hcImage: pixel (5, 7) outside 3 x 2"); }
}

TEST(hcImage, ShiftXWrapsAroundTheRow)
{
	const auto row = [](hcImage<int> &img) {
		std::vector<int> v;
		for (uint x = 0; x < img.width; ++x)
			v.push_back(img.content(x, 0));
		return v;
	};
	hcImage<int> img(4, 1);
	for (uint x = 0; x < 4; ++x)
		img(x, 0) = static_cast<int>(x);

	img.shiftXdirection(1);
	EXPECT_EQ(row(img), (std::vector<int>{3, 0, 1, 2}));
	img.shiftXdirection(-1);
	EXPECT_EQ(row(img), (std::vector<int>{0, 1, 2, 3}));
	img.shiftXdirection(5);
	EXPECT_EQ(row(img), (std::vector<int>{3, 0, 1, 2}))	<< "more than a width: modulo the width";
	img.shiftXdirection(-5);
	EXPECT_EQ(row(img), (std::vector<int>{0, 1, 2, 3}));
	img.shiftXdirection(4);
	EXPECT_EQ(row(img), (std::vector<int>{0, 1, 2, 3}))	<< "a whole width: unchanged";
}

TEST(hcImage, ExtractingIntoAnImageCopiesTheOverlap)
{
	hcImage<int> src(4, 4);
	for (uint x = 0; x < 4; ++x)
		for (uint y = 0; y < 4; ++y)
			src(x, y) = static_cast<int>(x + 10 * y);

	hcImage<int> part(2, 2);
	EXPECT_TRUE(src.extractSubimage(1, 1, part));
	EXPECT_EQ(part.content(0, 0), 11);
	EXPECT_EQ(part.content(1, 1), 22);

	hcImage<int> edge(2, 2);
	EXPECT_TRUE(src.extractSubimage(3, 3, edge));
	EXPECT_EQ(edge.content(0, 0), 33)					<< "the part inside the source";
	EXPECT_EQ(edge.content(1, 1), 0)					<< "outside: left as it was";
}

TEST(hcImage, ExtractingAtANegativePositionCopiesTheOverlap)
{
	// IM9: x < extractPosX + width mixed int and unsigned: from a negative position nothing was copied
	hcImage<int> src(4, 4);
	for (uint x = 0; x < 4; ++x)
		for (uint y = 0; y < 4; ++y)
			src(x, y) = static_cast<int>(x + 10 * y);

	hcImage<int> edge(2, 2);
	EXPECT_TRUE(src.extractSubimage(-1, 3, edge));
	EXPECT_EQ(edge.content(1, 0), 30)					<< "the part inside the source";
	EXPECT_EQ(edge.content(0, 0), 0)					<< "outside: left as it was";
	EXPECT_EQ(src.extractSubimage(-1, -1, 2, 2).content(1, 1), 0);
}

TEST(hcImage, ExtractingByValueCopiesTheRequestedRegion)
{
	// IM5: the bounds were checked against the requested size, whose parameters shadowed the image's
	hcImage<int> src(4, 4);
	for (uint x = 0; x < 4; ++x)
		for (uint y = 0; y < 4; ++y)
			src(x, y) = static_cast<int>(x + 10 * y);

	const hcImage<int> part = src.extractSubimage(1, 1, 2, 2);
	ASSERT_EQ(part.width, 2u);
	EXPECT_EQ(part.content(0, 0), 11);
	EXPECT_EQ(part.content(1, 0), 12);
	EXPECT_EQ(part.content(0, 1), 21);
	EXPECT_EQ(part.content(1, 1), 22);

	const hcImage<int> edge = src.extractSubimage(2, 2, 3, 3);
	EXPECT_EQ(edge.content(1, 1), 33);
	EXPECT_EQ(edge.content(2, 2), 0)					<< "outside the source: zero";
}

TEST(hcImage, PixelsAreARowMajorCopy)
{
	hcImage<int> img(2, 2);
	img(1, 0) = 4;
	img(0, 1) = 5;
	std::vector<int> copy = img.pixels();
	EXPECT_EQ(copy, (std::vector<int>{0, 4, 5, 0}));
	copy[0] = 9;
	EXPECT_EQ(img.content(0, 0), 0)						<< "a copy";
	EXPECT_TRUE(hcImage<int>().pixels().empty());
}

TEST(hcImage, TheBaseCannotLoadOrSave)
{
	// IM7: they returned true doing nothing
	hcImage<int> img(1, 1);
	EXPECT_FALSE(img.save(tempFile("base.bmp").string()));
	EXPECT_FALSE(img.load(tempFile("base.bmp").string()));
	EXPECT_FALSE(std::filesystem::exists(tempFile("base.bmp")));
}

// the contract: value types whose moves cannot throw (containers move them rather than copy), polymorphic
// through the virtual load/save
static_assert(std::is_nothrow_move_constructible_v<hcImage<int>>);
static_assert(std::is_nothrow_move_assignable_v<hcImage<int>>);
static_assert(std::is_nothrow_move_constructible_v<hcImageRGBA>);
static_assert(std::is_nothrow_move_assignable_v<hcImageRGBA>);
static_assert(std::is_nothrow_move_constructible_v<hcImageFloat>);
static_assert(std::is_nothrow_move_assignable_v<hcImageFloat>);
static_assert(std::is_nothrow_move_constructible_v<hcImageBool>);
static_assert(std::is_nothrow_move_constructible_v<hcImageVec3D>);
static_assert(std::is_nothrow_move_constructible_v<hcImageInt>);
static_assert(std::is_nothrow_move_constructible_v<hcScribbleDot>);
static_assert(std::is_nothrow_move_constructible_v<hcScribbleVertLine>);
static_assert(std::is_copy_constructible_v<hcImageRGBA> && std::is_copy_assignable_v<hcImageRGBA>);
static_assert(std::is_copy_constructible_v<hcScribbleDot> && std::is_copy_assignable_v<hcScribbleDot>);
static_assert(std::has_virtual_destructor_v<hcImage<int>>);

TEST(hcImage, AMoveTakesThePixelsAndLeavesAnEmptyImage)
{
	hcImage<int> source(3, 2);
	source(2, 1) = 7;
	const int *pixels = source.getData();

	hcImage<int> moved(std::move(source));
	EXPECT_EQ(moved.getData(), pixels)					<< "taken, not copied";
	EXPECT_EQ(moved.width, 3u);
	EXPECT_EQ(moved.content(2, 1), 7);
	EXPECT_EQ(source.width, 0u);						// NOLINT(bugprone-use-after-move): the contract under test
	EXPECT_EQ(source.height, 0u);
	EXPECT_EQ(source.getData(), nullptr);

	hcImage<int> assigned(1, 1);
	assigned = std::move(moved);
	EXPECT_EQ(assigned.getData(), pixels);
	EXPECT_EQ(assigned.height, 2u);
	EXPECT_EQ(moved.width, 0u);							// NOLINT(bugprone-use-after-move)
	EXPECT_EQ(moved.getData(), nullptr);

	source.init(2, 2);
	EXPECT_EQ(source.content(1, 1), 0)					<< "a moved-from image is usable again";
}

TEST(hcImage, MovingIntoItselfKeepsThePixels)
{
	hcImage<int> img(2, 1);
	img(1, 0) = 4;
	hcImage<int> &alias = img;							// the alias keeps -Wself-move quiet
	img = std::move(alias);
	EXPECT_EQ(img.width, 2u);
	EXPECT_EQ(img.content(1, 0), 4);
}

TEST(hcImage, SwapExchangesPixelsAndSizes)
{
	hcImage<int> a(1, 1), b(2, 3);
	a(0, 0) = 5;
	b(1, 2) = 6;
	swap(a, b);
	EXPECT_EQ(a.width, 2u);
	EXPECT_EQ(a.height, 3u);
	EXPECT_EQ(a.content(1, 2), 6);
	EXPECT_EQ(b.width, 1u);
	EXPECT_EQ(b.content(0, 0), 5);
}

TEST(hcImageRGBA, AMovedImageKeepsItsColoursAndLeavesAnEmptyOne)
{
	hcImageRGBA source(2, 2, red);
	const hcImageRGBA moved(std::move(source));
	EXPECT_EQ(moved.content(1, 1), red);
	EXPECT_EQ(source.width, 0u);						// NOLINT(bugprone-use-after-move)
	EXPECT_EQ(source.getData(), nullptr);
}

TEST(hcImageRGBA, SavingThroughTheBaseSavesTheBitmap)
{
	hcImageRGBA img(2, 2, red);
	hcImage<uint> &base = img;
	const auto file = tempFile("through_base.bmp");
	EXPECT_TRUE(base.save(file.string()))				<< "save() is virtual: the base's returns false";
	EXPECT_TRUE(std::filesystem::exists(file));
	std::filesystem::remove(file);
}

//------------------------------------------------------------------------------------------------------------
// hcImageRGBA

TEST(hcImageRGBA, AColouredImageIsFilled)
{
	hcImageRGBA img(3, 2, red);
	for (uint x = 0; x < 3; ++x)
		for (uint y = 0; y < 2; ++y)
			EXPECT_EQ(img.content(x, y), red);

	img.init(2, 2, blue);
	EXPECT_EQ(img.content(1, 1), blue);
}

TEST(hcImageRGBA, BackgroundFillsTheRegionClippedToTheImage)
{
	hcImageRGBA img(4, 4, black);
	img.setBackgroundColor(red, 1, 1, 2, 2);
	EXPECT_EQ(img.content(0, 0), black);
	EXPECT_EQ(img.content(1, 1), red);
	EXPECT_EQ(img.content(2, 2), red);
	EXPECT_EQ(img.content(3, 3), black);

	img.setBackgroundColor(blue, 3, 3, 5, 5);
	EXPECT_EQ(img.content(3, 3), blue)					<< "clipped at the far edges";

	img.setBackgroundColor(white);
	EXPECT_EQ(img.content(0, 3), white)					<< "no region: all of it";
}

TEST(hcImageRGBA, BackgroundAtANegativePositionFillsTheOverlap)
{
	// IM9: y < heightTo compared int with unsigned: from a negative position nothing was filled
	hcImageRGBA img(4, 4, black);
	img.setBackgroundColor(red, -1, -1, 2, 2);
	EXPECT_EQ(img.content(0, 0), red);
	EXPECT_EQ(img.content(1, 1), black);
}

TEST(hcImageRGBA, InsertingBlendsBySourceAlpha)
{
	hcImageRGBA dst(3, 3, red);
	hcImageRGBA opaque(1, 1, blue);
	hcImageRGBA clear(1, 1, char2RGBA8(0, 255, 0, 0));
	hcImageRGBA half(1, 1, char2RGBA8(0, 0, 255, 128));

	EXPECT_TRUE(dst.insertSubimage(opaque, 0, 0));
	EXPECT_EQ(dst.content(0, 0), blue)					<< "alpha 255 replaces";
	EXPECT_TRUE(dst.insertSubimage(clear, 1, 0));
	EXPECT_EQ(channels(dst.content(1, 0)), (Channels{255, 0, 0, 255}))	<< "alpha 0 keeps; alpha the larger";
	EXPECT_TRUE(dst.insertSubimage(half, 2, 0));
	const Channels mixed = channels(dst.content(2, 0));
	EXPECT_NEAR(mixed.r, 127, 1)						<< "128/255 of the way";
	EXPECT_NEAR(mixed.b, 128, 1);
	EXPECT_EQ(mixed.a, 255);

	EXPECT_TRUE(dst.insertSubimage(opaque, 5, 5))		<< "outside: nothing written, still true";
	EXPECT_TRUE(dst.insertSubimage(opaque, -1, 2));
	EXPECT_EQ(dst.content(0, 2), red);
}

TEST(hcImageRGBA, BlendingAColourOverItselfKeepsIt)
{
	// IM14: the blend truncated, so a colour drawn over itself could lose a unit
	const uint grey			= char2RGBA8(24, 24, 24, 255);
	const uint faintGrey	= char2RGBA8(24, 24, 24, 65);
	hcImageRGBA dst(1, 1, grey);
	dst.insertSubimage(hcImageRGBA(1, 1, faintGrey), 0, 0);
	EXPECT_EQ(dst.content(0, 0), grey)					<< "0.745 * 24 + 0.255 * 24 is 24, truncated from 23.99999";

	uint raw = grey;
	insertSubimage(&raw, 1, 1, &faintGrey, 1, 1, 0, 0);
	EXPECT_EQ(raw, grey);
}

TEST(hcImageRGBA, CountsPixelsThatAreNotBlack)
{
	hcImageRGBA img(3, 1, char2RGBA8(0, 0, 0, 0));
	img(0, 0) = char2RGBA8(0, 0, 1, 0);
	img(1, 0) = char2RGBA8(0, 0, 0, 255);
	EXPECT_EQ(img.numNotBlackPixels(), 1u)				<< "alpha is not a colour";
}

TEST(hcImageRGBA, MagDiffMarksTheDifferingPixels)
{
	hcImageRGBA a(2, 1, red), b(2, 1, red);
	b(1, 0) = blue;
	hcImageRGBA diff;
	diff.magDiff(a, b);
	EXPECT_EQ(diff.content(0, 0), black)				<< "equal: opaque black";
	EXPECT_EQ(diff.content(1, 0), red)					<< "different: the first image's colour";

	hcImageRGBA other(3, 1, red);
	diff.magDiff(a, other);
	EXPECT_EQ(diff.width, 2u)							<< "mismatched sizes: reported, nothing done";
}

TEST(hcImageRGBA, LoadFromArrayCopiesRowMajor)
{
	uint array[] = {red, blue, white, black};
	hcImageRGBA img;
	EXPECT_TRUE(img.loadFromArray(array, 2, 2));
	EXPECT_EQ(img.content(1, 0), blue);
	EXPECT_EQ(img.content(0, 1), white);
}

TEST(hcImageRGBA, InterpolatingAnEmptyImageFails)
{
	hcImageRGBA img;
	EXPECT_FALSE(img.interpolateRectangularImage(4, 4));
}

TEST(hcImageRGBA, InterpolatingKeepsAUniformImageWithinAUnit)
{
	// the weaker form of the test below, kept: it held before IM10's fix too
	for (uint size : {3u, 4u, 16u, 90u, 128u})
		for (uint out : {1u, 2u, 7u, 45u, 64u, 200u})
		{
			SCOPED_TRACE(std::to_string(size) + " -> " + std::to_string(out));
			hcImageRGBA img(size, size, char2RGBA8(10, 200, 30, 255));
			ASSERT_TRUE(img.interpolateRectangularImage(out, out));
			EXPECT_EQ(img.width, out);
			EXPECT_EQ(img.height, out);
			for (const uint pixel : {img.content(0, 0), img.content(out - 1, out - 1)})
			{
				const Channels c = channels(pixel);
				EXPECT_NEAR(c.r, 10, 1);
				EXPECT_NEAR(c.g, 200, 1);
				EXPECT_NEAR(c.b, 30, 1);
				EXPECT_NEAR(c.a, 255, 1);
			}
		}
}

TEST(hcImageRGBA, InterpolatingKeepsAUniformImageUniform)
{
	// IM10: the channels were truncated, not rounded: 16 -> 45 turned alpha 255 into 254, 90 -> 2 blue 30 into 29
	for (uint size : {3u, 4u, 16u, 90u, 128u})
		for (uint out : {1u, 2u, 7u, 45u, 64u, 200u})
		{
			SCOPED_TRACE(std::to_string(size) + " -> " + std::to_string(out));
			hcImageRGBA img(size, size, char2RGBA8(10, 200, 30, 255));
			ASSERT_TRUE(img.interpolateRectangularImage(out, out));
			for (uint x = 0; x < out; x += out / 3 + 1)
				for (uint y = 0; y < out; y += out / 3 + 1)
					EXPECT_EQ(img.content(x, y), char2RGBA8(10, 200, 30, 255)) << x << "/" << y;
		}
}

TEST(hcImageFunctions, InterpolatingAnArrayKeepsItsInsideExactlyUniform)
{
	// IM10 for the array version; its right and bottom edges are IM12, below
	std::vector<uint> in(16 * 16, char2RGBA8(10, 200, 30, 255)), out(45 * 45);
	interpolateRectangularImage_orig(in.data(), out.data(), 16, 16, 45, 45);
	for (uint x = 0; x < 40; ++x)
		for (uint y = 0; y < 40; ++y)
			ASSERT_EQ(out[y * 45 + x], char2RGBA8(10, 200, 30, 255)) << x << "/" << y;
}

TEST(hcImageFunctions, UpscalingAnArrayRepeatsItsEdges)
{
	// IM12: beyond the last column and row the neighbours were read as black: 16 -> 45 darkened the right and
	// bottom edges to about two thirds
	std::vector<uint> in(16 * 16, char2RGBA8(10, 200, 30, 255)), out(45 * 45);
	interpolateRectangularImage_orig(in.data(), out.data(), 16, 16, 45, 45);
	for (const uint pixel : out)
		ASSERT_EQ(pixel, char2RGBA8(10, 200, 30, 255));
}

TEST(hcImageRGBA, DownscalingThroughALargerPowerOfTwoKeepsTheEdges)
{
	// IM12 on the menus' path: 100 rounds up to 128 (an upscale), then halves to 64 and samples 40
	hcImageRGBA img(100, 100, char2RGBA8(10, 200, 30, 255));
	ASSERT_TRUE(img.interpolateRectangularImage(40, 40));
	for (uint x = 0; x < 40; ++x)
		for (uint y = 0; y < 40; ++y)
			ASSERT_EQ(img.content(x, y), char2RGBA8(10, 200, 30, 255)) << x << "/" << y;
}

TEST(hcImageRGBA, DownscalingByMoreThanTwoKeepsTheHalves)
{
	// 128 wide, left half black, right half white, to 32: the halving loop runs (128 -> 64 -> 32)
	hcImageRGBA img(128, 4, black);
	img.setBackgroundColor(white, 64, 0, 64, 4);
	ASSERT_TRUE(img.interpolateRectangularImage(32, 4));
	EXPECT_EQ(channels(img.content(0, 0)).r, 0);
	EXPECT_EQ(channels(img.content(31, 0)).r, 255);
}

TEST(hcImageRGBA, DownscalingJustOverTwoKeepsTheRightEdge)
{
	// IM1: 90 wide rounds to 64, a scale of 1.4 to 45 — the halving loop does not run, and the 64-wide
	// intermediate was not used: the output sampled the left 64 columns of the original
	hcImageRGBA img(90, 4, black);
	img.setBackgroundColor(white, 64, 0, 26, 4);
	ASSERT_TRUE(img.interpolateRectangularImage(45, 4));
	EXPECT_LT(channels(img.content(0, 0)).r, 10)		<< "the left edge is black";
	EXPECT_GT(channels(img.content(44, 0)).r, 245)		<< "the right edge is white";
}

TEST(hcImageFunctions, InterpolatingAnArrayJustOverTwoKeepsTheRightEdge)
{
	std::vector<uint> in(90 * 4, black), out(45 * 4);
	for (uint y = 0; y < 4; ++y)
		for (uint x = 64; x < 90; ++x)
			in[y * 90 + x] = white;
	interpolateRectangularImage_orig(in.data(), out.data(), 90, 4, 45, 4);
	EXPECT_LT(channels(out[0]).r, 10);
	EXPECT_GT(channels(out[44]).r, 245);
}

TEST(hcImageRGBA, SavedAndLoadedImagesKeepTheirColours)
{
	hcImageRGBA img(3, 2, black);
	img(0, 0) = red;
	img(2, 1) = blue;
	img(1, 1) = white;
	const auto file = tempFile("roundtrip.bmp");
	EXPECT_TRUE(img.save(file.string()));

	hcImageRGBA back;
	ASSERT_TRUE(back.load(file.string()));
	std::filesystem::remove(file);
	ASSERT_EQ(back.width, 3u);
	ASSERT_EQ(back.height, 2u);
	for (uint x = 0; x < 3; ++x)
		for (uint y = 0; y < 2; ++y)
		{
			const Channels want = channels(img.content(x, y)), got = channels(back.content(x, y));
			EXPECT_EQ((Channels{got.r, got.g, got.b, 0}), (Channels{want.r, want.g, want.b, 0}))
				<< "pixel " << x << "/" << y << ": same place, same colour";
		}
}

TEST(hcImageRGBA, SavingWritesThePixelsAlpha)
{
	// IM11: the RGBQUAD's alpha byte was never set: saved BMPs carried uninitialised memory there
	hcImageRGBA img(2, 1, char2RGBA8(10, 20, 30, 255));
	img(1, 0) = char2RGBA8(40, 50, 60, 128);
	const auto file = tempFile("alpha.bmp");
	ASSERT_TRUE(img.save(file.string()));

	// read back with FreeImage: SOIL's BMP loader ignores the fourth byte of a bitmap without an alpha mask
	FIBITMAP *bitmap = FreeImage_Load(FIF_BMP, file.c_str());
	ASSERT_NE(bitmap, nullptr);
	RGBQUAD pixel{};
	ASSERT_TRUE(FreeImage_GetPixelColor(bitmap, 1, 0, &pixel));
	FreeImage_Unload(bitmap);
	std::filesystem::remove(file);
	EXPECT_EQ((Channels{pixel.rgbRed, pixel.rgbGreen, pixel.rgbBlue, pixel.rgbReserved}), (Channels{40, 50, 60, 128}));
}

TEST(hcImageRGBA, LoadingAFileThatIsNotAnImageLeavesTheImageAlone)
{
	// IM13: when SOIL could not decode the file, init() ran with its uninitialised width and height — a
	// garbage size over an overflowed buffer, 15 s of zeroing, and every later access out of bounds
	const auto file = tempFile("not_an_image.png");
	{ std::FILE *f = std::fopen(file.c_str(), "w"); ASSERT_NE(f, nullptr); std::fputs("hello, not a png\n", f); std::fclose(f); }
	hcImageRGBA img(2, 2, red);
	EXPECT_FALSE(img.load(file.string()));
	std::filesystem::remove(file);
	EXPECT_EQ(img.width, 2u);
	EXPECT_EQ(img.height, 2u);
	EXPECT_EQ(img.content(1, 1), red);
}

TEST(hcImageRGBA, LoadingAMissingFileFails)
{
	hcImageRGBA img;
	EXPECT_FALSE(img.load(tempFile("does_not_exist.png").string()));
}

//------------------------------------------------------------------------------------------------------------
// hcImageFloat

TEST(hcImageFloat, AColouredImageIsFilled)
{
	hcImageFloat img(2, 2, 1.5f);
	EXPECT_DOUBLE_EQ(img.content(1, 1), 1.5);
}

TEST(hcImageFloat, DifferencesPixelByPixel)
{
	hcImageFloat a = ramp(2, 2), b(2, 2, 1.0f);
	hcImageFloat diff, rel;
	diff.diffImage(a, b);
	EXPECT_DOUBLE_EQ(diff.content(1, 1), 11.0 - 1.0);
	rel.reldiffImage(a, b);
	EXPECT_DOUBLE_EQ(rel.content(1, 1), 10.0 / 11.0)	<< "|a - b| / |a|";
	EXPECT_TRUE(std::isinf(rel.content(0, 0)))			<< "a = 0: infinite";

	hcImageFloat wrong(3, 2);
	diff.diffImage(a, wrong);
	EXPECT_EQ(diff.width, 2u)							<< "mismatched sizes: reported, nothing done";
}

TEST(hcImageFloat, AbsMeanAndMeanSquaredDiff)
{
	hcImageFloat img(2, 1);
	img(0, 0) = -2.0;
	img(1, 0) = 4.0;
	EXPECT_FLOAT_EQ(img.absMean(), 3.0f);

	hcImageFloat other(2, 1, 1.0f);
	EXPECT_DOUBLE_EQ(img.meanSquaredDiff(other), (9.0 + 9.0) / 2);
}

TEST(hcImageFloat, BackgroundAndInsertReplacePixels)
{
	hcImageFloat img(4, 4, 0.0f);
	img.setBackgroundColor(2.0f, 2, 2);
	EXPECT_DOUBLE_EQ(img.content(1, 1), 0.0);
	EXPECT_DOUBLE_EQ(img.content(3, 3), 2.0)			<< "from (2, 2) to the edge";

	const hcImageFloat patch = ramp(2, 2);
	EXPECT_TRUE(img.insertSubimage(patch, 3, 3));
	EXPECT_DOUBLE_EQ(img.content(3, 3), 0.0)			<< "opaque: replaced; the rest outside, skipped";
}

TEST(hcImageFloat, LoadFromArrayCopiesRowMajor)
{
	float array[] = {1.0f, 2.0f, 3.0f, 4.0f, 5.0f, 6.0f};
	hcImageFloat img;
	EXPECT_TRUE(img.loadFromArray(array, 3, 2));
	EXPECT_DOUBLE_EQ(img.content(0, 1), 4.0);
}

TEST(hcImageFloat, FileIoIsNotImplemented)
{
	// IM7: they printed "Not implemented yet!" and returned true
	hcImageFloat img(1, 1, 1.0f);
	const auto file = tempFile("float.bin");
	testing::internal::CaptureStdout();
	EXPECT_FALSE(img.save(file.string()));
	EXPECT_FALSE(std::filesystem::exists(file));
	{ std::FILE *f = std::fopen(file.c_str(), "w"); ASSERT_NE(f, nullptr); std::fclose(f); }
	EXPECT_FALSE(img.load(file.string()))				<< "an existing file: still not implemented";
	testing::internal::GetCapturedStdout();
	std::filesystem::remove(file);
}

TEST(hcImageRGBA, SavingIntoAMissingDirectoryFails)
{
	// IM7: save returned true whatever FreeImage said
	hcImageRGBA img(2, 2, red);
	EXPECT_FALSE(img.save(tempFile("no_such_dir/img.bmp").string()));
}

TEST(hcImageFloat, WhiteNoiseIsReproducibleAndHasTheRequestedSpread)
{
	hcImageFloat a(100, 100, 5.0f), b(100, 100, 5.0f), c(100, 100, 5.0f);
	a.addHomWhiteNoise(0.5f, 42);
	b.addHomWhiteNoise(0.5f, 42);
	c.addHomWhiteNoise(0.5f, 43);
	EXPECT_EQ(a.content(17, 3), b.content(17, 3))		<< "same seed, same noise";
	EXPECT_NE(a.content(17, 3), c.content(17, 3));

	double sum = 0.0, squares = 0.0;
	for (uint x = 0; x < 100; ++x)
		for (uint y = 0; y < 100; ++y)
		{
			const double n = a.content(x, y) - 5.0;
			sum += n;
			squares += n * n;
		}
	EXPECT_NEAR(sum / 1e4, 0.0, 0.02)					<< "5 sigma of the mean over 10^4 samples";
	EXPECT_NEAR(std::sqrt(squares / 1e4), 0.5, 0.02);
}

TEST(hcImageFloat, PixelNoiseScalesWithThePixel)
{
	hcImageFloat img(10, 10, 0.0f);
	img(3, 3) = 100.0;
	img.addPixelNoise(0.1f, 7);
	EXPECT_DOUBLE_EQ(img.content(0, 0), 0.0)			<< "a zero pixel gets no noise";
	EXPECT_NE(img.content(3, 3), 100.0);
}

TEST(hcImageFloat, SignedFractionNoiseMovesEachPixelByTheFraction)
{
	hcImageFloat img = ramp(10, 10);
	img.addSignedFractionNoise(0.25f, 3);
	int up = 0, down = 0;
	for (uint x = 1; x < 10; ++x)
		for (uint y = 0; y < 10; ++y)
		{
			const double p = x + 10.0 * y, v = img.content(x, y);
			if (v == p * 1.25)			++up;
			else if (v == p * 0.75)		++down;
			else ADD_FAILURE() << "pixel " << x << "/" << y << ": " << v << " from " << p;
		}
	EXPECT_GT(up, 20);
	EXPECT_GT(down, 20);
}

TEST(hcImageFloat, AMeanFilterWithAnEvenWindowAveragesTheBox)
{
	hcImageFloat img(5, 5, 1.0f);
	img.meanFilter(2, false);
	EXPECT_NEAR(img.content(2, 2), 1.0, 1e-6)			<< "a uniform image stays uniform (window 2: 3×3)";

	hcImageFloat spike(5, 5, 0.0f);
	spike(2, 2) = 9.0;
	spike.meanFilter(2, false);
	EXPECT_NEAR(spike.content(2, 2), 1.0, 1e-6);
	EXPECT_NEAR(spike.content(1, 1), 1.0, 1e-6);
	EXPECT_NEAR(spike.content(0, 0), 0.0, 1e-6);
}

TEST(hcImageFloat, AMeanFilterWrapsXWhenCircular)
{
	hcImageFloat img(5, 5, 0.0f);
	img(4, 2) = 9.0;
	img.meanFilter(2, true);
	EXPECT_NEAR(img.content(0, 2), 1.0, 1e-6)			<< "the right edge's neighbour is the left edge";
}

TEST(hcImageFloat, AMeanFilterWithAnOddWindowAveragesTheBox)
{
	// IM2: window 3 visits 3×3 pixels and divided by 4×4
	hcImageFloat img(5, 5, 1.0f);
	img.meanFilter(3, false);
	EXPECT_NEAR(img.content(2, 2), 1.0, 1e-6)			<< "a uniform image stays uniform";

	hcImageFloat spike(5, 5, 0.0f);
	spike(2, 2) = 9.0;
	spike.meanFilter(3, false);
	EXPECT_NEAR(spike.content(2, 2), 1.0, 1e-6);
}

TEST(hcImageFloat, AMedianFilterTakesTheMiddleValue)
{
	// IM3: an odd window sorted 7 uninitialised values in with its 9, and the 9 (an odd count) were
	// averaged between the 5th and 6th instead of taking the 5th
	for (uint window : {2u, 3u})
	{
		SCOPED_TRACE(window);
		hcImageFloat img(3, 3);
		const double values[] = {7, 2, 9, 4, 1, 8, 3, 6, 5};		// 1 … 9, shuffled: the median is 5
		for (uint i = 0; i < 9; ++i)
			img(i % 3, i / 3) = values[i];
		img.medianFilter(window, false);
		EXPECT_DOUBLE_EQ(img.content(1, 1), 5.0);

		hcImageFloat uniform(4, 4, 2.5f);
		uniform.medianFilter(window, true);
		EXPECT_DOUBLE_EQ(uniform.content(0, 0), 2.5);
	}
}

//------------------------------------------------------------------------------------------------------------
// hcImageVec3D, hcImageInt, hcImageBool: the template with their pixel type

TEST(hcImageVec3D, HoldsVectors)
{
	hcImageVec3D img(2, 1);
	EXPECT_EQ(img.content(1, 0), Vec3D(0.0, 0.0, 0.0));
	img(1, 0) = Vec3D(1.0, 2.0, 3.0);
	const hcImageVec3D copy(img);
	EXPECT_EQ(copy.content(1, 0), Vec3D(1.0, 2.0, 3.0));
}

TEST(hcImageInt, HoldsIntegers)
{
	hcImageInt img(2, 2);
	img(0, 1) = -3;
	hcImageInt copy;
	copy = img;
	EXPECT_EQ(copy.content(0, 1), -3);
}

TEST(hcImageBool, HoldsFlags)
{
	hcImageBool img(2, 2);
	EXPECT_FALSE(img.content(1, 1));
	img(1, 1) = true;
	const hcImageBool copy(img);
	EXPECT_TRUE(copy.content(1, 1));
}

//------------------------------------------------------------------------------------------------------------
// the scribbles

TEST(hcScribble, ADotIsDrawnAndItsBackgroundRestored)
{
	hcImageRGBA canvas(100, 100, black);
	hcScribbleDot dot(red, 0.1, 0.0, 0.0, &canvas);
	EXPECT_TRUE(dot.draw());
	EXPECT_EQ(canvas.content(50, 50), red)				<< "5 pixels wide, in the middle";
	EXPECT_EQ(canvas.content(10, 10), black);
	EXPECT_FALSE(dot.draw())							<< "not moved: nothing to do";

	dot.newRelPosX = 0.5;
	EXPECT_TRUE(dot.draw());
	EXPECT_EQ(canvas.content(50, 50), black)			<< "the old place restored";
	EXPECT_EQ(canvas.content(75, 50), red);

	EXPECT_TRUE(dot.redrawOrig());
	EXPECT_EQ(canvas.content(75, 50), black);
}

TEST(hcScribble, ADotInTheCornerIsErasedWhenItMoves)
{
	// IM9: at the canvas's corner the dot starts at a negative position, so what it overdrew was not saved
	// and moving it away left it behind
	hcImageRGBA canvas(100, 100, black);
	hcScribbleDot dot(red, 0.1, -1.0, -1.0, &canvas);
	EXPECT_TRUE(dot.draw());
	EXPECT_EQ(canvas.content(0, 0), red);
	dot.newRelPosX = 0.0;
	dot.newRelPosY = 0.0;
	EXPECT_TRUE(dot.draw());
	EXPECT_EQ(canvas.content(0, 0), black);
}

TEST(hcScribble, AVerticalLineIsTallerThanWide)
{
	hcImageRGBA canvas(100, 100, black);
	hcScribbleVertLine line(blue, 0.02, 0.0, 0.0, &canvas);
	EXPECT_TRUE(line.draw());
	EXPECT_EQ(line.width, 1u);
	EXPECT_EQ(line.height, 100u)						<< "1 pixel wide, as tall as its 1×100 original";
	EXPECT_EQ(canvas.content(49, 50), blue)				<< "inserted at 50 - 0.5, truncated";
	EXPECT_EQ(canvas.content(50, 50), black);
}

TEST(hcScribble, AScribbleWithoutCanvasDoesNothing)
{
	hcScribbleDot dot;
	EXPECT_FALSE(dot.draw());
	EXPECT_FALSE(dot.redrawOrig());
}

TEST(hcScribble, ACopyIsTheSameScribble)
{
	// IM6: the copy took the source's scaled image as its original, and no canvas, position or saved background
	hcImageRGBA canvas(100, 100, black);
	hcScribbleDot dot(red, 0.1, 0.5, 0.0, &canvas);
	ASSERT_TRUE(dot.draw());

	const hcScribbleDot copy(dot);
	hcScribbleDot assigned;
	assigned = dot;
	for (const hcScribbleDot *s : std::initializer_list<const hcScribbleDot *>{&copy, &assigned})
	{
		EXPECT_EQ(s->original.width, 1u)				<< "the 1×1 original, not the 5×5 scaled image";
		EXPECT_EQ(s->original.content(0, 0), red);
		EXPECT_EQ(s->width, dot.width);
		EXPECT_EQ(s->canvas, &canvas);
		EXPECT_DOUBLE_EQ(s->relPosX, dot.relPosX);
		EXPECT_EQ(s->canvasOrig.width, dot.canvasOrig.width);
	}
}

//------------------------------------------------------------------------------------------------------------
// the free functions

TEST(hcImageFunctions, MaxSinLatIsOnePixelInsideTheBorder)
{
	EXPECT_DOUBLE_EQ(getMaxSinLat(10, 1.0), 0.9);
	EXPECT_DOUBLE_EQ(getMaxSinLat(4, 0.8), 0.6);
}

TEST(hcImageFunctions, BackgroundFillsAllOfIt)
{
	hcImageRGBA img(2, 2, black);
	setBackgroundColor(img, red);
	EXPECT_EQ(img.content(1, 1), red);
}

TEST(hcImageFunctions, InsertingIntoAnArrayBlendsOrRefuses)
{
	std::vector<uint> dst(9, red);
	std::vector<uint> src(1, blue);
	EXPECT_EQ(insertSubimage(dst.data(), 3, 3, src.data(), 1, 1, 2, 2), 1u);
	EXPECT_EQ(dst[2 * 3 + 2], blue);
	EXPECT_EQ(insertSubimage(dst.data(), 3, 3, src.data(), 1, 1, 3, 0), 0u)	<< "does not fit: refused";
}

TEST(hcImageFunctions, InterpolatingAnArrayKeepsItUniform)
{
	std::vector<uint> in(16 * 16, char2RGBA8(1, 2, 3, 255)), out(5 * 5);
	interpolateRectangularImage_orig(in.data(), out.data(), 16, 16, 5, 5);
	EXPECT_EQ(out[0], char2RGBA8(1, 2, 3, 255));
	EXPECT_EQ(out[24], char2RGBA8(1, 2, 3, 255));
}

TEST(hcImageFunctions, LogPlotColoursBySign)
{
	float values[] = {0.0f, 0.001f, -0.001f};
	uint out[3];
	createLogPlot(values, 3, 1, out);
	EXPECT_EQ(channels(out[0]), (Channels{64, 64, 64, 255}))	<< "zero: grey";
	EXPECT_GT(channels(out[1]).r, 64)							<< "positive: towards red";
	EXPECT_GT(channels(out[2]).b, 64)							<< "negative: towards blue";
}

TEST(hcImageFunctions, ALogPlotSaturatesAtFullRed)
{
	// IM4: 192 + 64 = 256 went into a char — undefined, and 0 in practice: saturated red came out black-red
	float values[] = {1e6f, -1e6f};
	uint out[2];
	createLogPlot(values, 2, 1, out);
	EXPECT_EQ(channels(out[0]), (Channels{255, 0, 0, 255}));
	EXPECT_EQ(channels(out[1]), (Channels{0, 0, 255, 255}));
}

TEST(hcImageFunctions, AOneSidedLogPlotShowsOnlyPositiveValues)
{
	float values[] = {-5.0f, 0.001f, 1e6f};
	uint out[3];
	createOneSidedLogPlot(values, 3, 1, out);
	EXPECT_EQ(out[0], black);
	EXPECT_GT(channels(out[1]).r, 0);
	EXPECT_EQ(channels(out[2]).r, 255)							<< "saturated";
}

TEST(hcImageFunctions, BordertestRuns)
{
	testing::internal::CaptureStdout();
	bordertest(4, -0.9, 0.9);
	const std::string printed = testing::internal::GetCapturedStdout();
	EXPECT_NE(printed.find("numPixels:\t4"), std::string::npos);
}
