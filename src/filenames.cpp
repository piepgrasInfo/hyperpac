#include "src/filenames.h"

#include "engine/hcConstants.h"
#include "engine/hcTime.h"
#include "engine/hcTools.h"

#include <charconv>
#include <cmath>
#include <fstream>
#include <iostream>
#include <iomanip>
#include <regex>
#include <filesystem>
#include <sstream>
#include <stdexcept>
#include <string_view>

using namespace std;

string dirData   = "../data/";
string dirConfig = "../config/";

namespace {

constexpr uint lastEITrotation		= 2055;		// the EUV maps are EIT's until this Carrington rotation, AIA's after
constexpr uint lastEITseriesA_a		= 1975;		// EIT's maps are named A_a until this rotation, A_b until the next
constexpr uint lastEITseriesA_b		= 1989;		// limit, A_c after
constexpr uint dailyIDLimit			= 100000000;	// a daily ID has eight digits at most

// a solution's name; its groups:	1 CR, 2 observatory (and daily ID), 3 group, 4 model, 5 source surface (solar
// radii), 6 method, 7 ellipticity or SHC order, 8-10 grid points r x theta x phi
constexpr std::string_view pat_pfssSolutionInfo(R"(([0-9]{4})_(.*)_(.*)_((?:PFSS)|(?:CSSS))([0-9]+\.[0-9]{2})_((?:GridEll)|(?:GridSph)|(?:SHC))((?:[0-9]+\.[0-9]{2})|(?:[0-9]{2,}))?_([0-9]*)x([0-9]*)x([0-9]*)_)");

// a magnetic mapping's name after its solution's; its groups: 1 grid in latitude or sine latitude, 2 height
// (solar radii), 3 coordinates (computational or world), 4-5 resolution theta x phi
constexpr std::string_view pat_magMap(R"(((?:LinLat)|(?:SinLat))Map([0-9]+\.[0-9]{2})((?:comp)|(?:world))_res([0-9]*)x([0-9]*))");

// a directory and a path in it, joined with one separator, whether the directory ends in one or not
string joined(const string &dir, const string &inside)
{
	return (std::filesystem::path(dir) / inside).string();
}

// a whole number, a field of a name, as strtol() read it: 0 where there is none
uint wholeNumber(const string &field)
{
	uint value = 0;
	std::from_chars(field.data(), field.data() + field.size(), value);
	return value;
}

// a decimal, a field of a name, as strtof() read it - in float: 0 where there is none
hcFloat decimal(const string &field)
{
	float value = 0.0f;
	std::from_chars(field.data(), field.data() + field.size(), value);
	return value;
}

// a name's pattern followed by an ending, in any case
regex named(std::string_view pattern, std::string_view ending)
{
	return regex(string(pattern) + string(ending), std::regex_constants::icase);
}

// the name of an analysis of in-situ data against a model's: what it is, the spacecraft, the rotations, the
// instruments without their spacecraft's prefix, the source surface and the method; "" for an instrument that is
// not a spacecraft's
string analysisName(const string &kind, const string &dir, spacecraftID scid, uint crStart, uint crEnd,
					instrumentID magID, instrumentID xbID, hcFloat ss, methodID method, hcFloat ellipticity)
{
	const string instrMagNameFull	= getStringFromInstrumentID(magID);
	const string instrSpeedNameFull	= getStringFromInstrumentID(xbID);

	static const regex pattern("(?:STEREO|ACE|ULYSSES)-(.*)", std::regex_constants::icase);	// the spacecraft's prefix
	match_results<string::const_iterator> what;

	string instrMagName, instrSpeedName;
	if(regex_search(instrMagNameFull, what, pattern))	instrMagName = what[1];
	else
	{
		PRINTERR("instrument " + instrMagNameFull + " is no spacecraft's: no analysis name");
		return "";
	}

	if(regex_search(instrSpeedNameFull, what, pattern))	instrSpeedName = what[1];
	else
	{
		PRINTERR("instrument " + instrSpeedNameFull + " is no spacecraft's: no analysis name");
		return "";
	}

	stringstream fn;
	fn.precision(2);
	fn << kind << "_" << getStringFromSpacecraftID(scid) << "_";
	fn << "CR" << crStart << "-CR" << crEnd << "_";
	fn << instrMagName << "_" << instrSpeedName << "_";
	fn << "rss" << fixed << ss << "_";
	fn << (method==METH_SHC?"SHC":(method==METH_NUMERIC?"Spheric":"Elliptic"));
	if(method==METH_ELLIPTICAL)	fn  << "_" << "ell" << fixed << ellipticity;

	return joined(dir, fn.str());
}

}	// namespace

// ---------------------------------------------------------------------------------------------------------------
// configuration
// ---------------------------------------------------------------------------------------------------------------

bool setConfig(const string &filename)
{
	bool retval = true;

	if(!doesFileExist(filename))
	{
		PRINTERR("configuration file '" + filename + "' does not exist");
		return false;
	}

	std::ifstream config(filename);
	string line;
    while(getline(config, line))
    {
    	string option;
    	string argument;
    	stringstream stream(line);
    	stream >> option >> argument;
    	if(option == "dirData")			dirData			= argument;
    	if(option == "dirConfig")		dirConfig		= argument;
    }
    config.close();

    if(dirData.empty())
    {
    	PRINTERR("configuration file '" + filename + "' does not contain dirData field");
    	retval &= false;
    }
    else if(!directoryExists(dirData)) retval &= createDir(dirData);

    if(dirConfig.empty())
	{
		PRINTERR("configuration file '" + filename + "' does not contain dirConfig field");
		retval &= false;
	}
	else retval &= directoryExists(dirConfig);

	return retval;
}

string getFilename_crlist()
{
	return joined(dirConfig, "crlist");
}

// ---------------------------------------------------------------------------------------------------------------
// directories
// ---------------------------------------------------------------------------------------------------------------

string getDir_EUVdata(uint crNum)
{
	return crNum <= lastEITrotation ? "../data/photMaps/eit/" : "../data/photMaps/aia/";
}

// ---------------------------------------------------------------------------------------------------------------
// PFSS filenames
// ---------------------------------------------------------------------------------------------------------------

string getFilename_pfssSolutionInfo(const PFSSsolutionInfo &info)
{
    if(info.dailyID >= dailyIDLimit)
    {
    	PRINTERR("daily ID " + to_string(info.dailyID) + " too big: eight digits at most");
    	return "";
    }

    stringstream dailyIDstr, retval;
    retval.precision(2);
    if(info.instrument == ORIGIN_SOHOMDI_DAILY || info.instrument == ORIGIN_VER_DAILY)
    	dailyIDstr << setw(8) << setfill('0') << info.dailyID;

    retval << setw(4) << setfill('0') << info.CRnum 	<< "_";
    retval << getStringFromOriginID(info.instrument) 	<< dailyIDstr.str() 	<< "_";
    retval << getStringFromGroupID(info.group)			<< "_";
    retval << getStringFromModelID(info.model) 			<< fixed << info.rss/r_sol 		<< "_";
    retval << getStringFromMethodID(info.method);
    if(info.method==METH_ELLIPTICAL)	retval 			<< fixed 					<< info.ell;
    if(info.method==METH_SHC)			retval 			<< setw(2) << setfill('0') 	<< info.orderSHC;
    retval << "_";
    retval << info.numR << "x" << info.numTheta << "x" << info.numPhi 	<< "_";

    PFSSsolutionInfo inf_m;
    if(!getParamFromFN_pfssSolutionInfo(retval.str(), inf_m))
    {
		throw std::logic_error("the solution's name does not read back: '" + retval.str() + "'");
    }

    return retval.str();
}

string getFilename_pfssSolutionConfig(const PFSSsolutionInfo &info)
{
	stringstream retval;
	retval << getFilename_pfssSolutionInfo(info) << "config.cfg";
	return retval.str();
}

string getFilename_pfssSolutionBin(const PFSSsolutionInfo &info)
{
	stringstream retval;
	retval << getFilename_pfssSolutionInfo(info) << "grid.bin";
	return retval.str();
}

string getFilename_harmonicCoeff(const PFSSsolutionInfo &info)
{
	stringstream retval;
	retval << getFilename_pfssSolutionInfo(info) << "harm.coeff";
	return retval.str();
}

string getFilename_photMagfield(const PFSSsolutionInfo &info)
{
	return getFilename_pfssSolutionInfo(info) + "synPhotMagfield.fits";
}

namespace {

string getFilename_magMapping(	const PFSSsolutionInfo &info, hcFloat height,
								bool sinLatFormat, bool compCoords, uint resTheta, uint resPhi)
{
	stringstream retval;
	retval.precision(2);
	retval << getFilename_pfssSolutionInfo(info);
	retval << (sinLatFormat	? "SinLat":"LinLat") << "Map" << fixed << height/r_sol;
	retval << (compCoords 	? "comp"  :"world" ) << "_";
	retval << "res" << resTheta << "x" << resPhi;

	PFSSsolutionInfo inf_m;
	if(!getParamFromFN_magMapping(retval.str(), inf_m, height, sinLatFormat, compCoords, resTheta, resPhi))
		throw std::logic_error("the mapping's name does not read back: '" + retval.str() + "'");
	return retval.str();
}

string getFilename_magMappingExt(	const PFSSsolutionInfo &info, hcFloat height,
									bool sinLatFormat, bool compCoords, uint resTheta, uint resPhi, const string &extension)
{
	return joined(dirData, "PFSS/output/" + to_string(info.CRnum) + "/"
						   + getFilename_magMapping(info, height, sinLatFormat, compCoords, resTheta, resPhi) + extension);
}

}	// namespace

string getFilename_magMappingBin(	const PFSSsolutionInfo &info, hcFloat height,
									bool sinLatFormat, bool compCoords, uint resTheta, uint resPhi)
{
	return getFilename_magMappingExt(info, height, sinLatFormat, compCoords, resTheta, resPhi, ".map");
}

string getFilename_magMappingASCII(	const PFSSsolutionInfo &info, hcFloat height,
									bool sinLatFormat, bool compCoords, uint resTheta, uint resPhi)
{
	return getFilename_magMappingExt(info, height, sinLatFormat, compCoords, resTheta, resPhi, ".asc");
}

string getFilename_magMappingImg(	const PFSSsolutionInfo &info, hcFloat height,
									bool sinLatFormat, bool compCoords, uint resTheta, uint resPhi)
{
	return getFilename_magMappingExt(info, height, sinLatFormat, compCoords, resTheta, resPhi, ".bmp");
}

string getFilename_magMappingFootImg(	const PFSSsolutionInfo &info, hcFloat height,
										bool sinLatFormat, bool compCoords, uint resTheta, uint resPhi)
{
	return getFilename_magMappingExt(info, height, sinLatFormat, compCoords, resTheta, resPhi, "_foot.bmp");
}

string getFilename_magMappingExpansion(	const PFSSsolutionInfo &info, hcFloat height,
										bool sinLatFormat, bool compCoords, uint resTheta, uint resPhi)
{
	return getFilename_magMappingExt(info, height, sinLatFormat, compCoords, resTheta, resPhi, "_expansion.fits");
}

string getFilename_magMappingExpansionBitmap(	const PFSSsolutionInfo &info, hcFloat height,
												bool sinLatFormat, bool compCoords, uint resTheta, uint resPhi)
{
	return getFilename_magMappingExt(info, height, sinLatFormat, compCoords, resTheta, resPhi, "_expansion.bmp");
}

string getFilename_magMappingMagfield_r(	const PFSSsolutionInfo &info, hcFloat height,
										bool sinLatFormat, bool compCoords, uint resTheta, uint resPhi)
{
	return getFilename_magMappingExt(info, height, sinLatFormat, compCoords, resTheta, resPhi, "_br.fits");
}

string getFilename_magMappingMagfield_t(	const PFSSsolutionInfo &info, hcFloat height,
										bool sinLatFormat, bool compCoords, uint resTheta, uint resPhi)
{
	return getFilename_magMappingExt(info, height, sinLatFormat, compCoords, resTheta, resPhi, "_bt.fits");
}

string getFilename_magMappingMagfield_p(	const PFSSsolutionInfo &info, hcFloat height,
										bool sinLatFormat, bool compCoords, uint resTheta, uint resPhi)
{
	return getFilename_magMappingExt(info, height, sinLatFormat, compCoords, resTheta, resPhi, "_bp.fits");
}

string getFilenameAnalysisXB(	const string &dir, spacecraftID scid, uint crStart, uint crEnd,
								instrumentID magID, instrumentID xbID, hcFloat ss,
								methodID method, hcFloat ellipticity)
{
	return analysisName("XuBorovsky", dir, scid, crStart, crEnd, magID, xbID, ss, method, ellipticity);
}

string getFilenameAnalysisSWspeed(	const string &dir, spacecraftID scid, uint crStart, uint crEnd,
									instrumentID magID, instrumentID xbID, hcFloat ss,
									methodID method, hcFloat ellipticity)
{
	return analysisName("SWspeed", dir, scid, crStart, crEnd, magID, xbID, ss, method, ellipticity);
}

string getFilename_superconfig()
{
	return joined(dirData, "PFSS/superconfig.cfg");
}

// ------------------------------------------------------------------------------------------------------------------------
// EUV filenames
// ------------------------------------------------------------------------------------------------------------------------

string getFilename_EUVdata(uint crNum, euvID euv)
{
	const bool EIT 			= crNum <= lastEITrotation;
	const string directory 	= getDir_EUVdata(crNum);
	const string wlstr		= euv==W171?"171":(euv==W193?"193":(euv==W195?"195":(euv==W284?"284":(euv==W304?"304":"unknown"))));
	stringstream retval;
	retval << directory << "CR" << crNum << "_" << wlstr << (EIT?(crNum<=lastEITseriesA_a?"A_a":(crNum<=lastEITseriesA_b?"A_b":"A_c")):"") << ".fits";
	return retval.str();
}

string getFilename_EUVfootpointSummary(const PFSSsolutionInfo &info, hcFloat latThresh)
{
	stringstream retval;
	retval.precision(2);
	retval << getFilename_pfssSolutionInfo(info) << "_fpSummary_thresh" << fixed << latThresh << ".fs";
	return retval.str();
}

namespace {

string getFilename_EUVprefix(const string &obs, euvID id, const PFSSsolutionInfo &info, hcFloat latThresh)
{
	stringstream retval;
	retval.precision(6);
	retval << info.CRnum << "/" << obs << getStringFromEUVid(id) << "_lat" << fixed << latThresh << "_";
	return joined(dirData, retval.str());
}

}	// namespace

string getFilename_EUVimg(const string &obs, euvID id, const PFSSsolutionInfo &info, hcFloat latThresh)
{
	stringstream retval;
	retval.precision(6);
	retval << getFilename_EUVprefix(obs, id, info, latThresh) << "euvmap.fits";
	return retval.str();
}

string getFilename_EUVfootpoints(const string &obs, euvID id, const PFSSsolutionInfo &info, hcFloat latThresh)
{
	stringstream retval;
	retval.precision(6);
	retval << getFilename_EUVprefix(obs, id, info, latThresh) << getFilename_pfssSolutionInfo(info) << "_backmap.fits";
	return retval.str();
}

string getFilename_EUVforwOpen(const string &obs, euvID id, const PFSSsolutionInfo &info, hcFloat latThresh)
{
	stringstream retval;
	retval.precision(6);
	retval << getFilename_EUVprefix(obs, id, info, latThresh) << getFilename_pfssSolutionInfo(info) << "_forwmapOpen.fits";
	return retval.str();
}

string getFilename_EUVforwClose(const string &obs, euvID id, const PFSSsolutionInfo &info, hcFloat latThresh)
{
	stringstream retval;
	retval.precision(6);
	retval << getFilename_EUVprefix(obs, id, info, latThresh) << getFilename_pfssSolutionInfo(info) << "_forwmapClose.fits";
	return retval.str();
}

string getFilename_AIA(const string &instDir, euvID id, uint crNum)
{
	const string wl =  id == W171 ? "171" :
				(id == W195	? "195"	:
				(id == W304 ? "304"	: ""));
	if(wl.empty())
	{
		PRINTERR("wavelength " + getStringFromEUVid(id) + " not measured with AIA");
		return "";
	}

	stringstream retval;
	retval << "CR" << crNum << "_" << wl << ".fits";
	return joined(instDir, retval.str());
}

// ------------------------------------------------------------------------------------------------------------------------
// get parameters from filenames
// ------------------------------------------------------------------------------------------------------------------------

originID getOriginIDfromPhotFilename(const string &filename)
{
	regex pattern(".*WSO\\.[0-9]{4}\\.F\\.txt$", std::regex_constants::icase);
	if (regex_match(filename, pattern))	return ORIGIN_WSO;

	pattern.assign(".*hmi\\.synoptic_ml.*\\.[0-9]{4}.*\\.fits$", std::regex_constants::icase);
	if (regex_match(filename, pattern))	return ORIGIN_SDOHMI;

	pattern.assign(".*m[0-9]{4}f\\.fits$", std::regex_constants::icase);
	if (regex_match(filename, pattern))	return ORIGIN_NSOKPVT;

	pattern.assign(".*synop_ml_0\\.[0-9]{4}\\.fits$", std::regex_constants::icase);
	if (regex_match(filename, pattern))	return ORIGIN_SOHOMDI;

	pattern.assign(".*mrmqs[0-9]{6}t[0-9]{4}c[0-9]{4}_000\\.fits$", std::regex_constants::icase);
	if (regex_match(filename, pattern))	return ORIGIN_NSOGONG;

	pattern.assign(".*mdisynop\\.[0-9]{6}\\.fits$", std::regex_constants::icase);
	if (regex_match(filename, pattern))	return ORIGIN_SOHOMDI_DAILY;

	pattern.assign(".*verdaily[0-9]{8}\\.fits$", std::regex_constants::icase);
	if (regex_match(filename, pattern))	return ORIGIN_VER_DAILY;

	pattern.assign(".*[0-9]{4}_.*_.*\\.fits$", std::regex_constants::icase);
	if (regex_match(filename, pattern))	return ORIGIN_OWN;

    PRINTERR("no magnetogram's observatory known by the name '" + filename + "'");
    return ORIGIN_UNKNOWN;
}

bool getParamFromFN_pfssSolutionInfo(const string &filename, PFSSsolutionInfo &info)
{
	try
	{
		smatch what;
		static const regex solutionName = named(pat_pfssSolutionInfo, "");
		if(regex_search(filename, what, solutionName))
		{
			hcFloat ell 		= 1.0;
			uint orderSHC		= 0;
			const uint cr			= wholeNumber(what[1]);
			const string obsstr		= what[2];
			const groupID group		= getGroupIDfromString(what[3].str());
			const modelID model		= getModelIDfromString(what[4].str());
			const hcFloat rss		= decimal(what[5]);
			const methodID method	= getMethodIDfromString(what[6].str());
			if(method == METH_ELLIPTICAL)	ell 		= decimal(what[7]);
			if(method == METH_SHC)			orderSHC	= wholeNumber(what[7]);
			const uint numR			= wholeNumber(what[8]);
			const uint numT			= wholeNumber(what[9]);
			const uint numP			= wholeNumber(what[10]);

			// a name keeps two decimals: an ellipticity below one is one over two decimals (0.75 for 1/1.33)
			if(ell<1.0)	ell = 1.0/(round(1.0/ell*100)/100.0);

			static const regex daily("([^0-9]*)([0-9]+)", std::regex_constants::icase);	// the observatory, the daily ID
			smatch wha;

			const bool isDaily			= regex_match(obsstr, wha, daily);
			const originID magnetometer	= getOriginIDfromString(isDaily ? wha[1].str() : obsstr);
			const uint dailyID			= isDaily ? wholeNumber(wha[2]) : 0;

			SynopticInfo synInf;
			synInf.init(magnetometer, 0.0, cr, dailyID); //maxSinLat is not part of the filename, so we cannot extract it
			info.init(synInf, sizeof(hcFloat), model, method, group, rss*r_sol, ell, orderSHC, numR, numT, numP);

			return true;
		}
	}
	catch(const std::regex_error &e)
	{
        PRINTERR("the solution's pattern is no regex (" + string(e.what()) + "): " + string(pat_pfssSolutionInfo));
        return false;
	}

	return false;
}

bool getParamFromFN_magMapping(	const string &filename, PFSSsolutionInfo &info,
								hcFloat &height, bool &sinLatFormat, bool &compCoords,
								uint &resTheta, uint &resPhi)
{
	if(!getParamFromFN_pfssSolutionInfo(filename, info)) return false;

	smatch what;
	static const regex mappingName{string(pat_magMap)};
	if(regex_search(filename, what, mappingName))
	{
		sinLatFormat 	= what[1].str() == "SinLat";
		height			= decimal(what[2]) * r_sol;
		compCoords		= what[3].str() == "comp";
		resTheta		= wholeNumber(what[4]);
		resPhi			= wholeNumber(what[5]);
		return true;
	}
	return false;
}

bool isFileType_pfssSolutionConfig(const string &filename)
{
	static const regex name = named(pat_pfssSolutionInfo, "config\\.cfg$");
	return regex_search(filename, name);
}

bool isFileType_pfssSolutionBin(const string &filename)
{
	static const regex name = named(pat_pfssSolutionInfo, "grid\\.bin$");
	return regex_search(filename, name);
}

bool isFileType_harmonicCoeff(const string &filename)
{
	static const regex name = named(pat_pfssSolutionInfo, "harm\\.coeff$");
	return regex_search(filename, name);
}

bool isFileType_photMagfield(const string &filename)
{
	static const regex name = named(pat_pfssSolutionInfo, "synPhotMagfield\\.fits$");
	return regex_search(filename, name);
}

bool isFileType_magMappingBin(const string &filename)
{
	static const regex name = named(pat_magMap, "\\.map$");
	return regex_search(filename, name);
}

bool isFileType_magMappingAscii(const string &filename)
{
	static const regex name = named(pat_magMap, "\\.asc$");
	return regex_search(filename, name);
}

bool isFileType_magMappingImg(const string &filename)
{
	static const regex name = named(pat_magMap, "\\.bmp$");
	return regex_search(filename, name);
}

bool isFileType_magMappingFootImg(const string &filename)
{
	static const regex name = named(pat_magMap, "_foot\\.bmp$");
	return regex_search(filename, name);
}

string getHeader_main()
{
	stringstream retval;
	hcDate now;	now.setFromSystemTime();

	retval << "# This file was created using the pfss program developed at IEAP - Kiel University.\n";
	retval << "# Author                      Martin A. Kruse (martin@piepgras.info)\n";
	retval << "# Major Version number        " << PFSS_VER_MAJ 										<< "\n";
	retval << "# Minor Version number        " << PFSS_VER_MIN 										<< "\n";
	retval << "# Patch Version number        " << VERSION_PATCH 										<< "\n";
	retval << "# File generated              " << now.toString() 									<< "\n";
	return retval.str();
}
