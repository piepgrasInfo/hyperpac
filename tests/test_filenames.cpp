// Tests for src/filenames — the names of the PFSS project's files: solutions, magnetic mappings, EUV maps and their
// analyses, built from a solution's parameters and read back from a name; and the configuration file that moves
// the data directory. Characterization first, against the code as it was (refactor/units/src/filenames/plan.md).
//
// The functions read the program's globals dirData and dirConfig (main.cpp; tests/support/globals.cpp): "../data/"
// and "../config/". A test that changes them puts them back.

#include <gtest/gtest.h>

#include "src/filenames.h"
#include "src/pfssSolutionInfo.h"
#include "engine/hcConstants.h"

#include <filesystem>
#include <fstream>
#include <iterator>
#include <sstream>
#include <stdexcept>
#include <string>
#include <unistd.h>

extern std::string dirData;
extern std::string dirConfig;

namespace {

PFSSsolutionInfo solution(originID origin = ORIGIN_WSO, methodID method = METH_NUMERIC, hcFloat ell = 1.0,
						  uint orderSHC = 0, uint dailyID = 0, hcFloat rss = 2.5)
{
	return PFSSsolutionInfo(SynopticInfo(origin, 0.0, 2100, dailyID), sizeof(hcFloat), MODEL_PFSS, method, GROUP_KIEL,
							rss * r_sol, ell, orderSHC, 35, 87, 175);
}

// the globals as the tests found them, put back at the end of the scope
struct KeepDirs
{
	std::string data = dirData, config = dirConfig;
	~KeepDirs() { dirData = data; dirConfig = config; }
};

}	// namespace

//------------------------------------------------------------------------------------------------------------
// a solution's name

TEST(filenames, ASolutionIsNamedByItsParameters)
{
	EXPECT_EQ(getFilename_pfssSolutionInfo(solution()), "2100_WSO_Kiel_PFSS2.50_GridSph_35x87x175_");
	EXPECT_EQ(getFilename_pfssSolutionInfo(solution(ORIGIN_SDOHMI, METH_ELLIPTICAL, 1.5)),
			  "2100_HMI_Kiel_PFSS2.50_GridEll1.50_35x87x175_");
	EXPECT_EQ(getFilename_pfssSolutionInfo(solution(ORIGIN_NSOGONG, METH_SHC, 1.0, 9)),
			  "2100_GONG_Kiel_PFSS2.50_SHC09_35x87x175_");
}

TEST(filenames, ADailyMapsSolutionCarriesItsDailyID)
{
	EXPECT_EQ(getFilename_pfssSolutionInfo(solution(ORIGIN_SOHOMDI_DAILY, METH_NUMERIC, 1.0, 0, 12345)),
			  "2100_MDIDAILY00012345_Kiel_PFSS2.50_GridSph_35x87x175_");
	EXPECT_EQ(getFilename_pfssSolutionInfo(solution(ORIGIN_WSO, METH_NUMERIC, 1.0, 0, 12345)),
			  "2100_WSO_Kiel_PFSS2.50_GridSph_35x87x175_")									<< "only daily maps";
}

TEST(filenames, ADailyIDOfNineDigitsGivesNoName)
{
	testing::internal::CaptureStderr();
	EXPECT_EQ(getFilename_pfssSolutionInfo(solution(ORIGIN_SOHOMDI_DAILY, METH_NUMERIC, 1.0, 0, 100000000)), "");
	EXPECT_NE(testing::internal::GetCapturedStderr().find("100000000"), std::string::npos);
}

TEST(filenames, TheSolutionsFilesAreItsNameAndAnEnding)
{
	const PFSSsolutionInfo info = solution();
	const std::string name = getFilename_pfssSolutionInfo(info);
	EXPECT_EQ(getFilename_pfssSolutionConfig(info), name + "config.cfg");
	EXPECT_EQ(getFilename_pfssSolutionBin(info), name + "grid.bin");
	EXPECT_EQ(getFilename_harmonicCoeff(info), name + "harm.coeff");
	EXPECT_EQ(getFilename_photMagfield(info), name + "synPhotMagfield.fits");
}

TEST(filenames, ASolutionsNameIsReadBack)
{
	PFSSsolutionInfo read;
	ASSERT_TRUE(getParamFromFN_pfssSolutionInfo("../data/PFSS/2100_HMI_Kiel_CSSS2.50_GridEll1.50_35x87x175_grid.bin", read));
	EXPECT_EQ(read.CRnum, 2100u);
	EXPECT_EQ(read.instrument, ORIGIN_SDOHMI);
	EXPECT_EQ(read.group, GROUP_KIEL);
	EXPECT_EQ(read.model, MODEL_CSSS);
	EXPECT_NEAR(read.rss, 2.5 * r_sol, 1.0);
	EXPECT_EQ(read.method, METH_ELLIPTICAL);
	EXPECT_NEAR(read.ell, 1.5, 1E-6);
	EXPECT_EQ(read.numR, 35u);
	EXPECT_EQ(read.numTheta, 87u);
	EXPECT_EQ(read.numPhi, 175u);
	EXPECT_EQ(read.sizeofFloat, sizeof(hcFloat));

	ASSERT_TRUE(getParamFromFN_pfssSolutionInfo("2100_WSO_Stanford_PFSS2.00_SHC09_35x87x175_", read));
	EXPECT_EQ(read.method, METH_SHC);
	EXPECT_EQ(read.orderSHC, 9u);
	EXPECT_EQ(read.group, GROUP_STANFORD);

	EXPECT_FALSE(getParamFromFN_pfssSolutionInfo("photMaps/WSO.2100.F.txt", read));
}

TEST(filenames, AnEllipticityBelowOneIsReadAsOneOverTwoDecimals)
{
	PFSSsolutionInfo read;
	ASSERT_TRUE(getParamFromFN_pfssSolutionInfo("2100_WSO_Kiel_PFSS2.50_GridEll0.75_35x87x175_", read));
	EXPECT_NEAR(read.ell, 1.0 / 1.33, 1E-12)												<< "0.75 written for 1/1.33";
}

TEST(filenames, ADailyMapsNameIsReadBack)
{
	// FM1 (refactor/BUGS.md): the observatory's letters, then the daily ID's digits
	PFSSsolutionInfo read;
	ASSERT_TRUE(getParamFromFN_pfssSolutionInfo("2100_MDIDAILY00012345_Kiel_PFSS2.50_GridSph_35x87x175_", read));
	EXPECT_EQ(read.instrument, ORIGIN_SOHOMDI_DAILY);
	EXPECT_EQ(read.dailyID, 12345u);

	ASSERT_TRUE(getParamFromFN_pfssSolutionInfo(getFilename_pfssSolutionInfo(solution(ORIGIN_VER_DAILY, METH_NUMERIC, 1.0,
																					  0, 20100101)), read));
	EXPECT_EQ(read.instrument, ORIGIN_VER_DAILY)											<< "the round trip";
	EXPECT_EQ(read.dailyID, 20100101u);

	ASSERT_TRUE(getParamFromFN_pfssSolutionInfo("2100_WSO_Kiel_PFSS2.50_GridSph_35x87x175_", read));
	EXPECT_EQ(read.instrument, ORIGIN_WSO);
	EXPECT_EQ(read.dailyID, 0u);
}

TEST(filenames, AFarSourceSurfaceAHighOrderAndAHighMappingAreNamedAndReadBack)
{
	// FM2 (refactor/BUGS.md): the names were written with more digits than their patterns read, and exit(1) followed
	PFSSsolutionInfo read;
	const std::string far = getFilename_pfssSolutionInfo(solution(ORIGIN_WSO, METH_NUMERIC, 1.0, 0, 0, 15.0));
	EXPECT_EQ(far, "2100_WSO_Kiel_PFSS15.00_GridSph_35x87x175_")							<< "a CSSS model's distance";
	ASSERT_TRUE(getParamFromFN_pfssSolutionInfo(far, read));
	EXPECT_NEAR(read.rss, 15.0 * r_sol, 1.0);

	const std::string shc = getFilename_pfssSolutionInfo(solution(ORIGIN_WSO, METH_SHC, 1.0, 120));
	EXPECT_EQ(shc, "2100_WSO_Kiel_PFSS2.50_SHC120_35x87x175_");
	ASSERT_TRUE(getParamFromFN_pfssSolutionInfo(shc, read));
	EXPECT_EQ(read.orderSHC, 120u);

	const std::string ell = getFilename_pfssSolutionInfo(solution(ORIGIN_WSO, METH_ELLIPTICAL, 12.5));
	ASSERT_TRUE(getParamFromFN_pfssSolutionInfo(ell, read));
	EXPECT_NEAR(read.ell, 12.5, 1E-6);

	PFSSsolutionInfo info;
	hcFloat height = 0.0;
	bool sinLat = false, comp = false;
	uint resTheta = 0, resPhi = 0;
	const std::string map = getFilename_magMappingBin(solution(ORIGIN_WSO, METH_NUMERIC, 1.0, 0, 0, 15.0), 12.0 * r_sol,
													 true, true, 90, 180);
	EXPECT_NE(map.find("SinLatMap12.00comp_res90x180.map"), std::string::npos)				<< map;
	ASSERT_TRUE(getParamFromFN_magMapping(map, info, height, sinLat, comp, resTheta, resPhi));
	EXPECT_NEAR(height, 12.0 * r_sol, 1.0);
}

TEST(filenames, ANameThatDoesNotReadBackThrows)
{
	// decided at the gate: the self-check threw no exception but ended the program (exit(1))
	PFSSsolutionInfo info = solution();
	info.model = MODEL_UNKNOWN;													// "UnknownModel": neither PFSS nor CSSS
	EXPECT_THROW((void)getFilename_pfssSolutionInfo(info), std::logic_error);
	EXPECT_THROW((void)getFilename_magMappingBin(info, 1.5 * r_sol, true, true, 90, 180), std::logic_error);
}

//------------------------------------------------------------------------------------------------------------
// magnetic mappings

TEST(filenames, AMappingIsNamedAfterItsSolutionHeightAndResolution)
{
	const PFSSsolutionInfo info = solution();
	const std::string stem = "../data/PFSS/output/2100/2100_WSO_Kiel_PFSS2.50_GridSph_35x87x175_SinLatMap1.50comp_res90x180";
	EXPECT_EQ(getFilename_magMappingBin(info, 1.5 * r_sol, true, true, 90, 180), stem + ".map");
	EXPECT_EQ(getFilename_magMappingASCII(info, 1.5 * r_sol, true, true, 90, 180), stem + ".asc");
	EXPECT_EQ(getFilename_magMappingImg(info, 1.5 * r_sol, true, true, 90, 180), stem + ".bmp");
	EXPECT_EQ(getFilename_magMappingFootImg(info, 1.5 * r_sol, true, true, 90, 180), stem + "_foot.bmp");
	EXPECT_EQ(getFilename_magMappingExpansion(info, 1.5 * r_sol, true, true, 90, 180), stem + "_expansion.fits");
	EXPECT_EQ(getFilename_magMappingExpansionBitmap(info, 1.5 * r_sol, true, true, 90, 180), stem + "_expansion.bmp");
	EXPECT_EQ(getFilename_magMappingMagfield_r(info, 1.5 * r_sol, true, true, 90, 180), stem + "_br.fits");
	EXPECT_EQ(getFilename_magMappingMagfield_t(info, 1.5 * r_sol, true, true, 90, 180), stem + "_bt.fits");
	EXPECT_EQ(getFilename_magMappingMagfield_p(info, 1.5 * r_sol, true, true, 90, 180), stem + "_bp.fits");
	EXPECT_EQ(getFilename_magMappingBin(info, 2.5 * r_sol, false, false, 45, 90),
			  "../data/PFSS/output/2100/2100_WSO_Kiel_PFSS2.50_GridSph_35x87x175_LinLatMap2.50world_res45x90.map");
}

TEST(filenames, AMappingsNameIsReadBack)
{
	PFSSsolutionInfo info;
	hcFloat height = 0.0;
	bool sinLat = false, comp = false;
	uint resTheta = 0, resPhi = 0;
	ASSERT_TRUE(getParamFromFN_magMapping(getFilename_magMappingBin(solution(), 1.5 * r_sol, true, true, 90, 180), info,
										  height, sinLat, comp, resTheta, resPhi));
	EXPECT_EQ(info.CRnum, 2100u);
	EXPECT_NEAR(height, 1.5 * r_sol, 1.0);
	EXPECT_TRUE(sinLat);
	EXPECT_TRUE(comp);
	EXPECT_EQ(resTheta, 90u);
	EXPECT_EQ(resPhi, 180u);

	ASSERT_TRUE(getParamFromFN_magMapping("2100_WSO_Kiel_PFSS2.50_GridSph_35x87x175_LinLatMap2.50world_res45x90.map", info,
										  height, sinLat, comp, resTheta, resPhi));
	EXPECT_FALSE(sinLat);
	EXPECT_FALSE(comp);
	EXPECT_FALSE(getParamFromFN_magMapping("2100_WSO_Kiel_PFSS2.50_GridSph_35x87x175_grid.bin", info, height, sinLat,
										   comp, resTheta, resPhi))								<< "a solution, no mapping";
}

//------------------------------------------------------------------------------------------------------------
// what a file is

TEST(filenames, AFilesTypeIsToldByItsName)
{
	const std::string name = "2100_WSO_Kiel_PFSS2.50_GridSph_35x87x175_";
	EXPECT_TRUE(isFileType_pfssSolutionConfig(name + "config.cfg"));
	EXPECT_TRUE(isFileType_pfssSolutionBin(name + "grid.bin"));
	EXPECT_TRUE(isFileType_harmonicCoeff(name + "harm.coeff"));
	EXPECT_TRUE(isFileType_photMagfield(name + "synPhotMagfield.fits"));
	EXPECT_FALSE(isFileType_pfssSolutionConfig(name + "grid.bin"));
	EXPECT_FALSE(isFileType_pfssSolutionBin(name + "config.cfg"));
	EXPECT_FALSE(isFileType_harmonicCoeff("harm.coeff"))										<< "no solution's name";

	const std::string map = name + "SinLatMap1.50comp_res90x180";
	EXPECT_TRUE(isFileType_magMappingBin(map + ".map"));
	EXPECT_TRUE(isFileType_magMappingAscii(map + ".asc"));
	EXPECT_TRUE(isFileType_magMappingImg(map + ".bmp"));
	EXPECT_TRUE(isFileType_magMappingFootImg(map + "_foot.bmp"));
	EXPECT_FALSE(isFileType_magMappingImg(map + "_foot.bmp"))									<< "a footpoint image";
	EXPECT_FALSE(isFileType_magMappingBin(map + ".asc"));
	EXPECT_TRUE(isFileType_pfssSolutionConfig("2100_wso_kiel_pfss2.50_gridsph_35x87x175_CONFIG.CFG"))	<< "any case";
}

TEST(filenames, AMagnetogramsObservatoryIsToldByItsName)
{
	EXPECT_EQ(getOriginIDfromPhotFilename("../data/photMaps/WSO.2100.F.txt"), ORIGIN_WSO);
	EXPECT_EQ(getOriginIDfromPhotFilename("hmi.synoptic_ml_720s.2100.synopml.fits"), ORIGIN_SDOHMI);
	EXPECT_EQ(getOriginIDfromPhotFilename("m1900f.fits"), ORIGIN_NSOKPVT);
	EXPECT_EQ(getOriginIDfromPhotFilename("synop_Ml_0.1900.fits"), ORIGIN_SOHOMDI);
	EXPECT_EQ(getOriginIDfromPhotFilename("mrmqs100101t1234c2093_000.fits"), ORIGIN_NSOGONG);
	EXPECT_EQ(getOriginIDfromPhotFilename("mdisynop.123456.fits"), ORIGIN_SOHOMDI_DAILY);
	EXPECT_EQ(getOriginIDfromPhotFilename("verdaily20100101.fits"), ORIGIN_VER_DAILY);
	EXPECT_EQ(getOriginIDfromPhotFilename("2100_WSO_Kiel_PFSS2.50_GridSph_35x87x175_synPhotMagfield.fits"), ORIGIN_OWN);
	testing::internal::CaptureStderr();
	EXPECT_EQ(getOriginIDfromPhotFilename("photo.jpg"), ORIGIN_UNKNOWN);
	EXPECT_NE(testing::internal::GetCapturedStderr().find("photo.jpg"), std::string::npos);
}

//------------------------------------------------------------------------------------------------------------
// EUV

TEST(filenames, AnEUVMapIsEITsUntilRotation2055AndAIAsAfter)
{
	EXPECT_EQ(getDir_EUVdata(2055), "../data/photMaps/eit/");
	EXPECT_EQ(getDir_EUVdata(2056), "../data/photMaps/aia/");
	EXPECT_EQ(getFilename_EUVdata(1975, W195), "../data/photMaps/eit/CR1975_195A_a.fits");
	EXPECT_EQ(getFilename_EUVdata(1989, W284), "../data/photMaps/eit/CR1989_284A_b.fits");
	EXPECT_EQ(getFilename_EUVdata(2000, W171), "../data/photMaps/eit/CR2000_171A_c.fits");
	EXPECT_EQ(getFilename_EUVdata(2100, W193), "../data/photMaps/aia/CR2100_193.fits");
	EXPECT_EQ(getFilename_EUVdata(2100, W304), "../data/photMaps/aia/CR2100_304.fits");
}

TEST(filenames, TheEUVAnalysisFilesNameObservatoryWavelengthAndThreshold)
{
	const PFSSsolutionInfo info = solution();
	const std::string name = getFilename_pfssSolutionInfo(info);
	const std::string prefix = "../data/2100/EIT" + getStringFromEUVid(W195) + "_lat0.300000_";
	EXPECT_EQ(getFilename_EUVimg("EIT", W195, info, 0.3), prefix + "euvmap.fits");
	EXPECT_EQ(getFilename_EUVfootpoints("EIT", W195, info, 0.3), prefix + name + "_backmap.fits");
	EXPECT_EQ(getFilename_EUVforwOpen("EIT", W195, info, 0.3), prefix + name + "_forwmapOpen.fits");
	EXPECT_EQ(getFilename_EUVforwClose("EIT", W195, info, 0.3), prefix + name + "_forwmapClose.fits");
	EXPECT_EQ(getFilename_EUVfootpointSummary(info, 0.3), name + "_fpSummary_thresh0.30.fs");
}

TEST(filenames, AnAIAMapIsFoundForThreeWavelengths)
{
	EXPECT_EQ(getFilename_AIA("aia", W171, 2100), "aia/CR2100_171.fits");
	EXPECT_EQ(getFilename_AIA("aia", W195, 2100), "aia/CR2100_195.fits");
	EXPECT_EQ(getFilename_AIA("aia", W304, 2100), "aia/CR2100_304.fits");
	testing::internal::CaptureStderr();
	EXPECT_EQ(getFilename_AIA("aia", W284, 2100), "");
	EXPECT_FALSE(testing::internal::GetCapturedStderr().empty());
}

//------------------------------------------------------------------------------------------------------------
// the analyses

TEST(filenames, AnAnalysisIsNamedAfterSpacecraftRotationsInstrumentsAndModel)
{
	EXPECT_EQ(getFilenameAnalysisXB("out", SC_ACE, 2050, 2060, INST_ACE_MAG4MIN, INST_ACE_SWEPAM_full, 2.5, METH_NUMERIC, 1.0),
			  "out/XuBorovsky_ACE_CR2050-CR2060_MAG_4min_SWEPAM_full_rss2.50_Spheric");
	EXPECT_EQ(getFilenameAnalysisSWspeed("out", SC_ULYSSES, 1900, 1910, INST_ULYSSES_VHMFGM, INST_ULYSSES_SWICS, 2.0,
										 METH_ELLIPTICAL, 1.25),
			  "out/SWspeed_ULYSSES_CR1900-CR1910_VHMFGM_SWICS_rss2.00_Elliptic_ell1.25");
	EXPECT_EQ(getFilenameAnalysisXB("out", SC_STEREOA, 2050, 2060, INST_STEREO_MAG1MIN, INST_STEREO_PLASTIC, 2.5, METH_SHC, 1.0),
			  "out/XuBorovsky_STEREO-A_CR2050-CR2060_MAG_1min_PLASTIC_rss2.50_SHC");
	testing::internal::CaptureStderr();
	EXPECT_EQ(getFilenameAnalysisXB("out", SC_SOHO, 2050, 2060, INST_SOHO_EIT171, INST_ACE_SWEPAM_full, 2.5, METH_SHC, 1.0), "")
																						<< "no spacecraft's instrument";
	EXPECT_NE(testing::internal::GetCapturedStderr().find("EIT_171"), std::string::npos);
}

//------------------------------------------------------------------------------------------------------------
// configuration

TEST(filenames, TheConfigurationsFilesAreInItsDirectories)
{
	EXPECT_EQ(getFilename_crlist(), "../config/crlist");
	EXPECT_EQ(getFilename_superconfig(), "../data/PFSS/superconfig.cfg");
}

TEST(filenames, ADirectoryIsJoinedWithOneSeparator)
{
	// FM3 (refactor/BUGS.md): dirData + "PFSS/..." needed a trailing slash, dirData + "/PFSS/..." doubled it
	const KeepDirs keep;
	dirData		= "../data";
	dirConfig	= "../config";
	EXPECT_EQ(getFilename_magMappingBin(solution(), 1.5 * r_sol, true, true, 90, 180),
			  "../data/PFSS/output/2100/2100_WSO_Kiel_PFSS2.50_GridSph_35x87x175_SinLatMap1.50comp_res90x180.map");
	EXPECT_EQ(getFilename_superconfig(), "../data/PFSS/superconfig.cfg");
	EXPECT_EQ(getFilename_crlist(), "../config/crlist");
	EXPECT_EQ(getFilename_EUVimg("EIT", W195, solution(), 0.3),
			  "../data/2100/EIT" + getStringFromEUVid(W195) + "_lat0.300000_euvmap.fits");
	EXPECT_EQ(getFilenameAnalysisXB("out/", SC_ACE, 2050, 2060, INST_ACE_MAG4MIN, INST_ACE_SWEPAM_full, 2.5, METH_NUMERIC,
									1.0), "out/XuBorovsky_ACE_CR2050-CR2060_MAG_4min_SWEPAM_full_rss2.50_Spheric");
	EXPECT_EQ(getFilename_AIA("aia/", W171, 2100), "aia/CR2100_171.fits");
}

TEST(filenames, AConfigurationFileSetsTheDirectories)
{
	const KeepDirs keep;
	const auto dir = std::filesystem::temp_directory_path() / ("hyperpac_test_filenames_" + std::to_string(getpid()));
	std::filesystem::create_directories(dir / "config");
	const auto file = dir / "pfss.cfg";
	std::ofstream(file) << "dirData " << (dir / "data").string() << "\ndirConfig " << (dir / "config").string() << "\n";

	EXPECT_TRUE(setConfig(file.string()));
	EXPECT_EQ(dirData, (dir / "data").string());
	EXPECT_EQ(dirConfig, (dir / "config").string());
	EXPECT_TRUE(std::filesystem::is_directory(dir / "data"))									<< "made";
	std::filesystem::remove_all(dir);
}

TEST(filenames, AConfigurationWithoutADirectoryFails)
{
	const KeepDirs keep;
	const auto dir = std::filesystem::temp_directory_path() / ("hyperpac_test_filenames_" + std::to_string(getpid()));
	std::filesystem::create_directories(dir);
	const auto file = dir / "pfss.cfg";
	std::ofstream(file) << "dirConfig " << (dir / "nowhere").string() << "\n";
	dirData = "";

	testing::internal::CaptureStderr();
	EXPECT_FALSE(setConfig(file.string()))														<< "no dirData, and dirConfig does not exist";
	EXPECT_FALSE(setConfig((dir / "missing.cfg").string()));
	testing::internal::GetCapturedStderr();
	std::filesystem::remove_all(dir);
}

TEST(filenames, TheMainHeaderNamesTheProgramAndItsVersion)
{
	const std::string header = getHeader_main();
	EXPECT_NE(header.find("# Major Version number        " + std::to_string(PFSS_VER_MAJ)), std::string::npos)	<< header;
	EXPECT_NE(header.find("# Minor Version number        " + std::to_string(PFSS_VER_MIN)), std::string::npos)	<< header;
	EXPECT_NE(header.find("# Patch Version number        " + std::to_string(VERSION_PATCH)), std::string::npos)	<< header;
	EXPECT_NE(header.find("# File generated"), std::string::npos);
	EXPECT_EQ(header.back(), '\n');
}

//------------------------------------------------------------------------------------------------------------
// the contract, after the refactoring

TEST(filenames, EveryNameReadsBackIntoItsSolution)
{
	// not ORIGIN_OWN: its name "OWN" is written and read back as unknown - EN4, deferred (refactor/BUGS.md, src/enum)
	const originID origins[]	= {ORIGIN_WSO, ORIGIN_NSOGONG, ORIGIN_NSOKPVT, ORIGIN_SOHOMDI, ORIGIN_SOHOMDI_DAILY,
								   ORIGIN_VER_DAILY, ORIGIN_SDOHMI};
	const methodID methods[]	= {METH_NUMERIC, METH_ELLIPTICAL, METH_SHC};
	const modelID models[]		= {MODEL_PFSS, MODEL_CSSS};
	const hcFloat surfaces[]	= {1.5, 2.5, 12.25};
	for (const originID origin : origins)
		for (const methodID method : methods)
			for (const modelID model : models)
				for (const hcFloat rss : surfaces)
				{
					PFSSsolutionInfo info = solution(origin, method, 1.75, 21, 1234, rss);
					info.model = model;
					const std::string name = getFilename_pfssSolutionInfo(info);
					PFSSsolutionInfo read;
					ASSERT_TRUE(getParamFromFN_pfssSolutionInfo(name, read))									<< name;
					EXPECT_EQ(read.CRnum, info.CRnum)															<< name;
					EXPECT_EQ(read.instrument, origin)															<< name;
					const bool daily = origin == ORIGIN_SOHOMDI_DAILY || origin == ORIGIN_VER_DAILY;
					EXPECT_EQ(read.dailyID, daily ? 1234u : 0u)												<< name;
					EXPECT_EQ(read.group, info.group)															<< name;
					EXPECT_EQ(read.model, model)																<< name;
					EXPECT_NEAR(read.rss, info.rss, 1E-5 * r_sol)												<< name;
					EXPECT_EQ(read.method, method)																<< name;
					if (method == METH_ELLIPTICAL)	EXPECT_NEAR(read.ell, 1.75, 1E-6)							<< name;
					if (method == METH_SHC)			EXPECT_EQ(read.orderSHC, 21u)								<< name;
					EXPECT_EQ(read.numR, info.numR)																<< name;
					EXPECT_EQ(read.numTheta, info.numTheta)														<< name;
					EXPECT_EQ(read.numPhi, info.numPhi)															<< name;
				}
}

TEST(filenames, ANameThatIsNoSolutionsLeavesTheInfoAlone)
{
	PFSSsolutionInfo read = solution(ORIGIN_SDOHMI, METH_SHC, 1.0, 9);
	EXPECT_FALSE(getParamFromFN_pfssSolutionInfo("../data/photMaps/hmi.synoptic_ml_720s.2100.synopml.fits", read));
	EXPECT_EQ(read.instrument, ORIGIN_SDOHMI);
	EXPECT_EQ(read.orderSHC, 9u);
}

TEST(filenames, NoFileIsOfAnotherFilesType)
{
	const std::string name = "2100_WSO_Kiel_PFSS2.50_GridSph_35x87x175_";
	const std::string map = name + "SinLatMap1.50comp_res90x180";
	const std::string files[] = {name + "config.cfg", name + "grid.bin", name + "harm.coeff", name + "synPhotMagfield.fits",
								 map + ".map", map + ".asc", map + ".bmp", map + "_foot.bmp"};
	bool (*const types[])(const std::string &) = {isFileType_pfssSolutionConfig, isFileType_pfssSolutionBin,
												  isFileType_harmonicCoeff, isFileType_photMagfield, isFileType_magMappingBin,
												  isFileType_magMappingAscii, isFileType_magMappingImg,
												  isFileType_magMappingFootImg};
	for (uint f = 0; f < std::size(files); ++f)
		for (uint t = 0; t < std::size(types); ++t)
			EXPECT_EQ(types[t](files[f]), f == t)															<< files[f] << ", type " << t;
}

TEST(filenames, EveryLineOfTheMainHeaderIsAComment)
{
	std::istringstream lines(getHeader_main());
	std::string line;
	uint n = 0;
	while (std::getline(lines, line))
	{
		EXPECT_EQ(line.front(), '#')																			<< line;
		++n;
	}
	EXPECT_EQ(n, 6u);	// the program, the author, major, minor and patch version, the time
}
