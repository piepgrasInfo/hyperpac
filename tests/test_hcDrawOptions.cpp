// Characterization tests for engine/hcDrawOptions — the ten flags every fragment carries and the renderers read
// per frame: whether and how it is drawn. Written before the refactoring, against the code as it was
// (refactor/units/engine/hcDrawOptions/plan.md). DO1, dump()'s misspelt label, was the one bug: fixed. The
// static_asserts at the end pin the contract the refactoring gave the class.

#include <gtest/gtest.h>

#include "engine/hcDrawOptions.h"
#include "engine/hcTools.h"

#include <cstdio>
#include <string>
#include <type_traits>

namespace {

// every field, in declaration order
void expectSame(const hcDrawOptions &a, const hcDrawOptions &b)
{
	EXPECT_EQ(a.depthTest,			b.depthTest);
	EXPECT_EQ(a.backfaceCulling,	b.backfaceCulling);
	EXPECT_EQ(a.useTexColor,		b.useTexColor);
	EXPECT_EQ(a.monoColorTexture,	b.monoColorTexture);
	EXPECT_EQ(a.computeLighting,	b.computeLighting);
	EXPECT_EQ(a.useBlending,		b.useBlending);
	EXPECT_EQ(a.seamlessTextures,	b.seamlessTextures);
	EXPECT_EQ(a.visible,			b.visible);
	EXPECT_EQ(a.color,				b.color);
	EXPECT_EQ(a.renderingMode,		b.renderingMode);
}

// a set of flags that differs from the defaults in every field
hcDrawOptions unusual()
{
	return hcDrawOptions(false, false, false, true, false, false, true, false, char2RGBA8(1, 2, 3, 4), GL_LINES);
}

}	// namespace

TEST(hcDrawOptions, TheDefaultsDrawAVisibleLitTexturedTriangleMesh)
{
	const hcDrawOptions draw;
	EXPECT_TRUE(draw.depthTest);
	EXPECT_TRUE(draw.backfaceCulling);
	EXPECT_TRUE(draw.useTexColor);
	EXPECT_FALSE(draw.monoColorTexture);
	EXPECT_TRUE(draw.computeLighting);
	EXPECT_TRUE(draw.useBlending);
	EXPECT_FALSE(draw.seamlessTextures);
	EXPECT_TRUE(draw.visible);
	EXPECT_EQ(draw.color, char2RGBA8(200, 200, 200, 255))		<< "opaque light grey";
	EXPECT_EQ(draw.renderingMode, static_cast<GLuint>(GL_TRIANGLES));
}

TEST(hcDrawOptions, TheFullConstructorSetsEachFlagInOrder)
{
	const hcDrawOptions draw = unusual();
	EXPECT_FALSE(draw.depthTest);
	EXPECT_FALSE(draw.backfaceCulling);
	EXPECT_FALSE(draw.useTexColor);
	EXPECT_TRUE(draw.monoColorTexture);
	EXPECT_FALSE(draw.computeLighting);
	EXPECT_FALSE(draw.useBlending);
	EXPECT_TRUE(draw.seamlessTextures);
	EXPECT_FALSE(draw.visible);
	EXPECT_EQ(draw.color, char2RGBA8(1, 2, 3, 4));
	EXPECT_EQ(draw.renderingMode, static_cast<GLuint>(GL_LINES));
}

TEST(hcDrawOptions, ACopyIsTheSame)
{
	const hcDrawOptions original = unusual();
	const hcDrawOptions copy(original);
	expectSame(copy, original);

	hcDrawOptions assigned;
	assigned = original;
	expectSame(assigned, original);
}

TEST(hcDrawOptions, DumpPrintsEveryFlag)
{
	// DO1: computeLighting was labelled "computeLightning"
	testing::internal::CaptureStdout();
	unusual().dump();
	std::fflush(stdout);
	EXPECT_EQ(testing::internal::GetCapturedStdout(),
			  "depthTest:\t\t0\n"
			  "backfaceCulling:\t0\n"
			  "useTexColor:\t\t0\n"
			  "monoColorTexture:\t1\n"
			  "computeLighting:\t0\n"
			  "useBlending:\t\t0\n"
			  "seamlessTextures:\t1\n"
			  "visible:\t\t0\n"
			  "color:\t\t\t04030201\n"
			  "renderingMode:\t\t1\n");
}

// the contract: a plain value, copied with every fragment — trivially, and without a way to fail
static_assert(std::is_trivially_copyable_v<hcDrawOptions>);
static_assert(std::is_nothrow_default_constructible_v<hcDrawOptions>);
static_assert(std::is_nothrow_copy_constructible_v<hcDrawOptions> && std::is_nothrow_copy_assignable_v<hcDrawOptions>);
