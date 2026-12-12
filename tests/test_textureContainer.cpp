// Characterization tests for engine/textureContainer — the textures every drawable object keeps: their texels in
// memory and on the GPU, and the container that owns them. Written before the refactoring, against the code as
// it was (refactor/units/engine/textureContainer/plan.md). Where that behaviour was a bug, the test describes
// the correct behaviour and names the bug's id (TC3, TC4, TC5, TC8; the plan and refactor/BUGS.md): all fixed.
// TC1 and TC2 — the science textures' bits and their padding — were decided to stay as they are and are not
// pinned. The last tests pin the ownership the refactoring gave the classes.
//
// Textures need a GL context: the tests run in one without a display (tests/support/headlessGL.h) and read
// every texture back from the GPU; where there is none they are skipped.

#include "tests/support/headlessGL.h"	// first: GLEW before GL

#include <gtest/gtest.h>

#include "engine/textureContainer.h"
#include <GL/glew.h>
#include "engine/hcTools.h"

#include <filesystem>
#include <fstream>
#include <string>
#include <type_traits>
#include <unistd.h>
#include <utility>
#include <vector>

namespace {

const uint red		= char2RGBA8(255, 0, 0, 255);
const uint green	= char2RGBA8(0, 255, 0, 255);
const uint blue		= char2RGBA8(0, 0, 255, 255);
const uint white	= char2RGBA8(255, 255, 255, 255);

// the texels of a texture as the GPU holds them, row by row
std::vector<uint> fromGPU(int glID, int &width, int &height)
{
	glBindTexture(GL_TEXTURE_2D, static_cast<GLuint>(glID));
	glGetTexLevelParameteriv(GL_TEXTURE_2D, 0, GL_TEXTURE_WIDTH, &width);
	glGetTexLevelParameteriv(GL_TEXTURE_2D, 0, GL_TEXTURE_HEIGHT, &height);
	std::vector<uint> texels(static_cast<size_t>(width * height));
	glGetTexImage(GL_TEXTURE_2D, 0, GL_RGBA, GL_UNSIGNED_BYTE, texels.data());
	glBindTexture(GL_TEXTURE_2D, 0);
	return texels;
}

std::vector<uint> fromGPU(int glID)
{
	int width = 0, height = 0;
	return fromGPU(glID, width, height);
}

// an uncompressed TGA file of 3 x 2 texels, its first row the bottom one: 24 bits (no alpha) or 32 bits
void writeTGA(const std::filesystem::path &file, const std::vector<uint> &texels, int bits)
{
	std::ofstream out(file, std::ios::binary);
	const unsigned char header[18] = {0, 0, 2, 0, 0, 0, 0, 0, 0, 0, 0, 0, 3, 0, 2, 0, static_cast<unsigned char>(bits), 0};
	out.write(reinterpret_cast<const char *>(header), sizeof header);
	for (const uint texel : texels)
	{
		unsigned char r = 0, g = 0, b = 0, a = 0;
		RGBA82char(texel, r, g, b, a);
		out.put(static_cast<char>(b)).put(static_cast<char>(g)).put(static_cast<char>(r));
		if (bits == 32)
			out.put(static_cast<char>(a));
	}
}

hcImageRGBA image3x2()
{
	hcImageRGBA img(3, 2);
	img(0, 0) = red;	img(1, 0) = green;	img(2, 0) = blue;
	img(0, 1) = white;	img(1, 1) = blue;	img(2, 1) = red;
	return img;
}

class Texture_ : public HeadlessGL
{
protected:
	std::filesystem::path dir = std::filesystem::temp_directory_path()
								/ ("hyperpac_test_texture_" + std::to_string(getpid()));
	void SetUp() override
	{
		HeadlessGL::SetUp();
		std::filesystem::create_directories(dir);
	}
	void TearDown() override { std::filesystem::remove_all(dir); }
};

}	// namespace

//------------------------------------------------------------------------------------------------------------
// hcTextureStruct

TEST_F(Texture_, AMonoTextureIsOneTexelOnTheGPU)
{
	hcTextureStruct texture;
	const int id = texture.initMonoTexture2D(green);
	ASSERT_GT(id, 0);
	EXPECT_EQ(texture.width, 1u);
	EXPECT_EQ(texture.height, 1u);
	int width = 0, height = 0;
	const auto texels = fromGPU(id, width, height);
	EXPECT_EQ(width, 1);
	EXPECT_EQ(height, 1);
	EXPECT_EQ(texels[0], green);
}

TEST_F(Texture_, AnImageTextureKeepsItsTexelsInRowOrder)
{
	hcTextureStruct texture;
	hcImageRGBA img = image3x2();
	const int id = texture.initTexture2D(img, false);
	ASSERT_GT(id, 0);
	int width = 0, height = 0;
	EXPECT_EQ(fromGPU(id, width, height), (std::vector<uint>{red, green, blue, white, blue, red}));
	EXPECT_EQ(width, 3);
	EXPECT_EQ(height, 2);
	EXPECT_FALSE(texture.scienceData);
}

TEST_F(Texture_, ARangeTextureHoldsItsTwoColours)
{
	hcTextureStruct texture;
	const int id = texture.initTextureRange(blue, red);
	ASSERT_GT(id, 0);
	EXPECT_EQ(fromGPU(id), (std::vector<uint>{blue, red}));
}

TEST_F(Texture_, ACopyIsANewTextureWithTheSameTexels)
{
	hcTextureStruct texture;
	hcImageRGBA img = image3x2();
	texture.initTexture2D(img, false);

	const hcTextureStruct copy(texture);
	hcTextureStruct assigned;
	assigned.initMonoTexture2D(white);
	assigned = texture;
	for (const hcTextureStruct *t : std::initializer_list<const hcTextureStruct *>{&copy, &assigned})
	{
		EXPECT_GT(t->glID, 0);
		EXPECT_NE(t->glID, texture.glID)							<< "a texture of its own";
		EXPECT_EQ(fromGPU(t->glID), fromGPU(texture.glID));
	}
}

TEST_F(Texture_, AnImageTextureIsUpdatedInPlace)
{
	hcTextureStruct texture;
	hcImageRGBA img = image3x2();
	const int id = texture.initTexture2D(img, false);
	ASSERT_GT(id, 0);

	hcImageRGBA next(3, 2);
	next(0, 0) = blue;	next(1, 0) = blue;	next(2, 0) = white;
	next(0, 1) = green;	next(1, 1) = red;	next(2, 1) = green;
	EXPECT_TRUE(texture.updateTexture2D(next));
	EXPECT_EQ(texture.glID, id)												<< "the same GL texture";
	const std::vector<uint> expected{blue, blue, white, green, red, green};
	EXPECT_EQ(fromGPU(id), expected);
	EXPECT_EQ(texture.texture_data, expected);
}

TEST_F(Texture_, OnlyAColourTextureOfTheSameSizeIsUpdatedInPlace)
{
	hcTextureStruct texture;
	hcImageRGBA img = image3x2();
	const int id = texture.initTexture2D(img, false);
	EXPECT_FALSE(texture.updateTexture2D(hcImageRGBA(2, 3, white)))			<< "another size";
	EXPECT_EQ(fromGPU(id), (std::vector<uint>{red, green, blue, white, blue, red}))	<< "unchanged";

	hcTextureStruct empty;
	EXPECT_FALSE(empty.updateTexture2D(img))								<< "no GL texture";

	hcTextureStruct science;
	hcImage<float> values(3, 2);
	science.initFITSTexture2D(values, false);
	EXPECT_FALSE(science.updateTexture2D(img))								<< "a science texture";
}

TEST_F(Texture_, AnImageFileIsLoaded)
{
	hcImageRGBA img = image3x2();
	const auto file = dir / "image.bmp";
	ASSERT_TRUE(img.save(file.string()));
	hcTextureStruct texture;
	const int id = texture.load(file.c_str());
	ASSERT_GT(id, 0);
	EXPECT_EQ(fromGPU(id), (std::vector<uint>{red, green, blue, white, blue, red}));
}

TEST_F(Texture_, AMissingFileIsNotLoaded)
{
	hcTextureStruct texture;
	EXPECT_EQ(texture.load((dir / "missing.png").c_str()), -1);
}

TEST_F(Texture_, AFileThatIsNotAnImageIsNotLoaded)
{
	// TC3: SOIL's null result was dereferenced
	const auto file = dir / "text.png";
	std::ofstream(file) << "not an image\n";
	hcTextureStruct texture;
	EXPECT_EQ(texture.load(file.c_str()), -1);
}

TEST_F(Texture_, PaddingAColourTextureAddsBlackRowsAboveAndBelow)
{
#ifdef __SANITIZE_ADDRESS__
	GTEST_SKIP() << "TC2, kept as decided: sphericalPadding reads 8 bytes from a 4-byte local, which AddressSanitizer "
					"stops at (refactor/BUGS.md)";
#endif
	hcTextureStruct texture;
	hcImageRGBA img = image3x2();
	texture.initTexture2D(img, false);
	ASSERT_TRUE(texture.sphericalPadding(1u));
	EXPECT_EQ(texture.height, 4u);
	const uint black = char2RGBA8(0, 0, 0, 255);
	EXPECT_EQ(fromGPU(texture.glID), (std::vector<uint>{black, black, black, red, green, blue, white, blue, red, black, black, black}));
}

TEST_F(Texture_, SettingTheAlphaKeepsTheColours)
{
	// TC4: setAlpha rebuilt the texture from texel y + width + x
	hcTextureStruct texture;
	hcImageRGBA img = image3x2();
	texture.initTexture2D(img, false);
	ASSERT_TRUE(texture.setAlpha(100));
	const uint r = char2RGBA8(255, 0, 0, 100), g = char2RGBA8(0, 255, 0, 100), b = char2RGBA8(0, 0, 255, 100),
	           w = char2RGBA8(255, 255, 255, 100);
	EXPECT_EQ(fromGPU(texture.glID), (std::vector<uint>{r, g, b, w, b, r}));
}

//------------------------------------------------------------------------------------------------------------
// TextureContainer

TEST_F(Texture_, TheContainerKeepsTexturesInSlots)
{
	TextureContainer container;
	EXPECT_EQ(container.addMonoTexture(red), 0);
	hcImageRGBA img = image3x2();
	EXPECT_EQ(container.addTexture2D(img, false), 1);
	EXPECT_EQ(container.addTextureRange(blue, red), 2);
	EXPECT_EQ(fromGPU(container[0].glID), (std::vector<uint>{red}));
	EXPECT_EQ(fromGPU(container[2].glID), (std::vector<uint>{blue, red}));

	EXPECT_EQ(container.rmTexture(0), 1u);
	EXPECT_FALSE(container.isSlotOccupied(0));
	EXPECT_EQ(container.rmTexture(0), 0u)							<< "an empty slot: nothing removed";
}

TEST_F(Texture_, ATextureIsCopiedFromAnotherContainer)
{
	TextureContainer source, target;
	source.addMonoTexture(green);
	const int slot = target.getTextureFrom(source, 0);
	ASSERT_EQ(slot, 0);
	EXPECT_NE(target[0].glID, source[0].glID);
	EXPECT_EQ(fromGPU(target[0].glID), (std::vector<uint>{green}));
	EXPECT_EQ(target.getTextureFrom(source, 5), -1)					<< "an empty slot";
}

TEST_F(Texture_, AStandardTextureIsItsObjectsColour)
{
	// TC5: loadStdTex wrote pixel (1, 1) of a 1 x 1 image
	TextureContainer container;
	container.loadStdTex(POINT_2D);
	EXPECT_EQ(fromGPU(container[0].glID), (std::vector<uint>{red}));
}

TEST_F(Texture_, AFileThatDoesNotLoadIsNotKept)
{
	// TC8: the texture made for a file that did not load was leaked (LeakSanitizer saw it)
	TextureContainer container;
	EXPECT_EQ(container.addTexFromFile((dir / "missing.png").c_str()), -1);
	EXPECT_EQ(container.addFITSTexFromFile((dir / "missing.fits").c_str()), -1);
}

TEST_F(Texture_, ImagesWithAndWithoutAlphaAreLoaded)
{
	const uint seeThrough = char2RGBA8(10, 20, 30, 100);
	const std::vector<uint> texels{red, green, blue, white, seeThrough, red};
	writeTGA(dir / "rgb.tga", texels, 24);
	writeTGA(dir / "rgba.tga", texels, 32);

	hcTextureStruct rgb, rgba;
	ASSERT_GT(rgb.load((dir / "rgb.tga").c_str()), 0);
	ASSERT_GT(rgba.load((dir / "rgba.tga").c_str()), 0);
	EXPECT_EQ(fromGPU(rgb.glID), (std::vector<uint>{red, green, blue, white, char2RGBA8(10, 20, 30, 255), red}))
																	<< "no alpha: opaque";
	EXPECT_EQ(fromGPU(rgba.glID), texels);
}

TEST_F(Texture_, ATextureIsReadBackFromTheGPU)
{
	hcTextureStruct texture;
	hcImageRGBA img = image3x2();
	texture.initTexture2D(img, false);
	int width = 0, height = 0;
	EXPECT_EQ(getTextureFromGPU(texture.glID, width, height), fromGPU(texture.glID));
	EXPECT_EQ(width, 3);
	EXPECT_EQ(height, 2);

	testing::internal::CaptureStderr();
	EXPECT_TRUE(getTextureFromGPU(-1, width, height).empty())		<< "no texture";
	EXPECT_NE(testing::internal::GetCapturedStderr(), "")			<< "reported";
}

// the contract: a texture owns its texels and its GL texture; moves take them and cannot throw
static_assert(std::is_nothrow_move_constructible_v<hcTextureStruct>);
static_assert(std::is_nothrow_move_assignable_v<hcTextureStruct>);
static_assert(std::is_copy_constructible_v<hcTextureStruct> && std::is_copy_assignable_v<hcTextureStruct>);
static_assert(!std::is_convertible_v<uint, TextureContainer>);

TEST_F(Texture_, AMoveTakesTheTexture)
{
	hcTextureStruct texture;
	texture.initMonoTexture2D(green);
	const int id = texture.glID;

	hcTextureStruct moved(std::move(texture));
	EXPECT_EQ(moved.glID, id);
	EXPECT_EQ(fromGPU(moved.glID), (std::vector<uint>{green}));
	EXPECT_EQ(texture.glID, -1)										<< "the source empty";	// NOLINT(bugprone-use-after-move)
	EXPECT_TRUE(texture.texture_data.empty());

	hcTextureStruct assigned;
	assigned.initMonoTexture2D(red);
	const int replaced = assigned.glID;
	assigned = std::move(moved);
	EXPECT_EQ(assigned.glID, id);
	EXPECT_FALSE(glIsTexture(static_cast<GLuint>(replaced)))			<< "the texture it had deleted";
}

TEST_F(Texture_, TheGLTextureGoesWithTheStruct)
{
	int id = 0;
	{
		hcTextureStruct texture;
		id = texture.initMonoTexture2D(green);
		ASSERT_TRUE(glIsTexture(static_cast<GLuint>(id)));
	}
	EXPECT_FALSE(glIsTexture(static_cast<GLuint>(id)))				<< "deleted by the destructor";

	hcTextureStruct texture;
	id = texture.initMonoTexture2D(green);
	texture.clear();
	EXPECT_FALSE(glIsTexture(static_cast<GLuint>(id)))				<< "and by clear()";
	EXPECT_EQ(texture.glID, -1);
	EXPECT_EQ(texture.numTexels, 0u);
	EXPECT_TRUE(texture.texture_data.empty());
}

TEST_F(Texture_, InitStartsTheContainerAgain)
{
	TextureContainer container;
	const int a = container[static_cast<uint>(container.addMonoTexture(red))].glID;
	const int b = container[static_cast<uint>(container.addMonoTexture(green))].glID;
	container.init(3);
	EXPECT_FALSE(container.isSlotOccupied(0));
	EXPECT_FALSE(container.isSlotOccupied(1));
	EXPECT_FALSE(glIsTexture(static_cast<GLuint>(a)) || glIsTexture(static_cast<GLuint>(b)))	<< "its textures deleted";
	EXPECT_EQ(container.addMonoTexture(blue), 0);
}
