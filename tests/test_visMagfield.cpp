// VisMagfield: an old scene, parked (its holder, laplaceSolverApp, is commented out) - the Sun's field with its own
// camera, light, overlay and keys, which bundles the active solution's field lines into flux tubes (Fluxtube) and
// debugs one. Refactored at the gate. Characterization first, against the code as it was
// (refactor/units/src/visMagfield/plan.md), in a headless GL context. The lines are made by hand: two lines are in
// one tube when their feet lie closer than their tops (Magline::isInSameFluxtubeAs).

#include "tests/support/headlessGL.h"	// first: GLEW before GL

#include <gtest/gtest.h>

#include "src/visMagfield.h"
#include <GL/glew.h>
#include <GLFW/glfw3.h>
#include "src/DPFSSsolution.h"
#include "src/DMagline.h"
#include "engine/hcConstants.h"
#include "engine/math/hcVec.h"

#include <cstring>
#include <functional>
#include <new>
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

VisMagfield &scene()
{
	static const bool once = (Magline::initStaticMembers(), Magline3D::initStaticMembers(), true);
	(void)once;
	testing::internal::CaptureStdout();
	testing::internal::CaptureStderr();
	static VisMagfield made("../data/PFSS/");
	testing::internal::GetCapturedStdout();
	testing::internal::GetCapturedStderr();
	return made;
}

InputEvent press(int key)
{
	return InputEvent{.kind = InputEvent::Kind::key, .code = key, .action = GLFW_PRESS, .window = HeadlessGL::window()};
}

class VisMagfield_ : public HeadlessGL
{
protected:
	static constexpr uint numTheta	= 4;
	static constexpr uint numPhi	= 6;
	std::unique_ptr<DPFSSsolution> solution;

	void SetUp() override
	{
		HeadlessGL::SetUp();
		if (IsSkipped())								// no GL context: GTEST_SKIP() returned from the base only
			return;
		solution = std::make_unique<DPFSSsolution>(scene().helioMagfield);
		ASSERT_TRUE(solution->solver.init(true, 14.5 / 15.0, 2.5 * r_sol, 15, 1.0));
		solution->solver.solutionComputed = true;
		scene().helioMagfield.activeSolutionPtr = solution.get();
	}
	void TearDown() override
	{
		if (!IsSkipped())								// skipped, the scene was never made: nor is it here
			scene().helioMagfield.activeSolutionPtr = nullptr;
	}

	// the inverse map's lines by hand, from the source surface's lattice down to feet drawn towards a centre by the
	// factor `spread` (1: radial, no tube; below 1: one tube)
	void lattice(double spread)
	{
		solution->invMap->init(solution->info, true, true, 0.9, numTheta, numPhi, 2.5 * r_sol);
		const double centreTheta = 1.2, centrePhi = 1.0;
		for (uint j = 0; j < numTheta; ++j)
			for (uint k = 0; k < numPhi; ++k)
			{
				Magline &line = (*solution->invMap)(j, k);
				line.init();
				line.numSamples = 2;
				line.valid      = true;
				line.closed     = false;
				line.polarity   = true;
				const double theta = 0.8 + 0.25 * j, phi = 0.4 + 0.25 * k;
				line.posdata[0] = Vec3D(r_sol, centreTheta + spread * (theta - centreTheta), centrePhi + spread * (phi - centrePhi));
				line.posdata[1] = Vec3D(2.5 * r_sol, theta, phi);
				line.magdata[0] = line.magdata[1] = Vec3D(1.0, 0.0, 0.0);
			}
	}

	static int id(uint j, uint k) { return scene().fluxTubeID[j * numPhi + k]; }
};

}	// namespace

TEST_F(VisMagfield_, LinesWhoseFeetConvergeAreOneTube)
{
	VisMagfield &vis = scene();
	lattice(0.5);
	quietly([&] { vis.createFluxtubes(); });
	EXPECT_EQ(vis.numFluxtubes, 1u);
	for (uint j = 0; j < numTheta; ++j)
		for (uint k = 0; k < numPhi; ++k)
			EXPECT_EQ(id(j, k), 0)																	<< j << ", " << k;
	EXPECT_EQ(vis.fluxtubes[0]->numMaglines, numTheta * numPhi);
	EXPECT_EQ(vis.fluxtubes[1]->numMaglines, 0u)													<< "the last tube: lines of none";
}

TEST_F(VisMagfield_, RadialLinesAreNoTube)
{
	VisMagfield &vis = scene();
	lattice(1.0);
	quietly([&] { vis.createFluxtubes(); });
	EXPECT_EQ(vis.numFluxtubes, 0u);
	for (uint j = 0; j < numTheta; ++j)
		for (uint k = 0; k < numPhi; ++k)
			EXPECT_EQ(id(j, k), -1)																	<< j << ", " << k;
	EXPECT_EQ(vis.fluxtubes[0]->numMaglines, numTheta * numPhi)									<< "all in the last";
}

TEST_F(VisMagfield_, BundlingAgainFreesTheLastBundlesIDs)
{
	// VM2: the ID array, made by new[], was freed by delete (AddressSanitizer: alloc-dealloc-mismatch)
	VisMagfield &vis = scene();
	lattice(0.5);
	quietly([&] { vis.createFluxtubes(); });
	quietly([&] { vis.createFluxtubes(); });
	EXPECT_EQ(vis.numFluxtubes, 1u);
}

TEST_F(VisMagfield_, TwoTubesOfOneBundleAreMerged)
{
	// VM3: the merge kept tube IDs in a Vec2D's components through reinterpret_cast<float *> - Vec2D is double now,
	// the IDs came back as garbage, nothing merged and the loop never ended once two tubes needed merging (a hang)
	VisMagfield &vis = scene();
	lattice(0.5);
	quietly([&] { vis.createFluxtubes(); });
	for (uint j = 0; j < numTheta; ++j)
		for (uint k = 0; k < numPhi; ++k)
			vis.fluxTubeID[j * numPhi + k] = k < numPhi / 2 ? 1 : 2;
	quietly([&] { vis.mergeFluxtubes(3); });
	for (uint j = 0; j < numTheta; ++j)
		for (uint k = 0; k < numPhi; ++k)
			EXPECT_EQ(id(j, k), 1)																	<< j << ", " << k;
}

TEST_F(VisMagfield_, TheFirstTubeIsMergedAndALineOfNoneIsLeftAlone)
{
	// VM4: the merge asked `fluxTubeID[ind1] && fluxTubeID[ind2]` - tube 0 counted as none and never merged, a line of
	// no tube (-1) as one: it remapped a tube to -1 and indexed the table with it
	VisMagfield &vis = scene();
	lattice(0.5);
	quietly([&] { vis.createFluxtubes(); });
	for (uint j = 0; j < numTheta; ++j)
		for (uint k = 0; k < numPhi; ++k)
			vis.fluxTubeID[j * numPhi + k] = k == 0 ? -1 : (k < numPhi / 2 ? 0 : 1);
	quietly([&] { vis.mergeFluxtubes(2); });
	for (uint j = 0; j < numTheta; ++j)
		for (uint k = 0; k < numPhi; ++k)
			EXPECT_EQ(id(j, k), k == 0 ? -1 : 0)														<< j << ", " << k;
}

TEST_F(VisMagfield_, AnInvalidNeighbourIsNotComparedInTheFirstGuess)
{
	// VM5: the first guess asked whether line (j, k) was valid where it meant its neighbour (j2, k2) - an invalid
	// neighbour reached the comparison, which refused it with a report
	VisMagfield &vis = scene();
	lattice(1.0);															// radial: no pair is one tube
	(*solution->invMap)(1, 1).valid = false;
	const std::string out = quietly([&] { vis.createFluxtubes(); });
	EXPECT_EQ(out.find("not compared"), std::string::npos)										<< out.substr(0, 300);
	EXPECT_EQ(vis.numFluxtubes, 0u);
}

TEST_F(VisMagfield_, ASceneMadeInUsedMemoryStartsItsMembersUnset)
{
	// VM1: initNULL() set four pointers; the tube counts and pointers, the debug flags and IDs, the overlay's text IDs
	// were read as the memory held them - draw() asks fluxtubeActual first
	(void)scene();
	alignas(VisMagfield) static unsigned char storage[sizeof(VisMagfield)];
	std::memset(storage, 0xAB, sizeof(storage));
	VisMagfield *made = nullptr;
	quietly([&] { made = new (storage) VisMagfield("../data/PFSS/"); });
	EXPECT_TRUE(made->fluxtubeActual)																<< "nothing to debug";
	EXPECT_EQ(made->numFluxtubes, 0u);
	EXPECT_EQ(made->fluxTubePointer, -1);
	EXPECT_EQ(made->fluxtubeVisbilePointer, -1);
	EXPECT_EQ(made->textFluxtubeID, -1);
	EXPECT_EQ(made->numTriangPoints, 0u);
	EXPECT_EQ(made->tFluxtubeAnimPtr, 1u);
	EXPECT_FALSE(made->showSurfaceShape);
	EXPECT_FALSE(made->showRadialGrid);
	quietly([&] { made->~VisMagfield(); });
}

TEST_F(VisMagfield_, BundlingAgainTakesTheOldTubesOutOfTheScene)
{
	// VM7: the old tubes were deleted while the scene still listed them (it holds objects by address) - drawn, it
	// would read them freed
	VisMagfield &vis = scene();
	lattice(0.5);
	quietly([&] { vis.createFluxtubes(); });
	quietly([&] { vis.createFluxtubes(); });
	uint objects = 0;
	for (uint i = 0; i <= vis.lastOccSlot(); ++i)
		objects += vis.isOccupied(i) ? 1u : 0u;
	EXPECT_EQ(objects, 1 + vis.numFluxtubes + 1)													<< "the field and this bundle's tubes";
}

TEST_F(VisMagfield_, ItsKeysAreBoundAndActOnThePress)
{
	// they were polled in control(), each with a static flag; bound now, as scene 2's are
	VisMagfield &vis = scene();
	for (int key : {GLFW_KEY_I, GLFW_KEY_Y, GLFW_KEY_H, GLFW_KEY_T, GLFW_KEY_INSERT, GLFW_KEY_DELETE, GLFW_KEY_KP_DIVIDE,
					GLFW_KEY_KP_MULTIPLY, GLFW_KEY_0, GLFW_KEY_9, GLFW_KEY_8, GLFW_KEY_7, GLFW_KEY_1, GLFW_KEY_2, GLFW_KEY_3,
					GLFW_KEY_4, GLFW_KEY_5})
		EXPECT_TRUE(vis.keyBindings().binds(key, GLFW_PRESS, 0))									<< key;
	EXPECT_EQ(vis.keyBindings().list().size(), 17u);
	const bool overlay = vis.overlay.visible;
	EXPECT_TRUE(vis.handle(press(GLFW_KEY_T)));
	EXPECT_NE(vis.overlay.visible, overlay);
	EXPECT_TRUE(vis.handle(press(GLFW_KEY_2)));
	EXPECT_EQ(vis.primitiveID, PRIM_SURF);
	EXPECT_FALSE(vis.handle(press(GLFW_KEY_O)))													<< "parked";
}

//------------------------------------------------------------------------------------------------------------
// the contract after the refactoring (pass F)

static_assert(!std::is_copy_constructible_v<VisMagfield> && !std::is_copy_assignable_v<VisMagfield>,
			  "not copied: its operator= ended the program before");
static_assert(!std::is_move_constructible_v<VisMagfield>, "nor moved: the scene lists its tubes by address");
static_assert(!std::is_default_constructible_v<VisMagfield>, "made from a folder only");
static_assert(!std::is_convertible_v<std::string, VisMagfield>, "explicit: a path is no scene");
