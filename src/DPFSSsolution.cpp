#include "src/DPFSSsolution.h"
#include "src/filenames.h"

#include "engine/hcProgress.h"

#include <cmath>
#include <cstddef>
#include <iostream>
#include <memory>
#include <string>
#include <vector>

using namespace std;

//------------------------------------------------------------------------------------------------------------
//------------------------------------------------------------------------------------------------------------
//------------------------------------------------------------------------------------------------------------
//
//                          DGrid
//
//------------------------------------------------------------------------------------------------------------
//------------------------------------------------------------------------------------------------------------
//------------------------------------------------------------------------------------------------------------

DGrid::DGrid(LaplaceSolver &solverIn) :
    solver(solverIn)
{
	visible	= false;
}

void DGrid::init(bool radialIn, uint sliceIn)
{
    radial    = radialIn;
    slice     = sliceIn;
    create3Dobject();
}

void DGrid::create3Dobject()
{
    const uint sceneID_bu       = myIDInScene;
    hcSceneND<3, 9> *scene_bu   = containingScene;
    const bool tempVis 				= visible;		// DP7: before init(), which makes it visible

    hcDObject3D::init();

    myIDInScene         = sceneID_bu;
    containingScene     = scene_bu;

    if(radial)
        appendFragment(*createRadialFragment(slice).release());		// the object takes the fragment over
    else
        appendFragment(*createSphericalFragment(slice).release());

    visible 		= true;
    setVisibility(tempVis);
}

std::unique_ptr<hcDPointCloud3D> DGrid::createRadialFragment(uint sliceAsked) const
{
    uint sliceNum = 0;

    if(sliceAsked >= solver.grid->numPhi)
        PRINTERR("slice >= numPhi (" + to_string(sliceAsked) + " >= " + to_string(solver.grid->numPhi) + "): longitude 0 drawn");
    else
        sliceNum = sliceAsked;

    uint wp                 = 0;
    const uint numR         = solver.grid->numR;
    const uint numTheta    		= solver.grid->numTheta;
    std::vector<Vec3D> posData(std::size_t{numR} * numTheta);

    for(uint i=0; i<numR; ++i)
        for(uint j=0; j<numTheta; ++j)
            {
                const uint ind 	= solver.grid->getIndex(i, j, sliceNum);
                posData[wp] = solver.grid->getPos(ind, false);
                posData[wp] = posData[wp].convCoordSpher2Cart();
                posData[wp++].scale(drawScale);
            }
    return std::make_unique<hcDPointCloud3D>(numR * numTheta, posData.data());
}

std::unique_ptr<hcDPointCloud3D> DGrid::createSphericalFragment(uint sliceAsked) const
{
    uint sliceNum = 0;

    if(sliceAsked >= solver.grid->numR)
        PRINTERR("slice >= numR (" + to_string(sliceAsked) + " >= " + to_string(solver.grid->numR) + "): shell 0 drawn");
    else
        sliceNum = sliceAsked;

    uint wp                 = 0;
    const uint numTheta    = solver.grid->numTheta;
    const uint numPhi      = solver.grid->numPhi;
    std::vector<Vec3D> posData(std::size_t{numTheta} * numPhi);

    for(uint j=0;j<numTheta;++j)
        for(uint k=0;k<numPhi;++k)
        {
            const uint ind 	= solver.grid->getIndex(sliceNum, j, k);
            posData[wp] = solver.grid->getPos(ind, false);
            posData[wp] = posData[wp].convCoordSpher2Cart();
            posData[wp].scale(drawScale);
            ++wp;
        }

    return std::make_unique<hcDPointCloud3D>(numPhi * numTheta, posData.data());
}

void DGrid::set(bool radialIn, uint sliceIn)
{
    if(radial != radialIn || slice != sliceIn)
    {
        radial    = radialIn;
        slice     = sliceIn;
        create3Dobject();
    }
}

bool DGrid::getRadial() const
{
	return radial;
}

uint DGrid::getSlice() const
{
	return slice;
}

void DGrid::setVisibility(bool visibility)
{
	if(visibility == visible)
		return;

	// parked (kept at the gate): the debug print
	//printf("visibility: %u\n", visibility);
	visible = visibility;
	for(uint i=0; i<=lastOccSlot(); ++i)
		if(isSlotOccupied(i))
		{
			hcDFragmentND<3, 9> &frag = elementAt(i);
			frag.drawOptions.visible = visibility;
			// parked (kept at the gate): the debug print
			//if(i==0)
			//	printf("i: %u, frag.drawOptions.visible: %u\n", i, frag.drawOptions.visible);
		}
}

//------------------------------------------------------------------------------------------------------------
//------------------------------------------------------------------------------------------------------------
//------------------------------------------------------------------------------------------------------------
//
//                          DPFSSsolution
//
//------------------------------------------------------------------------------------------------------------
//------------------------------------------------------------------------------------------------------------
//------------------------------------------------------------------------------------------------------------

DPFSSsolution::DPFSSsolution(hcPlanet &sun_new_in) :
    sun(sun_new_in),
    dGrid(new DGrid(solver)),
    invMap(new DMagMapping()),
    forwMap(new DMagMapping())
{}

DPFSSsolution::~DPFSSsolution()
{
    clear();
}

void DPFSSsolution::clear()
{
    removeTextureFromSun();
    removeObjectsFromScene();
    delete dGrid;
    delete invMap;
    delete forwMap;
    dGrid	= nullptr;
    invMap	= nullptr;
    forwMap	= nullptr;
}

bool DPFSSsolution::solutionComputed() const
{
    return solver.solutionComputed;
}

namespace {

constexpr uint visMagLinesNumTheta	= 15;
constexpr uint visMagLinesNumPhi	= 30;
constexpr hcFloat visMagMaxSinLat	= 14.5/15.5;

}

bool DPFSSsolution::loadPrecomputed(const string &cfgFN, const string &path)
{
	PRINTMSG(1, "cfg-file '" + cfgFN + "' path '" + path + "'");

    if(!checkFileEx(cfgFN, "DPFSSsolution::loadPrecomputed"))	return false;
    if(!PFSSsolution::load(cfgFN))							   	return false;

    // a map saved by a build with the other hcFloat reads too: importBinary reads the float size its file records
    string fnMap = getFilename_magMappingBin(info, info.rss, true, true, visMagLinesNumTheta, visMagLinesNumPhi);
    if(!invMap->importBinary(fnMap.data()))
    {
    	PRINTMSG(0, "inverse visualization map could not be loaded from '" + fnMap + "': it is made");
    	createInvMapping(fnMap.data());
    }

    fnMap = getFilename_magMappingBin(info, r_sol, true, true, visMagLinesNumTheta, visMagLinesNumPhi);
    if(!forwMap->importBinary(fnMap.data()))
    {
    	PRINTMSG(0, "forward visualization map could not be loaded from '" + fnMap + "': it is made");
        createForwMapping(fnMap.data());
    }

    initDrawables();
    return true;
}

bool DPFSSsolution::precomputeDisplayMaps(const string &cfgFN, hcProgress *progress)
{
	PFSSsolution solution;						// the plain solution: nothing is drawn here
	if(!solution.load(cfgFN))
		return false;

	// the heights createInvMapping() and createForwMapping() trace from, under the names loadPrecomputed() reads
	struct DisplayMap{ hcFloat nameHeight; hcFloat height; const char *from; };
	const SphericalGrid &grid = *solution.solver.grid;
	const DisplayMap displayMaps[] = {
		{solution.info.rss,	grid.getPos(grid.numR-1, grid.isElliptical())[0],	"the source surface"},
		{r_sol,				grid.getPos(0, grid.isElliptical())[0],				"the photosphere"}};

	for(const DisplayMap &displayMap : displayMaps)
	{
		const string fnMap = getFilename_magMappingBin(solution.info, displayMap.nameHeight, true, true, visMagLinesNumTheta,
													   visMagLinesNumPhi);
		if(doesFileExist(fnMap))
		{
			if(progress != nullptr)
				progress->skip();
			continue;
		}
		if(progress != nullptr)
			progress->begin("CR " + to_string(solution.info.CRnum) + ": tracing the "
							+ to_string(visMagLinesNumTheta * visMagLinesNumPhi) + " lines drawn from " + displayMap.from);
		MagMapping map;
		if(!map.createAtHeightReporting(solution.info, solution.solver, displayMap.height, visMagLinesNumTheta, visMagLinesNumPhi,
										visMagMaxSinLat, true, true, progress))
			return false;
		map.exportBinary(fnMap.data());
	}
	return true;
}

void DPFSSsolution::appendObjectsToScene()
{
	extractObjectsFromScene();
    sun.appendCompoundFrag(*dGrid);
    sun.appendCompoundFrag(*invMap);
    sun.appendCompoundFrag(*forwMap);
}

void DPFSSsolution::removeObjectsFromScene()
{
	// DP1: a drawable the sun has destroyed, or not made, is null
    if(dGrid	&& sun.removeCompoundFrag(*dGrid))		dGrid 	= nullptr;
    if(invMap	&& sun.removeCompoundFrag(*invMap))		invMap 	= nullptr;
    if(forwMap	&& sun.removeCompoundFrag(*forwMap))	forwMap = nullptr;
}

void DPFSSsolution::extractObjectsFromScene()
{
	if(dGrid)	sun.extractCompoundFrag(*dGrid);
	if(invMap)	sun.extractCompoundFrag(*invMap);
	if(forwMap)	sun.extractCompoundFrag(*forwMap);
}

void DPFSSsolution::appendPhotosphereTexture()
{
	PRINTMSG(2, "appendPhotosphereTexture started");
    removeTextureFromSun();
    if(photBoundary.width == 0)
    {
        PRINTERR("the photosphere's magnetogram holds no data: no texture");
        return;
    }

    auto texture = std::make_unique<hcTextureStruct>();
    texture->load(photBoundary.filename.data(), true, false, false);
    const hcFloat maxSL		= photBoundary.synInfo.maxSinLat;
    const hcFloat thetaMin	= PI/2.0 - asin(maxSL);
    const hcFloat thetaMax	= PI/2.0 - asin(-maxSL);
    // parked (kept at the gate): the debug print - minSL is gone
    //printf("maxSinLat: %E, minSinLat: %E, thetaMin: %E, thetaMax: %E\n", maxSL, minSL, thetaMin, thetaMax);
    texture->sphericalPadding(thetaMin, thetaMax);
    sunTexPtr	= sun.texContainer.appendElement(*texture.release());		// the sun's container takes it over; never -1
    PRINTMSG(2, "the photosphere is the sun's texture " + to_string(sunTexPtr));
}

void DPFSSsolution::removeTextureFromSun()
{
    if(sunTexPtr != -1)
    {
        sun.texContainer.removeElement(sun.texContainer[static_cast<uint>(sunTexPtr)]);
        sunTexPtr = -1;
    }
}

void DPFSSsolution::initDrawables()
{
	PRINTMSG(2, "initDrawables started");
	extractObjectsFromScene();	// DP6: taken back from the sun, not destroyed - a second load used them after that
    appendPhotosphereTexture();
    dGrid->init(false, 0);
    invMap->create3Dobject();
    forwMap->create3Dobject();
    appendObjectsToScene();
}


bool DPFSSsolution::createInvMapping(const char *filename)
{
    if(!solver.solutionComputed)
    {
        PRINTERR("the solution is not computed: no inverse map");
        return false;
    }

    const hcFloat height	= solver.grid->getPos(solver.grid->numR-1, solver.grid->isElliptical())[0];
    PRINTMSG(2, "compute inverse map at height " + to_string(height) + "m");
    if(invMap != nullptr && !sun.removeCompoundFrag(*invMap))	// the sun destroys the one it holds
    	delete invMap;										// DP2: not in the scene yet - it leaked
    invMap = new DMagMapping();
    invMap->createAtHeight(info, solver, height, visMagLinesNumTheta, visMagLinesNumPhi, visMagMaxSinLat, true, true);
    invMap->exportBinary(filename);

    return true;
}

bool DPFSSsolution::createForwMapping(const char *filename)
{
    if(!solver.solutionComputed)
	{
    	PRINTERR("the solution is not computed: no forward map");
		return false;
	}

    const hcFloat height	= solver.grid->getPos(0, solver.grid->isElliptical())[0];
    PRINTMSG(2, "compute forward map at height " + to_string(height) + "m");
    if(forwMap != nullptr && !sun.removeCompoundFrag(*forwMap))	// the sun destroys the one it holds
    	delete forwMap;										// DP2: not in the scene yet - it leaked
    forwMap = new DMagMapping();
    forwMap->createAtHeight(info, solver, height, visMagLinesNumTheta, visMagLinesNumPhi, visMagMaxSinLat, true, true);
    forwMap->exportBinary(filename);

    return true;
}

void DPFSSsolution::getVisibility() const
{
	cout << "dGrid visible:  " << dGrid->isVisible() 	<< "\n";
	cout << "invMap visible: " << invMap->isVisible() 	<< "\n";
	cout << "forMap visible: " << forwMap->isVisible() 	<< "\n";
}

void DPFSSsolution::setVisibility(bool visibility)
{
	// parked (kept at the gate): the debug print
	//cout << "Set visibility to " << visibility << "\n";
	dGrid->setVisibility(visibility);
	invMap->setVisibility(visibility);
	forwMap->setVisibility(visibility);

	hcDFragmentND<3, 9> &surface = sun.compoundFragments[hcSSobject::modelSlot].object->fragmentAt(0);
	if(visibility)
	{
		if(sunTexPtr == -1)
		{
			PRINTERR("no photosphere texture (sunTexPtr == -1): the sun's own shown");
			surface.texturePointer               = 0;
			surface.drawOptions.monoColorTexture = false;
			surface.drawOptions.useTexColor      = true;
			surface.drawOptions.computeLighting  = true;
		}
		else
		{
			surface.texturePointer               = static_cast<uint>(sunTexPtr);
			surface.drawOptions.monoColorTexture = true;	// the magnetogram: its red channel as grey
			surface.drawOptions.useTexColor      = true;
			surface.drawOptions.computeLighting  = true;
		}
	}
	else
		surface.texturePointer = 0;

	// parked (kept at the gate): the debug prints
	//getVisibility();
	//cout << "see?\n";
}


void DPFSSsolution::dump() const
{
	printf("DPFSSsolution::dump:\n");
	printf("sunTexPtr: %i\n", sunTexPtr);
}
