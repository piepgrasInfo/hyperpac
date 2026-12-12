#include "engine/hcSpacecraft.h"

#include <memory>
#include <string>

using namespace std;

//------------------------------------------------------------------------------------------------------------
//------------------------------------------------------------------------------------------------------------
//------------------------------------------------------------------------------------------------------------
//
//                          hcSpacecraft
//
//------------------------------------------------------------------------------------------------------------
//------------------------------------------------------------------------------------------------------------
//------------------------------------------------------------------------------------------------------------

hcSpacecraft::hcSpacecraft(const std::string &filename, trajectoryFileID fileID, spacecraftID name) :
    trajectory(filename, fileID)
{
	PRINTMSG(0, "hcSpacecraft std constructor, filename: '" + filename + "'");
    this->id	= name;
}

void hcSpacecraft::addInstrument(Instrument &instrument)
{
	instruments.appendElement(instrument);
}

Vec3D hcSpacecraft::getPos(const hcDate &time) const
{
	return trajectory.evaluateAt(time);
}

Matrix4x4 hcSpacecraft::getOrientation(const hcDate &date) const
{
	(void)date;										// the attitude is not modelled
    Matrix4x4 retval;
    retval.loadIdentity();
    return retval;
}

Instrument *hcSpacecraft::getInstrument(instrumentID wanted)
{
	for(uint i=0; i<=instruments.lastOccSlot; ++i)
	{
		if(instruments.isSlotOccupied(i) && instruments.elements[i]->id == wanted)
			return instruments.elements[i];
	}

	return nullptr;
}

//------------------------------------------------------------------------------------------------------------
//------------------------------------------------------------------------------------------------------------
//------------------------------------------------------------------------------------------------------------
//
//                          hcSpacecraft
//
//------------------------------------------------------------------------------------------------------------
//------------------------------------------------------------------------------------------------------------
//------------------------------------------------------------------------------------------------------------
#ifdef GUI

hcDSpacecraft::hcDSpacecraft(const std::string &filename, trajectoryFileID fileID, hcFloat craftMass, hcFloat craftRadius,
							 spacecraftID craft) :
	hcSSobject(hcOrbit(), craftMass, craftRadius, getStringFromSpacecraftID(craft)),
	hcSpacecraft(filename, fileID, craft),
    trajectoryLine(hcSpacecraft::trajectory)
{
	PRINTMSG(3, "hcDSpacecraft constructor");
    const hcDate j2000(2000, 0, 0, 0, 0, 0);
    // this class's own: a constructor reaches no override
    hcDSpacecraft::appendModel();
    hcDSpacecraft::plotTrajectory(j2000);
    hcSSobject::appendCoordinateSystem();
    setVisible_coordinateSystem(false);
}

Vec3D hcDSpacecraft::getPos(const hcDate &time) const
{
	return hcSpacecraft::getPos(time);
}

Matrix4x4 hcDSpacecraft::getOrientation(const hcDate &date) const
{
	return hcSpacecraft::getOrientation(date);
}

void hcDSpacecraft::update(const hcDate &time, double scaler, hcCamera3D *cam)
{
	if(trajectoryLine.update(time))
		plotTrajectory(time);
    hcSSobject::update(time, scaler * sizeShare, cam);
}

void hcDSpacecraft::appendModel()
{
    auto model	= std::make_unique<hcDSphere3D>(Vec3D(0.0, 0.0, 0.0), radius);
    auto part	= std::make_unique<hcDObject3D>(*model.release());	// the part takes the sphere over
    appendCompoundFragAtPos(*part.release(), modelSlot);			// and the compound the part
}

void hcDSpacecraft::plotTrajectory(const hcDate &date)
{
	(void)date;										// the line shows its own window
	if(trajectoryLine.getNumDataPoints() == 0)		// no points, no line
		return;

	// a copy of the line for the compound, which owns its parts: held until it takes them over
	auto line = std::make_unique<hcDTrajectory>(trajectoryLine);
	auto part = std::make_unique<hcDObject3D>(*line.release());
	appendCompoundFragAtPos(*part.release(), orbitSlot);
}
#endif

