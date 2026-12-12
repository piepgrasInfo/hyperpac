// HelioMagfield: the Sun of the star-system scene with its PFSS solutions - loaded from the superconfig, filed by
// Carrington rotation and observatory, one of them active for the scene's date and drawn turned with the Sun.
// Characterization first, against the code as it was (refactor/units/src/helioMagfield/plan.md). Its solutions are
// GL objects: the tests run in a headless GL context.

#include "tests/support/headlessGL.h"	// first: GLEW before GL

#include <gtest/gtest.h>

#include "src/helioMagfield.h"
#include "src/carRotInfo.h"
#include "engine/hcConstants.h"
#include "engine/hcProgress.h"

#include <filesystem>
#include <fstream>
#include <functional>
#include <memory>
#include <string>
#include <type_traits>
#include <unistd.h>

extern std::string dirData;

namespace fs = std::filesystem;

namespace {

#if defined(__SANITIZE_ADDRESS__)
constexpr bool sanitized = true;
#else
constexpr bool sanitized = false;
#endif

const std::string cfg2066 = "../data/PFSS/output/2066/2066_MDI_Kiel_PFSS2.50_GridSph_35x87x175_config.cfg";

std::string quietly(const std::function<void()> &f)
{
	testing::internal::CaptureStdout();
	testing::internal::CaptureStderr();
	f();
	std::string out = testing::internal::GetCapturedStdout();
	out += testing::internal::GetCapturedStderr();
	return out;
}

class HelioMagfield_ : public HeadlessGL
{
protected:
	fs::path dir;
	std::string keepData;

	void SetUp() override
	{
		HeadlessGL::SetUp();
		dir = fs::temp_directory_path() / ("HelioMagfield-" + std::to_string(getpid()) + "-"
										   + ::testing::UnitTest::GetInstance()->current_test_info()->name());
		fs::create_directories(dir / "PFSS");
		keepData = dirData;
		dirData  = dir.string() + "/";								// the superconfig is looked for there
		ASSERT_TRUE(crInfoList::initStaticMembers());				// the rotations' dates
	}
	void TearDown() override
	{
		dirData = keepData;
		fs::remove_all(dir);
	}

	[[nodiscard]] std::string work() const { return (dir / "work").string(); }

	// a solution filed under a rotation and an observatory, not loaded: the filing is what is tested
	static DPFSSsolution *file(HelioMagfield &helio, uint rotation, originID observatory)
	{
		auto *solution				= new DPFSSsolution(helio);
		solution->info.CRnum		= rotation;
		solution->info.instrument	= observatory;
		const int slot				= helio.solutions.appendElement(*solution);
		EXPECT_TRUE(helio.crInfo.appendObservation(rotation, observatory, slot));
		return solution;
	}

	// an hour into a rotation, by the table's dates
	static hcDate during(HelioMagfield &helio, uint rotation)
	{
		const crListElement *element = helio.crInfo.getcrListElement(rotation);
		EXPECT_NE(element, nullptr);
		return element->timeStart + 3600LL * hcDate::facSec;
	}
};

}	// namespace

//------------------------------------------------------------------------------------------------------------
// making one

TEST_F(HelioMagfield_, ItMakesItsWorkFolderWithAnOutputFolder)
{
	std::unique_ptr<HelioMagfield> helio;
	quietly([&] { helio = std::make_unique<HelioMagfield>(work()); });
	EXPECT_TRUE(fs::is_directory(dir / "work"));
	EXPECT_TRUE(fs::is_directory(dir / "work" / "output"));
	EXPECT_EQ(helio->workDir, work());
}

TEST_F(HelioMagfield_, ItIsTheSunWithNoSolutionYet)
{
	std::unique_ptr<HelioMagfield> helio;
	quietly([&] { helio = std::make_unique<HelioMagfield>(work()); });
	EXPECT_EQ(helio->name, "Sun_h");
	EXPECT_DOUBLE_EQ(helio->radius, r_sol);
	EXPECT_EQ(helio->preferredObservatory, ORIGIN_WSO);
	EXPECT_EQ(helio->activeSolutionPtr, nullptr);
	EXPECT_EQ(helio->solutions.numOccupiedSlots, 0u);
}

//------------------------------------------------------------------------------------------------------------
// loading

TEST_F(HelioMagfield_, EveryEntryOfTheSuperconfigIsTried)
{
	{
		std::ofstream config(dir / "PFSS" / "superconfig.cfg");
		config << "first.cfg\nsecond.cfg\n";
	}
	std::unique_ptr<HelioMagfield> helio;
	quietly([&] { helio = std::make_unique<HelioMagfield>(work()); });
	bool read = false;
	const std::string out = quietly([&] { read = helio->loadSolutionsFromSuperconfig(); });
	EXPECT_TRUE(read);
	EXPECT_NE(out.find("first.cfg"), std::string::npos)											<< out;
	EXPECT_NE(out.find("second.cfg"), std::string::npos)										<< out;
	EXPECT_EQ(helio->solutions.numOccupiedSlots, 0u)												<< "neither exists";
	EXPECT_EQ(helio->activeSolutionPtr, nullptr);
}

TEST_F(HelioMagfield_, TheSuperconfigsLastEntryIsTriedWithoutANewline)
{
	// HM5: the read stopped at the end of the file before trying the entry it had just read - a superconfig without a
	// final newline lost its last solution
	{
		std::ofstream config(dir / "PFSS" / "superconfig.cfg");
		config << "first.cfg\nsecond.cfg";
	}
	std::unique_ptr<HelioMagfield> helio;
	quietly([&] { helio = std::make_unique<HelioMagfield>(work()); });
	const std::string out = quietly([&] { (void)helio->loadSolutionsFromSuperconfig(); });
	EXPECT_NE(out.find("second.cfg"), std::string::npos)										<< out;
}

TEST_F(HelioMagfield_, NoSuperconfigIsReported)
{
	std::unique_ptr<HelioMagfield> helio;
	quietly([&] { helio = std::make_unique<HelioMagfield>(work()); });
	bool read = true;
	const std::string out = quietly([&] { read = helio->loadSolutionsFromSuperconfig(); });
	EXPECT_FALSE(read);
	EXPECT_NE(out.find("superconfig.cfg"), std::string::npos)									<< out;
}

TEST_F(HelioMagfield_, ASolutionIsLoadedAndFiledUnderItsRotation)
{
	if (!fs::exists(cfg2066))
		GTEST_SKIP() << "no CR 2066 solution in ../data/PFSS/output/2066";
	if (sanitized)
		GTEST_SKIP() << "a load stops in hcTextureStruct::sphericalPadding (refactor/BUGS.md)";
	dirData = keepData;																		// the solution's files are the data's
	std::unique_ptr<HelioMagfield> helio;													// and its folder, as scene 2's
	quietly([&] { helio = std::make_unique<HelioMagfield>("../data/PFSS"); });
	bool loaded = false;
	const std::string out = quietly([&] { loaded = helio->loadSolutionFromConfigFile(cfg2066); });
	ASSERT_TRUE(loaded)																				<< out;
	EXPECT_EQ(helio->solutions.numOccupiedSlots, 1u);
	const crListElement *element = helio->crInfo.getcrListElement(2066);
	ASSERT_NE(element, nullptr);
	EXPECT_EQ(element->numMDI, 1u);
}

TEST_F(HelioMagfield_, AConfigThatDoesNotLoadIsReportedAndNotFiled)
{
	std::unique_ptr<HelioMagfield> helio;
	quietly([&] { helio = std::make_unique<HelioMagfield>(work()); });
	bool loaded = true;
	const std::string out = quietly([&] { loaded = helio->loadSolutionFromConfigFile((dir / "none.cfg").string()); });
	EXPECT_FALSE(loaded);
	EXPECT_NE(out.find("cannot not be loaded"), std::string::npos)								<< out;
	EXPECT_EQ(helio->solutions.numOccupiedSlots, 0u);
}

//------------------------------------------------------------------------------------------------------------
// the active solution

TEST_F(HelioMagfield_, TheActiveSolutionIsThePreferredObservatorysForTheDate)
{
	std::unique_ptr<HelioMagfield> helio;
	quietly([&] { helio = std::make_unique<HelioMagfield>(work()); });
	DPFSSsolution *wso = nullptr, *hmi = nullptr, *other = nullptr;
	quietly([&] {
		other	= file(*helio, 2065, ORIGIN_WSO);
		hmi		= file(*helio, 2066, ORIGIN_SDOHMI);
		wso		= file(*helio, 2066, ORIGIN_WSO);
	});
	helio->determineActiveSolution(during(*helio, 2066));
	EXPECT_EQ(helio->activeSolutionPtr, wso)														<< "WSO preferred";
	helio->determineActiveSolution(during(*helio, 2065));
	EXPECT_EQ(helio->activeSolutionPtr, other);

	helio->preferredObservatory = ORIGIN_SDOHMI;
	helio->determineActiveSolution(during(*helio, 2066));
	EXPECT_EQ(helio->activeSolutionPtr, hmi);

	helio->determineActiveSolution(during(*helio, 2066) + 50LL * 86400 * hcDate::facSec);	// a rotation later
	EXPECT_EQ(helio->activeSolutionPtr, nullptr)													<< "none filed for it";
}

TEST_F(HelioMagfield_, WithoutThePreferredObservatoryAnotherOfTheRotationIsActive)
{
	std::unique_ptr<HelioMagfield> helio;
	quietly([&] { helio = std::make_unique<HelioMagfield>(work()); });
	DPFSSsolution *gong = nullptr;
	quietly([&] {
		file(*helio, 2065, ORIGIN_WSO);
		gong = file(*helio, 2066, ORIGIN_NSOGONG);
	});
	helio->determineActiveSolution(during(*helio, 2066));
	EXPECT_EQ(helio->activeSolutionPtr, gong);
}

TEST_F(HelioMagfield_, ARotationWithOnlyADailyMapShowsItsOwn)
{
	// HM4: the fallback knew WSO, KPVT, GONG, MDI and HMI - for a rotation with only a daily MDI map it returned the
	// first slot's solution, another rotation's
	std::unique_ptr<HelioMagfield> helio;
	quietly([&] { helio = std::make_unique<HelioMagfield>(work()); });
	DPFSSsolution *daily = nullptr;
	quietly([&] {
		file(*helio, 2065, ORIGIN_WSO);
		daily = file(*helio, 2066, ORIGIN_SOHOMDI_DAILY);
	});
	helio->determineActiveSolution(during(*helio, 2066));
	EXPECT_EQ(helio->activeSolutionPtr, daily);
}

TEST_F(HelioMagfield_, TogglingGoesThroughTheRotationsSolutions)
{
	// HM2: toggleSolutions leaked its two lists on every call (LeakSanitizer); it runs under it now
	std::unique_ptr<HelioMagfield> helio;
	quietly([&] { helio = std::make_unique<HelioMagfield>(work()); });
	DPFSSsolution *wso = nullptr, *hmi = nullptr;
	quietly([&] {
		wso = file(*helio, 2066, ORIGIN_WSO);
		hmi = file(*helio, 2066, ORIGIN_SDOHMI);
	});
	const hcDate date = during(*helio, 2066);
	helio->determineActiveSolution(date);
	ASSERT_EQ(helio->activeSolutionPtr, wso);
	helio->toggleSolutions(date, true);
	EXPECT_EQ(helio->activeSolutionPtr, hmi);
	helio->toggleSolutions(date, true);
	EXPECT_EQ(helio->activeSolutionPtr, wso)														<< "wrapped round";
	helio->toggleSolutions(date, false);
	EXPECT_EQ(helio->activeSolutionPtr, hmi)														<< "backwards, wrapped";
}

// HM1: the default constructor, the copy constructor and the assignment printed "must not be used" and ended the
// program (exit(1)); only VisMagfield's own exiting constructors used one
static_assert(!std::is_default_constructible_v<HelioMagfield>, "made with its work folder");
static_assert(!std::is_copy_constructible_v<HelioMagfield> && !std::is_copy_assignable_v<HelioMagfield>, "not copied");

//------------------------------------------------------------------------------------------------------------
// the contract

static_assert(!std::is_convertible_v<std::string, HelioMagfield>, "explicit: a folder name is no Sun");
static_assert(std::has_virtual_destructor_v<HelioMagfield>, "virtual through hcPlanet: a body of the star system");
static_assert(!std::is_move_constructible_v<HelioMagfield>, "nor moved: its solutions point back at it");

//------------------------------------------------------------------------------------------------------------
// computing: the batch scene 2's key X and the program's --compute run (the solve and the mappings themselves are
// test_laplaceSolver's, test_magMapping's and test_pfssSolution's - on 35 shells they take minutes)

TEST_F(HelioMagfield_, TheMagnetogramsAreAFoldersRegularFiles)
{
	EXPECT_EQ(HelioMagfield::numMagnetograms((dir / "nowhere").string()), 0u)					<< "no folder: none, and no error";
	const fs::path input = dir / "PFSS" / "input";
	fs::create_directories(input / "period1");
	EXPECT_EQ(HelioMagfield::numMagnetograms(input.string()), 0u)								<< "a subfolder is none";
	std::ofstream(input / "synop_Ml_0.2066.fits") << "x";
	std::ofstream(input / "WSO.2066.F.txt") << "x";
	EXPECT_EQ(HelioMagfield::numMagnetograms(input.string()), 2u);
	EXPECT_EQ(HelioMagfield::numMagnetograms(input.string() + "/"), 2u);
}

TEST_F(HelioMagfield_, ABatchWithoutMagnetogramsRunsToItsEndAndFinishesItsProgress)
{
	fs::create_directories(dir / "PFSS" / "input");
	fs::create_directories(dir / "PFSS" / "output");
	hcProgress progress;
	bool done = false;
	const std::string out = quietly([&] { done = HelioMagfield::batchRotationComputing((dir / "PFSS" / "input").string() + "/", &progress); });
	EXPECT_TRUE(done)																			<< out;
	const hcProgress::Snapshot ended = progress.snapshot();
	EXPECT_FALSE(ended.running)																	<< "finished";
	EXPECT_EQ(ended.steps, 0u)																	<< "five steps a magnetogram: none";
	EXPECT_EQ(ended.step, 0u);
	EXPECT_NE(out.find("done after"), std::string::npos)										<< out;
}

TEST_F(HelioMagfield_, ABatchAskedToStopBeforeItBeganDoesNothingAndSaysItDidNotEnd)
{
	fs::create_directories(dir / "PFSS" / "input");
	std::ofstream(dir / "PFSS" / "input" / "synop_Ml_0.2066.fits") << "not read: stopped before";
	hcProgress progress;
	progress.requestStop();																		// while its thread was still getting going
	bool done = true;
	const std::string out = quietly([&] { done = HelioMagfield::batchRotationComputing((dir / "PFSS" / "input").string() + "/", &progress); });
	EXPECT_FALSE(done);
	EXPECT_FALSE(progress.snapshot().running)													<< "finished all the same";
	EXPECT_EQ(progress.snapshot().steps, 5u)													<< "five steps a magnetogram were planned";
	EXPECT_EQ(progress.snapshot().step, 0u)														<< "none begun";
	EXPECT_NE(out.find("stopped after"), std::string::npos)										<< out;
	EXPECT_FALSE(fs::exists(dir / "PFSS" / "output"))											<< "nothing written";
}

TEST_F(HelioMagfield_, ABatchRunsWithoutAProgressToo)
{
	fs::create_directories(dir / "PFSS" / "input");
	fs::create_directories(dir / "PFSS" / "output");
	bool done = false;
	quietly([&] { done = HelioMagfield::batchRotationComputing((dir / "PFSS" / "input").string() + "/"); });
	EXPECT_TRUE(done);
}

TEST_F(HelioMagfield_, ASolutionListedTwiceOrReadAgainIsLoadedOnce)
{
	if (!fs::exists(cfg2066))
		GTEST_SKIP() << "no CR 2066 solution in ../data/PFSS/output/2066";
	if (sanitized)
		GTEST_SKIP() << "a load stops in hcTextureStruct::sphericalPadding (refactor/BUGS.md)";
	// the solution's files in the test's dirData, where its configuration's name is the one the Sun compares
	const fs::path from	= fs::path(cfg2066).parent_path();
	const fs::path out	= dir / "PFSS" / "output" / "2066";
	fs::create_directories(out);
	const std::string stem = "2066_MDI_Kiel_PFSS2.50_GridSph_35x87x175";
	for (const char *suffix : {"_config.cfg", "_grid.bin", "_synPhotMagfield.fits", "_SinLatMap2.50comp_res15x30.map",
							   "_SinLatMap1.00comp_res15x30.map"})
		if (fs::exists(from / (stem + suffix)))													// a missing map is made
			fs::copy_file(from / (stem + suffix), out / (stem + suffix));
	const std::string cfg = dirData + "PFSS/output/2066/" + stem + "_config.cfg";
	std::ofstream(dir / "PFSS" / "superconfig.cfg") << cfg << "\n" << cfg << "\n";

	std::unique_ptr<HelioMagfield> helio;
	quietly([&] { helio = std::make_unique<HelioMagfield>(work()); });
	quietly([&] { (void)helio->loadSolutionsFromSuperconfig(); });
	EXPECT_EQ(helio->solutions.numOccupiedSlots, 1u)											<< "listed twice";
	ASSERT_NE(helio->activeSolutionPtr, nullptr);
	quietly([&] { (void)helio->loadSolutionsFromSuperconfig(); });
	EXPECT_EQ(helio->solutions.numOccupiedSlots, 1u)											<< "read again: the key I, or a computation's end";
}
