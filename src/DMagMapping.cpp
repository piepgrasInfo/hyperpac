#include "src/DMagMapping.h"
#include "src/DMagline.h"

#include <memory>

DMagMapping::DMagMapping()
{
	visible = false;
}

DMagMapping::DMagMapping(const PFSSsolutionInfo &infoIn, bool sinLatFormatIn, bool compCoordsIn, hcFloat maxSinLatIn,
		uint numThetaIn, uint numPhiIn, hcFloat heightIn)
{
	init(infoIn, sinLatFormatIn, compCoordsIn, maxSinLatIn, numThetaIn, numPhiIn, heightIn);
}

void DMagMapping::init(const PFSSsolutionInfo &infoIn, bool sinLatFormatIn, bool compCoordsIn, hcFloat maxSinLatIn,
		uint numThetaIn, uint numPhiIn, hcFloat heightIn)
{
	MagMapping::init(infoIn, sinLatFormatIn, compCoordsIn, maxSinLatIn, numThetaIn, numPhiIn, heightIn);
	hcDObject3D::init(initialSlots);
}

bool DMagMapping::createAtHeight(const PFSSsolutionInfo &infoIn, LaplaceSolver &solver, hcFloat heightIn, uint numThetaIn,
		uint numPhiIn, hcFloat maxSinLatIn, bool sinLatGridIn, bool compCoordsIn)
{
	const bool retval = MagMapping::createAtHeight(infoIn, solver, heightIn, numThetaIn, numPhiIn, maxSinLatIn, sinLatGridIn,
												   compCoordsIn);

	// parked (refactored at the gate): an elliptical grid's mapping converted to spherical coordinates - done by
	// MagMapping::createAtHeight() now, once
	//if(solver.grid->isElliptical())
	//	static_cast<const EllipticalGrid *>(solver.grid)->convertMagMapping(*this);

	if(retval)	create3Dobject();
	return retval;
}

void DMagMapping::create3Dobject()
{
	if(!isComputed())
		return;

	hcDObject3D::init(initialSlots);			// visible, its fragments too (DMM2: the visibility it saved was this one)
	texContainer = Magline3D::textureContainer;

	for(uint j=0; j<numTheta; ++j)
		for(uint k=0; k<numPhi; ++k)
		{
			auto line = std::make_unique<Magline3D>(this->operator()(j, k));
			appendFragment(*line.release());	// taken over by the set
		}
}

void DMagMapping::setVisibility(bool visibility)
{
	if(visibility == visible)	return;

	visible = visibility;
	for(uint i=0; i <= hcDObject3D::lastOccSlot(); ++i)
		if(isSlotOccupied(i))
			fragmentAt(i).drawOptions.visible = visibility;
}
