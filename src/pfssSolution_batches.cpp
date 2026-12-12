#include "src/pfssSolution.h"
#include "src/filenames.h"
#include "engine/hcTools.h"

#include "engine/hcConstants.h"
#include "engine/hcImageFITS.h"
#include "engine/hcProgress.h"
#include "engine/hcTime.h"
#include "engine/math/hcVec.h"
#include "src/enum.h"
#include "src/pfss.h"
#include "src/pfssSolutionInfo.h"

#include <array>
#include <iomanip>
#include <filesystem>
#include <sstream>
#include <iostream>

using namespace std;


bool PFSSsolution::batchKielSHC(const char *inDir, hcFloat r_ss,
		uint compResR, uint mapResTheta, uint mapResPhi, bool mapIntermediateHeights)
{
    if (!std::filesystem::exists(inDir) || !std::filesystem::is_directory(inDir))
    {
    	PRINTERR("input directory '" + string(inDir) + "' does not exist");
        return false;
    }

    if(!isDirSet()) return false;

	PRINTMSG(0, "started on directory '" + string(inDir) + "': r_ss " + toStr(r_ss / r_sol) + " r_sol, " + to_string(compResR)
				+ " shells, maps of " + to_string(mapResTheta) + " x " + to_string(mapResPhi));

	const std::filesystem::path directory(inDir);
	const std::filesystem::directory_iterator end_iter;

	for (std::filesystem::directory_iterator dir_iter(inDir) ; dir_iter != end_iter ; ++dir_iter)
        if (std::filesystem::is_regular_file(dir_iter->status()))
        {
        	const string filename = dir_iter->path().string();
			PRINTMSG(1, "working on file '" + filename + "'");
            computeAndMapKielSHC(filename, 9, r_ss, compResR, mapResTheta, mapResPhi, mapIntermediateHeights);
        }
        else
        {
            PRINTERR("file '" + dir_iter->path().string() + "' is not a regular file");
            continue;
        }

    PRINTMSG(0, "concluded");
    return true;
}

// the computation only; the GUI's batch is HelioMagfield::batchRotationComputing
bool PFSSsolution::batchKielGrid(const string &inDir, hcFloat r_ss,	uint resCompR, hcFloat ellipticity)
{
    if (!std::filesystem::exists(inDir) || !std::filesystem::is_directory(inDir))
    {
    	PRINTERR("input directory '" + inDir + "' does not exist");
        return false;
    }

    if(!isDirSet()) return false;

    PRINTMSG(0, "started batch computation on directory '" + inDir + "'");
    PRINTMSG(0, "r_ss:        " + toStr(r_ss /r_sol) + " r_sol");
    PRINTMSG(0, "ellipticity: " + toStr(ellipticity));
    PRINTMSG(0, "resCompR:    " + toStr(resCompR));

    const std::filesystem::path directory(inDir);
    const std::filesystem::directory_iterator end_iter;

	for (std::filesystem::directory_iterator dir_iter(inDir) ; dir_iter != end_iter ; ++dir_iter)
		if(progress != nullptr && progress->stopRequested())
			break;
		else if (std::filesystem::is_regular_file(dir_iter->status()))
        {
        	const string filename = dir_iter->path().string();
        	PRINTMSG(0, "working on file '" + filename + "'");
            computeKielGrid(filename, "", r_ss, resCompR, ellipticity);
        }
        else
        {
            PRINTERR("file '" + string(dir_iter->path().c_str()) + "' is not a regular file");
            continue;
        }

    return true;
}

bool PFSSsolution::batchMap(const string &outDir, uint resMapTheta, uint resMapPhi, bool mapIntermediateHeights)
{
    if(!isDirSet()) return false;

    if (!std::filesystem::exists(outDir) || !std::filesystem::is_directory(outDir))
    {
    	PRINTERR("output directory '" + outDir + "' does not exist");
        return false;
    }

    PRINTMSG(0, "started batch mapping on directory '" + outDir + "'");

    const std::filesystem::directory_iterator end_iter;

	for (std::filesystem::directory_iterator dir_iter(outDir) ; dir_iter != end_iter ; ++dir_iter)
	{
		if(progress != nullptr && progress->stopRequested())
			break;
		if(std::filesystem::is_directory(dir_iter->status()))
		{
			// parked (kept at the gate): the progress of the older reporting
			//printStdOutMess(__FILE__, __LINE__, "working on directory '" + dir_iter->path().string() + "'...");
			for (std::filesystem::directory_iterator dir_iter2(dir_iter->path().c_str()) ; dir_iter2 != end_iter ; ++dir_iter2)
			{
				//printStdOutMess(__FILE__, __LINE__, "working on file '" + dir_iter2->path().string() + "'...");
				if (std::filesystem::is_regular_file(dir_iter2->status()))
				{
					if(isFileType_pfssSolutionConfig(dir_iter2->path().string()))
					{
						PRINTMSG(0, "found PFSS solution config file '" + dir_iter2->path().string() + "', start mapping...");
						loadAndMapKielGrid(dir_iter2->path().string(), resMapTheta, resMapPhi, mapIntermediateHeights);
					}
				}
			}
		}
	}
    return true;
}

#ifdef GUI
bool PFSSsolution::batchFootpointAnalysis(	const string &inDir, hcFloat r_ss, uint compResR, methodID solutionMethod,
											hcFloat ellipticity, uint orderSHC, hcFloat latThresh)
{
    if (!std::filesystem::exists(inDir) || !std::filesystem::is_directory(inDir))
    {
    	PRINTERR("batchFootpointAnalysis\n\t input directory '" + inDir + "' does not exist");
        return false;
    }

    if(!isDirSet())	return false;

	PRINTMSG(0, "started on directory '" + inDir + "'");

	const std::filesystem::path directory(inDir);
	const std::filesystem::directory_iterator end_iter;

	uint numberOfComputations 	= 0;
	uint count 					= 0;
	hcDate startTime;
	startTime.setFromSystemTime();

	for (std::filesystem::directory_iterator dir_iter(inDir) ; dir_iter != end_iter ; ++dir_iter)
		if (std::filesystem::is_regular_file(dir_iter->status()))
			++numberOfComputations;

	for (std::filesystem::directory_iterator dir_iter(inDir) ; dir_iter != end_iter ; ++dir_iter)
	{
		string filename = dir_iter->path().c_str();

        if (std::filesystem::is_regular_file(dir_iter->status()))
        {
            PRINTMSG(1, "working on file '" + filename + "': r_ss " + toStr(r_ss / r_sol) + " r_sol, " + to_string(compResR)
            			+ " shells, ellipticity " + toStr(ellipticity) + ", order " + to_string(orderSHC));

            if(!photBoundary.load(filename.data()))
            {
            	PRINTERR("synoptic map '" + filename + "' cannot be loaded");
            	return false;
            }
            // parked (kept at the gate): the model named
            //modelID mod = MODEL_PFSS;
            uint numT, numP;
            hcFloat rfac;
            SphericalGrid::getOptimalGridParameters(compResR, r_sol, r_ss, rfac, numT, numP, false);
            const PFSSsolutionInfo solInf(photBoundary.synInfo, sizeof(hcFloat), MODEL_PFSS, solutionMethod, GROUP_KIEL, r_ss, ellipticity, 9, compResR, numT, numP);
            stringstream fpsummary;
            fpsummary << "../data/PFSS/output/" << photBoundary.synInfo.CRnum << "/" << getFilename_EUVfootpointSummary(solInf,latThresh);

            if(doesFileExist(fpsummary.str()))
            {
            	PRINTMSG(1, "footpoint analysis file '" + fpsummary.str() + "' exists already, skipped");
            	continue;
            }
            else
            	PRINTMSG(2, "footpoint analysis file '" + fpsummary.str() + "' does not exist");

            const uint cr = photBoundary.synInfo.CRnum;
            if(cr < 1916 || cr > 2186 || (cr > 2055 && cr < 2097))
            {
            	PRINTMSG(1, "no EUV data for CR " + to_string(cr));
            	continue;
            }

            if(solutionMethod==METH_NUMERIC || solutionMethod==METH_ELLIPTICAL)
            	computeKielGrid(filename.data(), "", r_ss, compResR, ellipticity);
            else if(solutionMethod==METH_SHC)
            	computeKielSHC(filename.data(), orderSHC, r_ss, 35);
            else
            {
            	PRINTERR("method " + getStringFromMethodID(solutionMethod) + " not supported for footpoint analysis");
            	return false;
            }
            PRINTMSG(2, getStringFromMethodID(info.method) + ", maxSinLat " + toStr(info.maxSinLat));
			footpointAnalysis(latThresh);
			++count;

			computationTimeEstimate(numberOfComputations, count, startTime);
        }
        else
        {
            PRINTERR("file '" + dir_iter->path().string() + "' is not a regular file");
            continue;
        }
	}

    PRINTMSG(0, "concluded");

    return true;
}

bool PFSSsolution::batchFootpointAnalysisAllComputed(hcFloat latThresh)
{
	if(!isDirSet()) return false;

	const std::filesystem::path directory(dirData);
	const std::filesystem::directory_iterator end_iter;
	const std::filesystem::directory_iterator endIter2;

	uint solutionCount = 0;

	for (std::filesystem::directory_iterator dir_iter(dirData) ; dir_iter != end_iter ; ++dir_iter)
		if(std::filesystem::is_directory(dir_iter->status()))
			for(std::filesystem::directory_iterator innerIter(dir_iter->path().c_str()); innerIter != endIter2; ++innerIter)
			{
				const string filename = innerIter->path().c_str();
				if(isFileType_pfssSolutionConfig(filename))
						++solutionCount;
			}

	hcDate startTime;
	startTime.setFromSystemTime();

	uint solutionsCompleted = 0;

	for (std::filesystem::directory_iterator dir_iter(dirData) ; dir_iter != end_iter ; ++dir_iter)
		if(std::filesystem::is_directory(dir_iter->status()))
			for(std::filesystem::directory_iterator innerIter(dir_iter->path().c_str()); innerIter != endIter2; ++innerIter)
			{
				string filename = innerIter->path().c_str();
				if(isFileType_pfssSolutionConfig(filename))
				{
					++solutionsCompleted;
					PRINTMSG(1, "working on file '" + filename + "'");
					PFSSsolutionInfo solInf;
					getParamFromFN_pfssSolutionInfo(filename, solInf);
					stringstream fnsummary;
					fnsummary << dirData << "/" << solInf.CRnum << "/" << getFilename_EUVfootpointSummary(solInf, INFINITY);

					const uint cr = solInf.CRnum;
					if(cr < 1916 || cr > 2186 || (cr > 2055 && cr < 2097))
					{
						PRINTMSG(1, "no EUV data for CR " + to_string(cr));
						continue;
					}

					if(doesFileExist(fnsummary.str()))
					{
						PRINTMSG(1, "footpoint analysis file '" + fnsummary.str() + "' exists already, skipped");
						continue;
					}

					if(load(filename.data()))	footpointAnalysis(latThresh);

					computationTimeEstimate(solutionCount, solutionsCompleted, startTime);
				}
			}


	return true;
}

// parked (kept at the gate): the coronagraph analysis over dates, with the Imager versions in pfssSolution.cpp
/*
bool PFSSsolution::batchCoronagraphAnalysis(hcSortedList<hcDate> &dates, const hcObliquity &solarRotAxis,
		uint compResR, uint mapResTheta, uint mapResPhi, Imager &coronagraph, Imager &euv, hcFloat ellipticity)
{
	cout <<"--------------------------------------------------------------------\n";
	cout << "-- PFSSsolution::batchCoronagraphAnalysis \n";
	cout << "--------------------------------------------------------------------\n\n";
	fflush(stdout);

	uint width 			= 100;
	uint height			= 50;
	uint numMaglX		= 100;
	uint numMaglY		= 50;
	hcFloat clipRadius	= 5*r_sol;

	for(uint i=0; i<dates.numElements; ++i)
	{
		hcDate date 		= *dates.elements[i];
		uint crNum			= date.getCarringtonRotationNum();
		ObservationImage *obsC1 	= coronagraph.getObservation(date);
		ObservationImage *obsEUV	= euv.getObservation(date);

		cout << "PFSSsolution::batchCoronagraphAnalysis: Analyze date " << date.toSpiceString() << "\n";

		if(obsC1 == NULL)
		{
			cout << "PFSSsolution::batchCoronagraphAnalysis: no observations for date " << date.toSpiceString() << "\n";
			cout << "obsC1:\t" << obsC1 << "\n";
			cout << "obsEUV:\t"<< obsEUV << "\n";
			continue;
		}

		stringstream magnetogramMDI;
		magnetogramMDI << "../data/photMaps/MDI/synop_Ml_0." << crNum << ".fits";

		if(doesFileExist(magnetogramMDI.str().data()))
			computeKielGrid(magnetogramMDI.str().data(), "", 2.5*r_sol, compResR, ellipticity);
		else
		{
			cout << "PFSSsolution::batchCoronagraphAnalysis: MDI map " << magnetogramMDI.str() << " does not exist\n";
			continue;
		}

		bool forwardMap = true;
		hcDate now;	now.setFromSystemTime();
		stringstream dir, fn, fnImg, fnInfo, fnLOS, fnImgCor;
		dir		<< "../data/images/" << date.getCarringtonRotationNum() << "/";
		fn 		<< dir.str() << crNum << "_" << now.toString() << "_" << getStringFromInstrumentID(coronagraph.id) << "-" << getStringFromInstrumentID(euv.id) << "_" << (forwardMap ? "forward" : "backward");
		fnImg	<< fn.str() << ".bmp";
		fnInfo	<< fn.str() << ".info";
		fnLOS	<< dir.str() << date.getCarringtonRotationNum() << "_" << now.toString() << "_magneticLOS.fits";
		fnImgCor<< dir.str() << date.getCarringtonRotationNum() << "_" << now.toString() << "_coronagraph.fits";

		createProjectedView(coronagraph, width, height, numMaglX, numMaglY, euv, solarRotAxis, clipRadius, date, forwardMap);
		createWhitelightCorona(coronagraph, width, height, clipRadius, date, fnLOS.str(), fnImgCor.str());
	}

	return true;
}//*/
#endif

void PFSSsolution::compare2Stanford(const char *photFilename, const char *StanfordCoeffFilename,
		uint compRadialRes, [[maybe_unused]] uint compThetaRes, [[maybe_unused]] uint compPhiRes,
		[[maybe_unused]] bool rDistribution, [[maybe_unused]] hcFloat geomIncFactor,
		uint imgThetaRes,   uint imgPhiRes,    bool mapIntermediateHeights)
{
	if (!doesFileExist(photFilename) || !doesFileExist(StanfordCoeffFilename))
	{
		PRINTERR("input file '" + string(photFilename) + "' or '" + StanfordCoeffFilename + "' does not exist");
		return;
	}

	if(!isDirSet()) return;

	PRINTMSG(0, "started on magnetogram '" + string(photFilename) + "' and coefficients '" + StanfordCoeffFilename + "'");

	computeAndMapKielSHC(photFilename, 9, 2.5*r_sol,				// Kiel SHC
			compRadialRes, imgThetaRes, imgPhiRes, mapIntermediateHeights);

	loadAndMapStanfordSHC(photFilename, StanfordCoeffFilename,		// Stanford SHC
			compRadialRes, imgThetaRes,   imgPhiRes,    mapIntermediateHeights);

	// PS4 (deferred, studies-and-comparisons.pdf): the ellipticity 0 - refused
	computeAndMapKielGrid(photFilename, "", 2.5*r_sol,				// Kiel grid
			compRadialRes, imgThetaRes, imgPhiRes, mapIntermediateHeights, 0.0);

	PRINTMSG(0, "concluded");
}

void PFSSsolution::compareSHCorders(const string &photFilename, hcFloat r_ss,
		uint compRadialRes, uint imgThetaRes, uint imgPhiRes, bool mapIntermediateHeights)
{
	if (!doesFileExist(photFilename.data()))
	{
		PRINTERR("file '" + photFilename + "' does not exist");
		return;
	}

	if(!isDirSet()) return;

	PRINTMSG(0, "started on file '" + photFilename + "'");

	for(uint k=5; k<36; ++k)
		computeAndMapKielSHC(photFilename, k, r_ss, compRadialRes, imgThetaRes, imgPhiRes, mapIntermediateHeights);

	// parked (kept at the gate): the grid's solution beside the orders
	//computeAndMapKielGrid(filename, "", r_ss, compRadialRes, imgThetaRes, imgPhiRes, mapIntermediateHeights, 1.0);

	PRINTMSG(0, "concluded");
}

void PFSSsolution::compareRdist(const char *inDir, uint compRadialRes, uint compThetaRes, [[maybe_unused]] uint compPhiRes,
								uint imgThetaRes, uint imgPhiRes)
{
	const std::filesystem::path directory(inDir);
	const std::filesystem::directory_iterator end_iter;

	if (!std::filesystem::exists(inDir) || !std::filesystem::is_directory(inDir))
	{
		PRINTERR("input directory '" + string(inDir) + "' does not exist");
		return;
	}

	if(!isDirSet()) return;

	PRINTMSG(0, "started on directory '" + string(inDir) + "'");

	const string filename = string(inDir) + "/synop_Ml_0.2046.fits";

	PRINTMSG(1, "working on file '" + filename + "'");

	char idString[1000];				// PS5 (deferred, studies-and-comparisons.pdf): never written, used in the names below
	const hcFloat highestFac 	= 1.07;
	const uint numRdists		= 10;

	for(uint l=0; l<numRdists; ++l)
	{
		const hcFloat rFactor = 1.0 + (highestFac-1.0)/(numRdists-1) * l;
		PRINTMSG(1, "radial distribution " + toStr(rFactor));

		solver.computeSolution(photBoundary);		// PS5: no magnetogram loaded
		save();
		multiMapSolution(imgThetaRes, imgPhiRes, false, true, true);

		const SphericalGrid &gr	= *solver.grid;
		const hcFloat upperR		= gr.upperR;
		const hcFloat lowerR		= gr.lowerR;
		const hcFloat dr 			= (1-highestFac) / (1-pow(highestFac, compRadialRes-1)) * (upperR - lowerR);
		const hcFloat minLowerDist= dr * (1-pow(highestFac, 1)) / (1-highestFac);
		const auto numR			= static_cast<uint>((upperR - lowerR) / minLowerDist);

		hcImageFITS	normedImage;
		normedImage.init(numR, compThetaRes);
		for(uint i=0; i<numR; ++i)
		{
			const hcFloat r	= lowerR + i * (upperR - lowerR) / numR;
			uint k=0;
			while(++k<numR && gr.pos[gr.getIndex(k, 0, 0)][0] < r);

			const hcFloat r_lo	= gr.pos[gr.getIndex(k-1, 0, 0)][0];
			const hcFloat r_hi	= gr.pos[gr.getIndex(k  , 0, 0)][0];
			const hcFloat frac	= (r_hi - r) / (r_hi - r_lo);

			for(uint j=0; j<compThetaRes; ++j)
			{
				const hcFloat val_lo	= gr.psi[gr.getIndex(k-1, j, 0)];
				const hcFloat val_hi	= gr.psi[gr.getIndex(k  , j, 0)];
				const hcFloat val		= frac * val_lo + (1-frac) * val_hi;
				normedImage(i,j) = val;
			}
		}

		string fnRadImage = dirData + "/" + "1_radialNormedMap_" + idString + ".fits";
		normedImage.save(fnRadImage);

		hcImageFITS	unnormedImage;
		unnormedImage.init(compRadialRes, compThetaRes);
		for(uint i=0; i<compRadialRes; ++i)
		{
			for(uint j=0; j<compThetaRes; ++j)
			{
				const hcFloat val		= gr.psi[gr.getIndex(i, j, 0)];
				unnormedImage(i,j) = val;
			}
		}

		fnRadImage = dirData + "/2_radialunNormedMap_" + idString + ".fits";
		unnormedImage.save(fnRadImage);
	}

	for(uint k=9; k<10; ++k)
		computeAndMapKielSHC(filename, k, 2.5*r_sol, compRadialRes, imgThetaRes, imgPhiRes, false);


	PRINTMSG(0, "concluded");
}



void PFSSsolution::compareAnaInter(const char *inDir)
{
	const uint imgThetaRes		= 100;		// the maps' resolution, fixed here
	const uint imgPhiRes			= 200;

	const std::filesystem::path directory(inDir);
	const std::filesystem::directory_iterator end_iter;

	if (!std::filesystem::exists(inDir) || !std::filesystem::is_directory(inDir))
	{
		PRINTERR("input directory '" + string(inDir) + "' does not exist");
		return;
	}

	if(!isDirSet()) return;

	PRINTMSG(0, "started on directory '" + string(inDir) + "'");

	for (std::filesystem::directory_iterator dir_iter(inDir) ; dir_iter != end_iter ; ++dir_iter)
	{
		if (std::filesystem::is_regular_file(dir_iter->status()))
		{
			// parked (kept at the gate): the older progress line
			//char filename[1000];
			//sprintf(filename, dir_iter->path().c_str());
			//cout << "Working on file\n'%s'\n\n", filename);
			const string filename = dir_iter->path().string();
			PRINTMSG(1, "working on file '" + filename + "'");

			// PS5 (deferred, studies-and-comparisons.pdf): ends the program here
			cout << "PFSSsolution::compareAnaInter needs optionalID for pfsssolutioninfo\n";
			exit(1);

			PRINTMSG(1, "computing the coefficients of order 9");

			string coeffFN = dirData + "/" + to_string(info.CRnum) + "/" + getFilename_harmonicCoeff(info);

			PFSSsolution_SHC_sun coeffMagfield;
			coeffMagfield.determineCoefficientsFromPhotMagfield(9, 2.5*r_sol, photBoundary);
			solver.solutionComputed = true;
			coeffMagfield.exportCoefficients(coeffFN.data());

			for(uint r=0;r<solver.grid->numR;++r)
				for(uint t=0;t<solver.grid->numTheta;++t)
					for(uint p=0;p<solver.grid->numPhi;++p)
					{
						const uint ind 		= solver.grid->getIndex(r, t, p);
						Vec3D result 	= solver.grid->getB(ind);
						coeffMagfield.eval(solver.grid->getPos(ind, false), result);
						solver.grid->setB(ind, result);
					}

			save();
			multiMapSolution(imgThetaRes, imgPhiRes, false, true, true);

			solver.grid->harmSolution = &coeffMagfield;		// PS5: a local's address, left behind
			save();
			multiMapSolution(imgThetaRes, imgPhiRes, false, true, true);
		}
		else
		{
			PRINTERR("file '" + dir_iter->path().string() + "' is not a regular file");
			continue;
		}
	}

	PRINTMSG(0, "concluded");
}

void PFSSsolution::paramStudyThresh(const char *filename, uint compRadialRes, [[maybe_unused]] uint compThetaRes,
		[[maybe_unused]] uint compPhiRes,
		uint imgThetaRes,  uint imgPhiRes)
{
    if (!doesFileExist(filename))
    {
    	PRINTERR("input file '" + string(filename) + "' does not exist");
        return;
    }

    if(!isDirSet()) return;

	PRINTMSG(0, "started on file '" + string(filename) + "'");

	const uint numThresholds = 30;

	for(uint i=1; i<=numThresholds; ++i)
	{
		hcFloat thresh;
		if(		i<=10)		thresh = i*1E-4;
		else if(i<=20)		thresh = (i-10)*1E-3;
		else				thresh = (i-20)*1E-2;

		std::ostringstream idString;									// as printf's %E
		idString << "thresh" << std::uppercase << std::scientific << std::setprecision(6) << thresh << "_";

		// PS4 (deferred, studies-and-comparisons.pdf): the older argument order - false the map's resolution, 1.0 the scale method
		computeAndMapKielGrid(filename, idString.str().c_str(), 2.5*r_sol, compRadialRes, false, imgThetaRes, imgPhiRes, false, 1.0);

		save();
		multiMapSolution(imgThetaRes, imgPhiRes, false, true, true);
	}

    PRINTMSG(0, "concluded");
}

void PFSSsolution::paramStudyRss(const char *inDir, uint compRadialRes, [[maybe_unused]] uint compThetaRes,
		[[maybe_unused]] uint compPhiRes,
								uint imgThetaRes,  uint imgPhiRes)
{
	const std::filesystem::path directory(inDir);
	const std::filesystem::directory_iterator end_iter;

    if (!std::filesystem::exists(inDir) || !std::filesystem::is_directory(inDir))
    {
    	PRINTERR("input directory '" + string(inDir) + "' does not exist");
        return;
    }

    if(!isDirSet()) return;

	PRINTMSG(0, "started on directory '" + string(inDir) + "'");

	for (std::filesystem::directory_iterator dir_iter(inDir) ; dir_iter != end_iter ; ++dir_iter)
    {
        if (std::filesystem::is_regular_file(dir_iter->status()))
        {
        	const string filename = dir_iter->path().string();
			PRINTMSG(1, "working on file '" + filename + "'");

            for(uint i=4; i<5; ++i)
            {
            	hcFloat rSourceSurface;

            	if(     i==1)	rSourceSurface = 1.50 * r_sol;
            	else if(i==2)	rSourceSurface = 2.00 * r_sol;
				else if(i==3)	rSourceSurface = 2.50 * r_sol;
				else if(i==4)	rSourceSurface = 3.00 * r_sol;
				else if(i==5)	rSourceSurface = 3.25 * r_sol;
				else if(i==6)	rSourceSurface = 5.00 * r_sol;
				else if(i==7)	rSourceSurface = 10.0 * r_sol;

            	// PS4 (deferred, studies-and-comparisons.pdf): the older argument order
            	computeAndMapKielGrid(filename, "", rSourceSurface, compRadialRes, false, imgThetaRes, imgPhiRes, false, 1.0);
            }
        }
        else
        {
            PRINTERR("file '" + dir_iter->path().string() + "' is not a regular file");
            continue;
        }
    }

    PRINTMSG(0, "concluded");
}

void PFSSsolution::paramStudyRes()
{
	if(!isDirSet()) return;

    stringstream filename;
    filename << "../data/PFSS/input/synop_Ml_0.2066.fits";
    const uint imgThetaRes	= 200;
    const uint imgPhiRes		= 400;
    const uint nlow			= 10;
	const uint nhigh			= 45;
	const hcFloat rss			= 2.5*r_sol;

	PRINTMSG(0, "started on file '" + filename.str() + "'");

	for(uint i=nlow; i<=nhigh; ++i)
	{
		PRINTMSG(1, "working on " + to_string(i) + " shells");
		computeAndMapKielGrid(filename.str().data(), "", rss, i, imgThetaRes, imgPhiRes, false, 2.0);
	}

    PRINTMSG(0, "concluded");
}

void PFSSsolution::paramStudyScaleMethod(const char *filename)
{
	if (!doesFileExist(filename))
	{
		PRINTERR("input file '" + string(filename) + "' does not exist");
		return;
	}

	if(!isDirSet()) return;

	PRINTMSG(0, "started on file '" + string(filename) + "'");

	for(uint k=0; k<8; ++k)
	{
		static constexpr std::array<const char *, 8> ids = {"scaleMethod_ownCos_", "scaleMethod_ownLin_", "scaleMethod_box_",
															  "scaleMethod_bilin_", "scaleMethod_bicub_", "scaleMethod_bspline_",
															  "scaleMethod_catmul_", "scaleMethod_lanczos_"};
		const char *const id = ids[k];

		for(uint i=0; i<1; ++i)
		{
			const uint compRadialRes		= 40+i;
			const uint imgThetaRes		= 100;
			const uint imgPhiRes			= 200;

			// PS4 (deferred, studies-and-comparisons.pdf): the older argument order
			computeAndMapKielGrid(filename, id, 2.5*r_sol, compRadialRes, false, imgThetaRes, imgPhiRes, false, 1.0);
		}
	}

	PRINTMSG(0, "concluded");
}

void PFSSsolution::paramStudyRadialRes(const char *filename)
{

	if (!doesFileExist(filename))
	{
		PRINTERR("input file '" + string(filename) + "' does not exist");
		return;
	}

	if(!isDirSet()) return;

	PRINTMSG(0, "started on file '" + string(filename) + "'");

	for(uint i=0; i<30; ++i)
	{
		const uint compRadialRes		= 10 + i;
		const uint imgThetaRes		= 100;
		const uint imgPhiRes			= 200;

		// PS4 (deferred, studies-and-comparisons.pdf): the older argument order
		computeAndMapKielGrid(filename, "", 2.5*r_sol, compRadialRes, false, imgThetaRes, imgPhiRes, false, 1.0);
		computeAndMapKielGrid(filename, "", 2.5*r_sol, compRadialRes, true, imgThetaRes, imgPhiRes, false, 1.0);
	}

	PRINTMSG(0, "concluded");
}
