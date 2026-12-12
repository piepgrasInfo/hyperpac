#include "src/helioMagfield.h"
#include "src/filenames.h"

#include "engine/hcProgress.h"

#include <array>
#include <filesystem>
#include <fstream>
#include <memory>
#include <iostream>
#include <sstream>
using namespace std;

namespace {

// a solution by the slot the rotation list files it under: an int there, a uint to the storage
DPFSSsolution *filed(hcSetStorage<DPFSSsolution> &solutions, int slot)
{
	return &solutions[static_cast<uint>(slot)];
}

}	// namespace

//------------------------------------------------------------------------------------------------------------
//------------------------------------------------------------------------------------------------------------
//------------------------------------------------------------------------------------------------------------
//
//                          HelioMagfield
//
//------------------------------------------------------------------------------------------------------------
//------------------------------------------------------------------------------------------------------------
//------------------------------------------------------------------------------------------------------------

HelioMagfield::HelioMagfield(const std::string &workDirIn) :
	workDir(workDirIn)
{
    solutions.init(128);

    stringstream dirname;
    dirname << workDir << "/output";

    if(!directoryExists(workDir))		createDir(workDir);
    if(!directoryExists(dirname.str()))	createDir(dirname.str());


    const hcDate date;
    const hcOrbit sunOrbit;
    const double sunMass          = 1.98855E30;
    const hcObliquity sunAxis(solarEquatorInclination, sunPoleRightAscension, sunPoleDeclination, sunRotationAtJ2000,
    					2 * PI / sunRotationRate * 24);											// Explanatory Supplement 1992
    hcPlanet::operator=(hcPlanet(sunOrbit, sunMass, r_sol, sunAxis, "Sun_h"));
    hcPlanet::update(date);

    /*! \todo the Sun's texture is looked for next to the work folder's parent, in starSystem0 - not configurable */
    const string texture = workDir + "/../starSystem0/textures/sun.jpg";
    hcPlanet::addTexture(texture.data());
}

bool HelioMagfield::loadSolutionFromConfigFile(const string &fn)
{
	PRINTMSG(0, "working on file '" + fn + "'");

	auto loaded = std::make_unique<DPFSSsolution>(*this);

	if(!loaded->loadPrecomputed(fn.data(), workDir))
	{
		PRINTERR("solution '" + fn + "' cannot not be loaded");
		return false;
	}

	DPFSSsolution *newSolution = loaded.release();				// the storage takes it over
	const int pos = solutions.appendElement(*newSolution);
	crInfo.appendObservation(newSolution->info.CRnum, newSolution->info.instrument, pos);
	newSolution->setVisibility(true);
	return true;
}

/*! loads PFSS solutions from disk. Configurations are stored in
 *  superconfig.cfg
 */
bool HelioMagfield::loadSolutionsFromSuperconfig()
{
	const string cfgFN	= getFilename_superconfig();

    if(!doesFileExist(cfgFN))
    {
        PRINTERR("file '" + cfgFN + "' does not exist");
        return false;
    }

    // a solution loaded already is not loaded again: the superconfig is read at the start, on the key I and after
    // every computation
    const auto loaded = [this](const string &configFile)
    {
    	for(uint i=0; i<=solutions.lastOccSlot; ++i)
    		if(solutions.isSlotOccupied(i) && solutions[i].getFilenameConfig() == configFile)
    			return true;
    	return false;
    };

    std::ifstream config(cfgFN);
    string fn;
    while(config >> fn)		// HM5: an end-of-file check here dropped the last entry of a file without a final newline
    	if(!loaded(fn))
    		loadSolutionFromConfigFile(fn);
    config.close();

    if(activeSolutionPtr == nullptr && solutions.numOccupiedSlots != 0)
    	for(uint i=0; i<=solutions.lastOccSlot; ++i)
    		if(solutions.isSlotOccupied(i))
    		{
    			activeSolutionPtr = solutions.elements[i];
    			break;
    		}

    return true;
}

DPFSSsolution *HelioMagfield::getRandomSolutionFromListElement(const crListElement &listEl)
{
    if(listEl.numWSO > 0)   return filed(solutions, listEl.WSO_solution[0]);
    if(listEl.numKPVT > 0)	return filed(solutions, listEl.KPVT_solution[0]);
    if(listEl.numGONG > 0)	return filed(solutions, listEl.GONG_solution[0]);
    if(listEl.numMDI > 0)	return filed(solutions, listEl.MDI_solution[0]);
    if(listEl.numHMI > 0)	return filed(solutions, listEl.HMI_solution[0]);
    // HM4: these two were not asked, and the first slot's solution - another rotation's - was returned for them
    if(listEl.numMDIDAILY > 0)	return filed(solutions, listEl.MDIDAILY_solution[0]);
    if(listEl.numOWN > 0)		return filed(solutions, listEl.OWN_solution[0]);

    return nullptr;
}

void HelioMagfield::toggleSolutions(const hcDate &date, bool dir)
{
	const crListElement *listEl	= crInfo.getcrListElement(static_cast<uint>(crInfoList::getCRnumber(date)));	// none: no element has the number

	if(listEl == nullptr)
	{
		if(activeSolutionPtr != nullptr)
			activeSolutionPtr->setVisibility(false);

		activeSolutionPtr = nullptr;
		return;
	}

	// HM2: both lists were new[] and never freed - on every call
	constexpr uint numArrays	= 6;
	std::array<int *, numArrays> solutionID{};
	std::array<uint, numArrays> numSolutions{};

	solutionID[0]		= listEl->WSO_solution;
	solutionID[1]		= listEl->KPVT_solution;
	solutionID[2]		= listEl->MDI_solution;
	solutionID[3]		= listEl->MDIDAILY_solution;
	solutionID[4]		= listEl->GONG_solution;
	solutionID[5]		= listEl->HMI_solution;

	numSolutions[0]		= listEl->numWSO;
	numSolutions[1]		= listEl->numKPVT;
	numSolutions[2]		= listEl->numMDI;
	numSolutions[3]		= listEl->numMDIDAILY;
	numSolutions[4]		= listEl->numGONG;
	numSolutions[5]		= listEl->numHMI;

	uint numSol	= 0;
	for(uint i=0; i<numArrays; ++i)
		numSol += numSolutions[i];

	if(numSol < 2)
		return;

	uint posActSol	= 0;
	uint counter	= 0;

	for(uint i=0; i<numArrays; ++i)
		for(uint j=0; j<numSolutions[i]; ++j)
		{
			++counter;
			const DPFSSsolution *sol	= filed(solutions, solutionID[i][j]);
			if(activeSolutionPtr == sol)
				posActSol = counter;
		}

	const bool wrap		= (dir && posActSol == numSol) || (!dir && posActSol == 1);
	counter			= 0;

	bool breaker	= false;
	for(uint i=0; i<numArrays; ++i)
	{
		for(uint j=0; j<numSolutions[i]; ++j)
		{
			++counter;
			if(counter == (wrap ? (dir ? 1 : numSol) : (dir ? posActSol+1 : posActSol-1)))
			{
				if(activeSolutionPtr != nullptr)
					activeSolutionPtr->setVisibility(false);

				activeSolutionPtr = filed(solutions, solutionID[i][j]);
				activeSolutionPtr->setVisibility(true);

				breaker = true;
				break;
			}
		}
		if(breaker)
			break;
	}
}

void HelioMagfield::determineActiveSolution(const hcDate &date)
{
    const crListElement *listEl   = crInfo.getcrListElement(static_cast<uint>(crInfoList::getCRnumber(date)));	// none: no element has the number

    if(listEl == nullptr)
    {
    	if(activeSolutionPtr != nullptr)	activeSolutionPtr->setVisibility(false);
        activeSolutionPtr = nullptr;
        return;
    }

    if(activeSolutionPtr == nullptr || activeSolutionPtr->info.CRnum != listEl->CRnum)
    {
    	if(activeSolutionPtr != nullptr)	activeSolutionPtr->setVisibility(false);

		if(		preferredObservatory == ORIGIN_WSO 		&& listEl->numWSO  > 0)	activeSolutionPtr = filed(solutions, listEl->WSO_solution[0]);
		else if(preferredObservatory == ORIGIN_NSOGONG 	&& listEl->numGONG > 0)	activeSolutionPtr = filed(solutions, listEl->GONG_solution[0]);
		else if(preferredObservatory == ORIGIN_NSOKPVT 	&& listEl->numKPVT > 0)	activeSolutionPtr = filed(solutions, listEl->KPVT_solution[0]);
		else if(preferredObservatory == ORIGIN_SDOHMI 	&& listEl->numHMI  > 0)	activeSolutionPtr = filed(solutions, listEl->HMI_solution[0]);
		else if(preferredObservatory == ORIGIN_SOHOMDI 	&& listEl->numMDI  > 0)	activeSolutionPtr = filed(solutions, listEl->MDI_solution[0]);
		else																	activeSolutionPtr = getRandomSolutionFromListElement(*listEl);

		if(activeSolutionPtr != nullptr)	activeSolutionPtr->setVisibility(true);
    }
}

uint HelioMagfield::numMagnetograms(const string &inDir)
{
	std::error_code error;						// a folder that is not there: none
	uint num = 0;
	for(std::filesystem::directory_iterator file(inDir, error), end; !error && file != end; file.increment(error))
		if(file->is_regular_file(error))
			++num;
	return num;
}

/*! opens inDir and computes PFSS model for each photospheric map as well as
 *  magnetic field line maps
 */
bool HelioMagfield::batchRotationComputing(const string &inDir, hcProgress *progress)
{
	const uint numRGrid = 35;
	constexpr uint stepsPerMagnetogram = 5;		// the solve, the overlay's two mappings, the two maps drawn
	PFSSsolution solution;
	solution.progress = progress;
	const auto stopped = [progress]{ return progress != nullptr && progress->stopRequested(); };
	if(progress != nullptr)
		progress->start(stepsPerMagnetogram * numMagnetograms(inDir));
	// parked (kept at the gate): the commented blocks and everything after the return below - parameter studies and
	// the run's timing
	hcDate start, stop;
	start.setFromSystemTime();

	/*
	string filenameMap, filenameExpansion;
	filenameMap			= "../data/PFSS/output/2066/2066_MDI_Kiel_PFSS2.50_GridSph_35x87x175_SinLatMap1.00comp_res200x400.map";
	filenameExpansion	= "../data/PFSS/output/2066/2066_MDI_Kiel_PFSS2.50_GridSph_35x87x175_SinLatMap1.00comp_res200x400_expansion.fits";

	MagMapping map;
	if(doesFileExist(filenameMap))
	{
		cout << "PFSSsolution::mapHeightLevel map already exist, do not recompute.\n";fflush(stdout);
		if(!map.importBinary(filenameMap))
		{
			cerr << __LINE__ << "/" << __FILE__ << ": file " << filenameMap << " cannot be loaded.\n";
		}
		map.dump(1);
		exit(1);
	}//*/

	//solution.computeAndMapKielGrid("../data/PFSS/input/synop_Ml_0.2066.fits", "", 2.5*r_sol, numRGrid, mapThetaRes, mapPhiRes, false, 2.0);
	solution.batchKielGrid(inDir, 2.5*r_sol, numRGrid);
	if(!stopped())
		solution.batchMap(dirData + "PFSS/output", overlayNumTheta, overlayNumPhi, false);

	// the maps a loaded solution draws, of every solution the superconfig lists: loading then only reads them
	std::ifstream superconfig(getFilename_superconfig());
	string cfgFN;
	while(!stopped() && superconfig >> cfgFN)
		if(!DPFSSsolution::precomputeDisplayMaps(cfgFN, progress) && !stopped())
			PRINTERR("the maps drawn for '" + cfgFN + "' could not be made");

	stop.setFromSystemTime();
	PRINTMSG(0, string(stopped() ? "stopped" : "done") + " after " + to_string(static_cast<uint>((stop-start)/hcDate::facSec)) + " s");
	if(progress != nullptr)
		progress->finish();
	return !stopped();

	/*
	uint numFrames = 20;
	hcFloat de = 2.0 / (numFrames-1);

	for(uint l=0; l<numFrames;++l)
	{
		hcFloat r_ss    = 2.5;
		hcFloat e       = -1.0+de*l;

		if(e<0.0)	e = 1.0/(1.0-e);
		else
		{
			e = e + 1.0;
			r_ss = 2.5/e;
		}
		cout << "compute l: " << l << "\n";fflush(stdout);
		if(fabs(r_ss-1.48)<0.01)
			continue;
		solution.computeKielGrid("../data/PFSS/input/synop_Ml_0.2066.fits", "", r_ss*r_sol, 35, e);
	}//*/

	uint numFrames = 18;
	hcFloat dr = (3.0-1.3) / (numFrames-1);

	for(uint l=0; l<numFrames;++l)
	{
		hcFloat r_ss    = 1.3 + l*dr;
		hcFloat e       = 1.0;

		cout << "compute l: " << l << "\n";fflush(stdout);
		solution.computeKielGrid("../data/PFSS/input/synop_Ml_0.2066.fits", "", r_ss*r_sol, 35, e);
	}


	numFrames = 20;
	hcFloat de = 2.0 / (numFrames-1);

	for(uint l=0; l<numFrames;++l)
	{
		hcFloat r_ss    = 2.5;
		hcFloat e       = -1.0+de*l;

		if(e<0.0)	e = 1.0/(1.0-e);
		else
		{
			e = e + 1.0;
			//r_ss = 2.5/e;
		}
		cout << "compute l: " << l << "\n";fflush(stdout);
		solution.computeKielGrid("../data/PFSS/input/synop_Ml_0.2066.fits", "", r_ss*r_sol, 35, e);
	}

	//solution.batchKielGrid(inDir, 2.5*r_sol, numRGrid, mapThetaRes, mapPhiRes, false, 1.00);
	//solution.computeKielGrid("../data/PFSS/input/synop_Ml_0.2071.fits", "", 2.0*r_sol, 35, 1.5);
	//solution.batchKielGrid(inDir, 2.5*r_sol, numRGrid, mapThetaRes, mapPhiRes, false, 1.01);
	//solution.batchKielGrid(inDir, 2.5*r_sol, numRGrid, mapThetaRes, mapPhiRes, false, 1.67);
	//solution.batchKielGrid(inDir, 2.5*r_sol, numRGrid, mapThetaRes, mapPhiRes, false, 2.00);
	//solution.batchKielGrid(inDir, 2.5*r_sol, numRGrid, mapThetaRes, mapPhiRes, false, 1.0/1.01);
	//solution.batchKielGrid(inDir, 2.5*r_sol, numRGrid, mapThetaRes, mapPhiRes, false, 1.0/1.67);
	//solution.batchKielGrid(inDir, 2.5*r_sol, numRGrid, mapThetaRes, mapPhiRes, false, 1.0/2.00);
	//solution.compareSHCorders("../data/PFSS/input/WSO.2066.F.txt", 2.5*r_sol, numRGrid, mapThetaRes, mapPhiRes);
	//solution.compareSHCorders("../data/PFSS/input/synop_Ml_0.2066.fits", 2.5*r_sol, numRGrid, mapThetaRes, mapPhiRes);
	/*
	solution.load("../data/PFSS/output/2066/2066_MDI_Kiel_PFSS2.50_GridSph_35x87x175_config.cfg");
	for(uint i=0; i<solution.solver.grid->numR; ++i)
		cout << solution.solver.grid->pos[solution.solver.grid->getIndex(i,0,0)][0] / r_sol << "\n";
	exit(1);//*/
	//solution.paramStudyRes();
	/*
	solution.batchKielGrid(inDir, 2.0*r_sol, numRGrid, mapThetaRes, mapPhiRes, false, 1.0);
	solution.batchKielGrid(inDir, 2.1*r_sol, numRGrid, mapThetaRes, mapPhiRes, false, 1.0);
	solution.batchKielGrid(inDir, 2.2*r_sol, numRGrid, mapThetaRes, mapPhiRes, false, 1.0);
	solution.batchKielGrid(inDir, 2.3*r_sol, numRGrid, mapThetaRes, mapPhiRes, false, 1.0);
	solution.batchKielGrid(inDir, 2.4*r_sol, numRGrid, mapThetaRes, mapPhiRes, false, 1.0);
	solution.batchKielGrid(inDir, 2.5*r_sol, numRGrid, mapThetaRes, mapPhiRes, false, 1.0);
	solution.batchKielGrid(inDir, 2.6*r_sol, numRGrid, mapThetaRes, mapPhiRes, false, 1.0);
	solution.batchKielGrid(inDir, 2.7*r_sol, numRGrid, mapThetaRes, mapPhiRes, false, 1.0);
	solution.batchKielGrid(inDir, 2.8*r_sol, numRGrid, mapThetaRes, mapPhiRes, false, 1.0);
	solution.batchKielGrid(inDir, 2.9*r_sol, numRGrid, mapThetaRes, mapPhiRes, false, 1.0);
	solution.batchKielGrid(inDir, 3.0*r_sol, numRGrid, mapThetaRes, mapPhiRes, false, 1.0);
	solution.batchKielGrid(inDir, 3.1*r_sol, numRGrid, mapThetaRes, mapPhiRes, false, 1.0);
	solution.batchKielGrid(inDir, 3.2*r_sol, numRGrid, mapThetaRes, mapPhiRes, false, 1.0);
	solution.batchKielGrid(inDir, 3.25*r_sol, numRGrid, mapThetaRes, mapPhiRes, false, 1.0);

	solution.batchKielSHC(inDir, 2.5*r_sol, numRGrid, mapThetaRes, mapPhiRes, false);
	solution.batchKielSHC(inDir, 2.0*r_sol, numRGrid, mapThetaRes, mapPhiRes, false);
	solution.batchKielSHC(inDir, 2.1*r_sol, numRGrid, mapThetaRes, mapPhiRes, false);
	solution.batchKielSHC(inDir, 2.2*r_sol, numRGrid, mapThetaRes, mapPhiRes, false);
	solution.batchKielSHC(inDir, 2.3*r_sol, numRGrid, mapThetaRes, mapPhiRes, false);
	solution.batchKielSHC(inDir, 2.4*r_sol, numRGrid, mapThetaRes, mapPhiRes, false);
	solution.batchKielSHC(inDir, 2.5*r_sol, numRGrid, mapThetaRes, mapPhiRes, false);
	solution.batchKielSHC(inDir, 2.6*r_sol, numRGrid, mapThetaRes, mapPhiRes, false);
	solution.batchKielSHC(inDir, 2.7*r_sol, numRGrid, mapThetaRes, mapPhiRes, false);
	solution.batchKielSHC(inDir, 2.8*r_sol, numRGrid, mapThetaRes, mapPhiRes, false);
	solution.batchKielSHC(inDir, 2.9*r_sol, numRGrid, mapThetaRes, mapPhiRes, false);
	solution.batchKielSHC(inDir, 3.0*r_sol, numRGrid, mapThetaRes, mapPhiRes, false);
	solution.batchKielSHC(inDir, 3.1*r_sol, numRGrid, mapThetaRes, mapPhiRes, false);
	solution.batchKielSHC(inDir, 3.2*r_sol, numRGrid, mapThetaRes, mapPhiRes, false);
	solution.batchKielSHC(inDir, 3.25*r_sol, numRGrid, mapThetaRes, mapPhiRes, false);

	solution.batchKielGrid(inDir, 1.7*r_sol, numRGrid, mapThetaRes, mapPhiRes, false, 2.0);
	solution.batchKielGrid(inDir, 3.0*r_sol, numRGrid, mapThetaRes, mapPhiRes, false, 1.4);
	solution.batchKielGrid(inDir, 3.0*r_sol, numRGrid, mapThetaRes, mapPhiRes, false, 1.5);
	solution.batchKielGrid(inDir, 3.0*r_sol, numRGrid, mapThetaRes, mapPhiRes, false, 1.6);
	solution.batchKielGrid(inDir, 3.0*r_sol, numRGrid, mapThetaRes, mapPhiRes, false, 1.7);
	solution.batchKielGrid(inDir, 3.0*r_sol, numRGrid, mapThetaRes, mapPhiRes, false, 1.8);
	solution.batchKielGrid(inDir, 3.0*r_sol, numRGrid, mapThetaRes, mapPhiRes, false, 1.9);
	solution.batchKielGrid(inDir, 3.0*r_sol, numRGrid, mapThetaRes, mapPhiRes, false, 2.0);


	solution.batchKielGrid(inDir, 1.3*r_sol, numRGrid, mapThetaRes, mapPhiRes, false, 1.0);
	solution.batchKielGrid(inDir, 1.3*r_sol, numRGrid, mapThetaRes, mapPhiRes, false, 1.1);
	solution.batchKielGrid(inDir, 1.3*r_sol, numRGrid, mapThetaRes, mapPhiRes, false, 1.2);
	solution.batchKielGrid(inDir, 1.3*r_sol, numRGrid, mapThetaRes, mapPhiRes, false, 1.3);
	solution.batchKielGrid(inDir, 1.3*r_sol, numRGrid, mapThetaRes, mapPhiRes, false, 1.4);
	solution.batchKielGrid(inDir, 1.3*r_sol, numRGrid, mapThetaRes, mapPhiRes, false, 1.5);
	solution.batchKielGrid(inDir, 1.3*r_sol, numRGrid, mapThetaRes, mapPhiRes, false, 1.6);
	solution.batchKielGrid(inDir, 1.3*r_sol, numRGrid, mapThetaRes, mapPhiRes, false, 1.7);
	solution.batchKielGrid(inDir, 1.3*r_sol, numRGrid, mapThetaRes, mapPhiRes, false, 1.8);
	solution.batchKielGrid(inDir, 1.3*r_sol, numRGrid, mapThetaRes, mapPhiRes, false, 1.9);
	solution.batchKielGrid(inDir, 1.3*r_sol, numRGrid, mapThetaRes, mapPhiRes, false, 2.0);
	solution.batchKielGrid(inDir, 1.3*r_sol, numRGrid, mapThetaRes, mapPhiRes, false, 1.0/1.1);
	solution.batchKielGrid(inDir, 1.3*r_sol, numRGrid, mapThetaRes, mapPhiRes, false, 1.0/1.2);
	solution.batchKielGrid(inDir, 1.3*r_sol, numRGrid, mapThetaRes, mapPhiRes, false, 1.0/1.3);
	solution.batchKielGrid(inDir, 1.3*r_sol, numRGrid, mapThetaRes, mapPhiRes, false, 1.0/1.4);
	solution.batchKielGrid(inDir, 1.3*r_sol, numRGrid, mapThetaRes, mapPhiRes, false, 1.0/1.5);
	solution.batchKielGrid(inDir, 1.3*r_sol, numRGrid, mapThetaRes, mapPhiRes, false, 1.0/1.6);
	solution.batchKielGrid(inDir, 1.3*r_sol, numRGrid, mapThetaRes, mapPhiRes, false, 1.0/1.7);
	solution.batchKielGrid(inDir, 1.3*r_sol, numRGrid, mapThetaRes, mapPhiRes, false, 1.0/1.8);
	solution.batchKielGrid(inDir, 1.3*r_sol, numRGrid, mapThetaRes, mapPhiRes, false, 1.0/1.9);
	solution.batchKielGrid(inDir, 1.3*r_sol, numRGrid, mapThetaRes, mapPhiRes, false, 1.0/2.0);
	//*/

	stop.setFromSystemTime();
	uint min = (stop-start)/hcDate::facSec/60;
	uint sec = (stop-start)/hcDate::facSec;
	printf("HelioMagfield::batchRotationComputing: Took %u minutes (%u seconds).\n", min, sec);
}

void HelioMagfield::update(const hcDate &time, double scaler, hcCamera3D *cam)
{
    hcPlanet::update(time, scaler, cam);

    determineActiveSolution(time);

    if(activeSolutionPtr == nullptr)
        return;

    const Matrix4x4 orientation = getOrientation(time);
    activeSolutionPtr->dGrid->elements[0]->TFfrag   = orientation;
    for(uint i=0; i<=activeSolutionPtr->invMap->lastOccSlot(); ++i)
        if(activeSolutionPtr->invMap->isSlotOccupied(i))
            activeSolutionPtr->invMap->elements[i]->TFfrag = orientation;
    for(uint i=0; i<=activeSolutionPtr->forwMap->lastOccSlot(); ++i)
        if(activeSolutionPtr->forwMap->isSlotOccupied(i))
            activeSolutionPtr->forwMap->elements[i]->TFfrag = orientation;

}

void HelioMagfield::control(GLFWwindow * /*window*/) const
{

}
