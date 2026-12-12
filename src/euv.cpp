#include "src/euv.h"

#include <charconv>
#include <memory>
#include <random>
#include <regex>

using namespace std;

//------------------------------------------------------------------------------------------------------------
//------------------------------------------------------------------------------------------------------------
//------------------------------------------------------------------------------------------------------------
//
//                          EUVdata
//
//------------------------------------------------------------------------------------------------------------
//------------------------------------------------------------------------------------------------------------
//------------------------------------------------------------------------------------------------------------

EUVdata::EUVdata(const std::string &filename)
{
	init(filename);
}

void EUVdata::initNULL()
{
	crNum 			= 0;
	wavelength		= 0;
	height			= 0.0;
	data.clear();
}

void EUVdata::clear()
{
	data.clear();
	initNULL();
}

bool EUVdata::init(const std::string &filename)
{
	clear();

	if(!checkFileEx(filename.data(), "EUVdata::init"))
		return false;

	static const regex re(".*CR([0-9]{4})_([0-9]{3}).*.fits", std::regex_constants::icase);	// rotation, wavelength

	smatch what;
	if (!data.load(filename) || !regex_match(filename, what, re))
	{
		PRINTERR("'" + filename + "' is no EUV map (CRnnnn_www...fits)");
		return false;
	}

	for(uint x=0; x<data.width; ++x)
		for(uint y=0; y<data.height; ++y)
			if(data(x,y) < 0.0)
				data(x,y) = 1E-20;

	const string cr = what[1], wl = what[2];
	from_chars(cr.data(), cr.data() + cr.size(), crNum);
	from_chars(wl.data(), wl.data() + wl.size(), wavelength);
	height				= 1300000;	// TODO adjust for different wavelengths

	return true;
}

void EUVdata::dump() const
{
	printf("Dump EUVdata:\n");
	printf("wavelength:\t%u Angstroem\n", wavelength);
	data.dump();
}

//------------------------------------------------------------------------------------------------------------
//------------------------------------------------------------------------------------------------------------
//------------------------------------------------------------------------------------------------------------
//
//                          EUVmapSolution
//
//------------------------------------------------------------------------------------------------------------
//------------------------------------------------------------------------------------------------------------
//------------------------------------------------------------------------------------------------------------

#ifdef GUI
EUVmapSolution::EUVmapSolution(DPFSSsolution &compared, EUVdata &map)
{
	initNULL();
	init(compared, map);
}

EUVmapSolution::~EUVmapSolution()
{
	clear();
}

void EUVmapSolution::initNULL()
{
	solution 	= nullptr;
	euv			= nullptr;
}

void EUVmapSolution::clear()
{
	initNULL();
}

void EUVmapSolution::init(DPFSSsolution &compared, EUVdata &map)
{
	clear();
	solution 	= &compared;
	euv			= &map;

	const uint nTheta		= 10;
	const uint nPhi		= 20;
	const hcFloat maxSinLat	= 14.5/15.0;				// TODO: the solution's grid's

	const MagMapping named(compared.info, true, true, maxSinLat, nTheta, nPhi, map.height);	// only to be named
	const string filename = compared.getMagneticMappingFilename(named) + ".map";

	if(doesFileExist(filename))
		magmap.importBinary(filename);
	else
	{
		magmap.createAtHeight(compared.info, compared.solver, r_sol+map.height, nTheta, nPhi, maxSinLat, true, true);
		magmap.exportBinary(filename);
	}
	magmap.create3Dobject();

}

//------------------------------------------------------------------------------------------------------------
//------------------------------------------------------------------------------------------------------------
//------------------------------------------------------------------------------------------------------------
//
//                          DEUVdata
//
//------------------------------------------------------------------------------------------------------------
//------------------------------------------------------------------------------------------------------------
//------------------------------------------------------------------------------------------------------------

DEUVdata::DEUVdata(const std::string &euvFN)
{
	initNULL();
	init(euvFN);
}

DEUVdata::~DEUVdata()
{
	clear();
}

void DEUVdata::initNULL()
{
}

void DEUVdata::clear()
{
	for(uint i=0; i<=solutions.lastOccSlot; ++i)
		if(solutions.isSlotOccupied(i))
			removeCompoundFrag(solutions[i].magmap);
	initNULL();
}

bool DEUVdata::init(const std::string &filename)
{
	clear();

	if(!loadEUV(filename))
		return false;

	hcPlanet::operator=(hcPlanet(hcOrbit(), 0.0, r_sol+euv.height, hcObliquity(solarEquatorInclination, sunPoleRightAscension,
								 sunPoleDeclination, sunRotationAtJ2000, 2 * PI / sunRotationRate * 24), "EUVsphere_1"));

	return true;
}

bool DEUVdata::loadEUV(const std::string &filename)
{
	return euv.init(filename);
}

int DEUVdata::appendSolution(DPFSSsolution &solution)	// TODO: the mapping is to be added to the EUV sphere
{
	auto newsol	= make_unique<EUVmapSolution>(solution, euv);
	newsol->magmap.setVisibility(true);
	return solutions.appendElement(*newsol.release());		// the set owns it
}

void DEUVdata::update(const hcDate &date, double scaler, hcCamera3D *cam)	// TODO: only the first solution's field lines turn with the sphere
{
	hcPlanet::update(date, scaler, cam);

	const Matrix4x4 orientation = getOrientation(date);

	if(solutions.isSlotOccupied(0))
	{
		DMagMapping *maglines = &solutions[0].magmap;
		for(uint i=0; i<=maglines->lastOccSlot(); ++i)
			if(maglines->isSlotOccupied(i))
				maglines->elements[i]->TFfrag = orientation;
	}
}

void DEUVdata::dump() const
{
	printf("Dumping DEUVdata:\n");
}

//------------------------------------------------------------------------------------------------------------
//------------------------------------------------------------------------------------------------------------
//------------------------------------------------------------------------------------------------------------
//
//                          EITobservation
//
//------------------------------------------------------------------------------------------------------------
//------------------------------------------------------------------------------------------------------------
//------------------------------------------------------------------------------------------------------------


EITobservation::EITobservation(hcStarSystem *system, uint crNum, const std::string &directory)
{
	initNULL();
	init(system, crNum, directory);
}

EITobservation::~EITobservation()
{
	clear();
}

bool EITobservation::operator==(const EITobservation &other) const
{
	return(this->rotInfo == other.rotInfo);
}

bool EITobservation::operator>(const EITobservation &other) const
{
	return(this->rotInfo > other.rotInfo);
}

bool EITobservation::operator<(const EITobservation &other) const
{
	return(this->rotInfo < other.rotInfo);
}

bool EITobservation::operator>=(const EITobservation &other) const
{
	return(this->rotInfo >= other.rotInfo);
}

bool EITobservation::operator<=(const EITobservation &other) const
{
	return(this->rotInfo <= other.rotInfo);
}

void EITobservation::initNULL()
{
	starSystem	= nullptr;
	w171		= nullptr;
	w195		= nullptr;
	w284		= nullptr;
	w304		= nullptr;
}

void EITobservation::clear()
{
	for(DEUVdata *sphere : {w171, w195, w284, w304})
		if(sphere != nullptr)
			starSystem->removeElement(*sphere);		// out of the system, which destroys it

	initNULL();
}

void EITobservation::init(hcStarSystem *system, uint crNum, const std::string &directory)
{
	clear();
	rotInfo.init(crNum);
	starSystem	= system;

	// a sphere for each map there is, the system's: it draws and owns it
	const auto sphere = [&](const char *wavelength) -> DEUVdata *
	{
		const string fn = directory + "CR" + to_string(crNum) + "_" + wavelength + "A_c.fits";
		if(system == nullptr || !doesFileExist(fn))
			return nullptr;
		auto made = make_unique<DEUVdata>(fn);
		if(made->euv.wavelength == 0)						// the map did not load: reported
			return nullptr;
		if(system->appendObject(*made) == -1)
			return nullptr;
		return made.release();
	};

	w171	= sphere("171");
	w195	= sphere("195");
	w284	= sphere("284");
	w304	= sphere("304");
}

void EITobservation::setVisibility(euvID id, bool visibility)
{
	if(id == W171)
	{
		if(w171 != nullptr)
			w171->visible = visibility;
	}
	else if(id == W195)
	{
		if(w195 != nullptr)
			w195->visible = visibility;
	}
	else if(id == W284)
	{
		if(w284 != nullptr)
			w284->visible = visibility;
	}
	else if(id == W304)
	{
		if(w304 != nullptr)
			w304->visible = visibility;
	}
}

bool EITobservation::footpointAnalysis(PFSSsolution &solution, [[maybe_unused]] uint numTheta, [[maybe_unused]] uint numPhi)
{
	return solution.footpointAnalysis();			// at the analysis's own resolution: the two are not passed on
}

void EITobservation::dump() const
{
	printf("Dumping EITobservation:\n");
	printf("Rotation#: %u\n", rotInfo.CRnum);
}

//------------------------------------------------------------------------------------------------------------
//------------------------------------------------------------------------------------------------------------
//------------------------------------------------------------------------------------------------------------
//
//                          EITcontainer
//
//------------------------------------------------------------------------------------------------------------
//------------------------------------------------------------------------------------------------------------
//------------------------------------------------------------------------------------------------------------

EITcontainer::EITcontainer(hcStarSystem *system)
{
	initNULL();
	init(system);
}

EITcontainer::~EITcontainer()
{
	clear();
}

void EITcontainer::initNULL()
{}

void EITcontainer::clear()
{}

void EITcontainer::init(hcStarSystem *system)
{
	starSystem = system;
}

void EITcontainer::appendObservedRotations(HelioMagfield *magfield)
{
	for(uint i=0; i<=magfield->solutions.lastOccSlot; ++i)
		if(magfield->solutions.occupied[i])
		{
			const uint crNum = magfield->solutions[i].info.CRnum;
			appendObservation(crNum);
		}
}

bool EITcontainer::appendObservation(uint crNum)
{
	for(uint i=0; i<numElements; ++i)
		if(elements[i]->rotInfo.CRnum == crNum)
			return false;

	hcSortedListStorage::insertElement(*make_unique<EITobservation>(starSystem, crNum).release());	// the list owns it
	return true;
}

bool EITcontainer::setVisibility(uint crNum, euvID id, bool visibility)
{
	for(uint i=0; i<numElements; ++i)
		if(elements[i]->rotInfo.CRnum == crNum)
		{
			elements[i]->setVisibility(id, visibility);
			return true;
		}

	return false;
}

bool EITcontainer::footpointAnalysis(PFSSsolution &solution, uint numTheta, uint numPhi)
{
	bool found = false;

	for(uint i=0; i<numElements; ++i)
	{
		EITobservation *obs = elements[i];

		if(obs->rotInfo.timeStart == solution.info.timeStart)
		{
			PRINTMSG(1, "rotation " + to_string(obs->rotInfo.CRnum) + " observed: its footpoints analysed");
			obs->footpointAnalysis(solution, numTheta, numPhi);
			found = true;
		}
	}

	if(!found)						// it checked the last observation visited, not whether one matched
	{
		PRINTERR("rotation " + to_string(solution.info.CRnum) + " is not observed: no footpoint analysis");
		return false;
	}

	return true;
}

void EITcontainer::dump() const
{
	printf("Dumping EITcontainer:\n");
	for(uint i=0; i<numElements; ++i)
		printf("i: %u, CR#: %u\n", i, elements[i]->rotInfo.CRnum);
}
#endif
