// DPFSSsolution and DGrid: a PFSS solution drawn around the sun - the grid's slices and the two visualization maps
// hung on the sun as parts, the photosphere as its texture. Characterization first, against the code as it was
// (refactor/units/src/DPFSSsolution/plan.md). Loading needs a GL context (HeadlessGL) and CR 2066's solution in
// ../data/, and does not run under the sanitizers: SynopticInfo's new/delete mismatch and textureContainer's
// sphericalPadding stop it first (refactor/BUGS.md, their units).

#include "tests/support/headlessGL.h"	// first: GLEW before GL

#include <gtest/gtest.h>

#include "src/DPFSSsolution.h"
#include "engine/hcConstants.h"
#include "engine/hcProgress.h"
#include "engine/hcSSObjects.h"
#include "engine/math/hcVec.h"

#include <filesystem>
#include <string>
#include <type_traits>
#include <unistd.h>

extern std::string dirData;

namespace {

#if defined(__SANITIZE_ADDRESS__)
constexpr bool sanitized = true;
#else
constexpr bool sanitized = false;
#endif

const std::string dir2066	= "../data/PFSS/output/2066/";
const std::string stem2066	= "2066_MDI_Kiel_PFSS2.50_GridSph_35x87x175";
const std::string cfg2066	= dir2066 + stem2066 + "_config.cfg";

Vec3D positionOf(const hcDFragmentND<3, 9> &frag, uint i)
{
	return Vec3D(frag.vbo_frag_data[i][0], frag.vbo_frag_data[i][1], frag.vbo_frag_data[i][2]);
}

// where DGrid draws a grid point: its position in Cartesian coordinates, in drawing units, as the vertex's floats
Vec3D drawn(const SphericalGrid &grid, uint ind)
{
	Vec3D pos = grid.getPos(ind, false).convCoordSpher2Cart();
	pos.scale(drawScale);
	return Vec3D(static_cast<float>(pos[0]), static_cast<float>(pos[1]), static_cast<float>(pos[2]));
}

// the sun as HelioMagfield makes it: a planet with its model, the surface the solution's texture goes on, in slot 0
hcPlanet theSun()
{
	return hcPlanet(hcOrbit(), 1.989e30, r_sol, hcObliquity(), "Sun");
}

bool same(const Vec3D &a, const Vec3D &b)
{
	return a[0] == b[0] && a[1] == b[1] && a[2] == b[2];
}

// a small solution with a radial field, B_r = (r_sol / r)^2: nothing to solve. Elliptical by a hair: written when the
// field lines downcast every grid to EllipticalGrid, which UBSan stopped for a spherical one (magline's ML1, fixed)
void radial(PFSSsolution &solution, hcFloat ell = 1.000001)
{
	ASSERT_TRUE(solution.solver.init(true, 14.5 / 15.0, 2.5 * r_sol, 15, ell));
	SphericalGrid &grid = *solution.solver.grid;
	solution.info = PFSSsolutionInfo(SynopticInfo(ORIGIN_WSO, 14.5 / 15.0, 2100), sizeof(hcFloat), MODEL_PFSS, METH_NUMERIC,
									 GROUP_KIEL, 2.5 * r_sol, ell, 0, grid.numR, grid.numTheta, grid.numPhi);
	for (uint i = 0; i < grid.numGridPoints; ++i)
	{
		const hcFloat r = grid.pos[i][0];
		grid.B[i] = Vec3D(r_sol * r_sol / (r * r), 0.0, 0.0);
	}
	solution.solver.solutionComputed = true;
}

class DPFSSsolution_ : public HeadlessGL
{
protected:
	std::filesystem::path dir;

	void SetUp() override
	{
		HeadlessGL::SetUp();
		dir = std::filesystem::temp_directory_path()
			/ ("DPFSSsolution-" + std::to_string(getpid()) + "-"
			   + ::testing::UnitTest::GetInstance()->current_test_info()->name());
		std::filesystem::create_directories(dir);
	}
	void TearDown() override { std::filesystem::remove_all(dir); }

};

// GTEST_SKIP() returns from the function it is written in: a helper's skip let the test run on without its data
#define NEEDS_DATA()																								\
	if (!std::filesystem::exists(cfg2066))																			\
		GTEST_SKIP() << "no CR 2066 solution in ../data/PFSS/output/2066"

#define SKIP_IF_SANITIZED_LOAD()																					\
	if (sanitized)																									\
		GTEST_SKIP() << "a load stops in hcTextureStruct::sphericalPadding (refactor/BUGS.md; SynopticInfo::importBinary's half fixed, SP1)"

}	// namespace

//------------------------------------------------------------------------------------------------------------
// DGrid: a slice of the solver's grid as a point cloud

TEST_F(DPFSSsolution_, TheSphericalSliceIsAShellsPoints)
{
	LaplaceSolver solver;
	ASSERT_TRUE(solver.init(true, 14.5 / 15.0, 2.5 * r_sol, 15, 1.0));
	const SphericalGrid &grid = *solver.grid;
	DGrid dgrid(solver);
	EXPECT_FALSE(dgrid.isVisible())																	<< "made invisible";

	dgrid.init(false, 2);
	EXPECT_FALSE(dgrid.getRadial());
	EXPECT_EQ(dgrid.getSlice(), 2u);
	ASSERT_TRUE(dgrid.isSlotOccupied(0));
	ASSERT_EQ(dgrid.lastOccSlot(), 0u)																<< "one fragment";
	const hcDFragmentND<3, 9> &frag = dgrid.elementAt(0);
	ASSERT_EQ(frag.numVertices, grid.numTheta * grid.numPhi);
	for (uint j = 0; j < grid.numTheta; ++j)
		for (uint k = 0; k < grid.numPhi; ++k)
			ASSERT_TRUE(same(positionOf(frag, j * grid.numPhi + k), drawn(grid, grid.getIndex(2, j, k))))	<< j << " " << k;
}

TEST_F(DPFSSsolution_, TheRadialSliceIsALongitudesPoints)
{
	LaplaceSolver solver;
	ASSERT_TRUE(solver.init(true, 14.5 / 15.0, 2.5 * r_sol, 15, 1.0));
	const SphericalGrid &grid = *solver.grid;
	DGrid dgrid(solver);
	dgrid.init(true, 3);
	EXPECT_TRUE(dgrid.getRadial());
	EXPECT_EQ(dgrid.getSlice(), 3u);
	const hcDFragmentND<3, 9> &frag = dgrid.elementAt(0);
	ASSERT_EQ(frag.numVertices, grid.numR * grid.numTheta);
	for (uint i = 0; i < grid.numR; ++i)
		for (uint j = 0; j < grid.numTheta; ++j)
			ASSERT_TRUE(same(positionOf(frag, i * grid.numTheta + j), drawn(grid, grid.getIndex(i, j, 3))))	<< i << " " << j;
}

TEST_F(DPFSSsolution_, ASlicesVisibilityGoesToItsFragment)
{
	LaplaceSolver solver;
	ASSERT_TRUE(solver.init(true, 14.5 / 15.0, 2.5 * r_sol, 15, 1.0));
	DGrid dgrid(solver);
	dgrid.init(false, 0);
	dgrid.setVisibility(true);
	EXPECT_TRUE(dgrid.isVisible());
	EXPECT_TRUE(dgrid.elementAt(0).drawOptions.visible);
	dgrid.init(true, 1);
	EXPECT_TRUE(dgrid.elementAt(0).drawOptions.visible)											<< "a new slice keeps it";
	dgrid.setVisibility(false);
	EXPECT_FALSE(dgrid.elementAt(0).drawOptions.visible);
}

TEST_F(DPFSSsolution_, ANewSliceKeepsTheGridsVisibility)
{
	// DP7: create3Dobject read the visibility after hcDObject3D::init() had reset it to true - every new slice was
	// visible, whatever the grid had been
	LaplaceSolver solver;
	ASSERT_TRUE(solver.init(true, 14.5 / 15.0, 2.5 * r_sol, 15, 1.0));
	DGrid dgrid(solver);
	dgrid.init(false, 1);
	EXPECT_FALSE(dgrid.isVisible())																	<< "made invisible, sliced invisible";
	EXPECT_FALSE(dgrid.elementAt(0).drawOptions.visible);
	dgrid.setVisibility(true);
	dgrid.init(true, 2);
	EXPECT_TRUE(dgrid.isVisible());
	EXPECT_TRUE(dgrid.elementAt(0).drawOptions.visible);
	dgrid.setVisibility(false);
	dgrid.set(false, 3);
	EXPECT_FALSE(dgrid.isVisible());
	EXPECT_FALSE(dgrid.elementAt(0).drawOptions.visible);
}

TEST_F(DPFSSsolution_, SetMakesTheSliceAnewOnlyWhenItChanges)
{
	LaplaceSolver solver;
	ASSERT_TRUE(solver.init(true, 14.5 / 15.0, 2.5 * r_sol, 15, 1.0));
	DGrid dgrid(solver);
	dgrid.init(false, 1);
	const hcDFragmentND<3, 9> *before = &dgrid.elementAt(0);
	dgrid.set(false, 1);
	EXPECT_EQ(&dgrid.elementAt(0), before)															<< "the same slice: kept";
	dgrid.set(true, 1);
	EXPECT_TRUE(dgrid.getRadial());
	EXPECT_EQ(dgrid.elementAt(0).numVertices, solver.grid->numR * solver.grid->numTheta)		<< "made anew";
}

TEST_F(DPFSSsolution_, ARadialSliceOutOfRangeIsReportedAndSliceZeroDrawn)
{
	LaplaceSolver solver;
	ASSERT_TRUE(solver.init(true, 14.5 / 15.0, 2.5 * r_sol, 15, 1.0));
	const SphericalGrid &grid = *solver.grid;
	DGrid dgrid(solver);
	testing::internal::CaptureStderr();
	dgrid.init(true, grid.numPhi + 3);
	const std::string err = testing::internal::GetCapturedStderr();
	EXPECT_NE(err.find("slice >= numPhi"), std::string::npos)										<< err;
	EXPECT_EQ(dgrid.getSlice(), grid.numPhi + 3)													<< "the slice asked for is kept";
	const hcDFragmentND<3, 9> &frag = dgrid.elementAt(0);
	EXPECT_TRUE(same(positionOf(frag, grid.numTheta + 1), drawn(grid, grid.getIndex(1, 1, 0))))	<< "slice 0's points";
}

TEST_F(DPFSSsolution_, ASphericalSliceOutOfRangeIsReportedAndShellZeroDrawn)
{
	// DP3: the fallback to shell 0 was overwritten the next line - getIndex reported every point and returned an index
	// in another shell and latitude, past the grid's end for the last points (drawn at the origin)
	LaplaceSolver solver;
	ASSERT_TRUE(solver.init(true, 14.5 / 15.0, 2.5 * r_sol, 15, 1.0));
	const SphericalGrid &grid = *solver.grid;
	DGrid dgrid(solver);
	testing::internal::CaptureStdout();
	testing::internal::CaptureStderr();
	dgrid.init(false, grid.numR + 3);
	const std::string out = testing::internal::GetCapturedStdout();
	const std::string err = testing::internal::GetCapturedStderr();
	EXPECT_NE(err.find("slice >= numR"), std::string::npos)										<< err;
	EXPECT_EQ(out.find("getIndex out of bounds"), std::string::npos)								<< "no point outside the grid";
	EXPECT_EQ(err.find("out of bounds"), std::string::npos)										<< err;
	EXPECT_EQ(dgrid.getSlice(), grid.numR + 3)														<< "the slice asked for is kept";
	const hcDFragmentND<3, 9> &frag = dgrid.elementAt(0);
	ASSERT_EQ(frag.numVertices, grid.numTheta * grid.numPhi);
	for (uint j = 0; j < grid.numTheta; ++j)
		for (uint k = 0; k < grid.numPhi; ++k)
			ASSERT_TRUE(same(positionOf(frag, j * grid.numPhi + k), drawn(grid, grid.getIndex(0, j, k))))	<< j << " " << k;
}

//------------------------------------------------------------------------------------------------------------
// DPFSSsolution: made, loaded, shown

TEST_F(DPFSSsolution_, ADefaultSolutionHasItsDrawablesButNoTexture)
{
	hcPlanet sun;
	const uint parts = sun.compoundFragments.numOccupiedSlots;
	DPFSSsolution solution(sun);
	EXPECT_NE(solution.dGrid, nullptr);
	EXPECT_NE(solution.invMap, nullptr);
	EXPECT_NE(solution.forwMap, nullptr);
	EXPECT_EQ(solution.sunTexPtr, -1);
	EXPECT_FALSE(solution.solutionComputed());
	EXPECT_EQ(solution.solver.grid, nullptr);
	EXPECT_EQ(sun.compoundFragments.numOccupiedSlots, parts)										<< "nothing on the sun yet";
	EXPECT_FALSE(solution.dGrid->isVisible());
}

TEST_F(DPFSSsolution_, CR2066LoadsWithItsMapsOnTheSunAndThePhotosphereAsItsTexture)
{
	NEEDS_DATA();
	SKIP_IF_SANITIZED_LOAD();
	hcPlanet sun;
	const uint parts	= sun.compoundFragments.numOccupiedSlots;
	const uint textures	= sun.texContainer.numOccupiedSlots;
	DPFSSsolution solution(sun);
	testing::internal::CaptureStdout();
	testing::internal::CaptureStderr();
	const bool loaded = solution.loadPrecomputed(cfg2066, "../data/PFSS/");
	const std::string out = testing::internal::GetCapturedStdout();
	testing::internal::GetCapturedStderr();
	ASSERT_TRUE(loaded);

	EXPECT_TRUE(solution.solutionComputed());
	EXPECT_EQ(solution.info.CRnum, 2066u);
	const SphericalGrid &grid = *solution.solver.grid;
	EXPECT_EQ(grid.numR, 35u);
	EXPECT_EQ(grid.numTheta, 87u);
	EXPECT_EQ(grid.numPhi, 175u);

	EXPECT_EQ(solution.invMap->getNumTheta(), 15u)													<< "the maps from their files";
	EXPECT_EQ(solution.invMap->getNumPhi(), 30u);
	EXPECT_EQ(solution.forwMap->getNumTheta(), 15u);
	EXPECT_EQ(solution.forwMap->getNumPhi(), 30u);
	EXPECT_NEAR(solution.invMap->getHeight(), grid.upperR, 64.0)									<< "the source surface";
	EXPECT_NEAR(solution.forwMap->getHeight(), grid.lowerR, 64.0)									<< "the photosphere";

	EXPECT_EQ(sun.compoundFragments.numOccupiedSlots, parts + 3)									<< "the grid and the two maps";
	EXPECT_FALSE(solution.dGrid->getRadial())														<< "shell 0";
	EXPECT_EQ(solution.dGrid->getSlice(), 0u);
	EXPECT_EQ(solution.dGrid->elementAt(0).numVertices, 87u * 175u);

	ASSERT_NE(solution.sunTexPtr, -1);
	EXPECT_EQ(sun.texContainer.numOccupiedSlots, textures + 1)										<< "the photosphere";
	EXPECT_TRUE(sun.texContainer.isSlotOccupied(static_cast<uint>(solution.sunTexPtr)));
	EXPECT_NE(out.find("the photosphere is the sun's texture " + std::to_string(solution.sunTexPtr)), std::string::npos) << out;
}

TEST_F(DPFSSsolution_, ASecondLoadLoadsAgainAndLeavesOneOfEachOnTheSun)
{
	// DP6: initDrawables destroyed the parts the sun held and nulled them, then sliced the grid - a crash (exit 139)
	NEEDS_DATA();
	SKIP_IF_SANITIZED_LOAD();
	hcPlanet sun;
	const uint parts	= sun.compoundFragments.numOccupiedSlots;
	const uint textures	= sun.texContainer.numOccupiedSlots;
	DPFSSsolution solution(sun);
	testing::internal::CaptureStdout();
	testing::internal::CaptureStderr();
	const bool first	= solution.loadPrecomputed(cfg2066, "../data/PFSS/");
	const bool second	= solution.loadPrecomputed(cfg2066, "../data/PFSS/");
	testing::internal::GetCapturedStdout();
	testing::internal::GetCapturedStderr();
	EXPECT_TRUE(first);
	EXPECT_TRUE(second);
	ASSERT_NE(solution.dGrid, nullptr);
	ASSERT_NE(solution.invMap, nullptr);
	ASSERT_NE(solution.forwMap, nullptr);
	EXPECT_EQ(sun.compoundFragments.numOccupiedSlots, parts + 3)									<< "the grid and the two maps, once";
	EXPECT_EQ(sun.texContainer.numOccupiedSlots, textures + 1)										<< "the photosphere, once";
	EXPECT_EQ(solution.dGrid->elementAt(0).numVertices, 87u * 175u);
	EXPECT_EQ(solution.invMap->getNumTheta(), 15u);
}

TEST_F(DPFSSsolution_, AMissingConfigurationDoesNotLoad)
{
	hcPlanet sun;
	const uint parts = sun.compoundFragments.numOccupiedSlots;
	DPFSSsolution solution(sun);
	testing::internal::CaptureStdout();
	testing::internal::CaptureStderr();
	const bool loaded = solution.loadPrecomputed((dir / "none_config.cfg").string(), dir.string());
	testing::internal::GetCapturedStdout();
	testing::internal::GetCapturedStderr();
	EXPECT_FALSE(loaded);
	EXPECT_FALSE(solution.solutionComputed());
	EXPECT_EQ(solution.sunTexPtr, -1);
	EXPECT_EQ(sun.compoundFragments.numOccupiedSlots, parts);
}

TEST_F(DPFSSsolution_, ShownTheSunWearsThePhotosphereAndHiddenItsDefaultTexture)
{
	NEEDS_DATA();
	SKIP_IF_SANITIZED_LOAD();
	hcPlanet sun = theSun();
	DPFSSsolution solution(sun);
	testing::internal::CaptureStdout();
	testing::internal::CaptureStderr();
	ASSERT_TRUE(solution.loadPrecomputed(cfg2066, "../data/PFSS/"));
	testing::internal::GetCapturedStdout();
	testing::internal::GetCapturedStderr();
	ASSERT_TRUE(sun.compoundFragments.isSlotOccupied(hcSSobject::modelSlot));
	const hcDFragmentND<3, 9> &surface = sun.compoundFragments[0].object->fragmentAt(0);

	solution.setVisibility(true);
	EXPECT_TRUE(solution.dGrid->isVisible());
	EXPECT_TRUE(solution.invMap->visible);
	EXPECT_TRUE(solution.forwMap->visible);
	EXPECT_EQ(surface.texturePointer, static_cast<uint>(solution.sunTexPtr));
	EXPECT_TRUE(surface.drawOptions.monoColorTexture);
	EXPECT_TRUE(surface.drawOptions.useTexColor);
	EXPECT_TRUE(surface.drawOptions.computeLighting);

	solution.setVisibility(false);
	EXPECT_FALSE(solution.dGrid->isVisible());
	EXPECT_FALSE(solution.invMap->visible);
	EXPECT_FALSE(solution.forwMap->visible);
	EXPECT_EQ(surface.texturePointer, 0u);
}

TEST_F(DPFSSsolution_, ShownWithoutATextureTheSunWearsItsDefaultOne)
{
	hcPlanet sun = theSun();
	ASSERT_TRUE(sun.compoundFragments.isSlotOccupied(hcSSobject::modelSlot));
	DPFSSsolution solution(sun);
	testing::internal::CaptureStderr();
	solution.setVisibility(true);
	const std::string err = testing::internal::GetCapturedStderr();
	EXPECT_NE(err.find("sunTexPtr == -1"), std::string::npos)										<< err;
	const hcDFragmentND<3, 9> &surface = sun.compoundFragments[0].object->fragmentAt(0);
	EXPECT_EQ(surface.texturePointer, 0u);
	EXPECT_FALSE(surface.drawOptions.monoColorTexture);
}

TEST_F(DPFSSsolution_, TheMapsAreMadeWithoutASolutionNot)
{
	hcPlanet sun;
	DPFSSsolution solution(sun);
	const std::string fn = (dir / "inv.map").string();
	testing::internal::CaptureStderr();
	EXPECT_FALSE(solution.createInvMapping(fn.c_str()));
	EXPECT_FALSE(solution.createForwMapping(fn.c_str()));
	const std::string err = testing::internal::GetCapturedStderr();
	EXPECT_NE(err.find("the solution is not computed: no inverse map"), std::string::npos)			<< err;
	EXPECT_NE(err.find("the solution is not computed: no forward map"), std::string::npos)			<< err;
	EXPECT_FALSE(std::filesystem::exists(fn));
}

TEST_F(DPFSSsolution_, TheMapsAreMadeAtTheSourceSurfaceAndThePhotosphereAndSaved)
{
	// DP2: a map made before the solution is in the scene replaced the constructor's and leaked it - LeakSanitizer,
	// 1880 bytes per map
	hcPlanet sun;
	DPFSSsolution solution(sun);
	radial(solution);
	const SphericalGrid &grid = *solution.solver.grid;
	const hcFloat top		= grid.getPos(grid.numR - 1, grid.isElliptical())[0];
	const hcFloat bottom	= grid.getPos(0, grid.isElliptical())[0];
	const std::string inv	= (dir / "inv.map").string();
	const std::string forw	= (dir / "forw.map").string();
	testing::internal::CaptureStdout();
	testing::internal::CaptureStderr();
	const bool madeInv	= solution.createInvMapping(inv.c_str());
	const bool madeForw	= solution.createForwMapping(forw.c_str());
	testing::internal::GetCapturedStdout();
	testing::internal::GetCapturedStderr();
	ASSERT_TRUE(madeInv);
	ASSERT_TRUE(madeForw);
	EXPECT_TRUE(std::filesystem::exists(inv));
	EXPECT_TRUE(std::filesystem::exists(forw));
	EXPECT_EQ(solution.invMap->getNumTheta(), 15u);
	EXPECT_EQ(solution.invMap->getNumPhi(), 30u);
	EXPECT_EQ(solution.invMap->getHeight(), top)													<< "DMM1: no longer through a float";
	EXPECT_EQ(solution.forwMap->getHeight(), bottom);
	EXPECT_EQ(top, grid.upperR);
	EXPECT_EQ(bottom, grid.lowerR);
}

TEST_F(DPFSSsolution_, AMissingMapIsMadeAndSavedBesideTheSolution)
{
	NEEDS_DATA();
	SKIP_IF_SANITIZED_LOAD();
	const std::filesystem::path out = dir / "PFSS" / "output" / "2066";
	std::filesystem::create_directories(out);
	for (const char *suffix : {"_config.cfg", "_grid.bin", "_synPhotMagfield.fits"})
		std::filesystem::copy_file(dir2066 + stem2066 + suffix, out / (stem2066 + suffix));
	const std::string keep = dirData;
	dirData = dir.string() + "/";
	{
		hcPlanet sun;
		DPFSSsolution solution(sun);
		testing::internal::CaptureStdout();
		testing::internal::CaptureStderr();
		const bool loaded = solution.loadPrecomputed((out / (stem2066 + "_config.cfg")).string(), (dir / "PFSS").string());
		const std::string err = testing::internal::GetCapturedStdout() + testing::internal::GetCapturedStderr();
		EXPECT_TRUE(loaded);
		EXPECT_NE(err.find("inverse visualization map could not be loaded"), std::string::npos)	<< err;
		EXPECT_EQ(solution.invMap->getNumTheta(), 15u);
		EXPECT_EQ(solution.forwMap->getNumPhi(), 30u);
	}
	dirData = keep;
	EXPECT_TRUE(std::filesystem::exists(out / (stem2066 + "_SinLatMap2.50comp_res15x30.map")))		<< "the inverse map";
	EXPECT_TRUE(std::filesystem::exists(out / (stem2066 + "_SinLatMap1.00comp_res15x30.map")))		<< "the forward map";
}

TEST_F(DPFSSsolution_, TheMapsDrawnAreMadeAheadWithoutDrawingAndSkippedWhenStored)
{
	NEEDS_DATA();
	const std::filesystem::path out = dir / "PFSS" / "output" / "2066";
	std::filesystem::create_directories(out);
	for (const char *suffix : {"_config.cfg", "_grid.bin", "_synPhotMagfield.fits"})
		std::filesystem::copy_file(dir2066 + stem2066 + suffix, out / (stem2066 + suffix));
	const std::string keep = dirData;
	dirData = dir.string() + "/";
	const std::string cfg = (out / (stem2066 + "_config.cfg")).string();
	hcProgress progress;
	progress.start(2);
	testing::internal::CaptureStdout();
	testing::internal::CaptureStderr();
	const bool made = DPFSSsolution::precomputeDisplayMaps(cfg, &progress);
	const hcProgress::Snapshot first = progress.snapshot();
	progress.start(2);
	const bool again = DPFSSsolution::precomputeDisplayMaps(cfg, &progress);
	const hcProgress::Snapshot second = progress.snapshot();
	const bool none = DPFSSsolution::precomputeDisplayMaps((dir / "none_config.cfg").string());
	testing::internal::GetCapturedStdout();
	testing::internal::GetCapturedStderr();
	dirData = keep;

	EXPECT_TRUE(made);
	EXPECT_TRUE(std::filesystem::exists(out / (stem2066 + "_SinLatMap2.50comp_res15x30.map")))		<< "the inverse map";
	EXPECT_TRUE(std::filesystem::exists(out / (stem2066 + "_SinLatMap1.00comp_res15x30.map")))		<< "the forward map";
	EXPECT_EQ(first.step, 2u);
	EXPECT_EQ(first.label, "CR 2066: tracing the 450 lines drawn from the photosphere");
	EXPECT_DOUBLE_EQ(first.fraction, 1.0);
	EXPECT_TRUE(again);
	EXPECT_EQ(second.step, 2u)																		<< "both counted";
	EXPECT_TRUE(second.label.empty())																<< "neither begun: they are stored";
	EXPECT_FALSE(none)																				<< "a configuration that does not load";
}

// DP4: the copy constructor made an empty solution - no grid, no description, no maps - of the same sun; nothing
// copies one (HelioMagfield's own copies exit), and PFSSsolution's copies are deleted (LS1)
static_assert(!std::is_copy_constructible_v<DPFSSsolution> && !std::is_copy_assignable_v<DPFSSsolution>,
			  "a solution is not copied");

TEST_F(DPFSSsolution_, ItsDumpTellsTheTextureSlot)
{
	// DP5: an int through %u - no texture was 4294967295
	hcPlanet sun;
	const DPFSSsolution solution(sun);
	testing::internal::CaptureStdout();
	solution.dump();
	const std::string out = testing::internal::GetCapturedStdout();
	EXPECT_NE(out.find("sunTexPtr: -1\n"), std::string::npos)										<< out;
}

//------------------------------------------------------------------------------------------------------------
// the contract

static_assert(!std::is_default_constructible_v<DGrid> && !std::is_copy_constructible_v<DGrid>
			  && !std::is_copy_assignable_v<DGrid>,											"a grid slices a solver's grid, not copied");
static_assert(!std::is_convertible_v<LaplaceSolver &, DGrid>,								"explicit");
static_assert(!std::is_default_constructible_v<DPFSSsolution> && !std::is_move_constructible_v<DPFSSsolution>
			  && !std::is_move_assignable_v<DPFSSsolution>,									"the sun holds its parts by address");
static_assert(!std::is_convertible_v<hcPlanet &, DPFSSsolution>,								"explicit");
static_assert(std::is_base_of_v<PFSSsolution, DPFSSsolution> && std::has_virtual_destructor_v<DPFSSsolution>);

TEST_F(DPFSSsolution_, PartsHandedBackAreTheSolutionsAndPartsTakenOffAreGone)
{
	hcPlanet sun;
	const uint parts = sun.compoundFragments.numOccupiedSlots;
	{
		DPFSSsolution solution(sun);
		radial(solution);
		testing::internal::CaptureStdout();
		testing::internal::CaptureStderr();
		solution.dGrid->init(false, 0);
		testing::internal::GetCapturedStdout();
		testing::internal::GetCapturedStderr();
		DGrid *const grid = solution.dGrid;

		solution.appendObjectsToScene();
		EXPECT_EQ(sun.compoundFragments.numOccupiedSlots, parts + 3);
		solution.appendObjectsToScene();
		EXPECT_EQ(sun.compoundFragments.numOccupiedSlots, parts + 3)								<< "taken back first: once";

		solution.extractObjectsFromScene();
		EXPECT_EQ(sun.compoundFragments.numOccupiedSlots, parts);
		EXPECT_EQ(solution.dGrid, grid)																<< "the solution's again";
		EXPECT_EQ(solution.dGrid->getSlice(), 0u);

		solution.appendObjectsToScene();
		solution.removeObjectsFromScene();
		EXPECT_EQ(sun.compoundFragments.numOccupiedSlots, parts);
		EXPECT_EQ(solution.dGrid, nullptr)															<< "the sun destroyed them";
		EXPECT_EQ(solution.invMap, nullptr);
		EXPECT_EQ(solution.forwMap, nullptr);
	}																									// and the solution goes
	EXPECT_EQ(sun.compoundFragments.numOccupiedSlots, parts);
}

TEST_F(DPFSSsolution_, AMapMadeWhileOnTheSunReplacesTheOneTheSunDestroyed)
{
	// DP2's other branch: the sun destroys the map it holds; the new one is not on the sun until appended
	hcPlanet sun;
	const uint parts = sun.compoundFragments.numOccupiedSlots;
	DPFSSsolution solution(sun);
	radial(solution);
	solution.appendObjectsToScene();
	const std::string fn = (dir / "inv.map").string();
	testing::internal::CaptureStdout();
	testing::internal::CaptureStderr();
	const bool made = solution.createInvMapping(fn.c_str());
	testing::internal::GetCapturedStdout();
	testing::internal::GetCapturedStderr();
	ASSERT_TRUE(made);
	EXPECT_EQ(sun.compoundFragments.numOccupiedSlots, parts + 2)									<< "the grid and the forward map";
	solution.appendObjectsToScene();
	EXPECT_EQ(sun.compoundFragments.numOccupiedSlots, parts + 3);
	EXPECT_EQ(solution.invMap->getNumTheta(), 15u);
}

TEST_F(DPFSSsolution_, ADestroyedSolutionLeavesTheSunAsItWas)
{
	NEEDS_DATA();
	SKIP_IF_SANITIZED_LOAD();
	hcPlanet sun;
	const uint parts	= sun.compoundFragments.numOccupiedSlots;
	const uint textures	= sun.texContainer.numOccupiedSlots;
	{
		DPFSSsolution solution(sun);
		testing::internal::CaptureStdout();
		testing::internal::CaptureStderr();
		const bool loaded = solution.loadPrecomputed(cfg2066, "../data/PFSS/");
		testing::internal::GetCapturedStdout();
		testing::internal::GetCapturedStderr();
		ASSERT_TRUE(loaded);
		EXPECT_EQ(sun.texContainer.numOccupiedSlots, textures + 1);

		solution.removeTextureFromSun();
		EXPECT_EQ(solution.sunTexPtr, -1);
		EXPECT_EQ(sun.texContainer.numOccupiedSlots, textures);
		solution.appendPhotosphereTexture();
		EXPECT_EQ(sun.texContainer.numOccupiedSlots, textures + 1)									<< "the old one removed first";
		solution.appendPhotosphereTexture();
		EXPECT_EQ(sun.texContainer.numOccupiedSlots, textures + 1);
	}
	EXPECT_EQ(sun.compoundFragments.numOccupiedSlots, parts);
	EXPECT_EQ(sun.texContainer.numOccupiedSlots, textures);
}
