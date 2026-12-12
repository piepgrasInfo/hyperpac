#include "engine/hcSSObjects.h"
#include "src/solarRotation.h"
#include <algorithm>
#include <cmath>
#include <memory>
#include <string>
#include <vector>

using namespace std;

namespace {

// a fragment made here, handed to a compound as the part in a slot: the part takes the fragment over and the compound
// the part, as the compound's API asks of objects made with new
void appendAsPart(hcDCompoundObject3D &compound, std::unique_ptr<hcDFragment3D> fragment, uint slot)
{
    auto part = std::make_unique<hcDObject3D>(*fragment.release());
    compound.appendCompoundFragAtPos(*part.release(), slot);
}

}   // namespace

//------------------------------------------------------------------------------------------------------------
//------------------------------------------------------------------------------------------------------------
//------------------------------------------------------------------------------------------------------------
//
//                          hcSSobject
//
//------------------------------------------------------------------------------------------------------------
//------------------------------------------------------------------------------------------------------------
//------------------------------------------------------------------------------------------------------------

hcSSobject::hcSSobject()
{
    hcSSobject::appendCoordinateSystem();                // this class's own: a constructor reaches no override
}

hcSSobject::hcSSobject(const hcOrbit &bodyOrbit, double bodyMass, double bodyRadius, const std::string &bodyName) :
	name(bodyName),
	orbit(bodyOrbit),
	mass(bodyMass),
	radius(bodyRadius)
{}

Vec3D hcSSobject::getPos(const hcDate & /*date*/) const
{
    return Vec3D(0.0, 0.0, 0.0);
}

Matrix4x4 hcSSobject::getOrientation(const hcDate &date) const
{
	(void)date;
	PRINTERR("hcSSobject has no orientation of its own: the identity");
    Matrix4x4 retval;
    retval.loadIdentity();
    return retval;
}

void hcSSobject::update(const hcDate &date, double scaler, hcCamera3D *cam)
{
    Vec3D pos           = getPos(date);
    visible             = pos.isValid();
    if(!visible)
        return;

    pos                 *= drawScale;                   // in the drawing, with or without a camera
    double scale        = drawScale;

    if(cam != nullptr && radius != 0.0)                 // a body without a radius has no size to keep in view
    {
        // a distant body is enlarged so that it covers at least \p scaler of the view's height per its diameter
        const Vec3D camPos        = cam->pos;
        const Vec3D distVec       = pos - camPos;                       // connects camera and object
        const Vec3D camForw       = cam->up.cp(cam->right);             // the camera looks in this direction
        const double viewDist     = distVec.length();                   // distance in the drawing
        const double alpha        = camForw.getAngle(distVec);
        const double near_proj    = cam->projection.near / cos(alpha);  // from the camera to the near plane, towards the object
        const double viewScale    = std::max(1.0, (viewDist * (cam->projection.top - cam->projection.bottom) * 0.5)
                                                  / (near_proj * radius * drawScale) * scaler);
        scale = drawScale * radius * viewScale;
    }

    const Matrix4x4 orientation = getOrientation(date);
    const auto place = [&](uint slot)
    {
        hcDObject3D &part   = *compoundFragments[slot].object;
        part.TFmodel        = orientation;
        part.TFmodel.scaleAllDim(static_cast<float>(scale));        // the parts' transformations are float
        part.TFmodel.translate(pos);
    };

    if(compoundFragments.isSlotOccupied(modelSlot))
    {
        place(modelSlot);
        // the sphere's own transformation scales it by its radius, and the model's above does too: the sphere's is
        // dropped
        compoundFragments[modelSlot].TFfrag_bu[0].loadIdentity();
    }
    else
        PRINTERR("Model object not loaded (slot " + to_string(modelSlot) + " is empty)");

    // the orbit or trajectory is drawn where it is: nothing to place, and a body may have none

    if(compoundFragments.isSlotOccupied(axesSlot))
        place(axesSlot);
    else
        PRINTERR("Objects coordinate system not loaded (slot " + to_string(axesSlot) + " is empty)");

    if(compoundFragments.isSlotOccupied(flaresSlot))
        place(flaresSlot);

    bakeTF();
    TFmodel.loadIdentity();
}

void hcSSobject::appendCoordinateSystem()
{
	auto axisX = std::make_unique<hcDVector3D>(Vec3D(1.0, 0.0, 0.0), char2RGBA8(255, 100, 100, 255));
	auto axisY = std::make_unique<hcDVector3D>(Vec3D(0.0, 1.0, 0.0), char2RGBA8(100, 255, 100, 255));
	auto axisZ = std::make_unique<hcDVector3D>(Vec3D(0.0, 0.0, 1.0), char2RGBA8(100, 100, 255, 255));
	axisX->scale(1.3f);
	axisY->scale(1.3f);
	axisZ->scale(1.3f);

	auto axes = std::make_unique<hcDObject3D>(*axisZ.release());
	axes->appendFragment(*axisX.release());
	axes->appendFragment(*axisY.release());

    appendCompoundFragAtPos(*axes.release(), axesSlot);
}

void hcSSobject::plotParkerSpiral(const hcDate &date, hcFloat lowerSphere, hcFloat solarWindSpeed,
                                  bool differentialRotation)
{
    const uint numSpiralPoints	= 100;
    const Vec3D posHAE_c        = getPos(date);					// position in Heliocentric Aries Ecliptic coordinates
    if(!posHAE_c.isValid())
    	return;

    const hcFloat dr           	= (posHAE_c.convCoordCart2Spher()[0] - lowerSphere) / (numSpiralPoints - 1);
    std::vector<Vec3D> positions{posHAE_c};
    positions.reserve(numSpiralPoints);
    for(uint i=1; i<numSpiralPoints; ++i)
	{
    	const Vec3D previous	= positions.back();
    	positions.push_back(parkerBackmapHAE_c(previous, date, previous.convCoordCart2Spher()[0] - dr, solarWindSpeed,
    										   !differentialRotation));
	}

    for(Vec3D &position : positions)
    	position *= drawScale;

    const uint colour = differentialRotation ? char2RGBA8(150, 150, 230, 255) : char2RGBA8(230, 150, 150, 255);
    appendAsPart(*this, std::make_unique<hcDLineStrip3D>(numSpiralPoints, positions.data(), colour),
                 differentialRotation ? differentialSpiralSlot : spiralSlot);
}

void hcSSobject::setName(const std::string &newName)
{
	name = newName;
}

void hcSSobject::setOrbit(const hcOrbit &newOrbit)
{
	orbit = newOrbit;
}

void hcSSobject::setMass(double newMass)
{
	mass = newMass;
}

void hcSSobject::setRadius(double newRadius)
{
	radius = newRadius;
}

hcOrbit &hcSSobject::getOrbit()
{
	return orbit;
}

const hcOrbit &hcSSobject::getOrbit() const
{
	return orbit;
}

double hcSSobject::getMass() const
{
	return mass;
}

double hcSSobject::getRadius() const
{
	return radius;
}

void hcSSobject::setVisible_coordinateSystem(bool shown)
{
    if(!compoundFragments.isSlotOccupied(axesSlot))
        return;

    compoundFragments[axesSlot].setVisible(shown);
}

void hcSSobject::setVisibility(bool shown)
{
	for(uint i=0; i<=compoundFragments.lastOccSlot; ++i)
		if(compoundFragments.isSlotOccupied(i))
			compoundFragments[i].setVisible(shown);
}

void hcSSobject::dump() const
{
    printf("-----------------------------------------------------------------------\n");
    printf("--- Dumping hcSSobject %s\n", name.c_str());
    printf("-----------------------------------------------------------------------\n");
	printf("Mass:\t%E\n", mass);
	printf("Radius:\t%E\n", radius);
    hcDCompoundObject3D::dump();
    printf("\n");
}

//------------------------------------------------------------------------------------------------------------
//------------------------------------------------------------------------------------------------------------
//------------------------------------------------------------------------------------------------------------
//
//                          hcPlanet
//
//------------------------------------------------------------------------------------------------------------
//------------------------------------------------------------------------------------------------------------
//------------------------------------------------------------------------------------------------------------

hcPlanet::hcPlanet(const hcOrbit &bodyOrbit, double bodyMass, double bodyRadius, const hcObliquity &axis,
				   const std::string &bodyName) :
    hcSSobject(bodyOrbit, bodyMass, bodyRadius, bodyName),
    rotAxis(axis)
{
	const hcDate j2000(2000, 0, 0, 0, 0, 0);
	// this class's own: a constructor reaches no derived class's override
	hcPlanet::appendModel();
	hcPlanet::plotTrajectory(j2000);
	hcSSobject::appendCoordinateSystem();
	setVisible_coordinateSystem(false);
}

bool hcPlanet::setActiveTexture(int id)
{
	if(id < 0 || static_cast<uint>(id) >= texContainer.numMaxSlots)
	{
		PRINTERR("id (" + to_string(id) + ") not valid");
		return false;
	}

	if(!compoundFragments.isSlotOccupied(modelSlot))
	{
		PRINTERR("there is no model to show the texture on");
		return false;
	}

	if(!texContainer.occupied[static_cast<uint>(id)])
	{
		PRINTERR("texContainer[" + to_string(id) + "] is empty");
		return false;
	}

	compoundFragments[modelSlot].object->fragmentAt(0).texturePointer = static_cast<uint>(id);
	return true;
}

int hcPlanet::addTexture(hcTextureStruct &texture)
{
	if(!compoundFragments.isSlotOccupied(modelSlot))
	{
		PRINTERR("there is no model to add the texture to");
		return -1;
	}

	const int retval = texContainer.addTexture2D(texture);
	if(retval == -1)
	{
		PRINTERR("the texture could not be added to texContainer");
		return retval;
	}

	compoundFragments[modelSlot].object->fragmentAt(0).texturePointer 			= static_cast<uint>(retval);
	compoundFragments[modelSlot].object->fragmentAt(0).drawOptions.useTexColor 	= true;

	return retval;
}

int hcPlanet::addTexture(const std::string &filename)
{
    if(!compoundFragments.isSlotOccupied(modelSlot))
    {
        PRINTERR("there is no model to add the texture to");
        return -1;
    }

    const int retval = texContainer.addTexFromFile(filename.c_str());
    if(retval == -1)
    {
        PRINTERR("texture " + filename + " could not be loaded");
        return retval;
    }

    setActiveTexture(retval);

    return retval;
}

int hcPlanet::addFITSTexture(const std::string &filename)
{
    if(!compoundFragments.isSlotOccupied(modelSlot))
    {
        PRINTERR("there is no model to add the texture to");
        return -1;
    }

    const int retval = texContainer.addFITSTexFromFile(filename.c_str());
    if(retval == -1)
    {
        PRINTERR("texture " + filename + " could not be loaded");
        return retval;
    }

    setActiveTexture(retval);

    return retval;
}

Vec3D hcPlanet::getPos(const hcDate &date) const
{
    return orbit.evaluateAt(date);
}

Matrix4x4 hcPlanet::getOrientation(const hcDate &date) const
{
    return rotAxis.getOrientation(date);
}

void hcPlanet::appendModel()
{
    appendAsPart(*this, std::make_unique<hcDSphere3D>(Vec3D(0.0, 0.0, 0.0), radius), modelSlot);
}

void hcPlanet::plotTrajectory(const hcDate &date)
{
    std::unique_ptr<hcDLineStrip3D> line = orbit.createDrawableOrbit(date, drawScale);
    if(line == nullptr)                                 // no motion, no orbit to draw
    {
        removeCompoundFragFromPos(orbitSlot);
        return;
    }
    appendAsPart(*this, std::move(line), orbitSlot);
}

