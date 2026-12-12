#include "src/synPhotMagfield.h"
#include "src/carRotInfo.h"
#include "src/filenames.h"

#include "boost/lexical_cast.hpp"
#include <cmath>
#include "engine/hcCamera.h"
#include "engine/math/hcMatrix.h"
#include "engine/hcConstants.h"

#include <fstream>
#include <iomanip>
#include <iostream>
#include <regex>
#include <sstream>
#include <tuple>

using namespace std;

//------------------------------------------------------------------------------------------------------------
//------------------------------------------------------------------------------------------------------------
//------------------------------------------------------------------------------------------------------------
//
//                          SynopticInfo
//
//------------------------------------------------------------------------------------------------------------
//------------------------------------------------------------------------------------------------------------
//------------------------------------------------------------------------------------------------------------

SynopticInfo::SynopticInfo(originID id, hcFloat maxSinLatIn, uint CRnumIn, uint dailyIDIn)
{
	init(id, maxSinLatIn, CRnumIn, dailyIDIn);
}

// SP6: == compared the latitude format, > and < did not - two infos differing only there were each less than the
// other. One order, over what == compared; the rotation as crInfo orders it.
std::partial_ordering SynopticInfo::operator<=>(const SynopticInfo &other) const
{
	return std::tie(CRnum, instrument, maxSinLat, dailyID, sinLatFormat)
	   <=> std::tie(other.CRnum, other.instrument, other.maxSinLat, other.dailyID, other.sinLatFormat);
}

bool SynopticInfo::operator==(const SynopticInfo &other) const
{
	return (*this <=> other) == 0;
}

bool SynopticInfo::exportBinary(ofstream &stream) const
{
	bool retval 		= true;
	uint sizeoffloat	= sizeof(hcFloat);
	stream.write(reinterpret_cast<const char*>(&sizeoffloat),	sizeof(uint));
	retval &= crInfo::exportBinary(stream);
	stream.write(reinterpret_cast<const char*>(&instrument),	sizeof(uint));
	stream.write(reinterpret_cast<const char*>(&dailyID),		sizeof(uint));
	stream.write(reinterpret_cast<const char*>(&sinLatFormat),sizeof(bool));
	stream.write(reinterpret_cast<const char*>(&maxSinLat),	sizeoffloat);
	return retval;
}

bool SynopticInfo::importBinary(ifstream &stream)
{
	bool retval 		= true;
	uint sizeoffloat	= 0;
	stream.read(reinterpret_cast<char*>(&sizeoffloat),	sizeof(uint));
	if(sizeoffloat != 4 && sizeoffloat != 8) return false;
	retval &= crInfo::importBinary(stream);
	stream.read(reinterpret_cast<char*>(&instrument),	sizeof(uint));
	stream.read(reinterpret_cast<char*>(&dailyID),		sizeof(uint));
	stream.read(reinterpret_cast<char*>(&sinLatFormat),	sizeof(bool));
	// SP1: read into a new float or double, deleted through a char * (new-delete-type-mismatch); the stream not asked
	if(sizeoffloat == 4)
	{
		float single = 0.0f;
		stream.read(reinterpret_cast<char*>(&single), sizeof(float));
		maxSinLat = single;
	}
	else
	{
		double twice = 0.0;
		stream.read(reinterpret_cast<char*>(&twice), sizeof(double));
		maxSinLat = static_cast<hcFloat>(twice);
	}
	return retval && stream.good();
}

void SynopticInfo::clear()
{
	dailyID				= 0;
	sinLatFormat		= true;
	instrument			= ORIGIN_UNKNOWN;
	maxSinLat			= 1.0;
	crInfo::clear();
}

void SynopticInfo::init(originID id, hcFloat maxSinLatIn, uint CRnumIn, uint dailyIDIn)
{
	clear();

	this->dailyID		= dailyIDIn;
	this->sinLatFormat	= true;
	this->instrument 	= id;
	this->maxSinLat		= maxSinLatIn;
	crInfo::init(CRnumIn);
}

void SynopticInfo::dump(uint indent) const
{
	stringstream ind;
	if(indent > 0) ind << setw(static_cast<int>(indent)) << setfill(' ') << " ";
	cout << ind.str() << "Dumping SynopticInfo:\n";(void)fflush(stdout);
	crInfo::dump(indent+1);
	cout << left;
	cout << ind.str() << setw(20) << setfill(' ') << "Instrument:" 		<< getStringFromOriginID(instrument) 	<< "\n";
	cout << ind.str() << setw(20) << setfill(' ') << "SinLatFormat:" 	<< (sinLatFormat ? "true" : "false")	<< "\n";
	cout << ind.str() << setw(20) << setfill(' ') << "maxSinLat:" 		<< maxSinLat							<< "\n";
	cout << ind.str() << setw(20) << setfill(' ') << "DailyID:" 		<< dailyID								<< "\n";
}


//------------------------------------------------------------------------------------------------------------
//------------------------------------------------------------------------------------------------------------
//------------------------------------------------------------------------------------------------------------
//
//                          SynPhotMagfield
//
//------------------------------------------------------------------------------------------------------------
//------------------------------------------------------------------------------------------------------------
//------------------------------------------------------------------------------------------------------------

bool SynPhotMagfield::load(const string &path)
{
	bool retval = false;
	const originID id = getOriginIDfromPhotFilename(path);

	PRINTMSG(2, "load originID: " + getStringFromOriginID(id));

	if (id == ORIGIN_WSO)
	{
		const size_t dot	= path.find_last_of('.');		// the extension's first four characters
		const string ext	= path.substr((dot == string::npos ? 0 : dot) + 1, 4);

		if (ext == "FITS")				retval = openWSOconverted(	path);
		else							retval = openWSO(			path);
	}
	else if(id == ORIGIN_NSOGONG)		retval = openNSOGONG(		path);
	else if(id == ORIGIN_NSOKPVT)		retval = openKPVT(			path);
	else if(id == ORIGIN_SOHOMDI)		retval = openSOHOMDI(		path);
	else if(id == ORIGIN_SOHOMDI_DAILY)	retval = openSOHOMDI_DAILY(	path);
	else if(id == ORIGIN_VER_DAILY)		retval = openVerDAILY(		path);
	else if(id == ORIGIN_SDOHMI)		retval = openSDOHMI(		path);
	else if(id == ORIGIN_OWN)			retval = openOwnFormat(		path);
	else	PRINTERR("'" + path + "' not loaded: its instrument is not known from its name");

	return retval;
}

bool SynPhotMagfield::openOwnFormat(const string &path)
{
	const regex re0(".*([0-9]{4})_(OWN|WSO|KPVT|GONG|HMI|MDI|MDI_DAILY|VER_DAILY)_.*\\.fits", std::regex_constants::icase);

	smatch what;
	uint CRnum = 0;
	std::string instrument;

	if(regex_search(path, what, re0))
	{
		CRnum 		= boost::lexical_cast<uint>(what[1]);
		instrument	= std::string(what[2]);
	}
	else
	{
		PRINTERR("Filename could not be matched!");
		return false;
	}

	bool retval = true;

	if(!hcImageFITS::load(path))
	{
		PRINTERR("File '" + path + "' cannot not be opened");
		retval = false;
	}

	if(!retval) return false;

	originID id = ORIGIN_UNKNOWN;

	if(     instrument == "WSO")			id = ORIGIN_WSO;
	else if(instrument == "MDI")			id = ORIGIN_SOHOMDI;
	else if(instrument == "HMI")			id = ORIGIN_SDOHMI;
	else if(instrument == "GONG")		id = ORIGIN_NSOGONG;
	else if(instrument == "KPVT")		id = ORIGIN_NSOKPVT;
	else if(instrument == "MDI_DAILY")	id = ORIGIN_SOHOMDI_DAILY;
	else if(instrument == "VER_DAILY")	id = ORIGIN_VER_DAILY;
	else if(instrument == "OWN")			id = ORIGIN_OWN;
	else
	{
		PRINTERR(" Instrument name '" + instrument+ "' cannot not be identified");
		return false;
	}

	hcFloat maxSinLat = 0.0, minSinLat = 0.0;

	if (!readKeyFloat(string("MAXSINLA"), maxSinLat)|| !readKeyFloat(string("MINSINLA"), minSinLat))
	{
		PRINTERR(": MAXSINLAT or MINSINLAT key not found in file " + path);
		return false;
	}

	synInfo.init(id, maxSinLat, CRnum, 0);
	return true;
}

bool SynPhotMagfield::openKPVT(const string &path)
{
	const regex pattern(".*m([0-9]{4})f\\.fits", std::regex_constants::icase);

	if (!hcImageFITS::load(path) || !regex_match(path, pattern))
	{
		PRINTERR("'" + path + "' is not a KPVT map that opens: not loaded");
		return false;
	}

	hcFloat bscale = 0.0;
	if (!readKeyFloat("BSCALE", bscale))
	{
		PRINTERR("'" + path + "' has no BSCALE, which KPVT maps have: not loaded");
		return false;
	}

	hcFloat bzero = 0.0;
	if (!readKeyFloat("BZERO", bzero))
	{
		PRINTERR("'" + path + "' has no BZERO, which KPVT maps have: not loaded");
		return false;
	}

	smatch what;
	regex_search(path, what, pattern);
	const uint CRnum = boost::lexical_cast<uint>(what[1]);

	/*! \todo the latitude range is taken as the full sine - KPVT's own is not read */
	synInfo.init(ORIGIN_NSOKPVT, 1.0, CRnum, 0);

	cropPolesFromImage(1);

	const auto dSinLat = static_cast<float>(2*synInfo.maxSinLat / (height - 1));	// a float, as it was
	for (uint x = 0; x < width; ++x)
		for (uint y = 0; y < height; ++y)
		{
			const hcFloat sinLat 		= synInfo.maxSinLat - static_cast<float>(y) * dSinLat;
			data[y * width + x] = (data[y * width + x])	* cos(asin(sinLat)); /*! \todo the scaling, after ftp://vso.nso.edu/kpvt/synoptic/README */
		}

	return true;
}

bool SynPhotMagfield::openWSO(const string &path)
{
	const string fitsFilename = path + ".FITS";
	SynPhotMagfield tempHandler;
	tempHandler.convertWSOtxtToWSOfits(path, fitsFilename);

	const bool retval = openWSOconverted(fitsFilename);
	(void)remove(fitsFilename.c_str());
	return retval;
}

bool SynPhotMagfield::openWSOconverted(const string &path) {

	const regex re(".*WSO\\.([0-9]{4})\\.F\\.txt\\.fits", std::regex_constants::icase);

	if (!hcImageFITS::load(path) || !regex_match(path, re))
	{
		PRINTERR("'" + path + "' is not a converted WSO map that opens: not loaded");
		return false;
	}

	smatch what;
	regex_search(path, what, re);
	const uint CRnum = boost::lexical_cast<uint>(what[1]);

	synInfo.init(ORIGIN_WSO, 14.5/15.0, CRnum, 0);

	return true;
}

bool SynPhotMagfield::openSOHOMDI(const string &path)
{
	const regex re(".*\\.([0-9]{4})\\.fits", std::regex_constants::icase);

	if (!hcImageFITS::load(path) || !regex_match(path, re))
	{
		PRINTERR("'" + path + "' is not an MDI map that opens: not loaded");
		return false;
	}

	hcFloat dSinLat = 0.0;
	if (!readKeyFloat("CDELT2", dSinLat))
	{
		PRINTERR("'" + path + "' has no CDELT2, which MDI maps have: not loaded");
		return false;
	}

	hcFloat bscale 	= 0.0;
	hcFloat bzero	= 0.0;

	if (!readKeyFloat("BSCALE", bscale))
	{
		PRINTERR("'" + path + "' has no BSCALE: not loaded");
		return false;
	}
	if (!readKeyFloat("BZERO", bzero))
	{
		PRINTERR("'" + path + "' has no BZERO: not loaded");
		return false;
	}

	for(uint j=0; j<height;++j)
		for(uint k=0; k<width;++k)
			data[j*width + k] = bzero + bscale*data[j*width + k];

	smatch what;
	regex_search(path, what, re);
	const uint CRnum = boost::lexical_cast<uint>(what[1]);

	const hcFloat maxSinLat = (height - 1) / 2.0 * dSinLat;
	synInfo.init(ORIGIN_SOHOMDI, maxSinLat, CRnum, 0);

	cropPolesFromImage(15);

	return true;
}

bool SynPhotMagfield::openSOHOMDI_DAILY(const string &path)
{
	const regex re(".*mdisynop\\.([0-9]{6})\\.fits", std::regex_constants::icase);

	if (!hcImageFITS::load(path) || !regex_match(path, re))
	{
		PRINTERR("'" + path + "' is not a daily MDI map that opens: not loaded");
		return false;
	}

	hcFloat dSinLat = 0.0;
	if (!readKeyFloat("CDELT2", dSinLat))
	{
		PRINTERR("'" + path + "' has no CDELT2: not loaded");
		return false;
	}

	hcFloat lonLast	= 0.0;
	if (!readKeyFloat("LON_LAST", lonLast))
	{
		PRINTERR("'" + path + "' has no LON_LAST, which daily MDI maps have: not loaded");
		return false;
	}

	hcFloat lonFirst	= 0.0;
	if (!readKeyFloat("LON_FRST", lonFirst))
	{
		PRINTERR("'" + path + "' has no LON_FRST, which daily MDI maps have: not loaded");
		return false;
	}

	smatch what;
	regex_search(path, what, re);
	const uint mdiNum = boost::lexical_cast<uint>(what[1]);

	const hcFloat cr		= lonLast / 360.0;
	const uint crNum		= static_cast<uint>(cr-floor(cr) > 0.5 ? ceil(cr) : floor(cr));
	const hcFloat crTime	= crNum * 360.0;
	const int shift		= static_cast<int>((crTime-lonLast)*width/360.0);
	shiftXdirection(shift);

	const hcFloat maxSinLat = (height - 1) / 2.0 * dSinLat;

	synInfo.init(ORIGIN_SOHOMDI_DAILY, maxSinLat, crNum, mdiNum);

	cropPolesFromImage(10);

	return true;
}

bool SynPhotMagfield::openNSOGONG(const string &path)
{
	const regex re(".*c([0-9]{4})_.*", std::regex_constants::icase);

	if (!hcImageFITS::load(path) || !regex_match(path, re))
	{
		PRINTERR("'" + path + "' is not a GONG map that opens: not loaded");
		return false;
	}

	hcFloat dSinLat = 0.0;
	if (!readKeyFloat("CDELT2", dSinLat))
	{
		PRINTERR("'" + path + "' has no CDELT2, which GONG maps have: not loaded");
		return false;
	}

	smatch what;
	regex_search(path, what, re);
	const uint CRnum = boost::lexical_cast<uint>(what[1]);

	const hcFloat maxSinLat = (height - 1) / 2.0 * dSinLat;

	synInfo.init(ORIGIN_NSOGONG, maxSinLat, CRnum, 0);

	cropPolesFromImage(1);

	return true;
}

bool SynPhotMagfield::openSDOHMI(const string &path)
{
	const regex re(".*hmi\\.synoptic_ml.*\\.([0-9]{4}).*\\.fits$", std::regex_constants::icase);	/*! \todo the pattern belongs with the others, in filenames.cpp */

	if (!hcImageFITS::load(path) || !regex_match(path, re))
	{
		PRINTERR("'" + path + "' is not an HMI map that opens: not loaded");
		return false;
	}

	smatch what;
	regex_search(path, what, re);
	const uint CRnum 		= boost::lexical_cast<uint>(what[1]);
	hcFloat dSinLat = 0.0;

	if (!readKeyFloat("CDELT2", dSinLat))
	{
		PRINTERR("'" + path + "' has no CDELT2, which HMI maps have: not loaded");
		return false;
	}

	const hcFloat maxSinLat = (height - 1) / 2.0 * dSinLat;

	synInfo.init(ORIGIN_SDOHMI, maxSinLat, CRnum, 0);

	cropPolesFromImage(15);

	return true;
}

bool SynPhotMagfield::openVerDAILY(const string &path)
{
	const regex re(".*verdaily([0-9]{8})\\.fits", std::regex_constants::icase);

	if (!hcImageFITS::load(path) || !regex_match(path, re))
	{
		PRINTERR("'" + path + "' is not a daily Verbeek map that opens: not loaded");
		return false;
	}

	smatch what;
	regex_search(path, what, re);

	const regex re_year(".*verdaily([0-9]{4})[0-9]{4}\\.fits", std::regex_constants::icase);
	regex_search(path, what, re_year);
	const uint year	= boost::lexical_cast<uint>(what[1]);

	const regex re_month(".*verdaily[0-9]{4}([0-9]{2})[0-9]{2}\\.fits", std::regex_constants::icase);
	regex_search(path, what, re_month);
	const uint month	= boost::lexical_cast<uint>(what[1]);

	const regex re_day(".*verdaily[0-9]{6}([0-9]{2})\\.fits", std::regex_constants::icase);
	regex_search(path, what, re_day);
	const uint day	= boost::lexical_cast<uint>(what[1]);

	const hcDate date(year, month-1, day-1, 12, 0, 0, HC_UTC, HC_GREGORIAN);
	const uint CRnum = date.getCarringtonRotationNum();

	const uint dailyNum	= year * 10000 + month * 100 + day;

	synInfo.init(ORIGIN_VER_DAILY, 1.0, CRnum, dailyNum);

	cropPolesFromImage(50);

	return true;
}

#ifdef GUI
#include "src/grids.h"
// parked (kept at the gate): no caller - a line-of-sight magnetogram from a grid, unfinished
bool SynPhotMagfield::createLOSfromGrid(const SphericalGrid &grid)
{
	const uint numTheta 		= grid.numTheta;
	const uint numPhi			= grid.numPhi;

	const hcFloat maxSinLat	= grid.maxSinLat;
	const hcFloat minSinLat	= grid.minSinLat;

	hcImageFloat::init(numPhi, numTheta);

	hcCamera3D cam;
	Vec3D observer(AU, PI/2.0, 0.0);
	observer = observer.convCoordSpher2Cart();
	const hcFloat dSinLat	= (maxSinLat - minSinLat) / (numTheta - 1);

	for (uint t=0; t<numTheta; ++t)
	{
		const hcFloat theta 	= PI/2.0 - asin(maxSinLat - t * dSinLat);
		const hcFloat phi		= 0.0;										// we only look at pixels when they are at center meridian
		Vec3D pos(static_cast<hcFloat>(r_sol), theta, phi);
		pos = pos.convCoordSpher2Cart();

		cam.setPos(pos);
		cam.lookat(observer);
		cam.update();

		Matrix3x3 rotMat;
		rotMat.content[0]	= cam.orientation[0];
		rotMat.content[1]	= cam.orientation[1];
		rotMat.content[2]	= cam.orientation[2];

		rotMat.content[3]	= cam.orientation[4];
		rotMat.content[4]	= cam.orientation[5];
		rotMat.content[5]	= cam.orientation[6];

		rotMat.content[6]	= cam.orientation[8];
		rotMat.content[7]	= cam.orientation[9];
		rotMat.content[8]	= cam.orientation[10];

		for(uint p=0; p<numPhi; ++p)
		{
			const uint indG		= grid.getIndex(0, t, p);
			[[maybe_unused]] const Vec3D gridPos	= grid.getPos(indG, false);	// parked: read by nothing
			Vec3D mag		= grid.getB(indG, false);
			//hcFloat sign	= mag[0] > 0.0 ? 1.0 : -1.0;
			mag 			= mag.convVecSpher2Cart(pos);
			const Vec3D proj		= rotMat * mag;
			const uint ind		= t * width + p;
			data[ind]		= -proj[2];

			//hcFloat Blos	= sin(theta) * mag.length() * sign;
		}
	}
	/*! \todo unfinished: the rotation 1600 is a placeholder, the sign lines above are parked */

	synInfo.init(ORIGIN_OWN, maxSinLat, 1600, 0);

	return true;
}

// parked (kept at the gate): no caller - a stub, it writes zeros where the dipole belongs
bool SynPhotMagfield::loadDipole([[maybe_unused]] hcFloat dipole, uint numTheta, uint numPhi, hcFloat maxSinLat, hcFloat minSinLat)
{
	if(maxSinLat == 0.0 && minSinLat==0.0)
	{
		maxSinLat = getMaxSinLat(numTheta, 1.0);
		minSinLat = -getMaxSinLat(numTheta, 1.0);
	}

	if(maxSinLat > getMaxSinLat(numTheta, 1.0) || minSinLat < -getMaxSinLat(numTheta, 1.0))
	{
		PRINTERR("a dipole of " + to_string(numTheta) + " latitudes reaches sin(lat) " + toStr(getMaxSinLat(numTheta, 1.0)) + ", not " + toStr(maxSinLat) + ": not made");
		return false;
	}

	hcImageFloat::init(numPhi, numTheta);

	hcCamera3D cam;
	Vec3D observer(AU, PI/2.0, 0.0);
	observer = observer.convCoordSpher2Cart();
	const hcFloat dSinLat	= (maxSinLat - minSinLat) / (numTheta - 1);

	for (uint t=0; t<numTheta; ++t)
	{
		const hcFloat theta 	= PI/2.0 - asin(maxSinLat - t * dSinLat);
		const hcFloat phi		= 0.0;										// we only look at pixels when they are at center meridian
		Vec3D pos(static_cast<hcFloat>(r_sol), theta, phi);
		pos = pos.convCoordSpher2Cart();

		cam.setPos(pos);
		cam.lookat(observer);
		cam.update();

		for(uint p=0; p<numPhi; ++p)
		{
			const uint ind	= t * width + p;
			data[ind]	= 0.0;
		}
	}
	/*! \todo unfinished: the dipole's field is not computed - the map stays zero */

	synInfo.init(ORIGIN_OWN, maxSinLat, 1600, 0);

	return true;
}
#endif

void SynPhotMagfield::removeMonopole()
{
#ifndef REMOVEMONOPOLE
	return;
#endif

	hcFloat numerator 	= 0.0;
	hcFloat delta 		= 0.0;
	const hcFloat dSinLat		= 2*synInfo.maxSinLat / (height-1);

	for (uint j=0; j<height; ++j)
	{
		const hcFloat theta 		= PI / 2.0 - asin(synInfo.maxSinLat - (height - 1 - j) * dSinLat);
		const hcFloat cosecans 	= 1.0 / sin(theta);
		hcFloat tempB 		= 0.0;

		numerator 			+= cosecans;

		for (uint k = 0; k < width; ++k)
			tempB += data[j * width + k];

		delta += tempB * cosecans;
	}

	delta /= (numerator * width);

	for (uint j = 0; j < height; ++j)
		for (uint k = 0; k < width; ++k)
			data[j * width + k] -= delta;
}

/*! Note: maxSinLat and minSinLat only relevant if scaleMethod=0 or scaleMethod=1
 *
 */
bool SynPhotMagfield::remeshImage(uint newWidth, uint newHeight, uint scaleMethod)
{
	if (data == nullptr)
	{
		PRINTERR("no magnetogram to remesh");
		return false;
	}

	if(newWidth == 0 || newHeight == 0)
	{
		PRINTERR("a magnetogram of " + to_string(newWidth) + " x " + to_string(newHeight) + " pixels requested: not remeshed");
		return false;
	}

	hcImageFITS newImage(newWidth, newHeight);

	bool retval = false;

	// WARNING: the first two methods should not be used, there are some implementation issues
	/*! \todo the methods 2-7 rescale without the sine-latitude spacing (maxSinLat) */
	if(     scaleMethod == 0)	retval = rescaleSinLatGrid(*this, synInfo.maxSinLat, newImage, newWidth, newHeight, synInfo.maxSinLat, true);
	else if(scaleMethod == 1)	retval = rescaleSinLatGrid(*this, synInfo.maxSinLat, newImage, newWidth, newHeight, synInfo.maxSinLat, false);
	else if(scaleMethod == 2)	retval = rescaleImage(*this, newImage, newWidth, newHeight, FILTER_BOX);		// maxSinLat not employed (see the \todo above)
	else if(scaleMethod == 3)	retval = rescaleImage(*this, newImage, newWidth, newHeight, FILTER_BILINEAR);	// maxSinLat not employed (see the \todo above)
	else if(scaleMethod == 4)	retval = rescaleImage(*this, newImage, newWidth, newHeight, FILTER_BICUBIC);	// maxSinLat not employed (see the \todo above)
	else if(scaleMethod == 5)	retval = rescaleImage(*this, newImage, newWidth, newHeight, FILTER_BSPLINE);	// maxSinLat not employed (see the \todo above)
	else if(scaleMethod == 6)	retval = rescaleImage(*this, newImage, newWidth, newHeight, FILTER_CATMULLROM); // maxSinLat not employed (see the \todo above)
	else if(scaleMethod == 7)	retval = rescaleImage(*this, newImage, newWidth, newHeight, FILTER_LANCZOS3);	// maxSinLat not employed (see the \todo above)

	if(!retval)		// SP3: the map was replaced by the new, empty image all the same
	{
		PRINTERR("the magnetogram could not be remeshed (method " + to_string(scaleMethod) + "): kept as it was");
		return false;
	}

	hcImageFloat::init(newWidth, newHeight);

	for(uint x=0;x<width;++x)
		for(uint y=0;y<height;++y)
			this->operator ()(x,y) = newImage(x,y);

	removeMonopole();

	return retval;
}

void SynPhotMagfield::cropPolesFromImage(uint numPixelsToCrop)
{
	if (2 * numPixelsToCrop >= height)
	{
		PRINTERR("cropping " + to_string(numPixelsToCrop) + " rows at each pole leaves nothing of " + to_string(height) + ": not cropped");
		return;
	}

	const hcFloat dSinLat 	= 2*synInfo.maxSinLat / (height - 1);
	auto imageNew 		= std::make_unique<hcFloat[]>(static_cast<size_t>(width) * (height - 2*numPixelsToCrop));

	for (uint x = 0; x < width; ++x)
		for (uint y = numPixelsToCrop; y < height - numPixelsToCrop; ++y)
			imageNew[(y - numPixelsToCrop) * width + x] = data[y * width + x];

	height -= 2 * numPixelsToCrop;
	data	= std::move(imageNew);

	const hcFloat maxSinLat 	= (height - 1) * dSinLat / 2.0;

	synInfo.init(synInfo.instrument, maxSinLat, synInfo.CRnum, synInfo.dailyID);
}

bool SynPhotMagfield::convertWSOtxtToWSOfits(const string &infile, const string &outfile)
{
	if (!checkFileEx(infile, "MagCRHandler"))
		return false;

	ifstream in(infile);
	if (!in.is_open())
	{
		PRINTERR("'" + infile + "' exists, but cannot be opened: not converted");
		return false;
	}

	string linein;
	getline(in, linein);   // we don't need the first three lines
	getline(in, linein);
	getline(in, linein);

	int j = -1;
	int i = -1;

	const uint ntheta 	= 30;
	const uint nphi 		= 72;
	init(nphi, ntheta);
	const bool lastColumn	= false;

	while (getline(in, linein))
	{
		uint l = 0;
		uint k = 0;

		if (linein.empty())
			continue;

		const auto at = [&linein](uint pos) { return pos < linein.size() ? linein[pos] : '\0'; };
		bool columnStart = linein.compare(0, 2, "CT") == 0;	// a longitude's first line: read once, before its first number

		char a = at(l);
		bool breaker = false;

		while (a != '\0')
		{
			if (columnStart)
			{
				columnStart = false;
				++j;
				//*							ignore last column
				if (j == static_cast<int>(nphi))
				{
					breaker = true;
					break;
				}
				// parked (kept at the gate): the last column smoothing the first - lastColumn is never set
				/*/							use last column to smooth first one
				if (j == nphi)
				{
					j = 1;
					lastColumn = true;
				}//*/

				i = -1;
				while (a != ' ' && a != '\t' && a != '\0')
					a = at(++l);

				if (a == '\0')
				{
					PRINTERR("longitude " + to_string(j) + "'s line has no values: the chart read up to it");
					breaker = true;
					break;
				}
			}

			while (!isdigit(a) && a != '-' && a != '\0')	a = at(++l);
			if (a == '\0')									continue;

			k = l;
			++i;
			a = at(++l);

			while (a != ' ' && a != '\t' && a != '\0' && a != '-')
				a = at(++l);

			// SP4: each number read from the line itself (it was copied over the previous one without a terminator)
			const double value = atof(linein.substr(k, l - k).c_str());
			if(!lastColumn)
				operator()(static_cast<uint>(static_cast<int>(nphi) - j - 1), static_cast<uint>(static_cast<int>(ntheta) - i - 1)) = value * 1E-2;	// WSO data in Micro Tesla -> convert to Gauss
			else
			{
				operator()(static_cast<uint>(static_cast<int>(nphi) - j - 1), static_cast<uint>(static_cast<int>(ntheta) - i - 1)) += value * 1E-2;
				operator()(static_cast<uint>(static_cast<int>(nphi) - j - 1), static_cast<uint>(static_cast<int>(ntheta) - i - 1)) /= 2.0;
			}
		}
		if (breaker) break;
	}

	save(outfile);

	return true;
}

bool SynPhotMagfield::save(const string &path)
{
	if(!hcImageFITS::save(path))
	{
		PRINTERR("'" + path + "' could not be saved");
		return false;
	}

	float mean 		= 0.0;
	float minVal 	= 100000;
	float maxVal 	= -minVal;

	for (uint x = 0; x < width; ++x)
		for (uint y = 0; y < height; ++y)
		{
			const auto val = static_cast<float>(data[y * width + x]);
			if (isnan(val))		// SP5: it ended the program here (hcImageFITS::save reloads the file first: not seen)
			{
				PRINTERR("a NaN pixel at " + to_string(x) + ", " + to_string(y) + " in '" + path + "': its keys not written");
				return false;
			}
			mean += val;
			if (val < minVal)	minVal = val;
			if (val > maxVal)	maxVal = val;
		}
	mean /= static_cast<float>(width*height);

	writeKeyFloat("IMGMN01", "Image mean", mean);
	writeKeyFloat("IMGMIN01", "Image Min", minVal);
	writeKeyFloat("IMGMAX01", "Image Max", maxVal);
	writeKeyFloat("CDELT1", "Carrington time / rad", (2*PI)/width);
	writeKeyFloat("CDELT2", "Sine latitude / 1", 2*synInfo.maxSinLat/(height-1));
	writeKeyFloat("MAXSINLA", "Sine latitude of center of north-most pixel", synInfo.maxSinLat);

	writeKeyFloat("MINSINLA", "Sine latitude of center of south-most pixel", -synInfo.maxSinLat);
	writeKeyString("BUNIT", "unit of pixel values", "GAUSS");

	return true;
}

void SynPhotMagfield::dump() const
{
	cout << "Dumping SynPhotMagfield:\n";
	synInfo.dump();
	cout << "width:  " << width << "\n";
	cout << "height: " << height << "\n";
}
