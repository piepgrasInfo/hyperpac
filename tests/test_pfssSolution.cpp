// Characterization tests for src/pfssSolution and src/pfssSolution_batches: a PFSS solution - its magnetogram, its
// solver's grid and its description - computed, saved beside its configuration and the superconfig, and loaded back.
// Written before the refactoring, against the code as it was (refactor/units/src/pfssSolution/plan.md); the deferred
// findings (PS1-PS5) are pinned where a test can see them.
//
// A solution is made here by spherical harmonics - no GPU - from the CR 2066 MDI magnetogram in ../data (the tests run
// in bin/), on 8 shells (20 latitudes, 40 longitudes), in a temporary dirData. The tests skip without the magnetogram.
#include <gtest/gtest.h>
#include "src/pfssSolution.h"
#include "src/pfss.h"
#include "src/carRotInfo.h"
#include "src/filenames.h"
#include "engine/hcConstants.h"
#include "engine/hcProgress.h"
#include <cuda_runtime.h>
#include <algorithm>
#include <filesystem>
#include <fstream>
#include <sstream>
#include <string>
#include <type_traits>
#include <unistd.h>
#include <vector>

extern std::string dirData;
namespace fs = std::filesystem;

namespace {

const fs::path magnetogram = fs::absolute("../data/PFSS/input/synop_Ml_0.2066.fits");

// a temporary dirData with a copy of the magnetogram in input/, the previous one restored on the way out
struct TempData
{
	fs::path dir		= fs::temp_directory_path() / ("pfssSolution-" + std::to_string(getpid()) + "-"
						  + ::testing::UnitTest::GetInstance()->current_test_info()->name());
	std::string keep	= dirData;

	TempData()
	{
		fs::create_directories(dir / "input");
		fs::copy_file(magnetogram, input());
		dirData = dir.string() + "/";
	}
	~TempData() { dirData = keep; fs::remove_all(dir); }
	fs::path input() const { return dir / "input" / "synop_Ml_0.2066.fits"; }
	fs::path solutionDir() const { return dir / "PFSS" / "output" / "2066"; }
};

std::string text(const fs::path &path)
{
	std::ifstream in(path);
	std::stringstream s;
	s << in.rdbuf();
	return s.str();
}

std::vector<std::string> filesIn(const fs::path &dir)
{
	std::vector<std::string> names;
	for (const auto &entry : fs::recursive_directory_iterator(dir))
		if (entry.is_regular_file())
			names.push_back(fs::relative(entry.path(), dir).string());
	std::sort(names.begin(), names.end());
	return names;
}

class pfssSolution : public ::testing::Test
{
protected:
	static void SetUpTestSuite() { (void)crInfoList::initStaticMembers(); }		// the rotations' dates

	void SetUp() override
	{
		if (!fs::exists(magnetogram))
			GTEST_SKIP() << "no " << magnetogram;
	}

	// the solution by spherical harmonics of order 9 on 8 shells, its console output swallowed
	static bool computeSHC(PFSSsolution &solution, const fs::path &input)
	{
		testing::internal::CaptureStdout();
		testing::internal::CaptureStderr();
		const bool ok = solution.computeKielSHC(input.string(), 9, 2.5 * r_sol, 8);
		(void)testing::internal::GetCapturedStderr();
		(void)testing::internal::GetCapturedStdout();
		return ok;
	}
};

}	// namespace

TEST_F(pfssSolution, ADefaultSolutionHasNoGridAndNoSolution)
{
	const PFSSsolution solution;
	EXPECT_EQ(solution.solver.grid, nullptr);
	EXPECT_FALSE(solution.solver.solutionComputed);
	EXPECT_EQ(solution.info.CRnum, 0u);
}

TEST_F(pfssSolution, ItsFolderMustBeSet)
{
	PFSSsolution solution;
	const std::string keep = dirData;
	dirData = "";
	testing::internal::CaptureStderr();
	EXPECT_FALSE(solution.isDirSet());
	EXPECT_NE(testing::internal::GetCapturedStderr().find("output directory has not been set"), std::string::npos);
	dirData = keep;
	EXPECT_TRUE(solution.isDirSet());
}

TEST_F(pfssSolution, ASolutionBySphericalHarmonicsIsSavedBesideItsConfiguration)
{
	const TempData data;
	PFSSsolution solution;
	ASSERT_TRUE(computeSHC(solution, data.input()));
	EXPECT_TRUE(solution.solver.solutionComputed);
	ASSERT_NE(solution.solver.grid, nullptr);
	EXPECT_EQ(solution.solver.grid->numR, 8u);
	EXPECT_EQ(solution.solver.grid->numTheta, 20u);
	EXPECT_EQ(solution.solver.grid->numPhi, 40u);
	EXPECT_EQ(solution.info.CRnum, 2066u);
	const std::string name = "2066_MDI_Kiel_PFSS2.50_SHC09_8x20x40_";
	EXPECT_EQ(solution.getFilenameConfig(), (data.solutionDir() / (name + "config.cfg")).string());
	EXPECT_EQ(solution.getFilenameGrid(), (data.solutionDir() / (name + "grid.bin")).string());
	EXPECT_EQ(solution.getFilenamePhotMagfield(), (data.solutionDir() / (name + "synPhotMagfield.fits")).string());
	EXPECT_EQ(filesIn(data.dir), (std::vector<std::string>{"PFSS/output/2066/" + name + "config.cfg",
														   "PFSS/output/2066/" + name + "grid.bin",
														   "PFSS/output/2066/" + name + "synPhotMagfield.fits",
														   "PFSS/superconfig.cfg", "input/synop_Ml_0.2066.fits"}))
		<< "PS3 (deferred): no coefficient file - it goes to dirData/2066/, which nobody creates";
	EXPECT_EQ(text(data.dir / "PFSS" / "superconfig.cfg"), solution.getFilenameConfig() + "\n");
	std::string config = text(solution.getFilenameConfig());
	const std::size_t produced = config.find("produced_at ");
	ASSERT_NE(produced, std::string::npos);
	config.erase(produced, config.find('\n', produced) + 1 - produced);					// its own test: when
	const std::size_t comptime = config.find("comptime ");									// the seconds it took
	ASSERT_NE(comptime, std::string::npos);
	EXPECT_EQ(config.substr(comptime, config.find('\n', comptime) - comptime),
			  "comptime " + std::to_string(solution.info.computationTime));
	config.erase(comptime, config.find('\n', comptime) + 1 - comptime);
	EXPECT_EQ(config,
			  "rotationNum 2066\ninstrument MDI\nmodel PFSS\nmethod SHC\ncomputed_by Kiel\n"
			  "solutionSteps 0\norderSHC 9\nnumR 8\nnumTheta 20\nnumPhi 40\n"
			  "sinLatGrid 1\nmaxSinLat 0.971296\nupperR 1.73875e+09\ngeometricFactor 1.16499\nellipticity 1\nsizeofFloat 8\n");
}

TEST_F(pfssSolution, ASavedSolutionLoadsBack)
{
	const TempData data;
	PFSSsolution saved;
	ASSERT_TRUE(computeSHC(saved, data.input()));
	PFSSsolution loaded;
	testing::internal::CaptureStdout();
	testing::internal::CaptureStderr();
	const bool ok = loaded.load(saved.getFilenameConfig());
	(void)testing::internal::GetCapturedStderr();
	(void)testing::internal::GetCapturedStdout();
	ASSERT_TRUE(ok);
	EXPECT_TRUE(loaded.solver.solutionComputed);
	EXPECT_EQ(loaded.info.CRnum, 2066u);
	EXPECT_DOUBLE_EQ(loaded.info.rss, saved.info.rss);
	EXPECT_NEAR(loaded.info.maxSinLat, saved.info.maxSinLat, 1E-6)							<< "the config's 6 digits";
	ASSERT_NE(loaded.solver.grid, nullptr);
	EXPECT_EQ(loaded.solver.grid->numGridPoints, saved.solver.grid->numGridPoints);
	uint differing = 0;
	for (uint i = 0; i < saved.solver.grid->numGridPoints; ++i)
		differing += loaded.solver.grid->B[i] != saved.solver.grid->B[i];
	EXPECT_EQ(differing, 0u);
}

TEST_F(pfssSolution, AMissingConfigurationDoesNotLoad)
{
	const TempData data;
	PFSSsolution solution;
	testing::internal::CaptureStdout();
	testing::internal::CaptureStderr();
	EXPECT_FALSE(solution.load((data.dir / "none_config.cfg").string()));
	EXPECT_NE(testing::internal::GetCapturedStderr().find("does not exist"), std::string::npos);
	(void)testing::internal::GetCapturedStdout();
	EXPECT_FALSE(solution.solver.solutionComputed);
}

TEST_F(pfssSolution, TheSuperconfigListsEachSolutionOnceAndKeepsTheOthers)
{
	const TempData data;
	fs::create_directories(data.dir / "PFSS");
	std::ofstream(data.dir / "PFSS" / "superconfig.cfg") << "another_config.cfg\n";
	PFSSsolution solution;
	ASSERT_TRUE(computeSHC(solution, data.input()));
	testing::internal::CaptureStdout();
	EXPECT_TRUE(solution.save());
	(void)testing::internal::GetCapturedStdout();
	EXPECT_EQ(text(data.dir / "PFSS" / "superconfig.cfg"), "another_config.cfg\n" + solution.getFilenameConfig() + "\n");
}

TEST_F(pfssSolution, ASecondComputationBySphericalHarmonicsComputesAgain)
{
	// PS3 (deferred): it looks for its coefficient file to skip the work, and that file is never written
	const TempData data;
	PFSSsolution solution;
	ASSERT_TRUE(computeSHC(solution, data.input()));
	testing::internal::CaptureStdout();
	testing::internal::CaptureStderr();
	EXPECT_TRUE(solution.computeKielSHC(data.input().string(), 9, 2.5 * r_sol, 8));
	(void)testing::internal::GetCapturedStderr();
	EXPECT_EQ(testing::internal::GetCapturedStdout().find("already exists"), std::string::npos);
	EXPECT_EQ(solution.getMagneticMappingFilename(MagMapping()).rfind(data.dir.string() + "//2066/", 0), 0u)
		<< "the mappings named in dirData/<CR>/ too";
}

TEST_F(pfssSolution, AMissingMagnetogramIsNotComputed)
{
	const TempData data;
	PFSSsolution solution;
	testing::internal::CaptureStderr();
	EXPECT_FALSE(solution.computeKielSHC((data.dir / "none.fits").string(), 9, 2.5 * r_sol, 8));
	EXPECT_FALSE(solution.computeKielGrid((data.dir / "none.fits").string(), "", 2.5 * r_sol, 8, 1.0));
	EXPECT_NE(testing::internal::GetCapturedStderr().find("does not exist"), std::string::npos);
	EXPECT_EQ(solution.solver.grid, nullptr);
}

TEST_F(pfssSolution, AMappingIsTimedFromItsStart)
{
	// PS1 (refactor/BUGS.md): multiMapSolution never set its start - a default hcDate, J2000: "took 849499099 s"
	// the field lines' downcast of a spherical grid to EllipticalGrid stopped UBSan here (magline's ML1, fixed)
	const TempData data;
	PFSSsolution solution;
	ASSERT_TRUE(computeSHC(solution, data.input()));
	testing::internal::CaptureStdout();
	testing::internal::CaptureStderr();
	EXPECT_TRUE(solution.multiMapSolution(4, 8, false, true, true));
	(void)testing::internal::GetCapturedStderr();
	const std::string out = testing::internal::GetCapturedStdout();
	// its own message: each height's MagMapping reports its own time first (J2000's too, until magMapping's MM2)
	const std::size_t heights = out.find(" s to compute all heights");
	ASSERT_NE(heights, std::string::npos)													<< out;
	const std::size_t at = out.rfind("took ", heights);
	ASSERT_NE(at, std::string::npos);
	EXPECT_LT(std::stod(out.substr(at + 5)), 3600.0)										<< out.substr(at, 60);
	const std::string name = "PFSS/output/2066/2066_MDI_Kiel_PFSS2.50_SHC09_8x20x40_SinLatMap";
	const std::vector<std::string> files = filesIn(data.dir);
	EXPECT_EQ(std::count_if(files.begin(), files.end(), [&name](const std::string &f){ return f.rfind(name, 0) == 0; }),
			  12)																			<< "two heights' maps, in the solution's folder";
}

TEST_F(pfssSolution, TheStanfordComparisonOfMissingFilesFails)
{
	// PS2 (deferred): its message prints the file name's std::string through %s - garbage, not checked here
	const TempData data;
	PFSSsolution solution;
	testing::internal::CaptureStdout();
	EXPECT_FALSE(solution.loadAndMapStanfordSHC("no_such_photfile", "no_such_coeffs", 8, 4, 8, false));
	(void)testing::internal::GetCapturedStdout();
}

TEST_F(pfssSolution, TheSourceSurfaceStudyComputesNothing)
{
	// PS4 (deferred): its call puts false in the map's resolution and 1.0 in the scale method - the remesh refuses
	const TempData data;
	PFSSsolution solution;
	testing::internal::CaptureStdout();
	testing::internal::CaptureStderr();
	solution.paramStudyRss((data.dir / "input").string().c_str(), 8, 20, 40, 4, 8);
	EXPECT_NE(testing::internal::GetCapturedStderr().find("reaches beyond a pole"), std::string::npos);
	(void)testing::internal::GetCapturedStdout();
	EXPECT_FALSE(fs::exists(data.dir / "PFSS" / "output"));
}

TEST_F(pfssSolution, TheAnalyticComparisonEndsTheProgram)
{
	// PS5 (deferred): compareAnaInter calls exit(1) on its first file
	const TempData data;
	GTEST_FLAG_SET(death_test_style, "threadsafe");
	EXPECT_EXIT({
		PFSSsolution solution;
		solution.compareAnaInter((data.dir / "input").string().c_str());
	}, testing::ExitedWithCode(1), "");
}

TEST_F(pfssSolution, ItsDumpTellsItsDescription)
{
	const TempData data;
	PFSSsolution solution;
	ASSERT_TRUE(computeSHC(solution, data.input()));
	testing::internal::CaptureStdout();
	solution.dump();
	const std::string out = testing::internal::GetCapturedStdout();
	EXPECT_NE(out.find("dumping PFSSsolution"), std::string::npos);
	EXPECT_NE(out.find("2066"), std::string::npos);
}

TEST_F(pfssSolution, ASolutionOnTheGridIsComputedOnTheGPU)
{
	int devices = 0;
#if defined(__SANITIZE_ADDRESS__)
	GTEST_SKIP() << "no CUDA device to the sanitizers";
#endif
	if (cudaGetDeviceCount(&devices) != cudaSuccess || devices == 0)
		GTEST_SKIP() << "no CUDA device";
	const TempData data;
	PFSSsolution solution;
	hcProgress progress;
	solution.progress = &progress;
	progress.start(1);
	testing::internal::CaptureStdout();
	testing::internal::CaptureStderr();
	const bool ok = solution.computeKielGrid(data.input().string(), "", 2.5 * r_sol, 8, 1.0);
	(void)testing::internal::GetCapturedStderr();
	(void)testing::internal::GetCapturedStdout();
	ASSERT_TRUE(ok);
	EXPECT_EQ(progress.snapshot().step, 1u);
	EXPECT_EQ(progress.snapshot().label, "CR 2066: solving Laplace's equation on the GPU")		<< "the solve is a step";
	EXPECT_TRUE(solution.solver.solutionComputed);
	EXPECT_GT(solution.info.solutionSteps, 0u);
	const std::string config = text(solution.getFilenameConfig());
	EXPECT_NE(config.find("method GridSph\n"), std::string::npos)								<< config;
	EXPECT_EQ(config.find("produced_at 1969"), std::string::npos)								<< "it records when";
	EXPECT_TRUE(fs::exists(solution.getFilenameGrid()));
}

TEST_F(pfssSolution, ASolutionInAFolderWithDigitsLoadsBack)
{
	// PS9 (refactor/BUGS.md): load() read the solution's description from the configuration's whole path, so a folder
	// named like run_12345_x gave the rotation 2345 - and the magnetogram and grid of a solution that does not exist
	const TempData data;
	const std::string keep = dirData;
	dirData = (data.dir / "run_12345_x").string() + "/";
	PFSSsolution saved;
	ASSERT_TRUE(computeSHC(saved, data.input()));
	PFSSsolution loaded;
	testing::internal::CaptureStdout();
	testing::internal::CaptureStderr();
	const bool ok = loaded.load(saved.getFilenameConfig());
	(void)testing::internal::GetCapturedStderr();
	(void)testing::internal::GetCapturedStdout();
	dirData = keep;
	EXPECT_TRUE(ok);
	EXPECT_EQ(loaded.info.CRnum, 2066u);
	EXPECT_EQ(loaded.info.instrument, ORIGIN_SOHOMDI);
}

TEST_F(pfssSolution, ASolutionBySphericalHarmonicsRecordsWhenItWasComputed)
{
	// PS10 (refactor/BUGS.md): computeKielSHC left the description's "not computed" date - its configuration said
	// produced_at 1969-12-31T235917Z (1970 in TT), as no other solution's does
	const TempData data;
	const hcDate before = hcDate::now();
	PFSSsolution solution;
	ASSERT_TRUE(computeSHC(solution, data.input()));
	EXPECT_GE(solution.info.dateComputed, before);
	EXPECT_LE(solution.info.dateComputed, hcDate::now());
	EXPECT_EQ(text(solution.getFilenameConfig()).find("produced_at 1969"), std::string::npos);
}

//------------------------------------------------------------------------------------------------------------
// the contract (pass F)

static_assert(!std::is_copy_constructible_v<PFSSsolution> && !std::is_copy_assignable_v<PFSSsolution>,
			  "its solver is not copied");
static_assert(!std::is_move_constructible_v<PFSSsolution>,	"nor moved: a polymorphic base nothing moves");
static_assert(std::has_virtual_destructor_v<PFSSsolution>,	"DPFSSsolution derives");

TEST_F(pfssSolution, ItsFilesAreNamedFromAConstSolution)
{
	const TempData data;
	PFSSsolution solution;
	ASSERT_TRUE(computeSHC(solution, data.input()));
	const PFSSsolution &named = solution;
	EXPECT_TRUE(PFSSsolution::isDirSet());
	EXPECT_EQ(fs::path(named.getFilenameConfig()).parent_path(), data.solutionDir());
	EXPECT_EQ(fs::path(named.getFilenameGrid()).parent_path(), data.solutionDir());
	EXPECT_EQ(fs::path(named.getFilenamePhotMagfield()).parent_path(), data.solutionDir());
	EXPECT_NE(named.getMagneticMappingFilename(MagMapping()), "");
}

TEST_F(pfssSolution, AMagnetogramIsRemeshedToTheDescriptionsGridAndSaved)
{
	const TempData data;
	PFSSsolution solution;
	uint numTheta = 0, numPhi = 0;
	hcFloat factor = 0.0;
	SphericalGrid::getOptimalGridParameters(8, r_sol, 2.5 * r_sol, factor, numTheta, numPhi);
	solution.info.init(SynopticInfo(), sizeof(hcFloat), MODEL_PFSS, METH_NUMERIC, GROUP_KIEL, 2.5 * r_sol, 1.0, 0, 8,
					   numTheta, numPhi);
	testing::internal::CaptureStdout();
	testing::internal::CaptureStderr();
	const bool ok = solution.loadPhotBoundary(data.input().string());
	(void)testing::internal::GetCapturedStderr();
	(void)testing::internal::GetCapturedStdout();
	ASSERT_TRUE(ok);
	EXPECT_EQ(solution.photBoundary.width, numPhi);
	EXPECT_EQ(solution.photBoundary.height, numTheta);
	EXPECT_EQ(solution.info.CRnum, 2066u)															<< "the magnetogram's description";
	ASSERT_NE(solution.solver.grid, nullptr);
	EXPECT_EQ(solution.solver.grid->numR, 8u);
	EXPECT_TRUE(fs::exists(solution.getFilenamePhotMagfield()));
	EXPECT_FALSE(solution.solver.solutionComputed);
}
TEST_F(pfssSolution, TheStanfordSolutionIsRefusedForItsEllipticityOfZero)
{
	// PS11 (deferred, refactor/units/src/pfssSolution/stanford-message.pdf): loadAndMapStanfordSHC describes its
	// solution with the ellipticity 0, which the solver refuses - it never gets past the magnetogram (loadAndMapCSSS too)
	const TempData data;
	PFSSsolution_SHC_sun stanford;
	stanford.init(9, 2.5 * r_sol);
	stanford.g[1][0] = 100.0;
	const std::string coefficients = (data.dir / "WSO.2066.F.txt").string();
	stanford.exportCoefficients(coefficients.c_str());
	PFSSsolution solution;
	testing::internal::CaptureStdout();
	testing::internal::CaptureStderr();
	EXPECT_FALSE(solution.loadAndMapStanfordSHC(data.input().string(), coefficients, 8, 4, 8, false));
	EXPECT_NE(testing::internal::GetCapturedStderr().find("ellipticity 0.0 not allowed"), std::string::npos);
	(void)testing::internal::GetCapturedStdout();
	EXPECT_EQ(solution.solver.grid, nullptr);
}

TEST_F(pfssSolution, AStoredMagnetogramIsNotWrittenAgainWhileASolutionHasItOpen)
{
	// PS12 (refactor/BUGS.md): a loaded solution keeps its magnetogram's file open. Computing the rotation again
	// removed that file and made it anew under its name; CFITSIO, which finds a file opened twice by its name, put
	// the new file's keys into the removed one, and the stored magnetogram - without MAXSINLA - never loaded again
	const TempData data;
	PFSSsolution shown;																			// as the scene's: stays open
	ASSERT_TRUE(computeSHC(shown, data.input()));
	const std::string stored = shown.getFilenamePhotMagfield();
	ASSERT_NE(text(stored).find("MAXSINLA"), std::string::npos);
	const auto written = fs::last_write_time(stored);
	{
		PFSSsolution again;																		// the key X, the rotation computed already
		ASSERT_TRUE(computeSHC(again, data.input()));
	}
	EXPECT_NE(text(stored).find("MAXSINLA"), std::string::npos)								<< "the file on disk kept its keys";
	EXPECT_EQ(fs::last_write_time(stored), written)											<< "it was not written again";

	// one that does not load - cut off - is written anew
	fs::resize_file(stored, 2880);
	shown.photBoundary.clear();																	// nobody has it open
	PFSSsolution repaired;
	ASSERT_TRUE(computeSHC(repaired, data.input()));
	EXPECT_NE(text(stored).find("MAXSINLA"), std::string::npos);
	EXPECT_GT(fs::file_size(stored), 2880u);
}

//------------------------------------------------------------------------------------------------------------
// progress and stopping (PFSSsolution::progress)

TEST_F(pfssSolution, MappingReportsAStepAHeightAndSkipsWhatIsStored)
{
	const TempData data;
	PFSSsolution solution;
	ASSERT_TRUE(computeSHC(solution, data.input()));
	hcProgress progress;
	solution.progress = &progress;
	progress.start(2);
	testing::internal::CaptureStdout();
	testing::internal::CaptureStderr();
	EXPECT_TRUE(solution.multiMapSolution(4, 8, false, true, true));
	hcProgress::Snapshot now = progress.snapshot();
	EXPECT_EQ(now.step, 2u)																		<< "the source surface, then the photosphere";
	EXPECT_EQ(now.label, "CR 2066: tracing 32 field lines from the photosphere");
	EXPECT_DOUBLE_EQ(now.fraction, 1.0);

	progress.start(2);																			// again: both are stored now
	EXPECT_TRUE(solution.multiMapSolution(4, 8, false, true, true));
	(void)testing::internal::GetCapturedStderr();
	(void)testing::internal::GetCapturedStdout();
	now = progress.snapshot();
	EXPECT_EQ(now.step, 2u)																		<< "counted";
	EXPECT_TRUE(now.label.empty())																<< "but not begun";
}

TEST_F(pfssSolution, AStoppedMappingSavesNothing)
{
	const TempData data;
	PFSSsolution solution;
	ASSERT_TRUE(computeSHC(solution, data.input()));
	hcProgress progress;
	solution.progress = &progress;
	progress.start(2);
	progress.requestStop();
	testing::internal::CaptureStdout();
	testing::internal::CaptureStderr();
	EXPECT_FALSE(solution.multiMapSolution(4, 8, false, true, true));
	(void)testing::internal::GetCapturedStderr();
	(void)testing::internal::GetCapturedStdout();
	for (const std::string &name : filesIn(data.dir))
		EXPECT_EQ(name.find(".map"), std::string::npos)											<< name;
}

TEST_F(pfssSolution, ABatchLeavesTheFilesAfterAStop)
{
	const TempData data;
	PFSSsolution solution;
	hcProgress progress;
	solution.progress = &progress;
	progress.start(5);
	progress.requestStop();
	testing::internal::CaptureStdout();
	testing::internal::CaptureStderr();
	EXPECT_TRUE(solution.batchKielGrid((data.dir / "input").string(), 2.5 * r_sol, 8));
	(void)testing::internal::GetCapturedStderr();
	(void)testing::internal::GetCapturedStdout();
	EXPECT_EQ(progress.snapshot().step, 0u)														<< "no solve begun";
	EXPECT_FALSE(fs::exists(data.solutionDir()))												<< "nothing computed";
}
