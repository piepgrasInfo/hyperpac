// Tests for src/euv — EUVdata, a synoptic EUV map read from a FITS file named after its rotation and wavelength
// (CR2100_195.fits), which pfssSolution's EUV footpoint analysis compares with its solutions. Characterization
// first, against the code as it was (refactor/units/src/euv/plan.md). The GUI classes (EUV spheres in the star
// system) are parked, and their EIT maps (../data/photMaps/eit) are not in the repository.

#include "tests/support/headlessGL.h"	// first: GLEW before GL

#include <gtest/gtest.h>

#include "src/euv.h"
#include "engine/hcImageFITS.h"
#include "engine/hcStarSystem.h"

#include <filesystem>
#include <string>
#include <type_traits>
#include <unistd.h>

namespace {

class EUVfile : public ::testing::Test
{
protected:
	std::filesystem::path dir = std::filesystem::temp_directory_path() / ("hyperpac_test_euv_" + std::to_string(getpid()));
	void SetUp() override { std::filesystem::create_directories(dir); }
	void TearDown() override { std::filesystem::remove_all(dir); }

	// a 4 x 3 map, one pixel negative
	std::string map(const std::string &name)
	{
		hcImageFITS image(4, 3);
		for (uint x = 0; x < 4; ++x)
			for (uint y = 0; y < 3; ++y)
				image(x, y) = 10.0 * x + y + 1.0;
		image(2, 1) = -5.0;
		const std::string path = (dir / name).string();
		EXPECT_TRUE(image.save(path));
		return path;
	}
};

}	// namespace

TEST_F(EUVfile, AMapIsReadWithItsRotationAndWavelength)
{
	EUVdata euv(map("CR2100_195.fits"));
	EXPECT_EQ(euv.crNum, 2100u);
	EXPECT_EQ(euv.wavelength, 195u);
	EXPECT_EQ(euv.height, 1300000.0)														<< "1300 km above the photosphere, every wavelength";
	ASSERT_EQ(euv.data.width, 4u);
	ASSERT_EQ(euv.data.height, 3u);
	EXPECT_EQ(euv.data(3, 2), 33.0);
}

TEST_F(EUVfile, ANegativePixelBecomesAlmostZero)
{
	EUVdata euv(map("CR1975_195A_a.fits"));											// EIT's names have more after the wavelength
	EXPECT_EQ(euv.crNum, 1975u);
	EXPECT_EQ(euv.data(2, 1), 1E-20)														<< "invalid: the analysis skips 1E-20";
	EXPECT_EQ(euv.data(1, 1), 12.0);
}

TEST_F(EUVfile, AFileWithoutRotationAndWavelengthIsNoMap)
{
	// EU1 (refactor/BUGS.md): the report passed the std::string to printf's %s - undefined, garbage printed
	EUVdata euv;
	const std::string path = map("synoptic.fits");
	testing::internal::CaptureStdout();
	testing::internal::CaptureStderr();
	EXPECT_FALSE(euv.init(path));
	const std::string said = testing::internal::GetCapturedStderr() + testing::internal::GetCapturedStdout();
	EXPECT_NE(said.find(path), std::string::npos)											<< said;
	EXPECT_EQ(euv.crNum, 0u);
	EXPECT_EQ(euv.wavelength, 0u);
}

TEST_F(EUVfile, AMissingFileIsNoMap)
{
	EUVdata euv;
	testing::internal::CaptureStdout();
	testing::internal::CaptureStderr();
	EXPECT_FALSE(euv.init((dir / "CR2100_195.fits").string()));
	testing::internal::GetCapturedStderr();
	testing::internal::GetCapturedStdout();
	EXPECT_EQ(euv.crNum, 0u);
	EXPECT_EQ(euv.data.width, 0u);
}

TEST(EUVdata_, ADefaultMapIsEmpty)
{
	const EUVdata euv;
	EXPECT_EQ(euv.crNum, 0u);
	EXPECT_EQ(euv.wavelength, 0u);
	EXPECT_EQ(euv.height, 0.0);
	EXPECT_EQ(euv.data.width, 0u);
}

TEST_F(EUVfile, ACopyIsTheMap)
{
	// the copy constructor called exit(1), the assignment printed "not implemented" and copied nothing
	EUVdata euv(map("CR2100_195.fits"));
	EUVdata copy(euv);
	EXPECT_EQ(copy.crNum, 2100u);
	EXPECT_EQ(copy.wavelength, 195u);
	EXPECT_EQ(copy.height, euv.height);
	ASSERT_EQ(copy.data.width, 4u);
	EXPECT_EQ(copy.data(3, 2), 33.0);
	copy.data(3, 2) = 0.0;
	EXPECT_EQ(euv.data(3, 2), 33.0)																<< "its own pixels";

	EUVdata other;
	other = euv;
	EXPECT_EQ(other.crNum, 2100u);
	EXPECT_EQ(other.data(1, 1), 12.0);
}

TEST_F(EUVfile, DumpPrintsTheWavelength)
{
	EUVdata euv(map("CR2100_195.fits"));
	testing::internal::CaptureStdout();
	euv.dump();
	EXPECT_NE(testing::internal::GetCapturedStdout().find("195 Angstroem"), std::string::npos);
}

//------------------------------------------------------------------------------------------------------------
// an EIT observation: four EUV spheres in the star system (the GUI part, parked)

namespace {

class EITspheres : public HeadlessGL
{
protected:
	std::filesystem::path dir = std::filesystem::temp_directory_path() / ("hyperpac_test_eit_" + std::to_string(getpid()));
	void SetUp() override { HeadlessGL::SetUp(); std::filesystem::create_directories(dir / "maps"); }
	void TearDown() override { std::filesystem::remove_all(dir); }

	void maps(uint cr)		// EIT's four wavelengths, series A_c
	{
		for (const char *wl : {"171", "195", "284", "304"})
		{
			hcImageFITS image(36, 18);
			for (uint x = 0; x < 36; ++x)
				for (uint y = 0; y < 18; ++y)
					image(x, y) = 1.0;
			ASSERT_TRUE(image.save((dir / "maps" / ("CR" + std::to_string(cr) + "_" + wl + "A_c.fits")).string()));
		}
	}
};

}	// namespace

TEST_F(EITspheres, AnObservationWithoutMapsAddsAndLeaksNothing)
{
	// EU4 (refactor/BUGS.md): the four spheres were made with new whatever their maps, never added to the system,
	// asked of it again on the way out, and leaked (LeakSanitizer)
	hcStarSystem system(dir.c_str());
	const uint bodies = system.ssObjects.numOccupiedSlots;
	testing::internal::CaptureStdout();
	testing::internal::CaptureStderr();
	{
		EITobservation none(&system, 3000);												// no rotation has EIT maps that late
		EXPECT_EQ(system.ssObjects.numOccupiedSlots, bodies);
	}
	testing::internal::GetCapturedStderr();
	testing::internal::GetCapturedStdout();
	EXPECT_EQ(system.ssObjects.numOccupiedSlots, bodies);
}

TEST_F(EITspheres, AnObservationsSpheresAreTheSystemsWhileItLasts)
{
	maps(1999);
	hcStarSystem system(dir.c_str());
	const uint bodies = system.ssObjects.numOccupiedSlots;
	{
		EITobservation obs(&system, 1999, (dir / "maps").string() + "/");
		EXPECT_EQ(system.ssObjects.numOccupiedSlots, bodies + 4)								<< "171, 195, 284, 304";
		ASSERT_NE(obs.w195, nullptr);
		EXPECT_EQ(obs.w195->euv.wavelength, 195u);
		EXPECT_EQ(obs.w304->euv.crNum, 1999u);
		obs.setVisibility(W284, false);
		EXPECT_FALSE(obs.w284->visible);
	}
	EXPECT_EQ(system.ssObjects.numOccupiedSlots, bodies)										<< "taken out, destroyed";
}

//------------------------------------------------------------------------------------------------------------
// a solution's field lines at the EUV map's height (the GUI part, parked)

extern std::string dirData;

TEST_F(EITspheres, TheMappingAtTheEUVHeightIsTheSolutions)
{
	// EU3 (refactor/BUGS.md): the mapping was computed with an empty PFSSsolutionInfo ("TODO: substitue")
	// the field lines' downcast of a spherical grid to EllipticalGrid stopped UBSan here (magline's ML1, fixed)
	const std::string keep = dirData;
	dirData = dir.string() + "/";													// the mapping's file goes there
	hcPlanet sun;
	DPFSSsolution solution(sun);
	ASSERT_TRUE(solution.solver.init(true, 14.5 / 15.0, 2.5 * r_sol, 15, 1.0));
	SphericalGrid &grid = *solution.solver.grid;
	solution.info = PFSSsolutionInfo(SynopticInfo(ORIGIN_WSO, 14.5 / 15.0, 2100), sizeof(hcFloat), MODEL_PFSS, METH_NUMERIC,
									 GROUP_KIEL, 2.5 * r_sol, 1.0, 0, grid.numR, grid.numTheta, grid.numPhi);
	for (uint i = 0; i < grid.numGridPoints; ++i)										// a radial field: no solve needed
	{
		const hcFloat r = grid.pos[i][0];
		grid.B[i] = Vec3D(r_sol * r_sol / (r * r), 0.0, 0.0);
	}
	solution.solver.solutionComputed = true;
	EUVdata euv;
	euv.height = 1300000;

	testing::internal::CaptureStdout();
	testing::internal::CaptureStderr();
	const EUVmapSolution mapped(solution, euv);
	testing::internal::GetCapturedStderr();
	testing::internal::GetCapturedStdout();
	dirData = keep;

	EXPECT_EQ(mapped.magmap.info.CRnum, 2100u)													<< "the solution's rotation";
	EXPECT_EQ(mapped.magmap.info.instrument, ORIGIN_WSO);
	EXPECT_EQ(mapped.magmap.numTheta, 10u);
	EXPECT_EQ(mapped.solution, &solution);
	EXPECT_EQ(mapped.euv, &euv);
}

//------------------------------------------------------------------------------------------------------------
// the container of observations (the GUI part, parked)

TEST_F(EITspheres, AnAnalysisOfARotationNotObservedReportsSo)
{
	// EU5 (refactor/BUGS.md): footpointAnalysis checked the last observation visited, not whether one matched
	if (std::filesystem::exists("../config/crlist"))
		ASSERT_TRUE(crInfoList::initStaticMembers());										// rotations with dates
	hcStarSystem system(dir.c_str());
	EITcontainer observations(&system);
	testing::internal::CaptureStdout();
	testing::internal::CaptureStderr();
	ASSERT_TRUE(observations.appendObservation(1999));										// its maps missing: no spheres
	EXPECT_FALSE(observations.appendObservation(1999))										<< "once";
	PFSSsolution solution;
	solution.info = PFSSsolutionInfo(SynopticInfo(ORIGIN_WSO, 14.5 / 15.0, 2100), sizeof(hcFloat), MODEL_PFSS,
									 METH_NUMERIC, GROUP_KIEL, 2.5 * r_sol, 1.0, 0, 15, 87, 175);
	const bool analysed = observations.footpointAnalysis(solution, 10, 20);
	const std::string said = testing::internal::GetCapturedStdout() + testing::internal::GetCapturedStderr();
	EXPECT_FALSE(analysed)																	<< "rotation 2100 is not observed";
	EXPECT_NE(said.find("2100"), std::string::npos)											<< said;
	EXPECT_EQ(observations.numElements, 1u);
	EXPECT_TRUE(observations.setVisibility(1999, W171, true));
	EXPECT_FALSE(observations.setVisibility(2100, W171, true));
}

//------------------------------------------------------------------------------------------------------------
// the contract, after the refactoring

static_assert(std::is_default_constructible_v<EUVdata> && std::is_copy_constructible_v<EUVdata>
			  && std::is_copy_assignable_v<EUVdata>, "a map is a value");
static_assert(!std::is_default_constructible_v<EITobservation> && !std::is_copy_constructible_v<EITobservation>
			  && !std::is_default_constructible_v<DEUVdata> && !std::is_copy_constructible_v<DEUVdata>
			  && !std::is_copy_constructible_v<EITcontainer> && !std::is_copy_constructible_v<EUVmapSolution>,
			  "the GUI classes are made for a system and not copied: they printed or exited when they were");
static_assert(!std::is_convertible_v<std::string, DEUVdata> && !std::is_convertible_v<hcStarSystem *, EITcontainer>);

TEST_F(EITspheres, AnObservationWithoutASystemHasNoSpheres)
{
	maps(1999);
	EITobservation alone(nullptr, 1999, (dir / "maps").string() + "/");
	EXPECT_EQ(alone.w171, nullptr)																<< "nowhere to put them";
	EXPECT_EQ(alone.rotInfo.CRnum, 1999u);
}

TEST_F(EITspheres, AContainerKeepsOneObservationPerRotationInOrder)
{
	hcStarSystem system(dir.c_str());
	EITcontainer observations(&system);
	ASSERT_TRUE(observations.appendObservation(2001));
	ASSERT_TRUE(observations.appendObservation(1999));
	ASSERT_TRUE(observations.appendObservation(2000));
	EXPECT_FALSE(observations.appendObservation(2000));
	ASSERT_EQ(observations.numElements, 3u);
	EXPECT_EQ(observations.elements[0]->rotInfo.CRnum, 1999u);
	EXPECT_EQ(observations.elements[2]->rotInfo.CRnum, 2001u);
}
