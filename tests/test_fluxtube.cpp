// Fluxtube: a tube of magnetic field lines - triangulated where it crosses each shell of a grid, its area and flux
// there, drawn as wires and lines. Parked (made only by VisMagfield, which nothing makes); refactored at the gate.
// Characterization first, against the code as it was (refactor/units/src/fluxtube/plan.md). It draws GL objects: the
// tests run in a headless GL context. The field is radial, B_r = (r_sol / r)^2: the flux through the tube is the same
// at every shell and its area grows as r^2.

#include "tests/support/headlessGL.h"	// first: GLEW before GL

#include <gtest/gtest.h>

#include "src/fluxtube.h"
#include "src/DMagline.h"
#include "engine/hcConstants.h"

#include <array>
#include <chrono>
#include <functional>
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

class Fluxtube_ : public HeadlessGL
{
protected:
	static constexpr uint numLines = 6;
	SphericalGrid grid;
	std::vector<Magline> lines;
	std::vector<Vec3D *> pos, mag;
	std::vector<uint> samples;

	void SetUp() override
	{
		HeadlessGL::SetUp();
		Magline::initStaticMembers();
		Magline3D::initStaticMembers();
		ASSERT_TRUE(grid.init(true, 14.5 / 15.0, -14.5 / 15.0, r_sol, 2.5 * r_sol, 5, 1.0));
		for (uint i = 0; i < grid.numGridPoints; ++i)
		{
			const hcFloat r = grid.pos[i][0];
			grid.B[i]       = Vec3D(r_sol * r_sol / (r * r), 0.0, 0.0);
		}
		// six lines around (theta, phi) = (1.5, 1.0), traced through 1.5 r_sol
		const std::array<hcFloat, numLines> theta = {1.4, 1.5, 1.6, 1.45, 1.55, 1.5};
		const std::array<hcFloat, numLines> phi   = {1.0, 1.0, 1.0, 1.1, 1.1, 0.9};
		lines.resize(numLines);
		for (uint i = 0; i < numLines; ++i)
		{
			quietly([&] { lines[i].createMaglineThroughPos(grid, Vec3D(1.5 * r_sol, theta[i], phi[i]), false); });
			pos.push_back(lines[i].posdata.data());
			mag.push_back(lines[i].magdata.data());
			samples.push_back(lines[i].numSamples);
		}
	}

	hcFloat shell(uint i) const { return grid.getPos(grid.getIndex(i, 0, 0), false)[0]; }

	// a line ending at its last sample below r: it crosses no shell above
	void cut(uint line, hcFloat r)
	{
		uint n = 0;
		while (n < lines[line].numSamples && lines[line].posdata[n][0] < r)
			++n;
		lines[line].numSamples = n;
		samples[line]          = n;
	}

	static uint fragments(Fluxtube &tube)
	{
		uint n = 0;
		for (uint i = 0; i <= tube.lastOccSlot(); ++i)
			n += tube.isOccupied(i) ? 1u : 0u;
		return n;
	}
};

}	// namespace

TEST_F(Fluxtube_, AnEmptyTubeHasTheGridsShellsAndNoLines)
{
	std::unique_ptr<Fluxtube> tube;
	quietly([&] { tube = std::make_unique<Fluxtube>(grid); });
	EXPECT_EQ(tube->numHeightLevels, grid.numR);
	EXPECT_EQ(tube->numMaglines, 0u);
	for (uint i = 0; i < grid.numR; ++i)
		EXPECT_FALSE(tube->triangulationsValid[i])													<< i;
	EXPECT_EQ(fragments(*tube), 0u);
}

TEST_F(Fluxtube_, ATubeOfLinesIsTriangulatedAtEachShell)
{
	std::unique_ptr<Fluxtube> tube;
	quietly([&] { tube = std::make_unique<Fluxtube>(pos.data(), mag.data(), samples.data(), numLines, grid, 0, grid.numR); });
	EXPECT_EQ(tube->numMaglines, numLines);
	for (uint i = 0; i < grid.numR; ++i)
	{
		EXPECT_TRUE(tube->triangulationsValid[i])													<< i;
		EXPECT_EQ(tube->triangulations[i]->vertices.numOccupiedSlots, 5u)							<< "six points, five triangles";
	}
}

TEST_F(Fluxtube_, ALineThatDoesNotReachAShellIsLeftOutThere)
{
	// FT9: getValuesAtHeight's failure was not asked - a line not crossing a shell was a point at the origin there; the
	// top shell, which no traced line crossed before ML10, was six points at the origin, one triangle
	cut(5, 1.6 * r_sol);
	std::unique_ptr<Fluxtube> tube;
	quietly([&] { tube = std::make_unique<Fluxtube>(pos.data(), mag.data(), samples.data(), numLines, grid, 0, grid.numR); });
	for (uint i = 0; i < grid.numR; ++i)
	{
		const hcSetStorage<DelPoint> &points = tube->delPointStorage[i];
		EXPECT_EQ(points.numOccupiedSlots, shell(i) < 1.6 * r_sol ? numLines : numLines - 1)		<< i;
		for (uint j = 0; j <= points.lastOccSlot; ++j)
			if (points.isSlotOccupied(j))
			{
				EXPECT_NEAR(points[j].coordsSpher[0] / shell(i), 1.0, 1E-5)							<< i << ": on its shell";
			}
	}
}

TEST_F(Fluxtube_, AShellOfFewerThanThreePointsIsNotTriangulated)
{
	for (uint line = 0; line < 4; ++line)
		cut(line, 1.6 * r_sol);
	std::unique_ptr<Fluxtube> tube;
	const std::string out = quietly([&] { tube = std::make_unique<Fluxtube>(pos.data(), mag.data(), samples.data(), numLines, grid, 0, grid.numR); });
	for (uint i = 0; i < grid.numR; ++i)
		EXPECT_EQ(tube->triangulationsValid[i], shell(i) < 1.6 * r_sol)								<< i;
	EXPECT_NE(out.find("fewer than 3"), std::string::npos)										<< out.substr(0, 300);
}

TEST_F(Fluxtube_, ItIsDrawnAsAWireAShellAndItsLines)
{
	std::unique_ptr<Fluxtube> tube;
	quietly([&] { tube = std::make_unique<Fluxtube>(pos.data(), mag.data(), samples.data(), numLines, grid, 0, grid.numR); });
	EXPECT_EQ(fragments(*tube), grid.numR + numLines);
	uint drawnLines = 0;
	for (uint i = 0; i <= tube->lastOccSlot(); ++i)
		if (tube->isOccupied(i))
			drawnLines += dynamic_cast<Magline3D *>(&tube->fragmentAt(i)) != nullptr ? 1u : 0u;
	EXPECT_EQ(drawnLines, numLines);
}

TEST_F(Fluxtube_, ARadialTubesFluxIsTheSameAtEachShellAndItsAreaGrowsAsRSquared)
{
	std::unique_ptr<Fluxtube> tube;
	quietly([&] { tube = std::make_unique<Fluxtube>(pos.data(), mag.data(), samples.data(), numLines, grid, 0, grid.numR); });
	quietly([&] { tube->determineCharaceristics(); });
	const hcFloat area0 = tube->area[0], flux0 = tube->flux[0];
	ASSERT_GT(area0, 0.0);
	EXPECT_NEAR(flux0 / area0, 1.0, 0.01)															<< "B_r = 1 at r_sol";
	for (uint i = 1; i < grid.numR; ++i)
	{
		const hcFloat r = shell(i) / r_sol;
		EXPECT_NEAR(tube->area[i] / area0, r * r, 0.01 * r * r)									<< i;
		EXPECT_NEAR(tube->flux[i] / flux0, 1.0, 0.06)												<< i;
	}
}

TEST_F(Fluxtube_, ATubeRetriangulatedLeavesNoShellsBehind)
{
	// FT3: initFromContainer allocated the shells' areas, fluxes, point storages and triangulations again over those
	// init() had made, which leaked (LeakSanitizer)
	std::unique_ptr<Fluxtube> tube;
	quietly([&] { tube = std::make_unique<Fluxtube>(grid); });
	for (uint i = 0; i < numLines; ++i)
		tube->appendMagline(*new Magline3D(lines[i]));
	quietly([&] { tube->initFromContainer(0, grid.numR); });
	EXPECT_EQ(tube->numMaglines, numLines);
	for (uint i = 0; i + 1 < grid.numR; ++i)
		EXPECT_TRUE(tube->triangulationsValid[i])													<< i;
}

TEST_F(Fluxtube_, ShellsPastTheGridsAreReportedNotTriangulated)
{
	// FT2: the upper shell was taken as given - VisMagfield asks for 50, written past the arrays of the grid's 5
	std::unique_ptr<Fluxtube> tube;
	quietly([&] { tube = std::make_unique<Fluxtube>(grid); });
	for (uint i = 0; i < numLines; ++i)
		tube->appendMagline(*new Magline3D(lines[i]));
	const std::string out = quietly([&] { tube->initFromContainer(0, 50); });
	EXPECT_NE(out.find("shells"), std::string::npos)												<< out.substr(0, 300);
	for (uint i = 0; i + 1 < grid.numR; ++i)
		EXPECT_TRUE(tube->triangulationsValid[i])													<< i;
}

TEST_F(Fluxtube_, ARedrawnTubeKeepsItsLines)
{
	// FT1: create3DObjects handed the tube's own lines to the drawing, which destroys its fragments when drawn again -
	// VisMagfield's sequence (lines appended, drawn, retriangulated and drawn again) read them freed (ASan)
	std::unique_ptr<Fluxtube> tube;
	quietly([&] { tube = std::make_unique<Fluxtube>(grid); });
	for (uint i = 0; i < numLines; ++i)
		tube->appendMagline(*new Magline3D(lines[i]));
	quietly([&] { tube->create3DObjects(TEX_NONE, PRIM_WIRE, MAGLINE_DRAW); });
	quietly([&] { tube->initFromContainer(0, grid.numR); });
	quietly([&] { tube->create3DObjects(TEX_NONE, PRIM_WIRE, MAGLINE_DRAW); });
	uint line = 0;
	for (uint j = 0; j < tube->numMaxMaglines; ++j)
		if (tube->maglineContainer.occupied[j])
		{
			EXPECT_EQ(tube->maglineContainer.elements[j]->numSamples, lines[line++].numSamples);
		}
	EXPECT_EQ(fragments(*tube), grid.numR + numLines);
}

TEST_F(Fluxtube_, APointIsTestedByALineTracedAsAMaglineIsQuietly)
{
	// FT4: it traced with (grid, point, true, false) - against (debug, epsMin, epsMax) the debug print on and epsMin 0
	std::unique_ptr<Fluxtube> tube;
	quietly([&] { tube = std::make_unique<Fluxtube>(pos.data(), mag.data(), samples.data(), numLines, grid, 0, grid.numR); });
	const std::string out = quietly([&] { (void)tube->isPointInsideFluxtube(Vec3D(1.5 * r_sol, 1.5, 1.0)); });
	EXPECT_EQ(out.find("createMagline through pos"), std::string::npos)							<< out.substr(0, 300);
}

TEST_F(Fluxtube_, ALineIsMeasuredAgainstATubeOfOneLine)
{
	// FT5: with one line in the tube the second-nearest stayed null and was read when the nearest's test failed
	std::unique_ptr<Fluxtube> tube;
	quietly([&] { tube = std::make_unique<Fluxtube>(grid); });
	tube->appendMagline(*new Magline3D(lines[0]));
	bool inside = true;
	quietly([&] { inside = tube->isMaglinePartOfFluxtube(lines[1]); });
	EXPECT_FALSE(inside)																			<< "radial: as far apart at both ends";
}

TEST_F(Fluxtube_, ARefinedShellKeepsItsPointsAndNoRejectedLine)
{
	// FT6: the subdivision's points went to shell 0's storage whatever the shell, and every line traced through one
	// and rejected leaked (LeakSanitizer)
	std::unique_ptr<Fluxtube> tube;
	quietly([&] { tube = std::make_unique<Fluxtube>(pos.data(), mag.data(), samples.data(), numLines, grid, 0, grid.numR); });
	const uint before2 = tube->delPointStorage[2].numOccupiedSlots;
	bool refined = false;
	quietly([&] { refined = tube->refineTriangulationLevel(2, 0.001f, 20); });
	ASSERT_TRUE(refined);
	EXPECT_GT(tube->delPointStorage[2].numOccupiedSlots, before2)									<< "the subdivision's points, its own";
}

TEST_F(Fluxtube_, ATubeExpandsWithoutReadingTrianglesItReplaced)
{
	// FT10: it walked a copy of the top shell's boundary triangles while each line it added retriangulated the shell
	// and freed some of them (ASan: heap-use-after-free)
	std::unique_ptr<Fluxtube> tube;
	quietly([&] { tube = std::make_unique<Fluxtube>(pos.data(), mag.data(), samples.data(), numLines, grid, 0, grid.numR); });
	bool expanded = false;
	quietly([&] { expanded = tube->expandFluxtube(); });
	EXPECT_GE(tube->numMaglines, numLines);
	// it adds points outside the top shell's hull, which the triangulation cannot link (BUGS.md, open): false exactly
	// when that broke the top shell
	EXPECT_EQ(expanded, tube->triangulationsValid[grid.numR - 1]);
}

TEST_F(Fluxtube_, AnEdgesTestTracesWithoutLeaking)
{
	// FT8: edgeInsideFT traced a line through the edge's middle into a new Magline3D it never freed (LeakSanitizer);
	// it decides nothing yet - false
	std::unique_ptr<Fluxtube> tube;
	quietly([&] { tube = std::make_unique<Fluxtube>(pos.data(), mag.data(), samples.data(), numLines, grid, 0, grid.numR); });
	const hcSetStorage<DelPoint> &points = tube->delPointStorage[0];
	bool inside = true;
	quietly([&] { inside = tube->edgeInsideFT(points[0], points[1]); });
	EXPECT_FALSE(inside);
}

TEST_F(Fluxtube_, SeveralThreadsFindTheTubesTrianglesWithoutWaitingASecond)
{
	// FT7: its threads shared volatile flags without atomics, the dispatcher spun, a failed thread ended the program
	// and the end was polled with sleep(1); now NUMTHREADS - 1 threads and the caller take shells in turn
	std::unique_ptr<Fluxtube> tube;
	quietly([&] { tube = std::make_unique<Fluxtube>(pos.data(), mag.data(), samples.data(), numLines, grid, 0, grid.numR); });
	const auto flags = [&]
	{
		std::vector<bool> part;
		for (uint i = 0; i < grid.numR; ++i)
			for (uint j = 0; j <= tube->triangulations[i]->vertices.lastOccSlot; ++j)
			{
				if (tube->triangulations[i]->vertices.occupied[j])
					part.push_back(static_cast<DelVertPayloadMag *>(tube->triangulations[i]->vertices.elements[j]->payload.get())->isPartOfFluxube);
			}
		return part;
	};
	quietly([&] { tube->determinePartsOfFluxtube(); });
	const std::vector<bool> single = flags();
	const auto start = std::chrono::steady_clock::now();
	quietly([&] { tube->determinePartsOfFluxtube_inParallel(4); });
	const double seconds = std::chrono::duration<double>(std::chrono::steady_clock::now() - start).count();
	EXPECT_EQ(flags(), single);
#if !defined(__SANITIZE_ADDRESS__)
	EXPECT_LT(seconds, 0.9);
#endif
}

//------------------------------------------------------------------------------------------------------------
// the contract after the refactoring (pass F)

static_assert(!std::is_copy_constructible_v<Fluxtube> && !std::is_copy_assignable_v<Fluxtube>,
			  "not copied: its counts are references into its own container");
static_assert(!std::is_move_constructible_v<Fluxtube>, "nor moved: hcDObjectND has no moves");
static_assert(!std::is_convertible_v<SphericalGrid &, Fluxtube>, "explicit: a grid is no tube");
static_assert(std::has_virtual_destructor_v<Fluxtube>, "deleted through hcDObject3D by a scene's holder");
