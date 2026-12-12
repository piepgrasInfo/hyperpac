#include "src/pfssSolution.h"
#include "src/pfss.h"
#include "src/ellipticalGrid.h"
#include "src/filenames.h"

#include "engine/hcProgress.h"

#include <array>
#include <fstream>
#include <string>
#include <random>
#include <memory>
#include <filesystem>
#include <sstream>
#include <iostream>


#ifdef GUI
#include "src/euv.h"
#endif

using namespace std;


//------------------------------------------------------------------------------------------------------------
//------------------------------------------------------------------------------------------------------------
//------------------------------------------------------------------------------------------------------------
//
//                          PFSSsolution
//
//------------------------------------------------------------------------------------------------------------
//------------------------------------------------------------------------------------------------------------
//------------------------------------------------------------------------------------------------------------

bool PFSSsolution::isDirSet()
{
	if(dirData.length() == 0)
	{
		PRINTERR("output directory has not been set");
		return false;
	}
	return true;
}

string PFSSsolution::getFilenamePhotMagfield() const
{
	return dirData + "PFSS/output/" + to_string(info.CRnum) + "/" + getFilename_photMagfield(info);
}

bool PFSSsolution::loadPhotBoundary(const string &filename, uint seed, uint scaleMethod)
{
    if(!checkFileEx(filename, "PFSSsolution::loadPhotBoundary"))
    	return false;
    if(!photBoundary.load(filename))
    	return false;

    if(seed!=0)	photBoundary.addSignedFractionNoise(0.1f, seed); 	// testing noise impact on computation

    if(!photBoundary.remeshImage(info.numPhi, info.numTheta, scaleMethod))
		return false;
    if(!solver.init(photBoundary.synInfo.sinLatFormat, photBoundary.synInfo.maxSinLat, info.rss, info.numR, info.ell))
    	return false;

    static_cast<SynopticInfo &>(info) = photBoundary.synInfo;

	string photMagfieldFN = getFilenamePhotMagfield();
	createFolderStructureTo(photMagfieldFN.data());

	// PS12: a stored magnetogram that loads is kept, not written again. It may be open - a loaded solution's, in the
	// scene - and CFITSIO takes a file that is opened twice by its name: after the file was removed and made anew
	// under that name, the new one's keys went to the removed one, and the stored magnetogram - without them - never
	// loaded again. One that does not load is written anew: nothing can have it open.
	if(doesFileExist(photMagfieldFN))
	{
		bool loads = false;
		{
			SynPhotMagfield stored;								// tried in an image of its own: photBoundary keeps the remesh
			loads = stored.load(photMagfieldFN);
		}
		if(loads)
			return photBoundary.load(photMagfieldFN);
		PRINTMSG(0, "the stored magnetogram '" + photMagfieldFN + "' does not load: written anew");
	}
	photBoundary.save(photMagfieldFN.data());

	if(!photBoundary.load(photMagfieldFN.data()))
		return false;

    return true;
}

// the grid, the configuration and the superconfig's line; the meaning in pfssSolution.h
bool PFSSsolution::save()
{
    if(!doesFileExist(photBoundary.filename))
    {
    	PRINTERR("the photospheric boundary's file '" + photBoundary.filename + "' does not exist");
        return false;
    }

    if(!isDirSet()) return false;

    if(info.CRnum < 1600)
    {
    	PRINTERR("Carrington rotation number " + to_string(info.CRnum) + " not valid");
        return false;
    }

    const string gridFilename = getFilenameGrid();
    const string cfgFilename	= getFilenameConfig();

    solver.grid->exportEntireGrid(gridFilename);

    hcFloat a = 1.0;
    if(solver.grid->isElliptical())
    {
    	const EllipticalGrid &eGrid = *static_cast<EllipticalGrid*>(solver.grid);
    	const uint numR	= eGrid.numR;
    	a			= eGrid.getEllA(numR-1);
    }

    string timeStamp 	= info.dateComputed.toString();

    ofstream config(cfgFilename);

    config << "rotationNum " 		<< info.CRnum 								<< "\n";
	config << "instrument " 		<< getStringFromOriginID(info.instrument) 	<< "\n";
	config << "model " 				<< getStringFromModelID(info.model) 		<< "\n";
	config << "method " 			<< getStringFromMethodID(info.method) 		<< "\n";
	config << "computed_by " 		<< getStringFromGroupID(info.group) 		<< "\n";
	config << "produced_at " 		<< timeStamp.data() 						<< "\n";
	config << "comptime " 			<< info.computationTime 					<< "\n";
	config << "solutionSteps "		<< info.solutionSteps	 					<< "\n";
	config << "orderSHC " 			<< info.orderSHC 							<< "\n";
	config << "numR " 				<< solver.grid->numR 						<< "\n";
	config << "numTheta " 			<< solver.grid->numTheta 					<< "\n";
	config << "numPhi " 			<< solver.grid->numPhi 						<< "\n";
	config << "sinLatGrid " 		<< solver.grid->sinLatGrid 					<< "\n";
	config << "maxSinLat " 			<< solver.grid->maxSinLat 					<< "\n";
	config << "upperR " 			<< solver.grid->upperR 						<< "\n";
	config << "geometricFactor " 	<< solver.grid->geometricFactor 			<< "\n";
	config << "ellipticity " 		<< a 										<< "\n";
	config << "sizeofFloat " 		<< info.sizeofFloat 						<< "\n";

    config.close();
    insertSolutionInSuperConfig();

    return true;
}

// the description from the file's name and the configuration's numbers, then the magnetogram and the grid
bool PFSSsolution::load(const string &cfgFN)
{
	PRINTMSG(2, "load started...");
    if(!checkFileEx(cfgFN, "PFSSsolution::loadPrecomputed"))
    {
        PRINTERR("file '" + cfgFN + "' does not exist");
        return false;
    }

    std::ifstream config(cfgFN);
    uint sizeofFloat		= 4;
    uint computationTime	= 0;
    hcFloat maxSinLat     	= 0.0;
    string boundaryFilename	= "";
    string gridFilename		= "";
    string timestamp		= "";
    string line				= "";

    // the description from the file's name alone: a folder's digits read as the rotation (PS9)
    getParamFromFN_pfssSolutionInfo(std::filesystem::path(cfgFN).filename().string(), info);

    while(getline(config, line))
    {
    	string option 		= "";
    	string argument 	= "";
    	stringstream stream(line);
    	stream >> option >> argument;
    	if(option == "produced_at")			timestamp			= argument;
        if(option == "comptime")        	computationTime 	= static_cast<uint>(atoi(argument.data()));
		if(option == "maxSinLat")           maxSinLat 			= atof(argument.data());
        if(option == "sizeofFloat")			sizeofFloat 		= static_cast<uint>(atoi(argument.data()));
    }
    config.close();
    info.sizeofFloat		= sizeofFloat;
    info.sinLatFormat		= true;
    info.maxSinLat			= maxSinLat;
    info.dateComputed		= hcDate(timestamp);
    info.computationTime 	= computationTime;

    solver.init(info.sinLatFormat, info.maxSinLat, info.rss, info.numR, info.ell);
    // parked (kept at the gate): the grid's kind, unused
    //SphericalGrid &gr 		= *solver.grid;
    //EllipticalGrid &egr 	= *(dynamic_cast<EllipticalGrid*>(&gr));
    //bool isEll				= gr.isElliptical();
    boundaryFilename 		= getFilenamePhotMagfield();
    gridFilename			= getFilenameGrid();

    PRINTMSG(2, "load phot boundary...");
    if(!photBoundary.load(boundaryFilename.data()))			return false;
    // the description's numbers come from the configuration's 6 significant digits; the grid from its own file
    if(!solver.grid->importEntireGrid(gridFilename)) return false;

    solver.solutionComputed = true;
    return true;
}

bool PFSSsolution::computeKielSHC(const string &filename, uint order, hcFloat r_ss, uint compResR)
{
	if (!doesFileExist(filename))
	{
		PRINTERR("input file '" + filename + "' does not exist");
		return false;
	}

	if(!isDirSet()) return false;

	const SynopticInfo synInf;
	uint numT, numP;
	hcFloat geomFac;
	SphericalGrid::getOptimalGridParameters(compResR, r_sol, r_ss, geomFac, numT, numP);
	info.init(synInf, sizeof(hcFloat), MODEL_PFSS, METH_SHC, GROUP_KIEL, r_ss, 1.0, order, compResR, numT, numP);

	if(!loadPhotBoundary(filename))
	{
		PRINTERR("file '" + filename + "' cannot not be loaded, continue with next file");
		return false;
	}

	// PS3 (deferred, file-locations.pdf): dirData/<CR>/, a folder nobody creates - the solution is in dirData/PFSS/output/<CR>/
	string coeffFN = dirData + "/" + to_string(info.CRnum) + "/" + getFilename_harmonicCoeff(info);

	if(doesFileExist(coeffFN))
	{
		PRINTMSG(0, "solution '" + coeffFN + "' already exists, skip recomputation");
		return true;
	}

	hcDate start, end;						// recorded as computeKielGrid records it (PS10)
	start.setFromSystemTime();

	PFSSsolution_SHC_sun coeffMagfield;
	coeffMagfield.determineCoefficientsFromPhotMagfield(order, r_ss, photBoundary);
	solver.solutionComputed = true;
	coeffMagfield.exportCoefficients(coeffFN.data());

	for(uint r=0;r<solver.grid->numR;++r)
		for(uint t=0;t<solver.grid->numTheta;++t)
			for(uint p=0;p<solver.grid->numPhi;++p)
			{
				const uint ind 	= solver.grid->getIndex(r, t, p);
				const Vec3D pos 	= solver.grid->getPos(ind, false);
				Vec3D result;
				coeffMagfield.eval(pos, result);
				solver.grid->setB(ind, result);
			}

	end.setFromSystemTime();
	info.dateComputed.setFromSystemTime();
	info.computationTime 	= static_cast<uint>((end-start)/hcDate::facSec);
	save();

	return true;
}

bool PFSSsolution::computeKielGrid(const string &filename, [[maybe_unused]] const string &optionalID, hcFloat r_ss, uint compResR, hcFloat ell, uint scaleMethod)
{
	if (!doesFileExist(filename))
	{
		PRINTERR("file '" + filename + "' does not exist");
		return false;
	}

	if(!isDirSet()) return false;

	const SynopticInfo synInf;
	uint numT, numP;
	hcFloat geomFac;
	SphericalGrid::getOptimalGridParameters(compResR, r_sol, r_ss, geomFac, numT, numP);
	info.init(	synInf, sizeof(hcFloat), MODEL_PFSS, ell==1.0?METH_NUMERIC:METH_ELLIPTICAL, GROUP_KIEL,	r_ss, ell, 0, compResR, numT, numP);

	if(!loadPhotBoundary(filename, 0, scaleMethod))
		return false;

	string gridFilename = getFilenameGrid();
	string cfgFilename	= getFilenameConfig();

	if(doesFileExist(gridFilename.data()))
	{
		PRINTMSG(0, "solution '" + gridFilename + "' already exists, skip recomputation");
		if(progress != nullptr)
			progress->skip();
		return (load(cfgFilename.data()) ? true : false);
	}
	PRINTMSG(0, "solution '" + gridFilename + "' does not exist, start computation");
	if(progress != nullptr)
	{
#ifdef CUDA
		const string where = "on the GPU";
#else
		const string where = "on the CPU, " + to_string(NUMTHREADS) + " threads";
#endif
		progress->begin("CR " + to_string(info.CRnum) + ": solving Laplace's equation " + where);
	}

	hcDate start, end;
	start.setFromSystemTime();

	const int retval = solver.computeSolution(photBoundary, progress);

	if(retval<0)	return false;

	end.setFromSystemTime();
	info.dateComputed.setFromSystemTime();
	info.computationTime 	= static_cast<uint>((end-start)/hcDate::facSec);
	info.solutionSteps		= static_cast<uint>(retval);

	return save();
}

// not working so far: SphericalGrid::evaluateCSSS evaluates the PFSS formula with the CSSS coefficients (pfss.h)
void PFSSsolution::loadAndMapCSSS(	const char *boundaryFN, const char *coeffFN,
									uint compRadialRes, uint imgThetaRes, uint imgPhiRes, bool mapIntermediateHeights)
{
	if (!doesFileExist(boundaryFN) || !doesFileExist(coeffFN))
	{
		PRINTERR("input file '" + string(boundaryFN) + "' or '" + coeffFN + "' does not exist");
		return;
	}

	if(!isDirSet()) return;

	const SynopticInfo synInf;
	uint numT, numP;
	hcFloat geomFac;
	SphericalGrid::getOptimalGridParameters(compRadialRes, r_sol, 2.5*r_sol, geomFac, numT, numP);
	// PS11 (deferred, stanford-message.pdf): the ellipticity 0, which the solver refuses - nothing gets further
	info.init(	synInf, sizeof(hcFloat), MODEL_CSSS, METH_NUMERIC, GROUP_BALA, 2.5*r_sol, 0.0, 0, compRadialRes, numT, numP);

	if(!loadPhotBoundary(boundaryFN))
	{
		PRINTERR("file '" + string(boundaryFN) + "' cannot not be loaded");
		return;
	}
	solver.grid->evaluateCSSS(coeffFN);
	save();
	multiMapSolution(imgThetaRes, imgPhiRes, mapIntermediateHeights, true, true);

	PRINTMSG(0, "evalCSSS concluded");
}

string PFSSsolution::getFilenameConfig() const
{
	return dirData + "PFSS/output/" + to_string(info.CRnum) + "/" + getFilename_pfssSolutionConfig(info);
}

string PFSSsolution::getFilenameGrid() const
{
	return dirData + "PFSS/output/" + to_string(info.CRnum) + "/" + getFilename_pfssSolutionBin(info);
}

bool PFSSsolution::insertSolutionInSuperConfig() const
{
	const string cfgFN	= getFilenameConfig();
	string superFN	= getFilename_superconfig();
    string cfgFNin;

    if(!createFolderStructureTo(superFN.data()))
	{
    	PRINTERR("cannot create the folders of the superconfig '" + superFN + "'");
    	return false;
	}
    std::ifstream config(superFN);
    stringstream temp;

    bool entryFound     = false;
    while(config >> cfgFNin)
    {
    	if(cfgFN != cfgFNin)
    		temp << cfgFNin	<< "\n";
    	else
    	{
    		temp << cfgFN	<< "\n";
    		entryFound = true;
    	}
    }

    if(!entryFound)	temp << cfgFN << "\n";

    config.close();
    std::ofstream supercfg(superFN);
    supercfg << temp.str();
    supercfg.close();

    return true;
}

LaplaceSolver &PFSSsolution::getSolver()
{
    return solver;
}

// field lines started at a height on a quasi-equidistant grid of start points, traced through the corona
bool PFSSsolution::mapHeightLevel(hcFloat height, hcFloat maxSinLat, uint numTheta, uint numPhi, bool sinLatFormat, bool compCoords)
{
	if(!isDirSet()) return false;

	const uint numTheta_m			= numTheta==0 ? solver.grid->numTheta 	: numTheta;
	const uint numPhi_m			= numTheta==0 ? solver.grid->numPhi		: numPhi;
	const hcFloat maxSinLat_m		= numTheta==0 ? solver.grid->maxSinLat	: maxSinLat;
	const bool sinLatGrid			= numTheta==0 ? solver.grid->sinLatGrid	: sinLatFormat;

	string filenameMap		= getFilename_magMappingBin(info, height, sinLatGrid, compCoords, numTheta_m, numPhi_m);

	MagMapping map;
	if(doesFileExist(filenameMap))
	{
		PRINTMSG(0, "map at height " + toStr(height) + " m does already exist, skip computation.");
		if(progress != nullptr)
			progress->skip();
		if(!map.importBinary(filenameMap.data()))
		{
			PRINTERR("file " + filenameMap + " cannot be loaded");
			return false;
		}
	}
	else
	{
		PRINTMSG(0, "map at height " + toStr(height) + " m does not exist, start computation.");
		if(progress != nullptr)
		{
			const string from = height == solver.grid->upperR ? "the source surface"
							  : height == solver.grid->lowerR ? "the photosphere"
							  : toStr(height / r_sol) + " solar radii";
			progress->begin("CR " + to_string(info.CRnum) + ": tracing " + to_string(numTheta_m * numPhi_m)
							+ " field lines from " + from);
		}
		map.createAtHeightReporting(info, solver, height, numTheta_m, numPhi_m, maxSinLat_m, sinLatGrid, compCoords, progress);
		if(progress != nullptr && progress->stopRequested())
			return false;										// stopped: lines untraced, nothing saved
		map.exportBinary(filenameMap);
	}

	map.exportImagePolarity();
	map.exportExpansionFactorImage();
	map.exportImageMagfield();
	// parked (kept at the gate): the footpoints' image
	//map.exportFootpointImage();
    return true;
}

string PFSSsolution::getMagneticMappingFilename(const MagMapping &magmap) const
{
	if(!isDirSet()) return "";
	// PS3 (deferred, file-locations.pdf): dirData/<CR>/, not the solution's folder
	string retval = dirData + "/" + to_string(info.CRnum) + "/" + getFilename_magMappingBin(	info, magmap.getHeight(), magmap.sinLatFormat, magmap.compCoords, magmap.numTheta, magmap.numPhi);
	return retval;
}

// two mappings at least, at the source surface and the photosphere; the heights between equally spaced
bool PFSSsolution::multiMapSolution(uint numTheta, uint numPhi, bool computeIntermediateHeightLevels, bool sinLatFormat, bool compCoords)
{
	constexpr uint numLevels	= 2;
	std::array<hcFloat, numLevels> heights{};	// PS1: a new[] here leaked on every early return
	const hcFloat upperBound	= 2.5*r_sol;
	const hcFloat lowerBound	= r_sol;
	const hcFloat dr			= (upperBound - lowerBound) / (numLevels+1);

    for(uint i=0; i<numLevels; ++i)
    {
    	// parked (kept at the gate): the first implementation, the shells' own heights
    	//uint ind	= solver.grid->getIndex(i, 0, 0);
    	//heights[i]	= solver.grid->getPos(ind, isEll)[0];

    	// equal distances from lower to upper (exclusive)
    	heights[i] 	= lowerBound + (i+1)*dr;

    	// parked (kept at the gate): only the lower levels, 0.05 r_sol apart
    	//dr			= 0.05*r_sol;
    	//heights[i] 	= lowerBound + (i+1)*dr;
    }

    hcDate start, stop;		// PS1 (mapping-time.pdf): start was never set - the time counted from J2000
    start.setFromSystemTime();

    const hcFloat lowerR	= solver.grid->lowerR;
	const hcFloat upperR	= solver.grid->upperR;

    if(!mapHeightLevel(upperR, 14.5/15.0, numTheta, numPhi, sinLatFormat, true)) return false;	// always create maps at photosphere and source surface
    if(!mapHeightLevel(lowerR, 14.5/15.0, numTheta, numPhi, sinLatFormat, true)) return false;

    if(!compCoords && !mapHeightLevel(upperR, 14.5/15.0, numTheta, numPhi, sinLatFormat, compCoords)) return false;

	if(computeIntermediateHeightLevels)
		for(uint i=0; i<numLevels; ++i)
			if(!mapHeightLevel(heights[i], 14.5/15.0, numTheta, numPhi, sinLatFormat, compCoords)) return false;

    stop.setFromSystemTime();
    const auto seconds = static_cast<uint>((stop-start)/hcDate::facSec);
    PRINTMSG(0, "took " + to_string(seconds) + " s to compute all heights.");
    return true;
}

#ifdef GUI
bool PFSSsolution::insertFootpointData(const string &fn, const FootpointData &data)
{
	if(!doesFileExist(fn))
		createFolderStructureTo(fn.c_str());

	hcSortedListStorage<FootpointData> list;

	std::ifstream stream(fn);
	string line;
	while(getline(stream, line))
		list.insertElement(*std::make_unique<FootpointData>(line).release());		// the list takes them over
	stream.close();

	for(uint i=0; i<list.numElements; ++i)
		if(data == *(list.elements[i]))	list.removeElement(*list.elements[i]);

	list.insertElement(*std::make_unique<FootpointData>(data).release());

	std::filesystem::remove(fn);
	ofstream file(fn);
	for(uint i=0; i<list.numElements; ++i)
		file << list.elements[i]->toString() << "\n";
	file.close();

	return true;
}

bool PFSSsolution::EUVanalysis(	euvID id, hcImageFITS &euv, bool EIT, hcFloat latThresh,
								MagMapping &mapBack, MagMapping &mapForw, FootpointData &retval) const
{
	if(!solver.solutionComputed)
	{
		PRINTERR("Solution has not been computed. No analysis possible!\n");
		return false;
	}

	const uint numX			= euv.width;
	const uint numY			= euv.height;

	std::mt19937 rng(0);
	// parked (kept at the gate): a name for the solver, unused
	//LaplaceSolver &sol 	= solver;

	const hcFloat maxLatitude	= (EIT ?  83 :  90) * 2*PI / 360;		// EIT images are linear in latitude as opposed to sine latitude
	const hcFloat minLatitude	= (EIT ? -83 : -90) * 2*PI / 360;
	const hcFloat tfX			= (numX-1)	/ (2*PI);
	const hcFloat tfY			= (numY-1) 	/ (maxLatitude - minLatitude);

	const string obs 			= EIT ? "EIT" : "AIA";
	string fnIMG		= getFilename_EUVimg(obs, id, info, latThresh);
	string fnFoot 		= getFilename_EUVfootpoints(obs, id, info, latThresh);
	string fnForwOpen	= getFilename_EUVforwOpen(obs, id, info, latThresh);
	string fnForwClose	= getFilename_EUVforwClose(obs, id, info, latThresh);

	std::uniform_int_distribution<int> genX(0, static_cast<int>(numX)-1);
	std::uniform_int_distribution<int> genY(0, static_cast<int>(numY)-1);

	hcImageFITS imgEUVCopy(numX, numY);
	hcImageFITS imgFoot(numX, numY);
	hcImageFITS imgOpen(numX, numY);
	hcImageFITS imgClosed(numX, numY);

	// collect all pixels from EUV map that are identified to be footpoints
	// of magnetic field lines tracked down from source surface
	for(uint j=0; j<mapBack.numTheta; ++j)
		for(uint k=0; k<mapBack.numPhi; ++k)
		{
			const Magline &magl 	= mapBack(j, k);
			const hcFloat lat		= PI/2.0-magl.posdata[0][1];				// latitude of footpoint
			const int x			= static_cast<int>(round(magl.posdata[0][2]*tfX));	// img position of footpoint
			const int y			= static_cast<int>(round((lat-minLatitude)*tfY));

			if(y>=0 && y<static_cast<int>(numY) && lat >= -latThresh && lat <= latThresh && fabs(euv(static_cast<uint>(x),static_cast<uint>(y)) - 1E-20)>1E-6)
			{
				// parked (kept at the gate): the older image
				//foot(x,y) 	= euv(x,y);
				imgFoot(static_cast<uint>(x),static_cast<uint>(y))= euv(static_cast<uint>(x),static_cast<uint>(y));
			}
		}

	uint numNAN = 0;

	// 1 - create copy of EUV map within specified latitude threshold (euvCopy)
	// 2 - create EUV copies of forward mapped maglines from photosphere discerning between open and closed maglines (forwOpen, forwClosed)
	for(uint x=0; x<numX; ++x)
		for(uint y=0; y<numY; ++y)
		{
			const Magline &magl 	= mapForw(numY-y-1, x);
			const hcFloat lat		= PI/2.0-magl.posdata[0][1];				// latitude of footpoint

			if(lat >= -latThresh && lat <= latThresh)	imgEUVCopy(x,y) = euv(x,y);

			if(fabs(euv(x,y) - 1E-20)<1E-6)				++numNAN;	// number of invalid pixels independent of latitude threshold
			else if(lat >= -latThresh && lat <= latThresh && magl.valid)
			{
				if(magl.closed)	imgClosed(x,y)	=  euv(x,y);
				else			imgOpen(x,y)	=  euv(x,y);
			}
		}

	const ImageStatistics statsEUVCopy	= imgEUVCopy.getImageStatistics();
	const ImageStatistics statsImgFoot	= imgFoot.getImageStatistics();
	const ImageStatistics statsImgOpen	= imgOpen.getImageStatistics();
	const ImageStatistics statsImgClosed	= imgClosed.getImageStatistics();

	const uint numRandRuns = 50;
	ImageStatistics stats[numRandRuns];
	ImageStatistics statsRandMean;

	for(uint n=0; n<numRandRuns; ++n)
		{
			hcImageFITS imgFootRand(numX, numY);

			for(uint k=0; k<statsImgFoot.numPixels; ++k)	// take the same number of random pixels as number of footpoints in the backmapping
			{
				int xr,yr;
				hcFloat latr;

				do
				{
					xr		= genX(rng);
					yr		= genY(rng);
					latr	= yr/tfY + minLatitude;
				}while(fabs(euv(static_cast<uint>(xr),static_cast<uint>(yr))-1E-20)<1E-6 && latr >= -latThresh && latr <= latThresh);	// PS7 (open): && for ||
				imgFootRand(static_cast<uint>(xr),static_cast<uint>(yr))	= euv(static_cast<uint>(xr),static_cast<uint>(yr));
			}
			stats[n] = imgFootRand.getImageStatistics();

			if(n==numRandRuns-1)
			{
				for(uint i=0; i<numRandRuns; ++i)
					statsRandMean += stats[i];

				statsRandMean /= numRandRuns;
			}
		}

	const hcFloat ratioOC		= statsImgOpen.mean/statsImgClosed.mean;
	const hcFloat ratioRand	= statsImgFoot.mean/statsRandMean.mean;

	imgEUVCopy.save(fnIMG.data());
	imgFoot.save(fnFoot.data());
	imgOpen.save(fnForwOpen.data());
	imgClosed.save(fnForwClose.data());

	const SphericalGrid &gr = *solver.grid;
	// parked (kept at the gate): the source surface's ellipticity, unused
	/*
	hcFloat ellipticity = 1.0;
	if(gr.isElliptical())
	{
		EllipticalGrid &egr = *(EllipticalGrid *)(&gr);
		ellipticity			= egr.getEllA(egr.numR-1);
	}
	*/

	retval 		= FootpointData(info, statsEUVCopy, statsImgFoot, statsImgOpen, statsImgClosed, statsRandMean,
								mapBack.numTheta, mapBack.numPhi, gr.maxSinLat, latThresh,
								id, euv.height, euv.width, numNAN, ratioRand, ratioOC);

	return true;
}


// PS8 (open, refactor/BUGS.md): leaks everything; 200 slots per output pixel, unchecked
void rescaleAnalysis(const string &fn)
{
	EUVdata *euvOrig	= new EUVdata(fn);
	EUVdata *euvRescale	= new EUVdata(fn);

	if(euvOrig == nullptr)
		return;

	euvRescale->data.rescale(360,167);

	const uint numTo			= euvOrig->data.height;
	const uint numTr			= euvRescale->data.height;
	const uint numPo			= euvOrig->data.width;
	const uint numPr			= euvRescale->data.width;

	Vec2D *coordsO		= new Vec2D[numTo*numPo];
	Vec2D *coordsR		= new Vec2D[numTr*numPr];

	const hcFloat maxSinLat	= 1.0;
	const hcFloat maxLatitude	= PI/2.0;
	const hcFloat minLatitude	= -PI/2.0;
	const hcFloat dLatO		= (asin(maxSinLat)-asin(-maxSinLat)) / (numTo-1);
	const hcFloat dLatR		= (asin(maxSinLat)-asin(-maxSinLat)) / (numTr-1);

	for(uint j=0; j<numTo; ++j)
		for(uint k=0; k<numPo; ++k)
		{
			const hcFloat theta		= PI/2-asin(maxSinLat) + j*dLatO;
			const hcFloat phi			= (k + 1.0/2.0) * 2 * PI / numPo;
			coordsO[j*numPo+k]	= Vec2D(theta, phi);
		}

	for(uint j=0; j<numTr; ++j)
		for(uint k=0; k<numPr; ++k)
		{
			const hcFloat theta		= PI/2-asin(maxSinLat) + j*dLatR;
			const hcFloat phi			= (k + 1.0/2.0) * 2 * PI / numPr;
			coordsR[j*numPr+k]	= Vec2D(theta, phi);
		}

	// parked (kept at the gate): the original's scale, unused
	//hcFloat tfXo		= (numPo-1)	/ (2*PI);
	//hcFloat tfYo		= (numTo-1)	/ (maxLatitude - minLatitude);
	const hcFloat tfXr		= (numPr-1)	/ (2*PI);
	const hcFloat tfYr		= (numTr-1)	/ (maxLatitude - minLatitude);

	hcFloat **pixels	= new hcFloat*[numTr*numPr];
	uint *numPixels		= new uint[numTr*numPr];

	for(uint x=0; x<numPr; ++x)
		for(uint y=0; y<numTr; ++y)
		{
			const uint ind		= y*numPr+x;
			pixels[ind] 	= new hcFloat[200];
			numPixels[ind]	= 0;
		}

	for(uint jo=0; jo<numTo; ++jo)
		for(uint ko=0; ko<numPo; ++ko)
		{
			const hcFloat lat	= PI/2.0-coordsO[jo*numPo+ko][0];				// latitude of footpoint
			const hcFloat lon	= coordsO[jo*numPo+ko][1];
			const int x		= static_cast<int>(round(lon*tfXr));			// img position of footpoint
			const int y		= static_cast<int>(round((lat-minLatitude)*tfYr));

			const uint ind	= static_cast<uint>(y)*numPr+static_cast<uint>(x);
			pixels[ind][numPixels[ind]++] = euvOrig->data(ko,jo);
		}

	hcImageFITS numImg, diff, onePixel;
	onePixel.init(10,10);
	numImg.init(numPr,numTr);
	diff.init(numPr,numTr);

	for(uint x=0; x<10; ++x)
		for(uint y=0; y<10; ++y)
			onePixel(x,y) = 0.0/0.0;

	for(uint x=0; x<numPr; ++x)
		for(uint y=0; y<numTr; ++y)
		{
			const uint ind		= y*numPr+x;
			numImg(x,y) 	= numPixels[ind];
			hcFloat mean, std;
			getMean(pixels[ind], numPixels[ind], mean, std);
			diff(x,y)		= euvRescale->data(x,y) - mean;

			if(x==3 && y==4)
			{
				printf("numPixels: %u\n", numPixels[ind]);
				for(uint t=0; t<numPixels[ind]; ++t)
				{
					const uint yi	= t/10;
					const uint xi = t%10;
					onePixel(xi,yi) = pixels[ind][t];
				}
			}
		}

	onePixel.save("onePixel.fits");
	euvRescale->data.save("rescaled.fits");
	numImg.save("numImg.fits");
	diff.save("diffMean-Rescaled.fits");
}


bool PFSSsolution::footpointAnalysis(hcFloat latThresh)
{
	PRINTMSG(0, "footpoint analysis, latitudes up to " + to_string(latThresh));

	if(!solver.solutionComputed)
	{
		PRINTERR("Solution has not been computed. No analysis possible");
		return false;
	}

	const uint cr				= info.CRnum;
	const bool EIT 			= cr <= 2055;
	const uint numX			= 360;
	const uint numY			= 167;
	const uint numTheta		= 200;
	const uint numPhi			= 400;

	stringstream fnSummary, fnMapBack, fnMapForw;
	// PS3 (deferred, file-locations.pdf): dirData/<CR>/, not the solution's folder
	fnMapBack	<< dirData << "/" << cr << "/" << getFilename_magMappingBin(info, info.rss, 	true,	true, 	numTheta, 	numPhi);
	fnMapForw	<< dirData << "/" << cr << "/" << getFilename_magMappingBin(info, r_sol, 	false, 	true,	numY, 		numX);
	fnSummary 	<< dirData << "/" << cr << "/" << getFilename_EUVfootpointSummary(info, latThresh);

	if(doesFileExist(fnSummary.str()))
	{
		PRINTMSG(0, "Footpoint analysis file does already exist:");
		PRINTMSG(0, fnSummary.str());
		return false;
	}

	if(cr < 1916 || cr > 2186 || (cr > 2055 && cr < 2097))
	{
		PRINTERR("No EUV data for CR=" + to_string(cr));
		return false;
	}

	const string fn171 	= getFilename_EUVdata(cr, W171);
	const string fn193 	= getFilename_EUVdata(cr, W193);
	const string fn195 	= getFilename_EUVdata(cr, W195);
	const string fn284 	= getFilename_EUVdata(cr, W284);
	const string fn304 	= getFilename_EUVdata(cr, W304);

	EUVdata *w171	= new EUVdata(fn171);
	EUVdata *w193	= EIT ? nullptr 			: new EUVdata(fn193);
	EUVdata *w195	= EIT ? new EUVdata(fn195) 	: nullptr;
	EUVdata *w284	= EIT ? new EUVdata(fn284) 	: nullptr;
	EUVdata *w304	= new EUVdata(fn304);

	// PS6 (open, refactor/BUGS.md): the EUV data leak on this return; the summary's fopen is not checked below
	if(w171->crNum == 0 || (EIT && w195->crNum == 0) || (!EIT && w193->crNum == 0) || (EIT && w284->crNum == 0) || w304->crNum == 0)
	{
		PRINTERR("EUV data for rotation " + to_string(cr) + " does not exist. Abort footpoint analysis.");
		return false;
	}

	w171->data.rescale(numX, numY);
	w304->data.rescale(numX, numY);
	if(EIT)
	{
		w284->data.rescale(numX, numY);
		w195->data.rescale(numX, numY);
	}
	else
		w193->data.rescale(numX, numY);

	for(uint x=0;x<numX; ++x)
		for(uint y=0;y<numY; ++y)
		{
			if(			w171->data(x,y) < 0.0)	w171->data(x,y) = 1E-20;
			if(!EIT && 	w193->data(x,y) < 0.0) 	w193->data(x,y) = 1E-20;
			if( EIT && 	w195->data(x,y) < 0.0) 	w195->data(x,y) = 1E-20;
			if( EIT && 	w284->data(x,y) < 0.0) 	w284->data(x,y) = 1E-20;
			if(			w304->data(x,y) < 0.0)	w304->data(x,y) = 1E-20;
		}

	hcFloat max171, max193, max195, max284, max304;
				max171	= w171->data.getHistogramMaximum(40);
	if(!EIT) 	max193	= w193->data.getHistogramMaximum(40);
	if(EIT)  	max195	= w195->data.getHistogramMaximum(40);
	if(EIT)  	max284	= w284->data.getHistogramMaximum(40);
				max304	= w304->data.getHistogramMaximum(40);

	for(uint x=0; x<numX; ++x)
		for(uint y=0; y<numY; ++y)
		{
						w171->data(x,y)	/= max171;
			if(!EIT) 	w193->data(x,y)	/= max193;
			if(EIT)	 	w195->data(x,y)	/= max195;
			if(EIT)  	w284->data(x,y)	/= max284;
						w304->data(x,y)	/= max304;
		}

	const std::mt19937 rng(0);
	LaplaceSolver &sol = solver;

	const hcFloat maxLatitude	= (EIT ?  83 :  90) * 2*PI / 360;				// EIT/AIA images are linear in latitude as opposed to sine latitude
	// parked (kept at the gate): the southern bound, unused
	//hcFloat minLatitude	= (EIT ? -83 : -90) * 2*PI / 360;

	MagMapping map, mapForw;

	// create backmapping from source surface down to photosphere
	if(!doesFileExist(fnMapBack.str()))
	{
		map.createAtHeight(info, sol, sol.grid->upperR, numTheta, numPhi, sol.grid->maxSinLat, true, true);
		if(sol.grid->isElliptical())
		{
			const auto *eGrid = static_cast<const EllipticalGrid *>(sol.grid);
			eGrid->convertMagMapping(map);
		}
		map.exportBinary(fnMapBack.str().data());
	}
	else
		map.importBinary(fnMapBack.str().data());

	// create forward mapping from photosphere to source surface
	if(!doesFileExist(fnMapForw.str()))
	{
		mapForw.createAtHeight(info, sol, sol.grid->lowerR, numY, numX, sin(maxLatitude), false, true);
		if(sol.grid->isElliptical())
		{
			const auto *eGrid = static_cast<const EllipticalGrid *>(sol.grid);
			eGrid->convertMagMapping(mapForw);
		}
		mapForw.exportBinary(fnMapForw.str().data());
	}
	else
		mapForw.importBinary(fnMapForw.str().data());

	PRINTMSG(0, "mapping done, starting the analysis");

	FootpointData ft171, ft193, ft195, ft284, ft304;
	EUVanalysis(W171, w171->data, EIT, latThresh, map, mapForw, ft171);
	EUVanalysis(W304, w304->data, EIT, latThresh, map, mapForw, ft304);
	if(EIT)
	{
		EUVanalysis(W195, w195->data, EIT, latThresh, map, mapForw, ft195);
		EUVanalysis(W284, w284->data, EIT, latThresh, map, mapForw, ft284);
	}
	else
	{
		EUVanalysis(W193, w193->data, EIT, latThresh, map, mapForw, ft193);
	}

	hcDate now;
	now.setFromSystemTime();
	string instr		= getStringFromOriginID(info.instrument);
	string timestamp 	= now.toString();

	FILE *summary = fopen(fnSummary.str().data(), "w");
	fprintf(summary, "%s footpoint summary file written at %s\n\n", EIT ? "EIT" : "AIA", timestamp.data());
	fprintf(summary, "Instrument: %s\n", instr.data());
	fprintf(summary, "Dimensions of solver:\t%u x %u x %u\n", sol.grid->numR, sol.grid->numTheta, sol.grid->numPhi);
	fprintf(summary, "MaxSinLat and MinSinLat of solver: %E / %E\n", sol.grid->maxSinLat, sol.grid->minSinLat);
	fprintf(summary, "Dimensions of magnetic mapping: %u x %u\n", map.numPhi, map.numTheta);
	fprintf(summary, "\tmaxSinLat: %E\n\tminSinLat:: %E\n", sol.grid->maxSinLat, sol.grid->minSinLat);
	fprintf(summary, "Image\twidth x height\t# inv. pixels\tmean value\t\t\tmedian value\n");
	fprintf(summary, "171\t\t%u x %u\t\t%u\t\t\t%E\t\t\t%E\n", w171->data.width, w171->data.height, ft171.euvNumInvalidPixels, ft171.statsEUVcopy.mean, ft171.statsEUVcopy.perc.perc50());
	if(EIT)
	{
		fprintf(summary, "193\t\tN/A\n");
		fprintf(summary, "195\t\t%u x %u\t\t%u\t\t\t%E\t\t\t%E\n", w195->data.width, w195->data.height, ft195.euvNumInvalidPixels, ft195.statsEUVcopy.mean, ft195.statsEUVcopy.perc.perc50());
		fprintf(summary, "284\t\t%u x %u\t\t%u\t\t\t%E\t\t\t%E\n", w284->data.width, w284->data.height, ft284.euvNumInvalidPixels, ft284.statsEUVcopy.mean, ft284.statsEUVcopy.perc.perc50());
	}
	else
	{
		fprintf(summary, "193\t\t%u x %u\t\t%u\t\t\t%E\t\t\t%E\n", w193->data.width, w193->data.height, ft193.euvNumInvalidPixels, ft193.statsEUVcopy.mean, ft193.statsEUVcopy.perc.perc50());
		fprintf(summary, "195\t\tN/A\n");
		fprintf(summary, "284\t\tN/A\n");
	}
	fprintf(summary, "304\t\t%u x %u\t\t%u\t\t\t%E\t\t\t%E\n", w304->data.width, w304->data.height, ft304.euvNumInvalidPixels, ft304.statsEUVcopy.mean, ft304.statsEUVcopy.perc.perc50());
	fprintf(summary, "Consider footpoints between latitudes %E and %E\n", -latThresh, latThresh);
	fprintf(summary, "wavelength\t# footp.\tmean bright. footp.\tmean bright. rand\tratio(back/rand)\t# open magl. (forw)\t# closed magl. (forw.)\tave. bright. open magl.\tave. bright. closed magl.\tratio(open/closed)\n");
	fprintf(summary, "171\t\t\t%u\t\t%E\t\t%E\t\t%E\t\t\t%u\t\t\t\t%u\t\t\t\t%E\t\t\t\t%E\t\t\t\t%E\n",
			ft171.statsFoot.numPixels, ft171.statsFoot.mean, ft171.statsRandMean.mean, ft171.ratioRand, ft171.statsOpen.numPixels,
			ft171.statsClosed.numPixels, ft171.statsOpen.mean, ft171.statsClosed.mean, ft171.ratioOC);
	if(EIT)
	{
		fprintf(summary, "193\t\t\tN/A\n");
		fprintf(summary, "195\t\t\t%u\t\t%E\t\t%E\t\t%E\t\t\t%u\t\t\t\t%u\t\t\t\t%E\t\t\t\t%E\t\t\t\t%E\n",
				ft195.statsFoot.numPixels, ft195.statsFoot.mean, ft195.statsRandMean.mean, ft195.ratioRand, ft195.statsOpen.numPixels,
				ft195.statsClosed.numPixels, ft195.statsOpen.mean, ft195.statsClosed.mean, ft195.ratioOC);
		fprintf(summary, "284\t\t\t%u\t\t%E\t\t%E\t\t%E\t\t\t%u\t\t\t\t%u\t\t\t\t%E\t\t\t\t%E\t\t\t\t%E\n",
				ft284.statsFoot.numPixels, ft284.statsFoot.mean, ft284.statsRandMean.mean, ft284.ratioRand, ft284.statsOpen.numPixels,
				ft284.statsClosed.numPixels, ft284.statsOpen.mean, ft284.statsClosed.mean, ft284.ratioOC);
	}
	else
	{
		fprintf(summary, "193\t\t\t%u\t\t%E\t\t%E\t\t%E\t\t\t%u\t\t\t\t%u\t\t\t\t%E\t\t\t\t%E\t\t\t\t%E\n",
				ft193.statsFoot.numPixels, ft193.statsFoot.mean, ft193.statsRandMean.mean, ft193.ratioRand, ft193.statsOpen.numPixels,
				ft193.statsClosed.numPixels, ft193.statsOpen.mean, ft193.statsClosed.mean, ft193.ratioOC);
		fprintf(summary, "195\t\t\tN/A\n");
		fprintf(summary, "284\t\t\tN/A\n");
	}
	fprintf(summary, "304\t\t\t%u\t\t%E\t\t%E\t\t%E\t\t\t%u\t\t\t\t%u\t\t\t\t%E\t\t\t\t%E\t\t\t\t%E\n",
			ft304.statsFoot.numPixels, ft304.statsFoot.mean, ft304.statsRandMean.mean, ft304.ratioRand, ft304.statsOpen.numPixels,
			ft304.statsClosed.numPixels, ft304.statsOpen.mean, ft304.statsClosed.mean, ft304.ratioOC);
	fclose(summary);

	const string fnData = dirData + "footpointData";

	insertFootpointData(fnData, ft171);
	insertFootpointData(fnData, ft304);
	if(EIT)
	{
		insertFootpointData(fnData, ft195);
		insertFootpointData(fnData, ft284);
	}
	else
		insertFootpointData(fnData, ft193);

	delete w171;
	delete w193;
	delete w195;
	delete w284;
	delete w304;
	return true;
}
#endif

// the field is analytic, but the mappings trace it on the grid, so it is evaluated there
bool PFSSsolution::computeAndMapKielSHC(const string &filename, uint order, hcFloat r_ss,
		uint compResR, uint mapResTheta, uint mapResPhi, bool mapIntermediateHeights)
{
	if(!computeKielSHC(filename, order, r_ss, compResR)) 						return false;
	if(!multiMapSolution(mapResTheta, mapResPhi, mapIntermediateHeights, true, true)) return false;
	return true;
}

bool PFSSsolution::computeAndMapKielGrid(
		const string &filename, const char *optionalID, hcFloat r_ss,
		uint compResR, 		uint mapResTheta, uint mapResPhi, 	bool mapIntermediateHeights,
		hcFloat ellipticity, uint scaleMethod)
{
	if(!computeKielGrid(filename, optionalID, r_ss, compResR, ellipticity, scaleMethod))	return false;
	if(!multiMapSolution(mapResTheta, mapResPhi, mapIntermediateHeights, true, true))		return false;
	return true;
}

// parked (kept at the gate): the older signature, with a height
//bool PFSSsolution::loadAndMapKielGrid(const string &filename, uint mapResTheta, uint mapResPhi, bool mapIntermediateHeights, hcFloat height)
bool PFSSsolution::loadAndMapKielGrid(const string &filename, uint mapResTheta, uint mapResPhi, bool mapIntermediateHeights)
{
	PRINTMSG(0, "load and map PFSS solution '" + filename + "'");
	return load(filename) && multiMapSolution(mapResTheta, mapResPhi, mapIntermediateHeights, true, true);
}

// the mappings need a grid, so the coefficients are evaluated on one
bool PFSSsolution::loadAndMapStanfordSHC(const string &photFilename, const string &StanfordCoeffFilename,
		uint compResR, uint mapResTheta, uint mapResPhi, bool mapIntermediateHeights)
{
	const hcFloat r_ss = 2.5*r_sol;
	if (!doesFileExist(photFilename) || !doesFileExist(StanfordCoeffFilename))
	{
		// PS2 (deferred, stanford-message.pdf): a std::string through %s - the name printed is garbage
		printf("ERROR!\tPFSSsoluion::loadAndMapStanfordSHC\n\t input file '%s' does not exist or is directory\n", photFilename);
		return false;
	}

	if(!isDirSet()) return false;

	PRINTMSG(0, "--------------------------------------------------------------------\n");
	PRINTMSG(0, "-- PFSS::loadAndMapStanfordSHC:");
	PRINTMSG(0, "-- photFile: '" + photFilename + "'");
	PRINTMSG(0, "-- oeffFile: '" + StanfordCoeffFilename + "'");
	PRINTMSG(0, "--------------------------------------------------------------------\n");

	const SynopticInfo synInf;
	uint numT, numP;
	hcFloat geomFac;
	SphericalGrid::getOptimalGridParameters(compResR, r_sol, r_ss, geomFac, numT, numP);
	// PS11 (deferred, stanford-message.pdf): the ellipticity 0, which the solver refuses - the magnetogram does not load
	info.init(synInf, sizeof(hcFloat), MODEL_PFSS, METH_SHC, GROUP_STANFORD, r_ss, 0.0, 9, compResR, numT, numP);

	if(!loadPhotBoundary(photFilename))	return false;

	PFSSsolution_SHC_sun coeffMagfield;
	coeffMagfield.importCoefficients(StanfordCoeffFilename, true, 2.5*r_sol);

	// PS3 (deferred, file-locations.pdf): dirData/<CR>/, a folder nobody creates - the solution is in dirData/PFSS/output/<CR>/
	string coeffFN = dirData + "/" + to_string(info.CRnum) + "/" + getFilename_harmonicCoeff(info);
	coeffMagfield.exportCoefficients(coeffFN.data());

	for(uint r=0;r<solver.grid->numR;++r)
		for(uint t=0;t<solver.grid->numTheta;++t)
			for(uint p=0;p<solver.grid->numPhi;++p)
			{
				// parked (kept at the gate): a debug flag
				//bool debug = false;
				const uint ind = solver.grid->getIndex(r, t, p);
				Vec3D result = solver.grid->getB(ind);
				coeffMagfield.eval(solver.grid->getPos(ind, false), result);
				solver.grid->setB(ind, result);
			}

	solver.solutionComputed = true;
	save();
	multiMapSolution(mapResTheta, mapResPhi, mapIntermediateHeights, true, true);

	PRINTMSG(0, "--------------------------------------------------------------------------\n");
	PRINTMSG(0, "--- INFO: PFSSsolution::loadAndMapStanfordSHC concluded. \n");
	PRINTMSG(0, "--------------------------------------------------------------------------\n\n");

	return true;
}


void plotLine(hcImageRGBA &img, hcImageFloat &zbuf, hcImageBool &occ, const uint &color, const Vec3D &posStart, const Vec3D &posEnd)
{
	const int width	= static_cast<int>(img.width);
	const int height	= static_cast<int>(img.height);
	const hcFloat tfx	= (width-1)/(2.0);
	const hcFloat tfy	= (height-1)/(2.0);
	const Vec3D slope	= posEnd-posStart;

	const int x0		= static_cast<int>(round((posStart[0] + 1.0)*tfx));
	const int x1		= static_cast<int>(round((posEnd[0]   + 1.0)*tfx));
	const int y0		= static_cast<int>(round((posStart[1] + 1.0)*tfy));
	const int y1		= static_cast<int>(round((posEnd[1]   + 1.0)*tfy));

	const int dx		= x1-x0 >= 0 ? 1 : -1;
	const int dy		= y1-y0 >= 0 ? 1 : -1;

	const bool b		= fabs(x1-x0)>=fabs(y1-y0);

	for(int m=b?x0:y0;b?(dx==1?m<=x1:m>=x1):(dy==1?m<=y1:m>=y1); m+=b?dx:dy)
	{
		hcFloat posX	= m/tfx - 1.0;
		hcFloat posY	= m/tfy - 1.0;
		const hcFloat tx		= (posX - posStart[0])/slope[0];
		const hcFloat ty		= (posY - posStart[1])/slope[1];
		const Vec3D pos		= posStart + (b?tx:ty)*slope;
		if(b) posY		= pos[1];
		else  posX		= pos[0];
		const hcFloat posZ	= pos[2];
		const int x			= b ? m	: static_cast<int>(round((posX + 1.0)*tfx));
		const int y			= b ? static_cast<int>(round((posY + 1.0)*tfy)) : m;

		if(x>=0 && x<width && y>=0 && y<height)
		{
			const auto px = static_cast<uint>(x);
			const auto py = static_cast<uint>(y);
			if(posZ < zbuf(px,py) && (occ(px,py) == true || posZ < 0.0))
			{
				zbuf(px,py) 	= posZ;
				img(px,py)	= color;
			}
		}
	}
}

#ifdef GUI

void createOcculterMap(hcImageBool &occ, [[maybe_unused]] const hcImageRGBA &imager, hcFloat clipRadius, hcFloat sizeHor,
		hcFloat sizeVert, [[maybe_unused]] const hcDate &date, hcFloat occRadius, bool invert)
{
	Vec3D lookDir, up, right;
	// parked (kept at the gate): the imager's view, before the fixed camera below
	//mager.getBaseVectors(lookDir, up, right, date, clipRadius);
	//Vec3D pos			= imager.getPos(date);
	//Vec3D target		= imager.getTarget(date);
	//hcCamera3D cam		= imager.getView(date, clipRadius);

	const Vec3D pos		= Vec3D(30.0, 30.0, 30.0);
	const Vec3D target 	= Vec3D(0.0, 0.0, 0.0);
	lookDir			= target - pos;
	up 				= Vec3D(0.0, 0.0, 1.0);
	right 			= Vec3D(1.0, 0.0, 0.0);
	const hcCamera3D cam;
	const hcFloat distCam		= (target - pos).length();
	const hcFloat near		=  distCam - clipRadius;
	const hcFloat far			=  distCam + clipRadius;

	const hcPerspectiveProjection3D projSun(static_cast<float>(near), static_cast<float>(far), static_cast<float>(-r_sol),
											static_cast<float>(r_sol), static_cast<float>(-r_sol), static_cast<float>(r_sol));

	const hcFloat tfX			= sizeHor/(occ.width-1);
	const hcFloat tfY			= sizeVert/(occ.height-1);

	for(uint x=0; x<occ.width; ++x)
		for(uint y=0; y<occ.height; ++y)
		{
			const hcFloat posX	= x*tfX-sizeHor/2.0;
			const hcFloat posY	= y*tfY-sizeVert/2.0;
			const hcFloat posZ	= near;
			const Vec3D posPix	= pos + posZ*lookDir + posX*right + posY*up;

			const Vec4D posPixHom	= Vec4D(posPix[0], posPix[1], posPix[2], 1.0);
			Vec4D projC2	= projSun * cam * posPixHom;
			projC2			/= projC2[3];

			const hcFloat projX	= projC2[0];
			const hcFloat projY	= projC2[1];

			occ(x,y)		= (sqrt(projX*projX + projY*projY) < occRadius ? (invert ? true : false) : (invert ? false : true));
		}
}

bool drawImageThesis(hcImageRGBA &canvas, hcImageBool &occ, hcFloat sizeHor, hcFloat sizeVert,
		const hcCamera3D &camIn, hcFloat radiusAroundTarget, const string &inImage)
{
	// parked (kept at the gate): the observation of the date, the imager's view and colour scale, before the image and camera given
	//ObservationImage *obs = getObservation(date);


	//fnObservation	= inImage;
	//hcImageFITS obsImg(fnObservation.data());
	hcImageRGBA obsImg;
	PRINTMSG(2, "drawing '" + inImage + "'");
	obsImg.load(inImage);
	obsImg.dump();

	//hcCamera3D cam							= getView(date, radiusAroundTarget);
	const hcCamera3D cam							= camIn;
	//Vec3D pos								= getPos(date);
	const Vec3D pos								= cam.pos;

	Vec3D lookDir 							= Vec3D(0.0, 0.0, 0.0) - pos;	lookDir.normalize();
	Vec3D up								= cam.up; 						up.normalize();
	Vec3D right								= lookDir.cp(up); 				right.normalize();

	//percentileDataStruct percentile 		= obsImg.getPercentiles();
	//hcFloat maxV							= percentile.perc90;
	//hcFloat minV							= percentile.perc05;

	//hcFloat colorScale 						= 255 / (maxV-minV);
	//hcFloat colorScale 						= 255;
	const hcPerspectiveProjection3D &projImager	= cam.projection;

	const hcFloat distCam							= (Vec3D(0.0, 0.0, 0.0) - pos).length();
	const hcFloat near							= distCam - radiusAroundTarget;
	const hcFloat tfX								= sizeHor /(canvas.width - 1);		// pixel -> world
	const hcFloat tfY								= sizeVert/(canvas.height- 1);
	const hcFloat tfx								= (obsImg.width - 1)/(2.0);			// normalized (-1,1) -> pixel
	const hcFloat tfy								= (obsImg.height- 1)/(2.0);

	for(uint x=0; x<canvas.width; ++x)
		for(uint y=0; y<canvas.height; ++y)
		{
			const hcFloat posX	= x*tfX-sizeHor/2.0;
			const hcFloat posY	= y*tfY-sizeVert/2.0;
			const hcFloat posZ	= near;
			const Vec3D posPix	= pos + posZ*lookDir + posX*right + posY*up;	// cartesian world coordinates

			const Vec4D posPixHom	= Vec4D(posPix[0], posPix[1], posPix[2], 1.0);
			Vec4D projC2	= projImager * cam * posPixHom;
			projC2			/= projC2[3];

			const hcFloat projX	= projC2[0];
			const hcFloat projY	= projC2[1];

			if(fabs(projX) < 1.0 && fabs(projY) < 1.0)
			{
				const auto pixX			= static_cast<uint>((projX + 1.0) * tfx);
				const auto pixY			= static_cast<uint>((projY + 1.0) * tfy);

				const uint val			= obsImg(pixX, pixY);
				// parked (kept at the gate): the colour scaled
				//uint col			= min((hcFloat)255.0, (max((hcFloat)(val-minV), (hcFloat)0.0))*colorScale);
				//uint color			= char2RGBA8(col, col, col, 255);
				const uint color			= val;

				if(occ(x,y))
				{
					// parked (kept at the gate): the template's choice
					//if(sizeof(T) == sizeof(hcImageRGBA))
						canvas(x,y)	= color;
					//else
					//	canvas(x,y)	= val;
				}
 			}
		}

	return true;
}

bool PFSSsolution::createProjectedView(hcImageRGBA &corImg, uint width, uint height, uint numMaglX, uint numMaglY,
		[[maybe_unused]] hcImageRGBA &photImg, const hcObliquity &solarRotAxis, hcFloat clipRadius, const hcDate &date,
		bool forwardMap)
{
	PRINTMSG(0, "createProjectedView started");

	const hcFloat aspRatio	= static_cast<hcFloat>(width)/height;
	// parked (kept at the gate): the imager's position and the older camera calls
	//Vec3D target		= corImg.getTarget(date);
	//Vec3D pos			= corImg.getPos(date);
	Vec3D pos;
	pos(0) = 15.0*r_sol;
	pos(1) = 0.0;
	pos(2) = 0.0;
	const Vec3D target		= Vec3D(0.0, 0.0, 0.0);

	const hcFloat distCam		= (target - pos).length();
	const hcFloat fov_2		= asin(clipRadius/distCam);
	const hcFloat d			= (distCam - clipRadius) * tan(fov_2);
	const hcFloat dh			= d;
	const hcFloat dv			= d/aspRatio;
	const hcFloat near		= distCam - clipRadius;
	const hcFloat far			= distCam + clipRadius;
	const hcFloat sizeHor		= 2*dh;
	const hcFloat sizeVert	= 2*dv;

	const Matrix4x4 solarOrientation 	= solarRotAxis.getOrientation(date);
	const hcPerspectiveProjection3D project(static_cast<float>(near), static_cast<float>(far), static_cast<float>(-dh),
											static_cast<float>(dh), static_cast<float>(-dv), static_cast<float>(dv));
	hcCamera3D cam(project, pos);
	//cam.setPos(pos);
	//cam.lookat(Vec3D(0.0, 0.0, 0.0), Vec3D(0.0, 0.0, 1.0));
	cam.setPos(pos);
	cam.lookat(Vec3D(0.0, 0.0, 0.0));
	//cam.projection.changeFOV(0.23);
	cam.update();

	hcImageRGBA img(width, height);
	hcImageBool occ(width, height);
	hcImageFloat zbuf(width, height);

	for(uint x=0; x<width; ++x)
		for(uint y=0; y<height; ++y)
		{
			img(x,y) 	= char2RGBA8(0,0,0,255);
			occ(x,y)	= false;
			zbuf(x,y)	= 1.0;
		}

	const bool isElliptic 		= solver.grid->isElliptical();
	const EllipticalGrid *eGrid 	= isElliptic ? static_cast<const EllipticalGrid *>(solver.grid) : nullptr;
	const hcFloat ellipticity		= isElliptic ? eGrid->getEllA(eGrid->getIndex(eGrid->numR-1, 0, 0)) : 1.0;

	// parked (kept at the gate): EIT's latitudes
	//bool EIT 				= false;
	//hcFloat maxLatitude		= (EIT ?  83 :  90) * 2*PI / 360;
	const hcFloat maxLatitude		= 75 * 2*PI / 360;


	const hcFloat heightMap 		= forwardMap ? solver.grid->lowerR : solver.grid->upperR;

	MagMapping map;
	string mapFN;
	// PS3 (deferred, file-locations.pdf): dirData/<CR>/, not the solution's folder
	mapFN = dirData + "/" + to_string(info.CRnum) + "/" + getFilename_magMappingBin(info, heightMap, true, true, numMaglY, numMaglX);

	if(!doesFileExist(mapFN))
	{
		map.createAtHeight(info, solver, heightMap, numMaglY,	numMaglX, sin(maxLatitude), false, true);
		if(isElliptic)		eGrid->convertMagMapping(map);

		map.exportASCII(mapFN, nullptr, 0, solver.grid->lowerR, solver.grid->upperR);
		map.exportBinary(mapFN);
	}
	else
		if(!map.importBinary(mapFN))
		{
			PRINTERR("magnetic map '" + mapFN + "' does exist but cannot not be loaded");
			return false;
		}

	hcDate now;	now.setFromSystemTime();
	stringstream dir, fn, fnImg, fnInfo, fnLOS, fnImgCor;
	dir		<< "../data/images/" << date.getCarringtonRotationNum() << "/";
	fn 		<< dir.str() << date.getCarringtonRotationNum() << "_" << now.toString() << "_" << "corrImg" << "-" << "photImg" << "_" << (forwardMap ? "forward" : "backward");
	fnImg	<< fn.str() << ".bmp";
	fnInfo	<< fn.str() << ".info";
	fnLOS	<< dir.str() << date.getCarringtonRotationNum() << "_" << now.toString() << "_magneticLOS.fits";
	fnImgCor<< dir.str() << date.getCarringtonRotationNum() << "_" << now.toString() << "_coronagraph.fits";

	// ---------------------------------------------------------------------------------------
	// 											Overlay Coronagraph and photospheric image
	// ---------------------------------------------------------------------------------------

	const string eclipseFN = "../data/eclipse.png";

	createOcculterMap(occ, corImg, clipRadius, sizeHor, sizeVert, date, 2*clipRadius/r_sol, true);
	PRINTMSG(1, "drawing the eclipse");
	drawImageThesis(img, occ, sizeHor, sizeVert, cam, clipRadius, eclipseFN);

	createOcculterMap(occ, corImg, clipRadius, sizeHor, sizeVert, date, 1.2, true);
	// parked (kept at the gate): the photosphere's image drawn in
	//photImg.drawImage(img, occ, sizeHor, sizeVert, date, clipRadius, photObsFN);

	// ---------------------------------------------------------------------------------------
	// 																print projected magmap
	// ---------------------------------------------------------------------------------------

	MagMapping projMap = map;
	projMap.dump();

	for(uint x=0; x<map.numPhi; ++x)
		for(uint y=0; y<map.numTheta; ++y)
		{
			const Magline &magl 		= map(y,x);
			Magline &projMagl		= projMap(y,x);		// written below (const before: magline's arrays were raw pointers)

			for(uint i=0; i<magl.numSamples; ++i)
			{
				const Vec3D cartesian	= magl.posdata[i].convCoordSpher2Cart();
				const Vec4D homPos	= Vec4D(cartesian[0], cartesian[1], cartesian[2], 1.0);
				Vec4D projPos	= cam.projection * cam * solarOrientation * homPos;
				projPos			/= projPos[3];
				const Vec3D projPos3D = Vec3D(projPos[0], projPos[1], projPos[2]);

				projMagl.posdata[i] = projPos3D;
			}
		}


	createOcculterMap(occ, corImg, clipRadius, sizeHor, sizeVert, date, 1.0, false);

	for(uint x=0; x<map.numPhi; ++x)
		for(uint y=0; y<map.numTheta; ++y)
		{
			const Magline &magl	= projMap(y,x);
			const uint color		= 	 !magl.valid 	? Magline::colorInvalid 	:
								(magl.closed 	? Magline::colorClosed 		:
								(!magl.polarity ? Magline::colorNegative	:
												  Magline::colorPositive));
			if(!magl.valid) continue;
			for(uint i=1; i<magl.numSamples; ++i)
			{
				const Vec3D &posStart	= magl.posdata[i-1];
				const Vec3D &posEnd	= magl.posdata[i];

				plotLine(img, zbuf, occ, color, posStart, posEnd);
			}
		}


	// ---------------------------------------------------------------------------------------
	// 																			Draw the sun
	// ---------------------------------------------------------------------------------------
	// parked (kept at the gate): the sun drawn by ray and sphere
	/*

	for(uint x=0; x<width; ++x)
		for(uint y=0; y<height; ++y)
		{
			if(y==0){ cout << x << "\n";fflush(stdout);}
			hcFloat posX	= x*tfX-d;
			hcFloat posY	= y*tfY-d;
			hcFloat posZ	= near;
			Vec3D posPix	= pos + posZ*lookDir + posX*right + posY*up;

			hcFloat res0, res1;
			hcLine3D line(pos, posPix);
			hcDSphere3D sun(Vec3D(0.0, 0.0, 0.0), r_sol);
			if(line.intersectsSphere3D(sun, res0, res1, false)==2)
			{
				Vec3D pos0, pos1;
				line.getPos(res0, pos0);
				line.getPos(res1, pos1);


				//pos0.convCoordCart2Spher().dump();
				//pos1.convCoordCart2Spher().dump();

				Vec4D hom0(pos0[0], pos0[1], pos0[2], 1.0f);
				Vec4D hom1(pos1[0], pos1[1], pos1[2], 1.0f);

				Vec4D proj0	= cam.projection * cam * hom0;
				Vec4D proj1	= cam.projection * cam * hom1;
				proj0		/= proj0[3];
				proj1		/= proj1[3];

				if(x>=0 && x<width && y>=0 && y<height)
					if(min(proj0[2], proj1[2]) < zbuf(x,y))
					{
						zbuf(x,y) 	= min(proj0[2], proj1[2]);
						img(x,y)	= char2RGBA8(150,150,150,255);
					}
			}
		}
	*/

	createFolderStructureTo(fnImg.str().data());
	img.save(fnImg.str().data());

	// parked (kept at the gate): the images' sizes in the information file
	//hcImageFITS corIMG(corObsFN.data());
	//hcImageFITS photIMG(photObsFN.data());

	ofstream infoFile(fnInfo.str());
	infoFile << "Filename:\t\t\t\t"				<< fnImg.str()		<< "\n";
	infoFile << "\tHorizontal res.:\t"			<< img.width 		<< "\n";
	infoFile << "\tVertical res.:\t\t"			<< img.height 		<< "\n";
	infoFile << "\tcreated at:\t\t\t"			<< now.toString() 	<< "\n";
	infoFile << "PFSS solution:\n";
	infoFile << "\tEllipticity:\t\t"			<< ellipticity 		<< "\n";
	infoFile << "\tnumR:\t\t\t\t"				<< solver.grid->numR<< "\n";
	infoFile << "\tnumT:\t\t\t\t"				<< solver.grid->numTheta<< "\n";
	infoFile << "\tnumP:\t\t\t\t"				<< solver.grid->numPhi	<< "\n";
	infoFile << "Magnetic mapping:\t\t"			<< (forwardMap?"forward":"backward") << "\n";
	infoFile << "\tZonal res.:\t\t\t" 			<< map.numPhi 		<< "\n";
	infoFile << "\tMeridional res.:\t"			<< map.numTheta		<< "\n";
	//info << "Solar surface image:\t"		<< corObsFN 		<< "\n";
	//info << "\tHorizontal res.:\t"			<< corIMG.width		<< "\n";
	//info << "\tVertical res.:\t\t"			<< corIMG.height	<< "\n";
	//info << "Photospheric image:\t\t"		<< photObsFN		<< "\n";
	//info << "\tHorizontal res.:\t"			<< photIMG.width	<< "\n";
	//info << "\tVertical res.:\t\t"			<< photIMG.height	<< "\n";

	return true;
}

// parked (kept at the gate): the Imager versions of the occulter map, the white-light corona and the projected view (they used
// boost::format, no longer included)
/*
void createOcculterMap(hcImageBool &occ, Imager &imager, hcFloat clipRadius, hcFloat sizeHor, hcFloat sizeVert,
		const hcDate &date, hcFloat occRadius, bool invert)
{
	Vec3D lookDir, up, right;
	imager.getBaseVectors(lookDir, up, right, date, clipRadius);
	Vec3D pos			= imager.getPos(date);
	Vec3D target		= imager.getTarget(date);
	hcCamera3D cam		= imager.getView(date, clipRadius);
	hcFloat distCam		= (target - pos).length();
	hcFloat near		=  distCam - clipRadius;
	hcFloat far			=  distCam + clipRadius;

	hcPerspectiveProjection3D projSun(near, far, -r_sol, r_sol, -r_sol, r_sol);

	hcFloat tfX			= sizeHor/(occ.width-1);
	hcFloat tfY			= sizeVert/(occ.height-1);

	for(uint x=0; x<occ.width; ++x)
		for(uint y=0; y<occ.height; ++y)
		{
			hcFloat posX	= x*tfX-sizeHor/2.0;
			hcFloat posY	= y*tfY-sizeVert/2.0;
			hcFloat posZ	= near;
			Vec3D posPix	= pos + posZ*lookDir + posX*right + posY*up;

			Vec4D posPixHom	= Vec4D(posPix[0], posPix[1], posPix[2], (hcFloat)1.0);
			Vec4D projC2	= projSun * cam * posPixHom;
			projC2			/= projC2[3];

			hcFloat projX	= projC2[0];
			hcFloat projY	= projC2[1];

			occ(x,y)	= (sqrt(projX*projX + projY*projY) < occRadius ? (invert ? true : false) : (invert ? false : true));
		}
}

bool PFSSsolution::createWhitelightCorona(Imager &corImg, uint width, uint height, hcFloat clipRadius,
		hcDate date, string fnLOS, string fnImgCor)
{
	//cout << "PFSSsolution::createWLcorona:\nwidth/height:\t" << width << "/" << height << "\n";
	//cout << "clipRad:\t" << clipRadius << "\ndate:\t" << date.toSpiceString() << "\n";

	hcFloat aspRatio	= (hcFloat)(width)/height;
	Vec3D target		= corImg.getTarget(date);
	Vec3D pos			= corImg.getPos(date);
	hcFloat distCam		= (target - pos).length();
	hcFloat fov_2		= asin(clipRadius/distCam);
	hcFloat d			= (distCam - clipRadius) * tan(fov_2);
	hcFloat dh			= d;
	hcFloat dv			= d/aspRatio;
	hcFloat near		= distCam - clipRadius;
	hcFloat far			= distCam + clipRadius;
	hcFloat sizeHor		= 2*dh;
	hcFloat sizeVert	= 2*dv;

	hcImageBool occ(width, height);
	hcImageFITS imgLOS(width,height), imgCor(width, height);

	for(uint x=0; x<width; ++x)
		for(uint y=0; y<height; ++y)
		{
			occ(x,y)	= false;
			imgLOS(x,y)	= 0.0;
			imgCor(x,y)	= 0.0;
		}

	string corObsFN;
	hcDate start, end;
	createOcculterMap(occ, corImg, clipRadius, sizeHor, sizeVert, date, 1.0, true);
	start.setFromSystemTime();
#ifdef NUMTHREADS
	corImg.drawMagneticLOS_MP(imgLOS, occ, sizeHor, sizeVert, date, clipRadius, *solver.grid);
#else
	corImg.drawMagneticLOS(imgLOS, occ, sizeHor, sizeVert, date, clipRadius, *solver.grid);
#endif
	end.setFromSystemTime();
	cout << "drawMagLOS took " << (uint)((end-start)/hcDate::facSec) << " s\n";
	fflush(stdout);
	createOcculterMap(occ, corImg, clipRadius, sizeHor, sizeVert, date, 2*clipRadius/r_sol, true);

	corImg.drawImage(imgCor, occ, sizeHor, sizeVert, date, clipRadius, corObsFN);

	createOcculterMap(occ, corImg, clipRadius, sizeHor, sizeVert, date, 1.0, false);
	undrawImage(imgCor, occ);

	imgLOS.normalize();
	imgCor.normalize();
	imgLOS.save(fnLOS.data());
	imgCor.save(fnImgCor.data());

	return true;
}


bool PFSSsolution::createProjectedView(Imager &corImg, uint width, uint height, uint numMaglX, uint numMaglY,
		Imager &photImg, const hcObliquity &solarRotAxis, hcFloat clipRadius, const hcDate &date, bool forwardMap)
{
	cout << "PFSSsolution::createProjectedView started\n";
	fflush(stdout);

	hcFloat aspRatio	= (hcFloat)(width)/height;
	Vec3D target		= corImg.getTarget(date);
	Vec3D pos			= corImg.getPos(date);
	hcFloat distCam		= (target - pos).length();
	hcFloat fov_2		= asin(clipRadius/distCam);
	hcFloat d			= (distCam - clipRadius) * tan(fov_2);
	hcFloat dh			= d;
	hcFloat dv			= d/aspRatio;
	hcFloat near		= distCam - clipRadius;
	hcFloat far			= distCam + clipRadius;
	hcFloat sizeHor		= 2*dh;
	hcFloat sizeVert	= 2*dv;

	Matrix4x4 solarOrientation 	= solarRotAxis.getOrientation(date);
	hcPerspectiveProjection3D project(near, far, -dh, dh, -dv, dv);
	hcCamera3D cam(project, pos);
	cam.setPos(pos);
	cam.lookat(Vec3D(0.0, 0.0, 0.0), Vec3D(0.0, 0.0, 1.0));

	hcImageRGBA img(width, height);
	hcImageBool occ(width, height);
	hcImageFloat zbuf(width, height);

	for(uint x=0; x<width; ++x)
		for(uint y=0; y<height; ++y)
		{
			img(x,y) 	= char2RGBA8(0,0,0,255);
			occ(x,y)	= false;
			zbuf(x,y)	= 1.0;
		}

	bool isElliptic 		= solver.grid->isElliptical();
	EllipticalGrid* eGrid 	= (EllipticalGrid*)solver.grid;
	hcFloat ellipticity		= isElliptic ? eGrid->getEllA(eGrid->getIndex(eGrid->numR-1, 0, 0)) : 1.0;

	bool EIT 				= false;
	hcFloat maxLatitude		= (EIT ?  83 :  90) * 2*PI / 360;
	hcFloat minLatitude		= (EIT ? -83 : -90) * 2*PI / 360;

	hcFloat heightMap 		= forwardMap ? solver.grid->lowerR : solver.grid->upperR;

	MagMapping map;
	/*
	char fnDisk[1000];
	getMagneticMappingFilename(true, numMaglY, numMaglX, heightMap, fnDisk);
	string mapFN	= str(format("%1%.map") % fnDisk);///
	string oDir 	= outDir;
	stringstream mapFN;
	mapFN << outDir << "/" << info.CRnum << "/" << getFilename_magMappingBin(info, heightMap, true, true, numMaglY, numMaglX);

	if(!doesFileExist(mapFN.str().data()))
	{
		map.createAtHeight(solver, heightMap, numMaglY,	numMaglX, sin(maxLatitude), false, true);
		if(isElliptic)
			eGrid->convertMagMapping(map);

		map.exportASCII(mapFN.str().data(), NULL, 0, solver.grid->lowerR, solver.grid->upperR);
		map.exportBinary(mapFN.str().data());
	}
	else
		if(!map.importBinary(mapFN.str().data()))
		{
			cerr << "PFSSsolution::createProjectedView: Magnetic map '" << mapFN.str() << "' does exist but could not be loaded!\n";
			return false;
		}

	hcDate now;	now.setFromSystemTime();
	stringstream dir, fn, fnImg, fnInfo, fnLOS, fnImgCor;
	dir		<< "../data/images/" << date.getCarringtonRotationNum() << "/";
	fn 		<< dir.str() << date.getCarringtonRotationNum() << "_" << now.toString() << "_" << getStringFromInstrumentID(corImg.id) << "-" << getStringFromInstrumentID(photImg.id) << "_" << (forwardMap ? "forward" : "backward");
	fnImg	<< fn.str() << ".bmp";
	fnInfo	<< fn.str() << ".info";
	fnLOS	<< dir.str() << date.getCarringtonRotationNum() << "_" << now.toString() << "_magneticLOS.fits";
	fnImgCor<< dir.str() << date.getCarringtonRotationNum() << "_" << now.toString() << "_coronagraph.fits";

	// ---------------------------------------------------------------------------------------
	// 											Overlay Coronagraph and photospheric image
	// ---------------------------------------------------------------------------------------

	string corObsFN;
	string photObsFN;

	//*
	createOcculterMap(occ, corImg, clipRadius, sizeHor, sizeVert, date, 2*clipRadius/r_sol, true);
	corImg.drawImage(img, occ, sizeHor, sizeVert, date, clipRadius, corObsFN);///

	//*
	createOcculterMap(occ, corImg, clipRadius, sizeHor, sizeVert, date, 1.2, true);
	photImg.drawImage(img, occ, sizeHor, sizeVert, date, clipRadius, photObsFN);//*/

	// ---------------------------------------------------------------------------------------
	// 																print projected magmap
	// ---------------------------------------------------------------------------------------

	/*
	MagMapping projMap = map;

	for(uint x=0; x<map.numPhi; ++x)
		for(uint y=0; y<map.numTheta; ++y)
		{
			Magline &magl 		= map(y,x);
			Magline &projMagl	= projMap(y,x);

			for(uint i=0; i<magl.numSamples; ++i)
			{
				Vec3D pos 		= magl.posdata[i].convCoordSpher2Cart();
				Vec4D homPos	= Vec4D(pos[0], pos[1], pos[2], (hcFloat)1.0);
				Vec4D projPos	= cam.projection * cam * solarOrientation * homPos;
				projPos			/= projPos[3];
				Vec3D projPos3D = Vec3D(projPos[0], projPos[1], projPos[2]);

				projMagl.posdata[i] = projPos3D;
			}
		}

	createOcculterMap(occ, corImg, clipRadius, sizeHor, sizeVert, date, 1.0, false);

	for(uint x=0; x<map.numPhi; ++x)
		for(uint y=0; y<map.numTheta; ++y)
		{
			Magline &magl	= projMap(y,x);
			uint color		= 	 !magl.valid 	? Magline::colorInvalid 	:
								(magl.closed 	? Magline::colorClosed 		:
								(!magl.polarity ? Magline::colorNegative	:
												  Magline::colorPositive));

			for(uint i=1; i<magl.numSamples; ++i)
			{
				Vec3D &posStart	= magl.posdata[i-1];
				Vec3D &posEnd	= magl.posdata[i];

				plotLine(img, zbuf, occ, color, posStart, posEnd);
			}
		}
	//*/


	// ---------------------------------------------------------------------------------------
	// 																			Draw the sun
	// ---------------------------------------------------------------------------------------
	/*

	for(uint x=0; x<width; ++x)
		for(uint y=0; y<height; ++y)
		{
			if(y==0){ cout << x << "\n";fflush(stdout);}
			hcFloat posX	= x*tfX-d;
			hcFloat posY	= y*tfY-d;
			hcFloat posZ	= near;
			Vec3D posPix	= pos + posZ*lookDir + posX*right + posY*up;

			hcFloat res0, res1;
			hcLine3D line(pos, posPix);
			hcDSphere3D sun(Vec3D(0.0, 0.0, 0.0), r_sol);
			if(line.intersectsSphere3D(sun, res0, res1, false)==2)
			{
				Vec3D pos0, pos1;
				line.getPos(res0, pos0);
				line.getPos(res1, pos1);


				//pos0.convCoordCart2Spher().dump();
				//pos1.convCoordCart2Spher().dump();

				Vec4D hom0(pos0[0], pos0[1], pos0[2], 1.0f);
				Vec4D hom1(pos1[0], pos1[1], pos1[2], 1.0f);

				Vec4D proj0	= cam.projection * cam * hom0;
				Vec4D proj1	= cam.projection * cam * hom1;
				proj0		/= proj0[3];
				proj1		/= proj1[3];

				if(x>=0 && x<width && y>=0 && y<height)
					if(min(proj0[2], proj1[2]) < zbuf(x,y))
					{
						zbuf(x,y) 	= min(proj0[2], proj1[2]);
						img(x,y)	= char2RGBA8(150,150,150,255);
					}
			}
		}///

	createFolderStructureTo(fnImg.str().data());
	img.save(fnImg.str().data());

	hcImageFITS corIMG(corObsFN.data());
	hcImageFITS photIMG(photObsFN.data());

	ofstream info(fnInfo.str());
	info << "Filename:\t\t\t\t"				<< fnImg.str()		<< "\n";
	info << "\tHorizontal res.:\t"			<< img.width 		<< "\n";
	info << "\tVertical res.:\t\t"			<< img.height 		<< "\n";
	info << "\tcreated at:\t\t\t"			<< now.toString() 	<< "\n";
	info << "PFSS solution:\n";
	info << "\tEllipticity:\t\t"			<< ellipticity 		<< "\n";
	info << "\tnumR:\t\t\t\t"				<< solver.grid->numR<< "\n";
	info << "\tnumT:\t\t\t\t"				<< solver.grid->numTheta<< "\n";
	info << "\tnumP:\t\t\t\t"				<< solver.grid->numPhi	<< "\n";
	info << "Magnetic mapping:\t\t"			<< (forwardMap?"forward":"backward") << "\n";
	info << "\tZonal res.:\t\t\t" 			<< map.numPhi 		<< "\n";
	info << "\tMeridional res.:\t"			<< map.numTheta		<< "\n";
	info << "Solar surface image:\t"		<< corObsFN 		<< "\n";
	info << "\tHorizontal res.:\t"			<< corIMG.width		<< "\n";
	info << "\tVertical res.:\t\t"			<< corIMG.height	<< "\n";
	info << "Photospheric image:\t\t"		<< photObsFN		<< "\n";
	info << "\tHorizontal res.:\t"			<< photIMG.width	<< "\n";
	info << "\tVertical res.:\t\t"			<< photIMG.height	<< "\n";

	return true;
}//*/
#endif //GUI

void PFSSsolution::dump() const
{
	PRINTMSG(0, "dumping PFSSsolution:");
    info.dump();
}
