#include "src/DMagline.h"
#include "engine/hcTools.h"

#include <string>
#include <vector>

//------------------------------------------------------------------------------------------------------------
//------------------------------------------------------------------------------------------------------------
//------------------------------------------------------------------------------------------------------------
//
//                          Magline3D
//
//------------------------------------------------------------------------------------------------------------
//------------------------------------------------------------------------------------------------------------
//------------------------------------------------------------------------------------------------------------

Magline3D::Magline3D(const Magline3D &other) : hcDLineStrip3D(), Magline(other)
{
	init3Dfragment();
}

Magline3D::Magline3D(const Magline &other) : hcDLineStrip3D(), Magline(other)
{
	init3Dfragment();
}

Magline3D::Magline3D(uint numSamplesIn, const Vec3D *magdataIn, const Vec3D *posdataIn)
{
	init(numSamplesIn, magdataIn, posdataIn);
}

Magline3D &Magline3D::operator=(const Magline3D &other) {

	if (this == &other)
		return *this;

	hcDLineStrip3D::operator=(other);
	Magline::operator=(other);

	return *this;
}

void Magline3D::init(uint numSamplesIn, const Vec3D *magdataIn, const Vec3D *posdataIn) {

	Magline::init();
	if(numSamplesIn > maxNumPointsPerMagline)		// DM5: copied as given - past the room for maxNumPointsPerMagline
	{
		PRINTERR("a field line of " + std::to_string(numSamplesIn) + " samples, more than " + std::to_string(maxNumPointsPerMagline) + ": not drawn");
		init3Dfragment();
		return;
	}
	numSamples = numSamplesIn;
	for(uint i=0;i<numSamples;++i)
	{
		posdata[i] = posdataIn[i];
		magdata[i] = magdataIn[i];
	}
	init3Dfragment();
}

void Magline3D::init3Dfragment() {

	hcDrawOptions drawOpt;
	drawOpt.computeLighting = false;
	drawOpt.depthTest 		= true;
	drawOpt.useTexColor 	= true;
	drawOpt.backfaceCulling = false;
	drawOpt.renderingMode 	= GL_LINE_STRIP;

	std::vector<Vec3D> vertData(numSamples);

	for (uint i = 0; i < numSamples; ++i)
	{
		Vec3D posDataScaled;
		posDataScaled	= posdata[i].convCoordSpher2Cart();
		posDataScaled	*= drawScale;
		vertData[i] 	= posDataScaled;
		// parked (refactored at the gate): each vertex printed - the old print showed y twice and not z
		//PRINTMSG(3, "vertex " + std::to_string(i) + ": " + toStr(vertData[i][0]) + " " + toStr(vertData[i][1]) + " " + toStr(vertData[i][2]));
	}

	hcDLineStrip3D::init(numSamples, vertData.data());
	this->drawOptions = drawOpt;
	if (!valid)
		texturePointer = 3;
	else
	{
		if (closed)
			texturePointer = 2;
		else if (magdata[0][0] < 0)
			texturePointer = 0;     // B_r < 0 at the lowest sample: colorNegative
		// parked (refactored at the gate): the test by the flag createMaglineThroughPos sets - it differs at B_r = 0
		//else if (!polarity)
		//	texturePointer = 0;
		else
			texturePointer = 1;     // B_r >= 0: colorPositive
	}
}

unsigned char Magline3D::createMaglineThroughPos(const SphericalGrid &grid, const Vec3D &posParam)
{
	// DM1: (grid, posParam, true, false) - the debug print on and epsMin 0: the step never grew
	const unsigned char error = Magline::createMaglineThroughPos(grid, posParam, false);
	/*! \todo valid would decide it directly: a valid line with an empty upper half (4) is not drawn by this */
	if (error <= 1) 	// 0, or only the lower half empty
	{
		init3Dfragment();
	}
	return error;
}

void Magline3D::initStaticMembers()
{
	// parked (refactored at the gate): the older palette - darker red and green, purple for closed lines; the invalid
	// lines' colour, white or under PRESENTATION black, is Magline::colorInvalid's choice now
	//textureContainer.init(4);
	//textureContainer.addMonoTexture(char2RGBA8(150, 0, 0, 255));		// B_r < 0 at the lowest sample
	//textureContainer.addMonoTexture(char2RGBA8(0, 150, 0, 255));		// B_r >= 0
	//textureContainer.addMonoTexture(char2RGBA8(200, 80, 200, 255));	// closed
	//textureContainer.addMonoTexture(Magline::colorInvalid);			// invalid
	textureContainer.init(4);
	textureContainer.addMonoTexture(Magline::colorNegative);        	// 0: B_r < 0 at the lowest sample
	textureContainer.addMonoTexture(Magline::colorPositive);     	// 1: B_r >= 0
	textureContainer.addMonoTexture(Magline::colorClosed);		    // 2: closed
	textureContainer.addMonoTexture(Magline::colorInvalid);			// 3: invalid
}
