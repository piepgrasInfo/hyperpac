// Magline3D: a magnetic field line drawn - a line strip through its samples, scaled to the drawing, coloured by its
// kind from a shared texture container. Characterization first, against the code as it was
// (refactor/units/src/DMagline/plan.md). Its strip is a GL object: the tests run in a headless GL context.

#include "tests/support/headlessGL.h"	// first: GLEW before GL

#include <gtest/gtest.h>

#include "src/DMagline.h"
#include "src/grids.h"
#include "engine/hcConstants.h"
#include "engine/math/hcVec.h"

#include <functional>
#include <memory>
#include <string>
#include <type_traits>
#include <vector>

namespace {

std::string quietly(const std::function<void()> &f)
{
	testing::internal::CaptureStdout();
	testing::internal::CaptureStderr();
	f();
	std::string out = testing::internal::GetCapturedStdout();
	out += testing::internal::GetCapturedStderr();
	return out;
}

// a line of three samples up a meridian, B_r of the given sign at the lowest
Magline sampled(double sign, bool closed = false, bool valid = true)
{
	Magline line;
	line.init();
	line.numSamples = 3;
	line.valid      = valid;
	line.closed     = closed;
	line.polarity   = sign > 0.0;
	for (uint i = 0; i < 3; ++i)
	{
		line.posdata[i] = Vec3D(r_sol * (1.0 + 0.5 * i), PI / 2, 0.5);
		line.magdata[i] = Vec3D(sign / (1.0 + i), 0.0, 0.0);
	}
	return line;
}

Vec3D vertex(const Magline3D &drawn, uint i)
{
	const auto &v = drawn.vbo_frag_data[i];
	return {v[0], v[1], v[2]};
}

class Magline3D_ : public HeadlessGL {};

}	// namespace

//------------------------------------------------------------------------------------------------------------
// drawing

TEST_F(Magline3D_, ALineIsDrawnThroughItsSamplesScaledToTheDrawing)
{
	const Magline3D drawn(sampled(1.0));
	ASSERT_EQ(drawn.numSamples, 3u);
	ASSERT_EQ(drawn.numVertices, 3u);
	for (uint i = 0; i < 3; ++i)
	{
		const Vec3D expected = drawn.posdata[i].convCoordSpher2Cart() * drawScale;
		const Vec3D got      = vertex(drawn, i);
		for (uint k = 0; k < 3; ++k)
			EXPECT_NEAR(got[k], expected[k], 1E-5)													<< "sample " << i << ", " << k;
	}
}

TEST_F(Magline3D_, ItsColourTellsItsKind)
{
	EXPECT_EQ(Magline3D(sampled(-1.0)).texturePointer, 0u)										<< "B_r < 0 at the lowest sample";
	EXPECT_EQ(Magline3D(sampled(1.0)).texturePointer, 1u)										<< "B_r > 0";
	EXPECT_EQ(Magline3D(sampled(1.0, true)).texturePointer, 2u)									<< "closed";
	EXPECT_EQ(Magline3D(sampled(1.0, false, false)).texturePointer, 3u)							<< "invalid";
}

TEST_F(Magline3D_, ALineIsMadeFromArrays)
{
	const Magline line = sampled(1.0);
	std::vector<Vec3D> mag(line.magdata.begin(), line.magdata.begin() + 3);
	std::vector<Vec3D> pos(line.posdata.begin(), line.posdata.begin() + 3);
	const Magline3D drawn(3, mag.data(), pos.data());
	EXPECT_EQ(drawn.numSamples, 3u);
	EXPECT_EQ(drawn.numVertices, 3u);
	EXPECT_DOUBLE_EQ(drawn.posdata[2][0], 2.0 * r_sol);
	EXPECT_EQ(drawn.texturePointer, 3u)																<< "not valid: the flag is not set by it";
}

TEST_F(Magline3D_, ArraysOfMoreSamplesThanALineHoldsAreRefused)
{
	// DM5: the count was taken as given - 1001 samples copied into room for 1000
	std::vector<Vec3D> mag(maxNumPointsPerMagline + 1, Vec3D(1.0, 0.0, 0.0));
	std::vector<Vec3D> pos(maxNumPointsPerMagline + 1, Vec3D(r_sol, PI / 2, 0.5));
	std::unique_ptr<Magline3D> drawn;
	const std::string out = quietly([&] {
		drawn = std::make_unique<Magline3D>(maxNumPointsPerMagline + 1, mag.data(), pos.data());
	});
	EXPECT_EQ(drawn->numSamples, 0u);
	EXPECT_EQ(drawn->numVertices, 0u);
	EXPECT_FALSE(out.empty())																		<< "reported";
}

TEST_F(Magline3D_, CopiesAndAssignmentsCarryTheSamplesAndTheDrawing)
{
	const Magline3D drawn(sampled(-1.0));
	const Magline3D copy(drawn);
	Magline3D assigned;
	assigned = drawn;
	for (const Magline3D *other : {&copy, static_cast<const Magline3D *>(&assigned)})
	{
		EXPECT_EQ(other->numSamples, 3u);
		EXPECT_EQ(other->numVertices, 3u);
		EXPECT_EQ(other->texturePointer, 0u);
		EXPECT_DOUBLE_EQ(other->posdata[1][0], 1.5 * r_sol);
	}
}

TEST_F(Magline3D_, ANewLineHasNothingToDraw)
{
	const Magline3D drawn;
	EXPECT_EQ(drawn.numSamples, 0u);
	EXPECT_EQ(drawn.numVertices, 0u);
}

TEST_F(Magline3D_, TheContainerHoldsTheFourColoursInTheKindsOrder)
{
	Magline::initStaticMembers();
	Magline3D::initStaticMembers();
	EXPECT_EQ(Magline3D::textureContainer.numOccupiedSlots, 4u);
}

//------------------------------------------------------------------------------------------------------------
// tracing

TEST_F(Magline3D_, ATracedLineIsDrawn)
{
	static SphericalGrid grid;
	ASSERT_TRUE(grid.init(false, 14.5 / 15.0, -14.5 / 15.0, r_sol, 2.5 * r_sol, 5, 1.0));
	for (uint ind = 0; ind < grid.numGridPoints; ++ind)
	{
		const double r = grid.pos[ind][0];
		grid.B[ind]    = Vec3D(1.0 / (r * r), 0.0, 0.0);
	}
	Magline3D drawn;
	unsigned char code = 255;
	quietly([&] { code = drawn.createMaglineThroughPos(grid, Vec3D(0.5 * (grid.lowerR + grid.upperR), PI / 2, 1.0)); });
	EXPECT_EQ(code, 0u);
	EXPECT_TRUE(drawn.valid);
	EXPECT_EQ(drawn.numVertices, drawn.numSamples)													<< "a vertex a sample";
	EXPECT_EQ(drawn.texturePointer, 1u);
}

TEST_F(Magline3D_, ATracedLineIsTracedAsAMaglineIsQuietly)
{
	// DM1: it passed (true, false) - against (debug, epsMin, epsMax) the debug print on and epsMin 0, so the step never
	// grew: 671 samples for this radial line, not 29, and a line printed for every trace
	static SphericalGrid grid;
	ASSERT_TRUE(grid.init(false, 14.5 / 15.0, -14.5 / 15.0, r_sol, 2.5 * r_sol, 5, 1.0));
	for (uint ind = 0; ind < grid.numGridPoints; ++ind)
	{
		const double r = grid.pos[ind][0];
		grid.B[ind]    = Vec3D(1.0 / (r * r), 0.0, 0.0);
	}
	const Vec3D start(0.5 * (grid.lowerR + grid.upperR), PI / 2, 1.0);
	Magline plain;
	quietly([&] { plain.createMaglineThroughPos(grid, start, false); });
	Magline3D drawn;
	const std::string out = quietly([&] { drawn.createMaglineThroughPos(grid, start); });
	EXPECT_EQ(drawn.numSamples, plain.numSamples);
	EXPECT_EQ(out.find("createMagline through pos"), std::string::npos)							<< out;
}

//------------------------------------------------------------------------------------------------------------
// the contract

static_assert(std::is_copy_constructible_v<Magline3D> && std::is_copy_assignable_v<Magline3D>, "copied, the strip rebuilt");
static_assert(!std::is_convertible_v<Magline, Magline3D>, "explicit: a Magline is drawn on purpose");
static_assert(std::has_virtual_destructor_v<Magline3D>, "deleted through its bases");
