// InterplanetaryMagField: scene 2 - the Sun as HelioMagfield, Ulysses, the flares, an overlay of the source-surface
// and photosphere maps with labels and backmapped points; TrackedMagline: a field line traced from a point, drawn in
// a solution's inverse map and marked on the overlay's maps. Characterization first, against the code as it was
// (refactor/units/src/interpMagField/plan.md). It is made as the program makes it - from ../data - in a headless GL
// context; the tracked lines run on a small radial solution, B_r = (r_sol / r)^2.

#include "tests/support/headlessGL.h"	// first: GLEW before GL

#include <gtest/gtest.h>

#include "src/interpMagField.h"
#include "src/helioMagfield.h"
#include "src/DPFSSsolution.h"
#include "src/carRotInfo.h"
#include "engine/hcConstants.h"
#include "engine/hcProgress.h"
#include "engine/math/hcVec.h"

#include <atomic>
#include <chrono>
#include <cmath>
#include <filesystem>
#include <functional>
#include <cstring>
#include <stdexcept>
#include <thread>
#include <new>
#include <string>
#include <type_traits>
#include <unistd.h>

extern std::string dirData;

namespace fs = std::filesystem;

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

// the program's one field: a function-local static, as starSystemApp::exemplar() makes it - in zeroed storage
InterplanetaryMagField &field()
{
	testing::internal::CaptureStdout();
	testing::internal::CaptureStderr();
	static InterplanetaryMagField made("../data/PFSS/", "../data/starSystem0", HeadlessGL::window());
	testing::internal::GetCapturedStdout();
	testing::internal::GetCapturedStderr();
	return made;
}

class InterplanetaryMagField_ : public HeadlessGL
{
protected:
	fs::path dir;

	void SetUp() override
	{
		HeadlessGL::SetUp();
		dir = fs::temp_directory_path() / ("interpMagField-" + std::to_string(getpid()) + "-"
										   + ::testing::UnitTest::GetInstance()->current_test_info()->name());
		fs::create_directories(dir);
	}
	void TearDown() override { fs::remove_all(dir); }

	// a radial solution with its inverse map, drawn in its own sun
	static void radial(DPFSSsolution &solution, const fs::path &file)
	{
		ASSERT_TRUE(solution.solver.init(true, 14.5 / 15.0, 2.5 * r_sol, 15, 1.0));
		SphericalGrid &grid = *solution.solver.grid;
		solution.info = PFSSsolutionInfo(SynopticInfo(ORIGIN_WSO, 14.5 / 15.0, 2100), sizeof(hcFloat), MODEL_PFSS,
										 METH_NUMERIC, GROUP_KIEL, 2.5 * r_sol, 1.0, 0, grid.numR, grid.numTheta, grid.numPhi);
		for (uint i = 0; i < grid.numGridPoints; ++i)
		{
			const hcFloat r = grid.pos[i][0];
			grid.B[i]       = Vec3D(r_sol * r_sol / (r * r), 0.0, 0.0);
		}
		solution.solver.solutionComputed = true;
		bool made = false;
		quietly([&] { made = solution.createInvMapping(file.c_str()); });
		ASSERT_TRUE(made);
	}

	static uint fragments(hcDObject3D &object)
	{
		uint n = 0;
		for (uint i = 0; i <= object.lastOccSlot(); ++i)
			n += object.isOccupied(i) ? 1u : 0u;
		return n;
	}
};

}	// namespace

//------------------------------------------------------------------------------------------------------------
// the scene

TEST_F(InterplanetaryMagField_, ItIsMadeAsTheProgramMakesIt)
{
	InterplanetaryMagField &f = field();
	EXPECT_NE(dynamic_cast<HelioMagfield *>(f.sun), nullptr)										<< "the Sun is the field's";
	EXPECT_EQ(f.ulysses != nullptr, fs::exists("../data/trajectories/ulysses.uk"))					<< "Ulysses only with its trajectory";
	for (hcDSpacecraft *parked : {f.stereoA, f.stereoB, f.soho, f.ace, f.psp, f.voy1, f.voy2})
		EXPECT_EQ(parked, nullptr)																	<< "parked, commented out";
	EXPECT_NE(f.flares, nullptr);
	EXPECT_NE(f.sourceSurfaceIMG, nullptr);
	EXPECT_NE(f.photosphereIMG, nullptr);
	EXPECT_EQ(f.trackedMaglines.numOccupiedSlots, 0u);
	EXPECT_TRUE(f.showInvMapping);
	EXPECT_FALSE(f.showForwMapping);
	EXPECT_FALSE(f.gridVisible);
}

TEST_F(InterplanetaryMagField_, ItsLabelsTellTheDateAndThatNoSolutionIsActive)
{
	InterplanetaryMagField &f = field();
	ASSERT_EQ(static_cast<HelioMagfield *>(f.sun)->activeSolutionPtr, nullptr);
	quietly([&] { f.update(); });
	char date[16];
	std::snprintf(date, sizeof(date), "%04d-%02d-%02d", static_cast<int>(f.date.year), static_cast<int>(f.date.month + 1),
				  static_cast<int>(f.date.dom + 1));
	EXPECT_EQ(f.labelTime->text, date);
	EXPECT_EQ(f.labelCR->text, "CR #: " + std::to_string(crInfoList::getCRnumber(f.date)));
	EXPECT_EQ(f.labelInstrument->text, "Instrument: N/A");
	EXPECT_EQ(f.labelModel->text, "Model: N/A");
	EXPECT_EQ(f.labelMethod->text, "Method: N/A");
	EXPECT_EQ(f.labelGroup->text, "computed by: N/A");
	EXPECT_EQ(f.labelGrid->text, "Grid: N/A");
}

TEST_F(InterplanetaryMagField_, AFieldMadeInUsedMemoryStartsItsMembersUnset)
{
	// IM1: initNULL() left ulysses2 to ulysses4 and gridRadial alone, and init() asked the three pointers - made over
	// non-zero memory it read them and segfaulted after making Ulysses; the program's static is zeroed storage
#if defined(__SANITIZE_ADDRESS__)
	GTEST_SKIP() << "the plain run shows it: the field takes 2.5 minutes to make under the sanitizers";
#endif
	(void)field();										// the static's own data first
	alignas(InterplanetaryMagField) static unsigned char storage[sizeof(InterplanetaryMagField)];
	std::memset(storage, 0xAB, sizeof(storage));
	InterplanetaryMagField *made = nullptr;
	quietly([&] { made = new (storage) InterplanetaryMagField("../data/PFSS/", "../data/starSystem0", HeadlessGL::window()); });
	EXPECT_EQ(made->ulysses2, nullptr);
	EXPECT_EQ(made->ulysses3, nullptr);
	EXPECT_EQ(made->ulysses4, nullptr);
	EXPECT_FALSE(made->gridRadial);
	quietly([&] { made->~InterplanetaryMagField(); });
}

//------------------------------------------------------------------------------------------------------------
// tracked field lines

TEST_F(InterplanetaryMagField_, ABundleOfTrackedLinesIsDrawnInTheSolutionsInverseMapAndCleared)
{
	InterplanetaryMagField &f = field();
	hcPlanet sun;
	DPFSSsolution solution(sun);
	radial(solution, dir / "inv.map");
	const uint before = fragments(*solution.invMap);
	quietly([&] { f.createMaglineBundle(Vec3D(2.5 * r_sol, PI / 2, 1.0), solution); });
	EXPECT_EQ(f.trackedMaglines.numOccupiedSlots, 21u)											<< "the centre and two circles of ten";
	EXPECT_EQ(fragments(*solution.invMap), before + 21);
	for (uint k = 0; k <= f.trackedMaglines.lastOccSlot; ++k)
		if (f.trackedMaglines.isSlotOccupied(k))
		{
			const TrackedMagline &tracked = f.trackedMaglines[k];
			EXPECT_EQ(tracked.solution, &solution);
			EXPECT_TRUE(tracked.maglineAppended);
			ASSERT_NE(tracked.magline, nullptr);
			EXPECT_TRUE(tracked.magline->valid);
			EXPECT_FALSE(tracked.magline->drawOptions.visible)										<< "not the active solution's";
		}
	quietly([&] { f.clearTrackedMaglines(); });
	EXPECT_EQ(f.trackedMaglines.numOccupiedSlots, 0u);
	EXPECT_EQ(fragments(*solution.invMap), before);
}

TEST_F(InterplanetaryMagField_, ClearingTrackedLinesLeavesTheInverseMapInItsSun)
{
	// IM3: each removal extracted the solution's inverse map from its sun and nothing appended it back - the map's
	// lines were no longer drawn until a new bundle was made
	InterplanetaryMagField &f = field();
	hcPlanet sun;
	DPFSSsolution solution(sun);
	radial(solution, dir / "inv.map");
	quietly([&] { f.createMaglineBundle(Vec3D(2.5 * r_sol, PI / 2, 1.0), solution); });
	const uint parts = sun.compoundFragments.numOccupiedSlots;
	quietly([&] { f.clearTrackedMaglines(); });
	EXPECT_EQ(sun.compoundFragments.numOccupiedSlots, parts)										<< "the grid and both maps";
}

TEST_F(InterplanetaryMagField_, TrackedLinesWhoseMapWasRemadeAreClearedWithoutLeaking)
{
	// IM2: removeFromSolution returned before its scribbles were freed when the inverse map no longer held the line -
	// remade, the old map freed its lines - and a line never appended was not freed either (LeakSanitizer)
	InterplanetaryMagField &f = field();
	hcPlanet sun;
	DPFSSsolution solution(sun);
	radial(solution, dir / "inv.map");
	quietly([&] { f.createMaglineBundle(Vec3D(2.5 * r_sol, PI / 2, 1.0), solution); });
	bool remade = false;
	quietly([&] { remade = solution.createInvMapping((dir / "inv2.map").c_str()); });
	ASSERT_TRUE(remade);
	quietly([&] { f.clearTrackedMaglines(); });
	EXPECT_EQ(f.trackedMaglines.numOccupiedSlots, 0u);
}

TEST_F(InterplanetaryMagField_, ATrackedLineDestroyedFreesWhatIsItsOwn)
{
	// IM4: TrackedMagline had no destructor - deleted without removeFromSolution, as the field's set deletes them at
	// exit, it leaked its two scribbles (LeakSanitizer); its line is the inverse map's once appended
	InterplanetaryMagField &f = field();
	hcPlanet sun;
	DPFSSsolution solution(sun);
	radial(solution, dir / "inv.map");
	const uint before = fragments(*solution.invMap);
	quietly([&] { TrackedMagline tracked(&f, &solution, Vec3D(2.5 * r_sol, PI / 2, 1.0)); });
	EXPECT_EQ(fragments(*solution.invMap), before + 1)												<< "the line stays the map's";
}

//------------------------------------------------------------------------------------------------------------
// the contract after the refactoring (pass F)

static_assert(!std::is_copy_constructible_v<InterplanetaryMagField> && !std::is_move_constructible_v<InterplanetaryMagField>,
			  "one scene, not copied or moved");
static_assert(!std::is_default_constructible_v<InterplanetaryMagField>, "made from its data only");
static_assert(std::has_virtual_destructor_v<InterplanetaryMagField>, "deleted through the star system");
static_assert(!std::is_copy_constructible_v<TrackedMagline> && !std::is_move_constructible_v<TrackedMagline>,
			  "a tracked line owns its marks: not copied or moved");

//------------------------------------------------------------------------------------------------------------
// the notice below the picture: what the scene says without a solution, and while one is computed

namespace {

using Notice = InterplanetaryMagField::Notice;

bool silent(const Notice &notice)
{
	for (const std::string &line : notice.lines)
		if (!line.empty())
			return false;
	return notice.bar < 0.0;
}

// frames until the scene has taken the computation's end up, at most two seconds of them
void framesUntilTheEndIsTakenUp(InterplanetaryMagField &f)
{
	for (int i = 0; i < 2000 && f.isComputing(); ++i)
	{
		std::this_thread::sleep_for(std::chrono::milliseconds(1));
		f.update();
	}
}

}	// namespace

TEST(InterplanetaryMagFieldNotice, WithASolutionAndNoComputationItSaysNothing)
{
	EXPECT_TRUE(silent(InterplanetaryMagField::composeNotice(true, false, false, 1, {})));
	EXPECT_TRUE(silent(InterplanetaryMagField::composeNotice(true, false, true, 0, {})))			<< "the picture says it";
}

TEST(InterplanetaryMagFieldNotice, WithoutASolutionItSaysHowToComputeOneAndWhatThisBuildSolvesOn)
{
	const Notice one = InterplanetaryMagField::composeNotice(false, false, false, 1, {});
	EXPECT_EQ(one.lines[0], "No PFSS solution of the Sun's magnetic field is computed yet.");
	EXPECT_EQ(one.lines[1], "X computes it from the 1 magnetogram in data/PFSS/input/.");
#ifdef CUDA
	EXPECT_NE(one.lines[2].find("on the GPU (CUDA)"), std::string::npos)							<< one.lines[2];
	EXPECT_NE(one.lines[2].find("about "), std::string::npos)										<< "a measured time: " << one.lines[2];
#else
	EXPECT_EQ(one.lines[2].find("Warning: no CUDA"), 0u)											<< "a build without CUDA warns: " << one.lines[2];
	EXPECT_NE(one.lines[2].find("possibly several hours"), std::string::npos)							<< one.lines[2];
#endif
	EXPECT_NE(one.lines[2].find(" a map."), std::string::npos)										<< "how long it takes: " << one.lines[2];
	EXPECT_LT(one.bar, 0.0)																			<< "no bar";
	const Notice three = InterplanetaryMagField::composeNotice(false, false, false, 3, {});
	EXPECT_EQ(three.lines[1], "X computes it from the 3 magnetograms in data/PFSS/input/.");
}

TEST(InterplanetaryMagFieldNotice, WithoutAMagnetogramItSaysHowToFetchOne)
{
	const Notice none = InterplanetaryMagField::composeNotice(false, false, false, 0, {});
	EXPECT_NE(none.lines[1].find("tools/fetch_external.sh demo"), std::string::npos)				<< none.lines[1];
	EXPECT_LT(none.bar, 0.0);
}

TEST(InterplanetaryMagFieldNotice, AComputationThatEndedWithoutASolutionIsSaid)
{
	const Notice failed = InterplanetaryMagField::composeNotice(false, false, true, 1, {});
	EXPECT_EQ(failed.lines[0], "The computation ended without a PFSS solution.");
	EXPECT_NE(failed.lines[1].find("X tries again"), std::string::npos);
}

TEST(InterplanetaryMagFieldNotice, AComputationShowsItsStepItsBarAndItsTimes)
{
	hcProgress::Snapshot progress;
	progress.running		= true;
	progress.step			= 2;
	progress.steps			= 5;
	progress.fraction		= 0.43;
	progress.label			= "CR 2066: tracing 20000 field lines from the source surface";
	progress.detail			= "a detail";
	progress.secondsInStep	= 252.0;
	progress.secondsInRun	= 760.0;
	for (const bool solutionLoaded : {false, true})												// another rotation's may be shown meanwhile
	{
		const Notice notice = InterplanetaryMagField::composeNotice(solutionLoaded, true, false, 1, progress);
		EXPECT_EQ(notice.lines[0], "Computing the PFSS solution - step 2 of 5");
		EXPECT_EQ(notice.lines[1], progress.label);
		EXPECT_EQ(notice.lines[2], "a detail");
		EXPECT_EQ(notice.lines[3], "43 %  -  4:12 in this step, about 5:34 left  -  12:40 in all");
		EXPECT_DOUBLE_EQ(notice.bar, 0.43);
	}
	progress.fraction		= 0.01;																	// too little behind it to say what is left
	EXPECT_EQ(InterplanetaryMagField::composeNotice(false, true, false, 1, progress).lines[3],
			  "1 %  -  4:12 in this step  -  12:40 in all");
}

TEST(InterplanetaryMagFieldNotice, AComputationBeforeItsFirstStepIsStarting)
{
	const Notice notice = InterplanetaryMagField::composeNotice(false, true, false, 1, {});
	EXPECT_EQ(notice.lines[0], "Computing the PFSS solution - starting");
	EXPECT_DOUBLE_EQ(notice.bar, 0.0)																<< "an empty bar";
}

TEST(InterplanetaryMagFieldNotice, ItsOwnLinesFitANarrowWindow)
{
	// a label wider than the window is left out of the overlay, and said so every frame
	constexpr std::size_t widest = 64;
	for (const Notice &notice : {InterplanetaryMagField::composeNotice(false, false, false, 1, {}),
								 InterplanetaryMagField::composeNotice(false, false, false, 12, {}),
								 InterplanetaryMagField::composeNotice(false, false, false, 0, {}),
								 InterplanetaryMagField::composeNotice(false, false, true, 1, {}),
								 InterplanetaryMagField::composeNotice(false, true, false, 1, {})})
		for (const std::string &line : notice.lines)
			EXPECT_LE(line.size(), widest)															<< line;
}

//------------------------------------------------------------------------------------------------------------
// computing on the scene's thread

TEST_F(InterplanetaryMagField_, ASceneWithoutASolutionShowsTheNoticeForItsState)
{
	InterplanetaryMagField &f = field();
	ASSERT_EQ(static_cast<HelioMagfield *>(f.sun)->solutions.numOccupiedSlots, 0u)				<< "the application loads, not the scene";
	ASSERT_FALSE(f.isComputing());
	quietly([&] { f.update(); });
	EXPECT_FALSE(f.noticeLabels[0]->text.empty())													<< "how to get a solution";
	EXPECT_EQ(f.noticeLabels[0]->text.find("Computing"), std::string::npos);
}

TEST_F(InterplanetaryMagField_, AComputationRunsOnItsThreadWhileTheSceneGoesOn)
{
	InterplanetaryMagField &f = field();
	std::atomic<bool> entered{false};
	std::atomic<bool> release{false};
	testing::internal::CaptureStdout();
	testing::internal::CaptureStderr();
	const bool started = f.startComputing([&](hcProgress &progress)
	{
		progress.start(2);
		progress.begin("a step");
		progress.set(0.5, "half of it");
		entered = true;
		while (!release)
			std::this_thread::sleep_for(std::chrono::milliseconds(1));
		progress.finish();
		return false;																				// nothing to load
	});
	EXPECT_TRUE(started);
	EXPECT_TRUE(f.isComputing());
	while (!entered)
		std::this_thread::sleep_for(std::chrono::milliseconds(1));
	f.update();																						// a frame meanwhile
	EXPECT_TRUE(f.isComputing());
	EXPECT_EQ(f.noticeLabels[0]->text, "Computing the PFSS solution - step 1 of 2");
	EXPECT_EQ(f.noticeLabels[1]->text, "a step");
	EXPECT_EQ(f.noticeLabels[2]->text, "half of it");
	EXPECT_EQ(f.noticeLabels[3]->text.rfind("50 %  -  0:00 in this step", 0), 0u)					<< f.noticeLabels[3]->text;

	EXPECT_FALSE(f.startComputing([](hcProgress &) { return false; }))								<< "one at a time";
	EXPECT_FALSE(f.startComputing())																<< "X while it computes";

	release = true;
	framesUntilTheEndIsTakenUp(f);
	const std::string out = testing::internal::GetCapturedStdout() + testing::internal::GetCapturedStderr();
	EXPECT_FALSE(f.isComputing())																	<< "the frame after its end took it up";
	EXPECT_NE(out.find("another computation has to wait"), std::string::npos)						<< out;
	EXPECT_EQ(f.noticeLabels[0]->text, "The computation ended without a PFSS solution.")			<< "it said: nothing to load";
}

TEST_F(InterplanetaryMagField_, AComputationIsStoppedAndWaitedFor)
{
	InterplanetaryMagField &f = field();
	std::atomic<bool> sawTheStop{false};
	testing::internal::CaptureStdout();
	testing::internal::CaptureStderr();
	ASSERT_TRUE(f.startComputing([&](hcProgress &progress)
	{
		progress.start(1);
		progress.begin("until stopped");
		while (!progress.stopRequested())
			std::this_thread::sleep_for(std::chrono::milliseconds(1));
		sawTheStop = true;
		return true;																				// it would load: a stopped one does not
	}));
	f.stopComputing();
	EXPECT_TRUE(sawTheStop)																			<< "stopComputing() waited for the thread";
	EXPECT_FALSE(f.isComputing());
	EXPECT_FALSE(f.computeProgress.snapshot().running)												<< "finished for the job, which did not";
	f.stopComputing();																				// none runs: nothing
	const std::string out = testing::internal::GetCapturedStdout() + testing::internal::GetCapturedStderr();
	EXPECT_NE(out.find("the PFSS computation was stopped"), std::string::npos)						<< out;
	EXPECT_EQ(out.find("superconfig"), std::string::npos)											<< "nothing was loaded: " << out;
}

TEST_F(InterplanetaryMagField_, AComputationThatThrowsEndsAsOneWithoutASolution)
{
	InterplanetaryMagField &f = field();
	testing::internal::CaptureStdout();
	testing::internal::CaptureStderr();
	ASSERT_TRUE(f.startComputing([](hcProgress &progress) -> bool
	{
		progress.start(1);
		throw std::runtime_error("the device said no");
	}));
	framesUntilTheEndIsTakenUp(f);
	const std::string out = testing::internal::GetCapturedStdout() + testing::internal::GetCapturedStderr();
	EXPECT_FALSE(f.isComputing());
	EXPECT_NE(out.find("the device said no"), std::string::npos)									<< out;
	EXPECT_FALSE(f.computeProgress.snapshot().running);
	EXPECT_EQ(f.noticeLabels[0]->text, "The computation ended without a PFSS solution.");
}

TEST_F(InterplanetaryMagField_, AComputationThatSaysSoHasTheSuperconfigRead)
{
	InterplanetaryMagField &f = field();
	const std::string keep = dirData;
	dirData = dir.string() + "/";																	// no superconfig there: nothing real is loaded
	testing::internal::CaptureStdout();
	testing::internal::CaptureStderr();
	ASSERT_TRUE(f.startComputing([](hcProgress &progress)
	{
		progress.start(0);
		progress.finish();
		return true;
	}));
	framesUntilTheEndIsTakenUp(f);
	const std::string out = testing::internal::GetCapturedStdout() + testing::internal::GetCapturedStderr();
	dirData = keep;
	EXPECT_FALSE(f.isComputing());
	EXPECT_NE(out.find("superconfig.cfg' does not exist"), std::string::npos)						<< "it looked: " << out;
	EXPECT_EQ(f.noticeLabels[0]->text, "The computation ended without a PFSS solution.")			<< "and found none";
}

TEST_F(InterplanetaryMagField_, WithoutAMagnetogramNothingIsComputed)
{
	InterplanetaryMagField &f = field();
	const std::string keep = dirData;
	dirData = dir.string() + "/";																	// no PFSS/input/ there
	bool started = true;
	const std::string out = quietly([&] { started = f.startComputing(); });
	dirData = keep;
	EXPECT_FALSE(started);
	EXPECT_FALSE(f.isComputing());
	EXPECT_NE(out.find("no magnetogram in"), std::string::npos)										<< out;
	EXPECT_NE(out.find("tools/fetch_external.sh demo"), std::string::npos)							<< out;
}

TEST_F(InterplanetaryMagField_, TheStoredSolutionsAreLookedForOnlyWithASuperconfig)
{
	InterplanetaryMagField &f = field();
	const std::string keep = dirData;
	dirData = dir.string() + "/";
	const std::string out = quietly([&] { f.loadStoredSolutions(); });
	dirData = keep;
	EXPECT_NE(out.find("no PFSS solution computed yet"), std::string::npos)							<< out;
	EXPECT_EQ(out.find("does not exist"), std::string::npos)										<< "not an error: " << out;
	EXPECT_EQ(static_cast<HelioMagfield *>(f.sun)->solutions.numOccupiedSlots, 0u);
}

//------------------------------------------------------------------------------------------------------------
// the start view

TEST_F(InterplanetaryMagField_, TheStartViewWithoutASolutionIsTheSystemFromAbove)
{
	InterplanetaryMagField &f = field();
	ASSERT_EQ(static_cast<HelioMagfield *>(f.sun)->activeSolutionPtr, nullptr);
	f.camera.setPos(Vec3D(12.0, -7.0, 3.0));
	f.pinCamToEarth = true;
	f.startView();
	EXPECT_FLOAT_EQ(f.camera.pos[0], 0.0f);
	EXPECT_FLOAT_EQ(f.camera.pos[1], 0.0f);
	EXPECT_FLOAT_EQ(f.camera.pos[2], 300.0f)														<< "as the star system is made";
	EXPECT_FALSE(f.pinCamToEarth)																	<< "freed from the Earth";
}

TEST_F(InterplanetaryMagField_, TheStartViewWithASolutionIsTheSunCloseUpWithBothKindsOfLines)
{
	InterplanetaryMagField &f	= field();
	HelioMagfield *helio		= static_cast<HelioMagfield *>(f.sun);
	hcPlanet sun;
	DPFSSsolution solution(sun);
	radial(solution, dir / "inv.map");
	f.startView();
	const float overviewFov		= f.camera.projection.fov;

	helio->activeSolutionPtr	= &solution;														// as if loaded and active
	f.showForwMapping			= false;
	f.startView();
	helio->activeSolutionPtr	= nullptr;
	const float distance = std::sqrt(f.camera.pos[0] * f.camera.pos[0] + f.camera.pos[1] * f.camera.pos[1]
									 + f.camera.pos[2] * f.camera.pos[2]);
	EXPECT_NEAR(distance, 10.0f, 1e-4f)																<< "ten drawing units: 15 solar radii";
	EXPECT_GT(f.camera.pos[2], 0.0f)																<< "from north of the ecliptic";
	EXPECT_LT(f.camera.projection.fov, overviewFov)													<< "a narrower view";
	EXPECT_TRUE(f.showInvMapping);
	EXPECT_TRUE(f.showForwMapping)																	<< "the closed lines too";

	f.showForwMapping = false;																		// as the scene is made
	f.startView();																					// none active: the overview again
	EXPECT_FLOAT_EQ(f.camera.pos[2], 300.0f);
	EXPECT_NEAR(f.camera.projection.fov, overviewFov, 1e-5f)										<< "its field of view back";
	EXPECT_FALSE(f.showForwMapping)																	<< "the overview leaves the lines as they are";
}
