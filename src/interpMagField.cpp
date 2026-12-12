/*!	\file
 * 	\brief InterplanetaryMagField's scene, overlay, keys and tracked lines; TrackedMagline
 */

	#include "src/interpMagField.h"
#include "src/helioMagfield.h"
#include "src/DMagline.h"
#include "src/euv.h"
#include "src/instrumentsUlysses.h"
#include "src/instrumentsACE.h"
#include "src/instrumentsSTEREO.h"
#include "src/filenames.h"
#include "src/XuBorovskyCompare.h"

#include "engine/math/hcCoordTransform.h"
#include <GL/glew.h>
#include <GLFW/glfw3.h>
#include "engine/glDebug.h"
#include "engine/hcConstants.h"
#include "engine/hcProgress.h"
#include "src/solarRotation.h"
#include "engine/hcTools.h"
#include "engine/math/hcVec.h"
#include "engine/hcImage.h"

#include <cmath>
#include <exception>
#include <filesystem>
#include <fstream>
#include <memory>
#include <system_error>
#include <utility>
#include <vector>
#include <string>
#include <sstream>
#include <iomanip>
#include <iostream>

#include "src/swregimes.h"
#include "engine/math/hcMath.h"

using namespace std;


namespace {

/*!	\brief an object made for an owner that takes it over (appendObject, addInstrument, appendPayload,
 * 	appendScribble, appendCompoundFrag...): made by make_unique, released to it
 */
template<class T, class... Args>
T *handedOver(Args&&... args)
{
	return std::make_unique<T>(std::forward<Args>(args)...).release();
}

/*!	\brief a coordinate from its range to the overlay's maps, -1 to 1 (posTransform(), which is float)	*/
float overlayPos(hcFloat rangeMin, hcFloat rangeMax, hcFloat value)
{
	return posTransform(static_cast<float>(rangeMin), static_cast<float>(rangeMax), -1.0f, 1.0f, static_cast<float>(value));
}

}	// namespace

namespace {

const uint colorStereoA 		= char2RGBA8(155,50,50,255);	/*!< \brief STEREO-A's sphere and backmapped point	*/
const uint colorStereoB 		= char2RGBA8(50,50,255,255);	/*!< \brief STEREO-B's									*/
const uint colorUlyssesHEEQ 	= char2RGBA8(0,150,255,255);	/*!< \brief Ulysses' in the HEEQ frame (parked)		*/

}	// namespace

//------------------------------------------------------------------------------------------------------------
//------------------------------------------------------------------------------------------------------------
//------------------------------------------------------------------------------------------------------------
//
//                          TrackedMagline
//
//------------------------------------------------------------------------------------------------------------
//------------------------------------------------------------------------------------------------------------
//------------------------------------------------------------------------------------------------------------

TrackedMagline::TrackedMagline(InterplanetaryMagField *magfieldIn, DPFSSsolution *solutionIn, const Vec3D &pos) :
	magfield(magfieldIn),
	solution(solutionIn)
{
	const hcFloat minTheta	= PI/2.0 - asin(solution->solver.grid->minSinLat);
	const hcFloat maxTheta	= PI/2.0 - asin(solution->solver.grid->maxSinLat);

	Magline newMagline;
	newMagline.createMaglineThroughPos(*solution->solver.grid, pos, false);
	magline				= std::make_unique<Magline3D>(newMagline).release();	// its own until appended

	const Vec3D posSS	= magline->posdata[magline->numSamples-1];
	const Vec3D posPhot	= magline->posdata[0];
	const Vec2D posPhoIMG(overlayPos(0, 2*PI, posPhot[2]), overlayPos(minTheta, maxTheta, posPhot[1]));
	const Vec2D posSSIMG( overlayPos(0, 2*PI, posSS[2]),   overlayPos(minTheta, maxTheta, posSS[1]));
	ssScribble			= std::make_unique<hcScribbleDot>(char2RGBA8(255, 150, 255, 255), 0.03, posSSIMG[0],  posSSIMG[1],  nullptr).release();
	photScribble		= std::make_unique<hcScribbleDot>(char2RGBA8(255, 150, 255, 255), 0.03, posPhoIMG[0], posPhoIMG[1], nullptr).release();

	if(!appendToSolution())
		PRINTERR("the line cannot be appended to the solution's inverse map");
}

TrackedMagline::~TrackedMagline()
{
	// IM4: none - deleted without removeFromSolution (the field's set at exit) it leaked its scribbles, and its line
	// when never appended; an appended line is the inverse map's
	if(!maglineAppended)
		delete magline;
	removeScribbles();
}

bool TrackedMagline::appendToSolution()
{
	if(magline == nullptr || solution == nullptr)
		return false;

	magline->drawOptions.visible = false;
	invPos		= solution->invMap->appendElement(*magline);
	const bool retval	= invPos != -1;
	if(retval)
		maglineAppended = true;
	return retval;
}

bool TrackedMagline::removeFromSolution()
{
	if(solution == nullptr || magfield == nullptr || magline == nullptr)
		return false;

	// IM2: when the map did not hold the line it returned here - its scribbles not freed, a line never appended not
	// either. A map remade has freed its lines with it; a line never appended is the tracked line's own.
	bool retval = true;
	if(maglineAppended)
	{
		retval = solution->invMap->extractElement(*magline);
		if(retval)
			delete magline;
		else
			PRINTERR("the line is not in the solution's inverse map any more: freed with it");
	}
	else
		delete magline;

	magline			= nullptr;
	maglineAppended = false;
	removeScribbles();
	return retval;
}

void TrackedMagline::appendScribbles()
{
	if(magfield == nullptr)
	{
		PRINTERR("no field to mark the line on");
		return;
	}

	if(scribblesAppended)
		extractScribbles();

	photScribble->setCanvas(&magfield->photosphereIMG->original);
	ssScribble->setCanvas(&magfield->sourceSurfaceIMG->original);

	const int retPhot	= magfield->photosphereIMG->appendScribble(*photScribble);
	const int retSS	= magfield->sourceSurfaceIMG->appendScribble(*ssScribble);

	if(retPhot == -1 || retSS == -1)
	{
		PRINTERR("the line's marks could not be appended to the overlay's maps");
		return;
	}
	scribblesAppended = true;
}

void TrackedMagline::removeScribbles()
{
	extractScribbles();
	delete photScribble;
	delete ssScribble;
	photScribble 	= nullptr;
	ssScribble		= nullptr;
}

void TrackedMagline::extractScribbles()
{
	if(magfield != nullptr && photScribble != nullptr && photScribble->canvas != nullptr)
	{
		// parked (refactored at the gate): the mark printed as it is taken off
		//PRINTMSG(3, "taking off the mark at " + toStr(photScribble->newRelPosX) + ", " + toStr(photScribble->newRelPosY));
		const bool retPhot 		= magfield->photosphereIMG->extractScribble(*photScribble);
		const bool retSS 			= magfield->sourceSurfaceIMG->extractScribble(*ssScribble);
		scribblesAppended 	= false;
		if(!retPhot || !retSS)
		{
			stringstream which;
			which << "the line's marks could not be taken off: photosphere " << retPhot << " (" << photScribble << " on "
				  << photScribble->canvas << "), source surface " << retSS << " (" << ssScribble << " on " << ssScribble->canvas << ")";
			PRINTERR(which.str());
		}
		photScribble->canvas 	= nullptr;
		ssScribble->canvas		= nullptr;
	}
}

void TrackedMagline::dump() const
{
	cout << "Dumping TrackedMagline:\n";
	cout << "Solution:\t\t\t"		<< static_cast<const void *>(solution)		<< "\n";
	cout << "Magline:\t\t\t"		<< static_cast<const void *>(magline)		<< "\n";
	cout << "MaglineAppended:\t"	<< maglineAppended							<< "\n";
	cout << "InvPos:\t\t\t\t"	<< invPos									<< "\n";
	cout << "photScribble:\t\t"	<< static_cast<const void *>(photScribble)	<< "\n";
	cout << "ssScribble:\t\t\t"	<< static_cast<const void *>(ssScribble)	<< "\n";
	cout << "scribblesAppended:\t"	<< scribblesAppended						<< "\n\n";
}


//------------------------------------------------------------------------------------------------------------
//------------------------------------------------------------------------------------------------------------
//------------------------------------------------------------------------------------------------------------
//
//                          InterplanetaryMagField
//
//------------------------------------------------------------------------------------------------------------
//------------------------------------------------------------------------------------------------------------
//------------------------------------------------------------------------------------------------------------

namespace {

const Fonthandler stdFont("../data/Roboto-Regular.ttf", 14);	/*!< \brief the overlay's font, made with the program		*/

/*!	\brief the folder of the magnetograms X computes solutions of: dirData/PFSS/input/	*/
string magnetogramDir()
{
	return dirData + "PFSS/input/";
}

// the start view with a solution: the Sun close up, seen from a little north of the ecliptic, the source surface
// (2.5 solar radii: 1.67 drawing units) inside the picture
constexpr double closeUpDistance	= 10.0;						// drawing units from the Sun's centre
constexpr double closeUpElevation	= 20 * 2*PI/360;			// above the ecliptic
constexpr float closeUpFov			= static_cast<float>(22 * 2*PI/360);
constexpr double overviewHeight		= 300.0;					// the start view without one: hcStarSystem's, from above

// the notice: its lines' places below the picture, the bar between the second and the third
constexpr std::array<double, 4> noticeLineY = {-0.56, -0.63, -0.77, -0.84};
constexpr double noticeBarY			= -0.70;
constexpr uint noticeBarWidth		= 400;						// pixels of the bar's image
constexpr uint noticeBarHeight		= 10;
const uint noticeBarFilled			= char2RGBA8(110, 180, 255, 255);
const uint noticeBarEmpty			= char2RGBA8( 70,  70,  70, 255);
const uint noticeBarNone			= char2RGBA8(  0,   0,   0,   0);

// the bar's image: \c filled of its pixels' columns in the filled colour, or with a negative number nothing at all
void paintBar(hcMenuImage &bar, long filled)
{
	bar.original.init(noticeBarWidth, noticeBarHeight, filled < 0 ? noticeBarNone : noticeBarEmpty);
	for(uint x=0; filled > 0 && x < static_cast<uint>(filled) && x < noticeBarWidth; ++x)
		for(uint y=0; y<noticeBarHeight; ++y)
			bar.original(x, y) = noticeBarFilled;
	bar.actual = false;											// drawn anew
}

// the columns of the bar a share fills; -1 for no bar
long barColumns(double share)
{
	return share < 0.0 ? -1 : std::lround(std::min(share, 1.0) * noticeBarWidth);
}

// seconds as m:ss
string clockTime(double seconds)
{
	const auto whole = static_cast<unsigned long>(std::max(seconds, 0.0));
	const string sec = to_string(whole % 60);
	return to_string(whole / 60) + ":" + (sec.size() < 2 ? "0" : "") + sec;
}

}	// namespace

InterplanetaryMagField::InterplanetaryMagField(const char *dataPath, const char *workPath, GLFWwindow *window) :
    hcSolarSystem(workPath),
    overlay(std::make_unique<hcMenuLooseCollection>(), stdFont, window, 2.0, 2.0)
{
    init(dataPath);
    bindKeys();
}

InterplanetaryMagField::~InterplanetaryMagField()
{
	stopComputing();		// the thread reports to this object: it ends before the object does
}

bool InterplanetaryMagField::init(const char *dataPath)
{
    date.set(2008, 0, 0, 21, 45, 0);
    overviewFov = camera.projection.fov;

    removeElement(*sun);
    hcPlanet *helioField = std::make_unique<HelioMagfield>(dataPath).release();
    const int pos              = appendObject(*helioField);				// the system's
    sun                  = static_cast<hcPlanet*>(&ssObjects.elementAt(static_cast<uint>(pos)));

    flares = handedOver<FlareContainer>("../data/goes-xrs-report_2014.txt", *sun);
    // parked (refactored at the gate): the EIT images of the rotations shown - the container's member is parked too
    //EITobs = handedOver<EITcontainer>(this);

    hcDate timeStart, timeEnd, timeMax;
    timeStart.set(2014,6,16,12,0,0);
    timeEnd.set(2014,6,16,13,0,0);
    timeMax.set(2014,6,16,12,30,0);

    const Vec2D helpos(270*deg2rad,-10*deg2rad);
    flares->addFlare(timeStart, timeEnd, timeMax, helpos, 'X', 50);
    sun->appendCompoundFragAtPos(*flares, 20);

    const string fnUlysses 		= "../data/trajectories/ulysses.uk";


    PRINTMSG(0, "Create spacecraft and trajectories...");
    PRINTMSG(0, "Ulysses...");
    // without its trajectory there is no Ulysses: a craft without positions reported that every frame
    std::error_code noFile;
    if(std::filesystem::exists(fnUlysses, noFile))
    	ulysses  = handedOver<hcDSpacecraft>(fnUlysses.data(), 	TRAJ_UK,	370, 2, SC_ULYSSES);
    else
    	PRINTMSG(0, "no trajectory '" + fnUlysses + "': the scene shows no Ulysses (documentation/data.md)");
    // parked (refactored at the gate): the other spacecraft - Ulysses in three more frames (HAE, HAED, HEEQ), STEREO-A
    // and -B, SOHO, ACE, Parker Solar Probe, the Voyagers; each is given its instruments below when made. Their
    // messages were printed whether made or not.
    //ulysses2  = handedOver<hcDSpacecraft>("../data/trajectories/ulysses_new.uk", 	TRAJ_UK,	370, 2, SC_ULYSSES);
    //ulysses3  = handedOver<hcDSpacecraft>("../data/trajectories/ulysses_new_HAED.uk", 	TRAJ_UK,	370, 2, SC_ULYSSES);
    //ulysses4  = handedOver<hcDSpacecraft>("../data/trajectories/ulysses_new_HEEQ.uk", 	TRAJ_UK,	370, 2, SC_ULYSSES);
    //stereoA	= handedOver<hcDSpacecraft>("../data/trajectories/stereoa.uk", 	TRAJ_UK,	300, 2, SC_STEREOA);
    //stereoB	= handedOver<hcDSpacecraft>("../data/trajectories/stereob.uk", 	TRAJ_UK, 	300, 2, SC_STEREOB);
    //soho		= handedOver<hcDSpacecraft>("../data/trajectories/d1/soho_d1.uk", 		TRAJ_UK,	1, 	 2, SC_SOHO);
    //ace		= handedOver<hcDSpacecraft>("../data/trajectories/d1/ace_d1.uk", 		TRAJ_UK,	1,   2, SC_ACE);
    //psp		= handedOver<hcDSpacecraft>("../data/trajectories/psp.uk", 		TRAJ_UK, 	1, 2, "PSP");
    //voy1		= handedOver<hcDSpacecraft>("../data/trajectories/voyager1.uk", 		TRAJ_UK, 	1, 2, SC_VOYAGER1);
    //voy2		= handedOver<hcDSpacecraft>("../data/trajectories/voyager2.uk", 		TRAJ_UK, 	1, 2, SC_VOYAGER2);

    if(ulysses	!= nullptr)
	{
    	PRINTMSG(0, "Create Ulysses instruments");
    	ulysses->addInstrument(*(handedOver<InstULYSSES_SWICS>( "../data/instruments/ulysses/swics", 		ulysses)));		// SWICS
    	ulysses->addInstrument(*(handedOver<InstULYSSES_SWOOPS>( "../data/instruments/ulysses/swoops_ion", 	ulysses)));		// SWOOPS
		ulysses->addInstrument(*(handedOver<InstULYSSES_VHMFGM>("../data/instruments/ulysses/vhmfgm", 		ulysses)));		// VHM/FGM
    	appendObject(*ulysses);
	}

    if(ulysses2	!= nullptr)
	{
    	PRINTMSG(0, "Create UlyssesHAE instruments");
    	hcDFragment3D *newSphere = handedOver<hcDSphere3D>();
		newSphere->drawOptions.color=colorStereoA;
		ulysses2->appendCompoundFragAtPos(*(handedOver<hcDObject3D>(*newSphere)), 0);
    	appendObject(*ulysses2);
	}

    if(ulysses3	!= nullptr)
	{
    	PRINTMSG(0, "Create UlyssesHAED instruments");
    	hcDFragment3D *newSphere = handedOver<hcDSphere3D>();
		newSphere->drawOptions.color=colorStereoB;
		ulysses3->appendCompoundFragAtPos(*(handedOver<hcDObject3D>(*newSphere)), 0);
    	appendObject(*ulysses3);
	}

    if(ulysses4	!= nullptr)
	{
    	PRINTMSG(0, "Create UlyssesHEEQ instruments");
    	hcDFragment3D *newSphere = handedOver<hcDSphere3D>();
		newSphere->drawOptions.color=colorUlyssesHEEQ;
		ulysses4->appendCompoundFragAtPos(*(handedOver<hcDObject3D>(*newSphere)), 0);
    	appendObject(*ulysses4);
	}

    if(stereoA	!= nullptr)
	{
    	PRINTMSG(0, "Create StereoA instruments");
    	// a sphere of its own colour: the craft is drawn in the default one otherwise
    	hcDFragment3D *newSphere = handedOver<hcDSphere3D>();
		newSphere->drawOptions.color=colorStereoA;
		stereoA->appendCompoundFragAtPos(*(handedOver<hcDObject3D>(*newSphere)), 0);
		stereoA->addInstrument(*(handedOver<InstSTEREO_MAG_1min>(   		"../data/instruments/stereoa/mag_1min", stereoA)));	// IMPACT MAG 1min
		// parked (refactored at the gate): PLASTIC's other products, CAU's and UCLA's
		//stereoA->addInstrument(*(handedOver<InstSTEREO_PLASTIC_CAU>(		"../data/instruments/stereoa/plastic_cau"   , stereoA)));
		//stereoA->addInstrument(*(handedOver<InstSTEREO_PLASTIC_UCLA>(		"../data/instruments/stereoa/plastic_ucla"   , stereoA)));
		stereoA->addInstrument(*(handedOver<InstSTEREO_PLASTIC_1min>(		"../data/instruments/stereoa/plastic_1min"   , stereoA)));	// PLASTIC
    	appendObject(*stereoA);
	}

    if(stereoB	!= nullptr)
    {
    	PRINTMSG(0, "Create StereoB instruments");
    	// a sphere of its own colour: the craft is drawn in the default one otherwise
    	hcDFragment3D *newSphere2 = handedOver<hcDSphere3D>();
		newSphere2->drawOptions.color=colorStereoB;
		stereoB->appendCompoundFragAtPos(*(handedOver<hcDObject3D>(*newSphere2)), 0);
		stereoB->addInstrument(*(handedOver<InstSTEREO_MAG_1min>(   	"../data/instruments/stereob/mag_1min", stereoB)));	// IMPACT MAG 1min
		//stereoB->addInstrument(*(handedOver<InstSTEREO_PLASTIC_CAU>(	"../data/instruments/stereob/plastic_cau"   , stereoB)));	// parked, as STEREO-A's
		//stereoB->addInstrument(*(handedOver<InstSTEREO_PLASTIC_UCLA>(	"../data/instruments/stereob/plastic_ucla"   , stereoB)));
		stereoB->addInstrument(*(handedOver<InstSTEREO_PLASTIC_1min>(		"../data/instruments/stereob/plastic_1min"   , stereoB)));	// PLASTIC
    	appendObject(*stereoB);
    }

    if(soho		!= nullptr)
	{
    	PRINTMSG(0, "Create SOHO instruments\n");
        const hcFloat fovC1	= 2*asin(3*r_sol/AU);			// not very accurate
    	const hcFloat fovC2	= 6089.0 /3600 * 4*PI/360.0;
    	const hcFloat fovC3	= 28300.0/3600 * 4*PI/360.0;
    	const hcFloat fovEIT	= 1359.0 /3600 * 4*PI/360.0;
    	soho->addInstrument(*(handedOver<Imager>(fovC1, "../data/instruments/soho/lasco_c1/config",	soho)));	// LASCO C1
		soho->addInstrument(*(handedOver<Imager>(fovC2, "../data/instruments/soho/lasco_c2/config",	soho)));	// LASCO C2
		soho->addInstrument(*(handedOver<Imager>(fovC3, "../data/instruments/soho/lasco_c3/config",	soho)));	// LASCO C3
		soho->addInstrument(*(handedOver<Imager>(fovEIT,"../data/instruments/soho/eit171/config",	soho)));	// EIT 171
		soho->addInstrument(*(handedOver<Imager>(fovEIT,"../data/instruments/soho/eit195/config",	soho)));	// EIT 195
		soho->addInstrument(*(handedOver<Imager>(fovEIT,"../data/instruments/soho/eit284/config",	soho)));	// EIT 284
		soho->addInstrument(*(handedOver<Imager>(fovEIT,"../data/instruments/soho/eit304/config",	soho)));	// EIT 304
    	appendObject(*soho);
	}

    if(ace		!= nullptr)
	{
    	PRINTMSG(0, "Create ACE instruments");
    	// parked (refactored at the gate): SWEPAM's full product
    	//ace->addInstrument(*(handedOver<InstACE_SWEPAM_full>("../data/instruments/ace/swepam", ace)));
    	ace->addInstrument(*(handedOver<InstACE_SWESWI>("../data/instruments/ace/sweswi", ace)));			// SWESWI
    	ace->addInstrument(*(handedOver<InstACE_MAG_4min>(  "../data/instruments/ace/mag_4min"	, ace)));		// MAG 4minute
    	appendObject(*ace);


    	// parked (refactored at the gate): ACE's SWE/SWI observations of 2008 written to the file "2008", each with its
    	// position in HAE and HGC (computed, not written) - it ended the program (exit(1)) afterwards; it returns now
    	//Instrument &inst = ace->instruments[0];
    	//inst.dump();
    	//inst.loadObservations(hcDate(2008, 0, 0, 0, 0, 0), hcDate(2009, 0, 0, 0, 0, 0));
    	//PRINTMSG(0, "observations of " + getStringFromInstrumentID(inst.id) + ": " + std::to_string(inst.observations.numElements));
    	//std::ofstream stream("2008");
    	//for(uint i=0; i<inst.observations.numElements; ++i)
    	//{
    	//	const auto &obs			= dynamic_cast<const ObsACE_SWESWI &>(inst.observations[i]);
    	//	const Vec3D posSC_HAE	= ace->getPos(obs.date);
    	//	const Vec3D posSC_HGC	= HAE2HGC_c(posSC_HAE, obs.date);
    	//	stream << obs.toString() << "\n";
    	//}
    	//return true;
	}

    if(psp		!= nullptr)	appendObject(*psp);
    if(voy1		!= nullptr) 	appendObject(*voy1);
    if(voy2		!= nullptr) 	appendObject(*voy2);

    initOverlay();

    return true;
}

bool InterplanetaryMagField::initOverlay()
{
	hcMenuLooseCollection &rootMenuEntry = static_cast<hcMenuLooseCollection&>(*overlay.root);

	sourceSurfaceIMG        = handedOver<hcMenuScribbleImage>();
	photosphereIMG			= handedOver<hcMenuScribbleImage>();
	sourceSurfaceIMG->loadSingleColor(360, 180, char2RGBA8(100, 100, 100, 255));
	photosphereIMG->loadSingleColor(  360, 180, char2RGBA8(100, 100, 100, 255));
	subSolarPoint           = handedOver<hcScribbleVertLine>(char2RGBA8(0, 0, 0, 255),  0.01, 0.0, 0.0, &sourceSurfaceIMG->original);
	earthParkerBackmapped   = handedOver<hcScribbleDot>(char2RGBA8(0,   0,   100, 255), 0.05, 0.0, 0.0, &sourceSurfaceIMG->original);
	ulyssesParkerBackmapped = handedOver<hcScribbleDot>(char2RGBA8(100, 100, 100, 255), 0.05, 0.0, 0.0, &sourceSurfaceIMG->original);
	stereoAbackmapped		= handedOver<hcScribbleDot>(colorStereoA, 0.05, 0.0, 0.0, &sourceSurfaceIMG->original);
	stereoBbackmapped		= handedOver<hcScribbleDot>(colorStereoB, 0.05, 0.0, 0.0, &sourceSurfaceIMG->original);

	sourceSurfaceIMG->appendScribble(*subSolarPoint);
	sourceSurfaceIMG->appendScribble(*earthParkerBackmapped);
	sourceSurfaceIMG->appendScribble(*ulyssesParkerBackmapped);
	sourceSurfaceIMG->appendScribble(*stereoAbackmapped);
	sourceSurfaceIMG->appendScribble(*stereoBbackmapped);

	subSolarPoint->relWidth   			= 0.01;
	earthParkerBackmapped->relWidth 	= 0.05;
	ulyssesParkerBackmapped->relWidth 	= 0.05;

	sourceSurfaceIMG->position       	= Vec2D(0.7, 0.7);
	photosphereIMG->position       		= Vec2D(0.7, 0.3);
	sourceSurfaceIMG->size.maxRelWidth 	= 0.5;
	photosphereIMG->size.maxRelWidth 	= 0.5;

	const uint bgColor			= char2RGBA8(0,0,0,0);
#ifdef PRESENTATION
	uint fontColor			= char2RGBA8(0,0,0,255);
#else
	const uint fontColor			= char2RGBA8(255,255,255,255);
#endif
	labelTime               = handedOver<hcMenuLabel>(bgColor, fontColor);
	labelCR             	= handedOver<hcMenuLabel>(bgColor, fontColor);
	labelInstrument         = handedOver<hcMenuLabel>(bgColor, fontColor);
	labelModel				= handedOver<hcMenuLabel>(bgColor, fontColor);
	labelMethod				= handedOver<hcMenuLabel>(bgColor, fontColor);
	labelGroup				= handedOver<hcMenuLabel>(bgColor, fontColor);
	labelGrid               = handedOver<hcMenuLabel>(bgColor, fontColor);
	labelIDstring			= handedOver<hcMenuLabel>(bgColor, fontColor);

	labelTime->position     	= Vec2D(0.7, 0.0);
	labelCR->position       	= Vec2D(0.7, -0.07);
	labelInstrument->position   = Vec2D(0.7, -0.14);
	labelModel->position		= Vec2D(0.7, -0.21);
	labelMethod->position		= Vec2D(0.7, -0.28);
	labelGroup->position		= Vec2D(0.7, -0.35);
	labelGrid->position         = Vec2D(0.7, -0.42);
	labelIDstring->position		= Vec2D(0.7, -0.49);

	rootMenuEntry.appendPayload(*sourceSurfaceIMG);
	rootMenuEntry.appendPayload(*photosphereIMG);
	rootMenuEntry.appendPayload(*labelTime);
	rootMenuEntry.appendPayload(*labelCR);
	rootMenuEntry.appendPayload(*labelInstrument);
	rootMenuEntry.appendPayload(*labelModel);
	rootMenuEntry.appendPayload(*labelMethod);
	rootMenuEntry.appendPayload(*labelGroup);
	rootMenuEntry.appendPayload(*labelGrid);
	rootMenuEntry.appendPayload(*labelIDstring);

	// the notice: empty lines and no bar until updateNotice() has something to say
	for(std::size_t i=0; i<noticeLabels.size(); ++i)
	{
		noticeLabels[i]				= handedOver<hcMenuLabel>(bgColor, fontColor);
		noticeLabels[i]->position	= Vec2D(0.0, noticeLineY[i]);
		rootMenuEntry.appendPayload(*noticeLabels[i]);
	}
	progressBar						= handedOver<hcMenuImage>();
	progressBar->loadSingleColor(noticeBarWidth, noticeBarHeight, noticeBarNone);
	progressBar->position			= Vec2D(0.0, noticeBarY);
	progressBar->size.maxRelWidth	= 0.8;
	rootMenuEntry.appendPayload(*progressBar);

	return true;
}

void InterplanetaryMagField::update()
{
	if(computing && computeEnded.load())
		finishComputing();

	if(pinCamToEarth)
	{
		Vec3D posE = earth->getPos(date);
		posE		*= drawScale;
		this->camera.setPos(posE);
		this->camera.lookat(Vec3D(0.0, 0.0, 0.0));
		this->camera.update();
	}

    hcStarSystem::update();

    DPFSSsolution *sol				= static_cast<HelioMagfield*>(sun)->activeSolutionPtr;

    if(sol != nullptr)
	{
		if(gridRadial != sol->dGrid->getRadial() || gridSlice != sol->dGrid->getSlice())
		{
			PRINTMSG(3, "the grid's slice: " + std::string(gridRadial ? "radial " : "spherical ") + std::to_string(gridSlice));
			sol->sun.extractCompoundFrag(*sol->dGrid);
			sol->dGrid->init(gridRadial, gridSlice);
			sol->appendObjectsToScene();
		}

		// parked (refactored at the gate): the visibility printed each frame
		//PRINTMSG(2, "grid visible: " + to_string(gridVisible) + ", invMap visible: " + to_string(showInvMapping) + ", forwMap visible: " + to_string(showForwMapping));
		sol->dGrid->setVisibility(gridVisible);
		sol->invMap->setVisibility(showInvMapping);
		sol->forwMap->setVisibility(showForwMapping);

		for(uint i=0; i<=sol->invMap->lastOccSlot(); ++i)
			if(sol->invMap->isSlotOccupied(i))
			{
				// valid: invMap's fragments are the Magline3D create3Dobject() appended - a copied DMagMapping's would
				// be plain hcDFragmentND<3, 9> (hcDObject3D.h, copies), and this cast undefined
				Magline3D *line = static_cast<Magline3D*>(&sol->invMap->fragmentAt(i));
				for(uint k=0; k<=trackedMaglines.lastOccSlot; ++k)
					if(trackedMaglines.isSlotOccupied(k))
						if(trackedMaglines[k].invPos == int(i))
							line->drawOptions.visible = showTrackedMaglines;
			}
	}

	// parked (refactored at the gate): the EIT image of the date's rotation shown in the wavelength F6 chooses, when
	// F5 shows them
    //if(EITobs != nullptr)
    //	for(uint i=0; i<EITobs->numElements; ++i)
    //	{
    //		const EITobservation &obs	= *EITobs->elements[i];
    //		const bool thisRotation		= date.getCarringtonRotationNum() == obs.rotInfo.CRnum;
    //		EITobs->setVisibility(obs.rotInfo.CRnum, W171, euvVisible && thisRotation && euvID == 0);
    //		EITobs->setVisibility(obs.rotInfo.CRnum, W195, euvVisible && thisRotation && euvID == 1);
    //		EITobs->setVisibility(obs.rotInfo.CRnum, W284, euvVisible && thisRotation && euvID == 2);
    //		EITobs->setVisibility(obs.rotInfo.CRnum, W304, euvVisible && thisRotation && euvID == 3);
    //	}

	// parked (refactored at the gate): the Earth's Parker spiral drawn
	//if(earth != nullptr)
	//	earth->plotParkerSpiral(date);

	if(ulysses != nullptr)
	{
		const InstULYSSES_SWICS *swics = dynamic_cast<InstULYSSES_SWICS*>(ulysses->getInstrument(INST_ULYSSES_SWICS));
		const hcFloat sws				= swics != nullptr && swics->getSpeed(date) != 0.0 ? swics->getSpeed(date) : 450000;
		ulysses->plotParkerSpiral(date, 2.5*r_sol, sws);
	}

	if(stereoA != nullptr)	stereoA->plotParkerSpiral(date);
	if(stereoB != nullptr)	stereoB->plotParkerSpiral(date);
	if(soho != nullptr)	soho->plotParkerSpiral(date);
	if(ace != nullptr)		ace->plotParkerSpiral(date);

    if(flares != nullptr)
    {
    	const DPFSSsolution *activeSolution = (static_cast<HelioMagfield*>(sun))->activeSolutionPtr;
    	const hcFloat minTheta	= activeSolution == nullptr ? 0.0 : PI/2.0 - asin(activeSolution->solver.grid->minSinLat);
    	const hcFloat maxTheta	= activeSolution == nullptr ? PI  : PI/2.0 - asin(activeSolution->solver.grid->maxSinLat);
    	flares->determineVisibility(date, flaresVisible, *photosphereIMG, minTheta, maxTheta);	// F3: those in progress
    }

    updateOverlay();
}

void InterplanetaryMagField::updateOverlay()
{
    DPFSSsolution *activeSolution 			= (static_cast<HelioMagfield*>(sun))->activeSolutionPtr;
    hcMenuLooseCollection &rootMenuEntry 	= static_cast<hcMenuLooseCollection&>(*overlay.root);
    bool changed							= false;	// a new image or label text: the canvas is drawn anew (below)

    const hcFloat minTheta	= activeSolution == nullptr ? 0.0 : PI/2.0 - asin(activeSolution->solver.grid->minSinLat);
	const hcFloat maxTheta	= activeSolution == nullptr ? PI  : PI/2.0 - asin(activeSolution->solver.grid->maxSinLat);

    // -----------------------------------------------------------------------------------------------------------------------------
	// --------------- backMapping -------------------------------------------------------------------------------------------------
	// -----------------------------------------------------------------------------------------------------------------------------

	stringstream text0, text1;
	if(activeSolution != nullptr)
	{
		const PFSSsolutionInfo &info 	= activeSolution->info;
		// parked (refactored at the gate): the maps looked for in the rotation's output folder, at 100 x 200
		//text0 << "../data/PFSS/output/" << info.CRnum << "/" << getFilename_magMappingImg(info, info.rss, true, true, 100, 200);
		text0 << getFilename_magMappingImg(info, info.rss, true, true, overlayNumTheta, overlayNumPhi);
		// parked (refactored at the gate): the map's name printed, whether it exists and whether it is new
		//PRINTMSG(3, text0.str() + (doesFileExist(text0.str()) ? " exists" : " does not exist") + (text0.str() != sourceSurfaceIMG_fn ? ", new" : ""));
		if(doesFileExist(text0.str()) && text0.str() != string(sourceSurfaceIMG_fn))
		{
			for(uint i=trackedMaglines.lastOccSlot+1; i-- > 0;)				// extract markings of maglines
				if(trackedMaglines.isSlotOccupied(i))						// from photosphere/source surface images
					trackedMaglines[i].extractScribbles();

			sourceSurfaceIMG_fn = text0.str();
			sourceSurfaceIMG->loadFromFile(text0.str().data());
			sourceSurfaceIMG->size.maxRelWidth = 0.5;
			changed = true;

			// parked (refactored at the gate): the image's other marks - the backmapped points - taken off before the new
			// image is loaded and put back after; stopped by "a strange error for hcSet<hcDObjectND<>>", not described
			//hcSet<hcScribble> marks(128);
			//for(int i=sourceSurfaceIMG->scribbles.lastOccSlot; i>=0; --i)
			//	if(sourceSurfaceIMG->scribbles.isSlotOccupied(i))
			//	{
			//		hcScribble &mark = sourceSurfaceIMG->scribbles[i];
			//		marks.appendElement(mark);
			//		sourceSurfaceIMG->extractScribble(mark);
			//	}
			//... the image loaded, as above
			//for(uint i=0; i<=marks.lastOccSlot; ++i)
			//	if(marks.isSlotOccupied(i))
			//	{
			//		sourceSurfaceIMG->appendScribble(marks[i]);
			//		marks.removeElement(marks[i]);
			//	}

			text0.str("");// load new photosphere image
			text0 << getFilename_magMappingImg(info, r_sol, true, true, overlayNumTheta, overlayNumPhi);
			photosphereIMG_fn = text0.str();
			photosphereIMG->loadFromFile(text0.str().data());
			photosphereIMG->size.maxRelWidth = 0.5;

			for(uint i=0; i<=trackedMaglines.lastOccSlot;++i)				// re-append markings of maglines
				if(trackedMaglines.isSlotOccupied(i))						// to photosphere/source surface images
					if(trackedMaglines[i].solution == activeSolution)
						trackedMaglines[i].appendScribbles();
		}
		else if(text0.str() != string(sourceSurfaceIMG_fn))
		{
			sourceSurfaceIMG_fn = text0.str();
			sourceSurfaceIMG->loadSingleColor(360, 180, char2RGBA8(100, 100, 100, 255));
			sourceSurfaceIMG->size.maxRelWidth = 0.5;
			changed = true;

			photosphereIMG_fn = text0.str();
			photosphereIMG->loadSingleColor(360, 180, char2RGBA8(100, 100, 100, 255));
			photosphereIMG->size.maxRelWidth = 0.5;
		}
	}

    Vec3D pos;
    Vec2D pos2D_ECL, pos2D_HGC;

    // subSolarPoint
    if(earth != nullptr)
    {
		pos         						= earth->getPos(date).convCoordCart2Spher();
		pos2D_ECL							= Vec2D(pos[2], PI/2-pos[1]);
		pos2D_HGC 							= hcTFcelECL2HGC(pos2D_ECL, date);
		subSolarPoint->newRelPosY 			= 0.0;
		subSolarPoint->newRelPosX 			= overlayPos(0, 2*PI, pos2D_HGC[0]);

    // earthParkerBackmapped
		pos         						= earth->getPos(date).convCoordCart2Spher();
		const hcFloat dPhi        						= parkerBackmapping(pos, 2.5*r_sol, 450000);
		pos2D_ECL							= Vec2D(cyclicPhi(pos[2]+dPhi), PI/2-pos[1]);
		pos2D_HGC 							= hcTFcelECL2HGC(pos2D_ECL, date);
		earthParkerBackmapped->newRelPosY 	= overlayPos(minTheta, maxTheta, PI/2 - pos2D_HGC[1]);
		earthParkerBackmapped->newRelPosX 	= overlayPos(0, 2*PI, pos2D_HGC[0]);
    }

    // ulyssesParkerBackmapped
    if(ulysses != nullptr)
	{
		pos         						= ulysses->getPos(date).convCoordCart2Spher();
		const hcFloat dPhi        						= parkerBackmapping(pos, 2.5*r_sol, 450000);
		pos2D_ECL							= Vec2D(cyclicPhi(pos[2]+dPhi), PI/2-pos[1]);
		pos2D_HGC 							= hcTFcelECL2HGC(pos2D_ECL, date);
		ulyssesParkerBackmapped->newRelPosY = overlayPos(minTheta, maxTheta, PI/2 - pos2D_HGC[1]);
		ulyssesParkerBackmapped->newRelPosX = overlayPos(0, 2*PI, pos2D_HGC[0]);
	}

    // stereoAbackmapped
    if(stereoA != nullptr)
    {
		pos         						= stereoA->getPos(date).convCoordCart2Spher();
		const hcFloat dPhi        						= parkerBackmapping(pos, 2.5*r_sol, 450000);
		pos2D_ECL							= Vec2D(cyclicPhi(pos[2]+dPhi), PI/2-pos[1]);
		pos2D_HGC 							= hcTFcelECL2HGC(pos2D_ECL, date);
		stereoAbackmapped->newRelPosY 		= overlayPos(minTheta, maxTheta, PI/2 - pos2D_HGC[1]);
		stereoAbackmapped->newRelPosX 		= overlayPos(0, 2*PI, pos2D_HGC[0]);
    }

	// stereoBbackmapped
    if(stereoB != nullptr)
    {
		pos         						= stereoB->getPos(date).convCoordCart2Spher();
		const hcFloat dPhi        						= parkerBackmapping(pos, 2.5*r_sol, 450000);
		pos2D_ECL							= Vec2D(cyclicPhi(pos[2]+dPhi), PI/2-pos[1]);
		pos2D_HGC 							= hcTFcelECL2HGC(pos2D_ECL, date);
		stereoBbackmapped->newRelPosY 		= overlayPos(minTheta, maxTheta, PI/2 - pos2D_HGC[1]);
		stereoBbackmapped->newRelPosX 		= overlayPos(0, 2*PI, pos2D_HGC[0]);
    }

    // -----------------------------------------------------------------------------------------------------------------------------
	// --------------- backMapping end----------------------------------------------------------------------------------------------
	// -----------------------------------------------------------------------------------------------------------------------------

    // --------------- labelTime -----------------------------------------
    text1.str("");
    text1 << setw(4) << date.year << "-" << setw(2) << setfill('0') << right << date.month+1 << "-" << setw(2) << setfill('0') << right << (date.dom+1);
    changed |= labelTime->setText(text1.str().data());

    // --------------- labelCR -------------------------------------------
    const int crNum = crInfoList::getCRnumber(date);
    text1.str("");
    text1 << "CR #: " << crNum;
    changed |= labelCR->setText(text1.str().data());

    // --------------- labelInstrument -----------------------------------
    text1.str("");
    text1 << "Instrument: " << (activeSolution == nullptr ? "N/A" : getStringFromOriginID(activeSolution->info.instrument));
    changed |= labelInstrument->setText(text1.str().data());

    // --------------- labelModel ----------------------------------------
	text1.str("");
	text1 << "Model: " << 	(activeSolution == nullptr ? "N/A" : getStringFromModelID(activeSolution->info.model));
	changed |= labelModel->setText(text1.str().data());

    // --------------- labelMethod ----------------------------------------
	text1.str("");
	text1 << "Method: " << 	(activeSolution == nullptr ? "N/A" : getStringFromMethodID(activeSolution->info.method));
	changed |= labelMethod->setText(text1.str().data());

	// --------------- labelGroup ----------------------------------------
	text1.str("");
	text1 << "computed by: " << (activeSolution == nullptr	? "N/A"	: getStringFromGroupID(activeSolution->info.group));
	changed |= labelGroup->setText(text1.str().data());

    // --------------- labelGrid ------------------------------------------
	text1.str("");
	text1 << "Grid: ";
	if(activeSolution == nullptr)
		text1 << "N/A";
	else
		text1 << activeSolution->getSolver().grid->numR << " x " << activeSolution->getSolver().grid->numTheta << " x " << activeSolution->getSolver().grid->numPhi;

	changed |= labelGrid->setText(text1.str().data());

    // --------------- labelID -------------------------------------------
	// parked (refactored at the gate): the solution's ID - its info's idString is gone, its file name names it now
	//changed |= labelIDstring->setText("ID: " + (activeSolution == nullptr ? std::string("N/A") : getFilename_pfssSolutionInfo(activeSolution->info)));

	changed |= updateNotice();

	// the canvas is cleared and drawn anew only when a label or an image may have changed its size - the old
	// pixels around a shorter text would stay otherwise. Moving marks redraw their image alone, and an
	// unchanged frame repaints nothing (hcMenu2D::draw)
	if(changed)
		rootMenuEntry.clearIMG();
}

void InterplanetaryMagField::createMaglineBundle(const Vec3D &pos, DPFSSsolution &solution)
{
	const uint numCircles 	= 3;
	const uint nL				= 10;
	const hcFloat rad			= 0.1;
	const hcFloat alpha		= 2*PI/nL;

	for(uint i=0; i<numCircles; ++i)
		for(uint j=0; j<nL; ++j)
		{
			const hcFloat angle		= j * alpha;
			const hcFloat offTheta	= i*rad*sin(angle);
			const hcFloat offPhi		= i*rad*cos(angle);
			hcFloat posTheta	= pos[1] + offTheta;
			hcFloat posPhi		= pos[2] + offPhi;

			if(posTheta < 0.0)
			{
				posTheta	= -posTheta;
				posPhi		+= PI;
			}
			else if(posTheta > PI)
			{
				posTheta	= posTheta - PI;
				posPhi		+= PI;
			}

			if(posPhi > 2*PI)		posPhi -= 2*PI;
			else if(posPhi < 0.0)	posPhi += 2*PI;

			const Vec3D startPos(pos[0], posTheta, posPhi);
			TrackedMagline *tracked			= handedOver<TrackedMagline>(this, &solution, startPos);	// to trackedMaglines
			const DPFSSsolution *activeSolution 	= (static_cast<HelioMagfield*>(sun))->activeSolutionPtr;
			if(&solution == activeSolution)
				tracked->magline->drawOptions.visible = true;
			trackedMaglines.appendElement(*tracked);

			if(i==0)	break;
		}
	solution.appendObjectsToScene();
}

void InterplanetaryMagField::clearTrackedMaglines()
{
	for(uint i=trackedMaglines.lastOccSlot+1; i-- > 0;)		// descending order because scribbles overwrite each other and the canvas
		if(trackedMaglines.isSlotOccupied(i))
		{
			const TrackedMagline &magl	= trackedMaglines[i];
			DPFSSsolution *sol		= magl.solution;
			DMagMapping &inv		= *sol->invMap;
			sol->sun.extractCompoundFrag(inv);			// the sun lends the map's lines: not while one is removed
			trackedMaglines[i].removeFromSolution();
			trackedMaglines.removeElement(trackedMaglines[i]);
			sol->appendObjectsToScene();				// IM3: the map was left out of the sun
		}
}

void InterplanetaryMagField::getMagneticConnection_stereoA()
{
	// ---------------- STEREO-A magnetic connection -----------------------------------------------------------------
	if(stereoA == nullptr)
		return;
	HelioMagfield *hMagfield		= (static_cast<HelioMagfield*>(sun));
	const DPFSSsolution *activeSolution 	= hMagfield->activeSolutionPtr;

	const Vec3D posECL_s 	= stereoA->getPos(date).convCoordCart2Spher();
	const hcFloat dPhi 	= parkerBackmapping(posECL_s, 2.5*r_sol, 450000);

	const Vec2D pos(cyclicPhi(posECL_s[2]+dPhi), PI/2.0-posECL_s[1]);
	const Vec2D posCar2D	= hcTFcelECL2HGC(pos, date);
	const Vec3D posCar3D(2.5*r_sol, PI/2.0-posCar2D[1], posCar2D[0]);

	const crListElement *currCR   = hMagfield->crInfo.getcrListElement(static_cast<uint>(crInfoList::getCRnumber(date)));
	if(currCR == nullptr)	return;

	clearTrackedMaglines();

	for(uint i=0; i<currCR->numWSO; ++i)		createMaglineBundle(posCar3D, hMagfield->solutions[static_cast<uint>(currCR->WSO_solution[i])]);
	for(uint i=0; i<currCR->numKPVT; ++i)		createMaglineBundle(posCar3D, hMagfield->solutions[static_cast<uint>(currCR->KPVT_solution[i])]);
	for(uint i=0; i<currCR->numMDI; ++i)		createMaglineBundle(posCar3D, hMagfield->solutions[static_cast<uint>(currCR->MDI_solution[i])]);
	for(uint i=0; i<currCR->numMDIDAILY; ++i)	createMaglineBundle(posCar3D, hMagfield->solutions[static_cast<uint>(currCR->MDIDAILY_solution[i])]);
	for(uint i=0; i<currCR->numGONG; ++i)		createMaglineBundle(posCar3D, hMagfield->solutions[static_cast<uint>(currCR->GONG_solution[i])]);
	for(uint i=0; i<currCR->numHMI; ++i)		createMaglineBundle(posCar3D, hMagfield->solutions[static_cast<uint>(currCR->HMI_solution[i])]);

	for(uint i=0; i<=trackedMaglines.lastOccSlot;++i)
		if(trackedMaglines.isSlotOccupied(i))
			if(trackedMaglines[i].solution == activeSolution)
				trackedMaglines[i].appendScribbles();
}

void InterplanetaryMagField::getMagneticConnection_stereoB()
{
	// ---------------- STEREO-B magnetic connection -----------------------------------------------------------------
	if(stereoB == nullptr)
		return;
	HelioMagfield *hMagfield		= (static_cast<HelioMagfield*>(sun));
	const DPFSSsolution *activeSolution 	= hMagfield->activeSolutionPtr;

	const Vec3D posECL_s 	= stereoB->getPos(date).convCoordCart2Spher();
	const hcFloat dPhi 	= parkerBackmapping(posECL_s, 2.5*r_sol, 450000);

	const Vec2D pos(cyclicPhi(posECL_s[2]+dPhi), PI/2.0-posECL_s[1]);
	const Vec2D posCar2D	= hcTFcelECL2HGC(pos, date);
	const Vec3D posCar3D(2.5*r_sol, PI/2.0-posCar2D[1], posCar2D[0]);

	const crListElement *currCR   = hMagfield->crInfo.getcrListElement(static_cast<uint>(crInfoList::getCRnumber(date)));
	if(currCR == nullptr)	return;

	clearTrackedMaglines();

	for(uint i=0; i<currCR->numWSO; ++i)		createMaglineBundle(posCar3D, hMagfield->solutions[static_cast<uint>(currCR->WSO_solution[i])]);
	for(uint i=0; i<currCR->numKPVT; ++i)		createMaglineBundle(posCar3D, hMagfield->solutions[static_cast<uint>(currCR->KPVT_solution[i])]);
	for(uint i=0; i<currCR->numMDI; ++i)		createMaglineBundle(posCar3D, hMagfield->solutions[static_cast<uint>(currCR->MDI_solution[i])]);
	for(uint i=0; i<currCR->numMDIDAILY; ++i)	createMaglineBundle(posCar3D, hMagfield->solutions[static_cast<uint>(currCR->MDIDAILY_solution[i])]);
	for(uint i=0; i<currCR->numGONG; ++i)		createMaglineBundle(posCar3D, hMagfield->solutions[static_cast<uint>(currCR->GONG_solution[i])]);
	for(uint i=0; i<currCR->numHMI; ++i)		createMaglineBundle(posCar3D, hMagfield->solutions[static_cast<uint>(currCR->HMI_solution[i])]);

	for(uint i=0; i<=trackedMaglines.lastOccSlot;++i)
		if(trackedMaglines.isSlotOccupied(i))
			if(trackedMaglines[i].solution == activeSolution)
				trackedMaglines[i].appendScribbles();
}

void InterplanetaryMagField::draw(float timediff, GLuint programID)
{
    hcStarSystem::draw(timediff, programID);
    if(overlay.visible)
        overlay.draw();
}

void InterplanetaryMagField::screenshot(const string &filename)
{
	const uint width 		= 700;
	const uint height 	= 700;
	std::vector<BYTE> pixels(static_cast<size_t>(3) * width * height);

	checkOGLError("InterplanetaryMagField::screenshot start");
	hcImageRGBA img(width, height);
	glReadBuffer(GL_FRONT);
	glReadPixels(0, 0, width, height, GL_RGB, GL_UNSIGNED_BYTE, pixels.data());
	checkOGLError("InterplanetaryMagField::screenshot getpixels");

	for(uint x=0; x<width; ++x)
		for(uint y=0; y<height; ++y)
		{
			const uint index 	= (y*width + x)*3;
			const BYTE r 		= pixels[index];
			const BYTE g 		= pixels[index+1];
			const BYTE b 		= pixels[index+2];
			img(x,y) 	= char2RGBA8(r, g, b, 255);
		}
	img.save(filename.data());
}

void InterplanetaryMagField::screenshotCompilation(GLFWwindow *window)
{
	const Vec3D posE(80.0, 0.0, 0.0);
	this->camera.setPos(posE);
	this->camera.lookat(Vec3D(0.0, 0.0, 0.0));
	this->camera.projection.changeFOV(0.001f);
	this->camera.update();
	overlay.visible 		= false;

	HelioMagfield *helioMagfield 	= static_cast<HelioMagfield*>(sun);
    helioMagfield->loadSolutionsFromSuperconfig();
    for(uint j=0; j<=helioMagfield->solutions.lastOccSlot; ++j)
		if(helioMagfield->solutions.isSlotOccupied(j))
			helioMagfield->solutions[j].setVisibility(false);

    stringstream filename;

	showInvMapping 	= true;
	showForwMapping	= true;
	gridVisible		= false;
	gridRadial		= false;

	uint i=0;
	while (i <= helioMagfield->solutions.lastOccSlot)
	{
		if(helioMagfield->solutions.isSlotOccupied(i))
		{
			if(helioMagfield->activeSolutionPtr != nullptr)	helioMagfield->activeSolutionPtr->setVisibility(false);
			helioMagfield->activeSolutionPtr = &(helioMagfield->solutions[i]);
			helioMagfield->activeSolutionPtr->setVisibility(true);
			gridSlice 	= helioMagfield->activeSolutionPtr->info.numR-1;
			date 		= helioMagfield->activeSolutionPtr->info.timeStart + 1000;

			glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT | GL_STENCIL_BUFFER_BIT);
			draw(1.0, 12);
	        glfwSwapBuffers(window);

			filename.str("");
			filename << getFilename_pfssSolutionInfo(helioMagfield->activeSolutionPtr->info) << ".bmp";
			screenshot(filename.str());
		}
		++i;
	}

	// parked (refactored at the gate): the solar system's views instead - from above out to the Voyagers, Pluto,
	// Jupiter and the Earth, and Jupiter's orbit seen in the ecliptic in 2006 - each saved under its name, the overlay
	// hidden, from 2012
	//struct View { Vec3D pos; Vec3D up; const char *file; };
	//const View views[] = {{Vec3D(0.0, 0.0, 30000.0), Vec3D(0.0, -1.0, 0.0), "solarsystem_all.bmp"},
	//                      {Vec3D(0.0, 0.0, 11500.0), Vec3D(0.0, -1.0, 0.0), "solarsystem_pluto.bmp"},
	//                      {Vec3D(0.0, 0.0,  1500.0), Vec3D(0.0, -1.0, 0.0), "solarsystem_jupiter.bmp"},
	//                      {Vec3D(0.0, 0.0,   290.0), Vec3D(0.0, -1.0, 0.0), "solarsystem_earth.bmp"},
	//                      {Vec3D(0.0, -1300.0, 0.0), Vec3D(0.0, 0.0, -1.0), "solarsystem_jupiter_inecliptic.bmp"},
	//                      {Vec3D(0.0, 0.0, 30000.0), Vec3D(0.0, -1.0, 0.0), "solarsystem_all.bmp"}};
	//date = hcDate(2012, 0, 0, 0, 0, 0);
	//for(const View &view : views)
	//{
	//	if(view.up[2] != 0.0)	date = hcDate(2006, 0, 0, 0, 0, 0);
	//	camera.setPos(view.pos);
	//	camera.lookat(Vec3D(0.0, 0.0, 0.0));
	//	camera.right	= Vec3D(-1.0, 0.0, 0.0);
	//	camera.up		= view.up;
	//	camera.projection.changeFOV(1);
	//	camera.update();
	//	glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT | GL_STENCIL_BUFFER_BIT);
	//	draw(1.0, 12);
	//	glfwSwapBuffers(window);
	//	screenshot(view.file);
	//}
}

void InterplanetaryMagField::control(GLFWwindow *window, int128 dt, double scrollX, double scrollY, bool updateCamera)
{
    hcStarSystem::control(window, dt, scrollX, scrollY, updateCamera);

    if(overlay.visible)
        overlay.userInput();
}

void InterplanetaryMagField::bindKeys()
{
    keys.onPress(GLFW_KEY_F2,  "show or hide the overlay",                    [this]{ overlay.visible = !overlay.visible; });
    keys.onPress(GLFW_KEY_F3,  "show or hide the flares",                     [this]{ flaresVisible = !flaresVisible; });
    keys.onPress(GLFW_KEY_F5,  "show or hide the EUV images",                 [this]{ euvVisible = !euvVisible; });
    keys.onPress(GLFW_KEY_F6,  "the next EUV image",                          [this]
    {
        if(		euvID == 0)	euvID = 1;
        else if(euvID == 1)	euvID = 2;
        else if(euvID == 2)	euvID = 3;
        else if(euvID == 3)	euvID = 0;
    });
    keys.onPress(GLFW_KEY_F8,  "the grid's next slice",                       [this]{ cycleGridSlice(); });
    keys.onPress(GLFW_KEY_F9,  "show or hide the computational grid",         [this]{ gridVisible = !gridVisible; });
    keys.onPress(GLFW_KEY_F10, "show or hide the field lines traced from the source surface",
                 [this]{ showInvMapping = !showInvMapping; });
    keys.onPress(GLFW_KEY_F11, "show or hide the field lines traced from the photosphere",
                 [this]{ showForwMapping = !showForwMapping; });
    keys.onPress(GLFW_KEY_F12, "show or hide the tracked field lines",        [this]{ showTrackedMaglines = !showTrackedMaglines; });
    keys.onPress(GLFW_KEY_HOME, "the start view",                             [this]{ startView(); });
    keys.onPress(GLFW_KEY_I,   "load the superconfig's solutions",            [this]
    {
        if(!busyComputing("loading the solutions"))
            loadSolutions();
    });
    keys.onPress(GLFW_KEY_G,   "screenshot compilation",                      [this](const InputEvent &event)
    {
        if(!busyComputing("the screenshots"))
            screenshotCompilation(event.window);
    });
    keys.onPress(GLFW_KEY_X,   "compute the rotations in ../data/PFSS/input/ while the program goes on",
                 [this]{ (void)startComputing(); });
    keys.onPress(GLFW_KEY_Y,   "render the cover image to test.bmp, then end the program", [this](const InputEvent &event)
    {
        if(!busyComputing("the cover image"))
            coverImageAndExit(event.window);
    });
    keys.onPress(GLFW_KEY_T,   "pin the camera to the Earth, or free it",     [this]{ pinCamToEarth = !pinCamToEarth; });
    keys.onPress(GLFW_KEY_C,   "STEREO-A's magnetic connection",              [this]{ getMagneticConnection_stereoA(); });
    keys.onPress(GLFW_KEY_U,   "dark or light background",                    [this]
    {
        darkTheme = !darkTheme;

        if(darkTheme)	glClearColor(0.2f, 0.2f, 0.2f, 1.0f);
        else			glClearColor(1.0f, 1.0f, 1.0f, 1.0f);
    });
    keys.onPress(GLFW_KEY_V,   "STEREO-B's magnetic connection",              [this]{ getMagneticConnection_stereoB(); });
    keys.onPress(GLFW_KEY_PAGE_UP,   "the rotation's next solution",
                 [this]{ static_cast<HelioMagfield*>(sun)->toggleSolutions(date, true); });
    keys.onPress(GLFW_KEY_PAGE_DOWN, "the rotation's previous solution",
                 [this]{ static_cast<HelioMagfield*>(sun)->toggleSolutions(date, false); });
}

void InterplanetaryMagField::cycleGridSlice()
{
	const DPFSSsolution *sol = static_cast<HelioMagfield*>(sun)->activeSolutionPtr;
	if(sol != nullptr)
	{
		if(gridRadial)
		{
			gridRadial 	= false;
			gridSlice	= 0;
		}
		else
		{
			if(gridSlice == 0)
				gridSlice = sol->info.numR-1;
			else
			{
				gridSlice 	= 0;
				gridRadial 	= true;
			}
		}
	}
}

void InterplanetaryMagField::loadSolutions()
{
	HelioMagfield *helioMagfield = static_cast<HelioMagfield*>(sun);
	helioMagfield->loadSolutionsFromSuperconfig();
	// parked (refactored at the gate): the rotations computed instead (X does), the EIT images of the loaded rotations
	//HelioMagfield::batchRotationComputing("../data/PFSS/input");
	//EITobs->appendObservedRotations(helioMagfield);
    if(helioMagfield->activeSolutionPtr != nullptr)
    {
    	date = helioMagfield->activeSolutionPtr->info.timeStart;
    	date += 1000;
    }
}

void InterplanetaryMagField::loadStoredSolutions()
{
	std::error_code noFile;
	if(std::filesystem::exists(getFilename_superconfig(), noFile))
		loadSolutions();
	else
		PRINTMSG(0, "no '" + getFilename_superconfig() + "': no PFSS solution computed yet (X computes one)");
}

void InterplanetaryMagField::startView()
{
	pinCamToEarth = false;
	if(static_cast<HelioMagfield*>(sun)->activeSolutionPtr != nullptr)
	{
		showInvMapping	= true;
		showForwMapping	= true;
		camera.setPos(Vec3D(closeUpDistance * std::cos(closeUpElevation), 0.0, closeUpDistance * std::sin(closeUpElevation)));
		camera.lookat(Vec3D(0.0, 0.0, 0.0), Vec3D(0.0, 0.0, 1.0));
		camera.projection.changeFOV(closeUpFov);
	}
	else
	{
		camera.setPos(Vec3D(0.0, 0.0, overviewHeight));			// as hcStarSystem makes it
		camera.lookat(Vec3D(0.0, 0.0, 0.0));
		camera.projection.changeFOV(overviewFov);
	}
	camera.update();
}

bool InterplanetaryMagField::busyComputing(const string &what) const
{
	if(computing)
		PRINTMSG(0, what + " has to wait: the PFSS computation is running");
	return computing;
}

bool InterplanetaryMagField::startComputing()
{
	if(busyComputing("another computation"))
		return false;
	const string inDir = magnetogramDir();
	if(HelioMagfield::numMagnetograms(inDir) == 0)
	{
		PRINTERR("no magnetogram in '" + inDir + "': tools/fetch_external.sh demo downloads one");
		return false;
	}
	return startComputing([inDir](hcProgress &progress){ return HelioMagfield::batchRotationComputing(inDir, &progress); });
}

bool InterplanetaryMagField::startComputing(std::function<bool(hcProgress &)> job)
{
	if(busyComputing("another computation"))
		return false;

	computeEnded.store(false);
	computeSucceeded.store(false);
	computeProgress.clearStopRequest();		// here, not on the thread: a stop asked right after this call holds
	lastComputeFailed	= false;
	try
	{
		computeThread = std::thread([this, job = std::move(job)]
		{
			bool loadNow = false;
			try
			{
				loadNow = job(computeProgress);
			}
			catch(const std::exception &e)						// a CUDA error is thrown (cuda_interface)
			{
				PRINTERR(string("the computation stopped on an error: ") + e.what());
			}
			computeSucceeded.store(loadNow);
			computeEnded.store(true);							// the last act: update() joins after it
		});
	}
	catch(const std::system_error &e)
	{
		PRINTERR(string("the computation's thread could not be started: ") + e.what());
		lastComputeFailed = true;
		return false;
	}
	computing = true;
	PRINTMSG(0, "computing on a thread of its own: the program goes on");
	return true;
}

void InterplanetaryMagField::stopComputing()
{
	if(!computing)
		return;
	computeProgress.requestStop();
	if(computeThread.joinable())
		computeThread.join();
	if(computeProgress.snapshot().running)						// a job that did not get to its end
		computeProgress.finish();
	computing = false;
	PRINTMSG(0, "the PFSS computation was stopped");
}

void InterplanetaryMagField::finishComputing()
{
	if(computeThread.joinable())
		computeThread.join();
	if(computeProgress.snapshot().running)
		computeProgress.finish();
	computing = false;

	const HelioMagfield *helioMagfield = static_cast<HelioMagfield*>(sun);
	if(computeSucceeded.load())
	{
		loadSolutions();
		startView();
		sourceSurfaceIMG_fn.clear();		// the overlay's maps may have been made since they were last looked
		photosphereIMG_fn.clear();			// for - a solution loaded before its maps were there: read them anew
	}
	lastComputeFailed = !computeSucceeded.load() || helioMagfield->solutions.numOccupiedSlots == 0;
	PRINTMSG(0, lastComputeFailed	? "the PFSS computation ended without a solution to show"
									: "the PFSS computation is done: its solutions are loaded");
}

InterplanetaryMagField::Notice InterplanetaryMagField::composeNotice(bool solutionLoaded, bool isComputing, bool lastRunFailed,
																	  uint magnetograms, const hcProgress::Snapshot &progress)
{
	Notice notice;
	if(isComputing)
	{
		if(!progress.running || progress.step == 0)				// the thread has not begun its first step
		{
			notice.lines[0] = "Computing the PFSS solution - starting";
			notice.bar		= 0.0;
			return notice;
		}
		notice.lines[0] = "Computing the PFSS solution - step " + to_string(progress.step) + " of " + to_string(progress.steps);
		notice.lines[1] = progress.label;
		notice.bar		= progress.fraction;
		notice.lines[2] = progress.detail;
		const double left = progress.secondsLeftInStep();
		notice.lines[3] = to_string(std::lround(progress.fraction * 100)) + " %  -  " + clockTime(progress.secondsInStep)
						+ " in this step" + (left < 0.0 ? "" : ", about " + clockTime(left) + " left")
						+ "  -  " + clockTime(progress.secondsInRun) + " in all";
		return notice;
	}
	if(solutionLoaded)
		return notice;											// the picture says it

	if(lastRunFailed)
	{
		notice.lines[0] = "The computation ended without a PFSS solution.";
		notice.lines[1] = "The terminal says why. X tries again.";
		return notice;
	}
	if(magnetograms == 0)
	{
		notice.lines[0] = "No PFSS solution yet, and no magnetogram to compute one from.";
		notice.lines[1] = "tools/fetch_external.sh demo  downloads the map of CR 2066.";
		notice.lines[2] = "Then X computes the solution.";
		return notice;
	}
	// every line under 64 characters: a label wider than the window is left out, and said so every frame
	notice.lines[0] = "No PFSS solution of the Sun's magnetic field is computed yet.";
	notice.lines[1] = "X computes it from the " + to_string(magnetograms) + (magnetograms == 1 ? " magnetogram" : " magnetograms")
					+ " in data/PFSS/input/.";
#ifdef CUDA
	notice.lines[2] = "This build solves on the GPU (CUDA): about 15 minutes a map.";
#else
	notice.lines[2] = "Warning: no CUDA - on the CPU possibly several hours a map.";
#endif
	notice.lines[3] = "The program stays usable meanwhile.";
	return notice;
}

bool InterplanetaryMagField::updateNotice()
{
	const auto now = std::chrono::steady_clock::now();
	if(now - magnetogramsCountedAt > std::chrono::seconds(2))	// a download may arrive while the program runs
	{
		magnetogramsFound		= HelioMagfield::numMagnetograms(magnetogramDir());
		magnetogramsCountedAt	= now;
	}

	const HelioMagfield *helioMagfield	= static_cast<HelioMagfield*>(sun);
	const Notice notice					= composeNotice(helioMagfield->solutions.numOccupiedSlots > 0, computing,
														lastComputeFailed, magnetogramsFound, computeProgress.snapshot());
	bool changed = false;
	for(std::size_t i=0; i<noticeLabels.size(); ++i)
		changed |= noticeLabels[i]->setText(notice.lines[i]);

	const long columns	= barColumns(notice.bar);
	const long shown	= barColumns(shownNotice.bar);
	if(columns != shown)
	{
		paintBar(*progressBar, columns);
		changed |= (columns < 0) != (shown < 0);				// a bar that comes or goes: the canvas anew
	}
	shownNotice = notice;
	return changed;
}

void InterplanetaryMagField::parkedRotationAnalyses()
{
	// parked (refactored at the gate): one rotation's solution loaded instead
	//helioMagfield->loadSolutionFromConfigFile("../data/PFSS/output/2066/2066_MDI_Kiel_PFSS2.50_GridSph_35x87x175_config.cfg");
	// parked: the rotations computed here on the key X, and the window asked to close after them - X is startComputing()
	// now, on a thread, and the program goes on
	//HelioMagfield::batchRotationComputing("../data/PFSS/input/");
	//glfwSetWindowShouldClose(window, GLFW_TRUE);	// the program ended after that frame: exit(1) before (decided at the gate)
	return;

	// parked (refactored at the gate), unreachable since the return above (an exit(1) before): the analyses that once
	// followed the rotations - other solution batches, Xu and Borovsky's solar-wind classification against the PFSS
	// maps for ACE (STEREO-A and -B commented) over three periods, the coronagraph analysis of SOHO's images - each
	// a step of a former study; they still compile against today's code.
	//PFSSsolution solution;
	//solution.setOutDir("../data/PFSS/output");
	//solution.computeKielGrid("../data/PFSS/input/period1/synop_Ml_0.2071.fits", "", 2.2*r_sol, 35, 1.1);
	//solution.batchKielGrid("../data/PFSS/input", 2.5*r_sol, 35, 200, 400, true, 1.0);
	//solution.batchFootpointAnalysisAllComputed();
	//solution.batchFootpointAnalysis("../data/PFSS/input", 2.5*r_sol, 35, METH_SHC, 1.0, 9);
	const SWregime ICME_STEREOA("../data/icme/icme_list_stereo_jian", SC_STEREOA);
	const SWregime ICME_STEREOB("../data/icme/icme_list_stereo_jian", SC_STEREOB);
	SWregime ICME_ACE("../data/icme/icme_list_ace_cane-richardson_orig", SC_ACE);
	const string dirdata	= "../data/PFSS/output";
	const string dirout 	= "../data/magana";

	for(uint i=1; i<2;++i)						// the second period only
	{
		hcDate start, end;
		std::vector<uint> excludedRot;			// rotations left out
		if(i==0)								// period 1 (CR2040-CR2055)
		{
			start 		= hcDate(2006, 1, 16, 12,0,0);
			end			= hcDate(2007, 3, 24, 12,0,0);
			excludedRot	= {2040, 2044, 2046, 2047, 2050, 2053};
		}
		else if(i==1)							// period 2 (CR2066-CR2075)
		{
			start 	= hcDate(2008, 0, 25, 12,0,0);
			end		= hcDate(2008, 9, 10, 12,0,0);
		}
		else									// period 3 (CR2133-CR2142)
		{
			start	= hcDate(2013, 1, 0,  0, 0, 0);
			end		= hcDate(2013, 9, 20, 0, 0, 0);
		}
		const auto numExcluded = static_cast<uint>(excludedRot.size());

		if(ace != nullptr)
		{
			hcSpacecraft &sc				= *ace;
			auto *instMag					= dynamic_cast<InstACE_MAG_4min*>(sc.getInstrument(INST_ACE_MAG4MIN));
			auto *instXB					= dynamic_cast<InstACE_SWESWI*>(sc.getInstrument(INST_ACE_SWESWI));
			batchXuBorovsky(dirdata, dirout, instMag, instXB, ICME_ACE, start, end, numExcluded, excludedRot.data());
			PRINTMSG(0, "done batch XuBorovsky for ACE");
		}

		// STEREO-A's and -B's, from the second period on
		//for(hcDSpacecraft *craft : {stereoA, stereoB})
		//	if(craft != nullptr && i>0)
		//	{
		//		auto *instMag	= dynamic_cast<InstSTEREO_MAG_1min*>(craft->getInstrument(INST_STEREO_MAG1MIN));
		//		auto *instXB	= dynamic_cast<InstSTEREO_PLASTIC_1min*>(craft->getInstrument(INST_STEREO_PLASTIC));
		//		batchXuBorovsky(dirdata, dirout, instMag, instXB, craft == stereoA ? ICME_STEREOA : ICME_STEREOB,
		//						start, end, numExcluded, excludedRot.data());
		//	}
	}
	return;										// an exit(1) as well

	const HelioMagfield *helioMagfield	= static_cast<HelioMagfield*>(sun);
	[[maybe_unused]] const string dir	= helioMagfield->workDir + "/output";	// the parked analysis's
	hcSpacecraft &sc				= *soho;
	const auto *lascoc1					= static_cast<Imager*>(sc.getInstrument(INST_SOHO_LASCOC1));
	const auto *eit171					= static_cast<Imager*>(sc.getInstrument(INST_SOHO_EIT171));
	const auto *eit195					= static_cast<Imager*>(sc.getInstrument(INST_SOHO_EIT195));
	const auto *eit284					= static_cast<Imager*>(sc.getInstrument(INST_SOHO_EIT284));
	const auto *eit304					= static_cast<Imager*>(sc.getInstrument(INST_SOHO_EIT304));
	if(lascoc1==nullptr || eit171==nullptr || eit195==nullptr || eit284==nullptr || eit304==nullptr)
	{
		PRINTERR("an imager of SOHO's is missing: LASCO C1 " + std::to_string(lascoc1 != nullptr) + ", EIT 171 "
				 + std::to_string(eit171 != nullptr) + ", 195 " + std::to_string(eit195 != nullptr) + ", 284 "
				 + std::to_string(eit284 != nullptr) + ", 304 " + std::to_string(eit304 != nullptr));
		return;
	}

	// the dates analysed: 2008-08-01, or twice a year from 1997 to 2006
	std::vector<hcDate> analysed = {hcDate("2008-08-01T102200Z")};
	//analysed = {hcDate("1997-01-09T151011Z"), hcDate("1997-03-09T151011Z"), hcDate("1997-05-09T151011Z"),
	//            hcDate("1997-07-09T151011Z"), hcDate("1997-09-09T151011Z"), hcDate("1997-11-09T151011Z")};
	//for(int year = 1998; year <= 2006; ++year)
	//	for(const char *monthDay : {"-01-09T151011Z", "-07-09T151011Z"})
	//		analysed.push_back(hcDate(std::to_string(year) + monthDay));
	hcSortedList<hcDate> dates;					// not owning: the vector keeps them
	for(hcDate &analysedDate : analysed)
		dates.insertElement(analysedDate);
	//PFSSsolution solution;
	//solution.setOutDir(dir.data());
	//for(const hcFloat sourceSurfaceRatio : {1.0, 1.5, 2.0})
	//	solution.batchCoronagraphAnalysis(dates, helioMagfield->rotAxis, 50, 100, 50, *lascoc1, *eit284, sourceSurfaceRatio);

	Vec3D posSoho 	= soho->getPos(date);
	posSoho 		*= drawScale;
	camera.setPos(posSoho);
	camera.lookat(Vec3D(0.0, 0.0, 0.0), Vec3D(0.0, 0.0, 1.0));
	camera.update();
}

void InterplanetaryMagField::coverImageAndExit(GLFWwindow *window)
{
    const HelioMagfield *helioMagfield = static_cast<HelioMagfield*>(sun);
    if(helioMagfield->activeSolutionPtr == nullptr)	// IM5: dereferenced below unchecked - Y before I crashed
    {
    	PRINTERR("no active solution to render: load one first (I)");
    	return;
    }

	// parked (refactored at the gate): the cover image instead - a solution of CR 2071 on an elliptical grid, its
	// lines projected over the coronagraph's view of 2008-07-01 (PFSSsolution::createProjectedView)
	//helioMagfield->loadSolutionFromConfigFile("../data/PFSS/output/2071/2071_MDI_Kiel_PFSS2.00_GridEll1.50_35x87x175_config.cfg");
	//for(uint i=0; i<=helioMagfield->solutions.lastOccSlot; ++i)
	//	if(helioMagfield->solutions.isSlotOccupied(i))
	//	{
	//		helioMagfield->activeSolutionPtr = &helioMagfield->solutions[i];
	//		break;
	//	}
	//hcImageRGBA phot, cor;
	//helioMagfield->activeSolutionPtr->createProjectedView(cor, 1190, 910, 40, 20, phot, sun->rotAxis, 2.75*r_sol,
	//                                                      hcDate(2008, 6, 0, 12, 0, 0), true);
	//glfwSetWindowShouldClose(window, GLFW_TRUE);
	//return;

	// parked (refactored at the gate): the camera at the Earth instead
	//const Vec3D posE = earth->getPos(date) * drawScale;
	const Vec3D posE(15.0, 0.0, 0.0);
	this->camera.setPos(posE);
	this->camera.lookat(Vec3D(0.0, 0.0, 0.0));
	this->camera.projection.changeFOV(0.23f);
	this->camera.update();
	overlay.visible 		= false;

	// parked (refactored at the gate): the image named after the solution
	//const string filename = getFilename_pfssSolutionInfo(helioMagfield->activeSolutionPtr->info) + ".bmp";
	const string filename = "test.bmp";
	screenshot(filename);

	showInvMapping 	= true;
	showForwMapping	= true;
	gridVisible		= false;
	gridRadial		= false;

	date 			= helioMagfield->activeSolutionPtr->info.timeStart + 1000;

	glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT | GL_STENCIL_BUFFER_BIT);
	draw(1.0, 12);
	glfwSwapBuffers(window);
	screenshot(filename);
	glfwSetWindowShouldClose(window, GLFW_TRUE);	// the program ends after this frame: exit(1) before (decided at the gate)

	// parked (refactored at the gate), after the end above: the superconfig's solutions loaded and the active one
	// mapped both ways for the overlay, the EIT images appended, the date set to its start
	//helioMagfield->loadSolutionsFromSuperconfig();
	//if(helioMagfield->activeSolutionPtr != nullptr)
	//{
	//	helioMagfield->activeSolutionPtr->multiMapSolution(overlayNumTheta, overlayNumPhi, true, true, true);
	//	helioMagfield->activeSolutionPtr->multiMapSolution(overlayNumTheta, overlayNumPhi, true, true, false);
	//}
	//EITobs->appendObservedRotations(helioMagfield);
	//date = helioMagfield->activeSolutionPtr->info.timeStart + 1000;
}


void InterplanetaryMagField::dump() const
{
	PRINTMSG(0, "--- Dumping InterplanetarymagField:\n");
    hcSolarSystem::dump();
}


