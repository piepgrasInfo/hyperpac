#include "src/XuBorovskyCompare.h"
#include "src/filenames.h"
#include "src/pfssSolution.h"

#include "src/instrumentsACE.h"
#include "src/pfssSolutionInfo.h"
#include "src/ellipticalGrid.h"
#include "src/solarRotation.h"
#include "engine/math/hcCoordTransform.h"
#include "engine/hcSpacecraft.h"

#include <algorithm>
#include <atomic>
#include <cmath>
#include <filesystem>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <memory>
#include <mutex>
#include <numeric>
#include <optional>
#include <regex>
#include <sstream>
#include <thread>
#include <vector>

using namespace std;

namespace {

#ifdef NUMTHREADS
constexpr uint analysisThreads = NUMTHREADS;	// the analysis' pool
#else
constexpr uint analysisThreads = 1;
#endif

}	// namespace

//------------------------------------------------------------------------------------------------------------
//------------------------------------------------------------------------------------------------------------
//------------------------------------------------------------------------------------------------------------
//
//                          MagfieldInsituCompareSample
//
//------------------------------------------------------------------------------------------------------------
//------------------------------------------------------------------------------------------------------------
//------------------------------------------------------------------------------------------------------------

MagfieldInsituCompareSample::MagfieldInsituCompareSample(const hcDate &when, const Vec3D &footField, const Vec3D &insituField,
														 hcFloat windSpeed) :
	date(when),
	magFoot(footField),
	magInsitu(insituField),
	speed(windSpeed)
{}

bool MagfieldInsituCompareSample::operator==(const MagfieldInsituCompareSample &other) const
{
	return date == other.date;
}

std::weak_ordering MagfieldInsituCompareSample::operator<=>(const MagfieldInsituCompareSample &other) const
{
	return date <=> other.date;
}

bool MagfieldInsituCompareSample::correctPolarity() const
{
	const bool signFoot	= magFoot[0] 	> 0.0;
	const bool signInsitu	= magInsitu[0] 	> 0.0;

	return signFoot == signInsitu;
}

string MagfieldInsituCompareSample::toString() const
{
	// data	speed magFoot(x3) magInsitu(x3) corrPolarity
	stringstream retval;
	retval << date.toString() 	<< "\t" << speed 		<< "\t";
	retval << magFoot[0] 		<< "/" 	<< magFoot[1]	<< "/" << magFoot[2] 	<< "\t";
	retval << magInsitu[0] 		<< "/" 	<< magInsitu[1] << "/" << magInsitu[2] 	<< "\t" << correctPolarity();
	return retval.str();
}

//------------------------------------------------------------------------------------------------------------
//------------------------------------------------------------------------------------------------------------
//------------------------------------------------------------------------------------------------------------
//
//                          XuBorovskySample
//
//------------------------------------------------------------------------------------------------------------
//------------------------------------------------------------------------------------------------------------
//------------------------------------------------------------------------------------------------------------

XuBorovskySample::XuBorovskySample(const hcDate &when, const Vec3D &footField, const Vec3D &insituField, hcFloat windSpeed,
								   hcFloat protonDensity, hcFloat temp, uint rotation) :
	MagfieldInsituCompareSample(when, footField, insituField, windSpeed),
	density(protonDensity),
	temperature(temp),
	CRnum(rotation)
{}

uint XuBorovskySample::getType() const
{
	if(speed==0.0 || magInsitu.length() == 0.0 || magFoot.length() == 0.0 || density == 0.0 || temperature == 0.0)	// sample invalid
	{
		return 4;
	}

	// Xu-Borovsky scheme, 2014

	const hcFloat kb		= 8.617333262145E-5;		// Boltzmann constant		(eV/K)
	const hcFloat T		= temperature*kb;			// temperatur 				(eV)
	const hcFloat v		= speed/1E3;				// sw speed 				(km/s)
	const hcFloat n		= density/1E6;				// proton particle density  (1/cm^3)
	const hcFloat B		= magInsitu.length()*1E9;	// magnetic flux density 	(nT)

	const hcFloat q1val	= 0.841 	* B * pow(n, -0.315) * pow(T, -0.222) * pow(v, -0.171);
	const hcFloat q2val	= 8.77E-11 	* T * pow(B, 1.42  ) * pow(v, 3.44  ) * pow(n, -2.12 );
	const hcFloat q3val	= 0.0561 	* T * pow(B, 0.752 ) * pow(v, 0.445 ) * pow(n, -1.14 );

	const bool q1			= q1val > 1.0;
	const bool q2			= q2val > 1.0;
	const bool q3			= q3val < 1.0;

	uint 		binNum	= 0;
	if(q1)		binNum	= 0;	// ejecta
	else if(q2)	binNum	= 1;	// coronal-hole
	else if(q3)	binNum	= 2;	// sector-reversal
	else		binNum	= 3;	// streamer-belt

	return binNum;
}

string XuBorovskySample::toString() const
{
	stringstream retval;
	retval << MagfieldInsituCompareSample::toString() << "\t" << density << "\t" << temperature << "\t" << CRnum << "\t" << getType();
	return retval.str();
}

//------------------------------------------------------------------------------------------------------------
//------------------------------------------------------------------------------------------------------------
//------------------------------------------------------------------------------------------------------------
//
//                          MagfieldInsituCompare
//
//------------------------------------------------------------------------------------------------------------
//------------------------------------------------------------------------------------------------------------
//------------------------------------------------------------------------------------------------------------

MagfieldInsituCompare::MagfieldInsituCompare(InstrumentMagnetometer *magnetometer, InstrumentSpeed *speedometer, uint numSpeedBins,
		const hcFloat *speedBounds, const hcDate &periodStart, const hcDate &periodEnd, hcFloat period, methodID model, hcFloat ell,
		hcFloat ssRadius, uint order, uint shells, uint latitudes, uint longitudes) :
	instMag(magnetometer),
	instSpeed(speedometer),
	start(periodStart),
	end(periodEnd),
	samplePeriod(period),
	method(model),
	ellipticity(ell),
	sourceSurfaceRadius(ssRadius),
	shcOrder(order),
	compResR(shells),
	compResTheta(latitudes),
	compResPhi(longitudes)
{
	allocate(numSpeedBins, speedBounds);
}

MagfieldInsituCompare::MagfieldInsituCompare(const MagfieldInsituCompare &other) :
	MagfieldInsituCompare(other.instMag, other.instSpeed, other.numBins, other.binUpperBounds, other.start, other.end, other.samplePeriod,
						  other.method, other.ellipticity, other.sourceSurfaceRadius, other.shcOrder, other.compResR,
						  other.compResTheta, other.compResPhi)
{
	copyCounts(other);
}

MagfieldInsituCompare &MagfieldInsituCompare::operator=(const MagfieldInsituCompare &other)
{
	if(this == &other)
		return *this;

	instMag				= other.instMag;
	instSpeed			= other.instSpeed;
	start				= other.start;
	end					= other.end;
	samplePeriod		= other.samplePeriod;
	method				= other.method;
	ellipticity			= other.ellipticity;
	sourceSurfaceRadius	= other.sourceSurfaceRadius;
	shcOrder			= other.shcOrder;
	compResR			= other.compResR;
	compResTheta		= other.compResTheta;
	compResPhi			= other.compResPhi;
	allocate(other.numBins, other.binUpperBounds);
	copyCounts(other);

	return *this;
}

// the counts and the bins anew, the old freed: there is no destructor, the last ones leak (XB4, deferred)
void MagfieldInsituCompare::allocate(uint numSpeedBins, const hcFloat *speedBounds)
{
	delete [] binUpperBounds;
	delete [] numAvailableSamples;
	delete [] numCorrPolarity;
	delete [] numFalsePolarity;
	delete [] bins;

	numRequestedSamples			= 0;
	numAvailableSamplesSpeed	= 0;
	numAvailableSamplesMag		= 0;
	numBins						= numSpeedBins;
	binUpperBounds 				= new hcFloat[numBins-1];		// 0 bins: 2^32-1 bounds, read from a null (XB3, deferred)
	numAvailableSamples			= new uint[numBins+1];			// invalid samples stored in slot numBins
	numCorrPolarity				= new uint[numBins];
	numFalsePolarity			= new uint[numBins];
	bins						= new hcSortedListStorage<MagfieldInsituCompareSample>[numBins+1];

	for(uint i=0; i<numBins+1; ++i)
	{
		if(i<numBins-1)
			binUpperBounds[i]	= speedBounds[i];

		if(i<numBins)
		{
			numCorrPolarity[i]		= 0;
			numFalsePolarity[i]		= 0;
		}

		numAvailableSamples[i]		= 0;
	}
}

// numBins of the numBins+1 bins: the invalid samples are left out (XB4, deferred)
void MagfieldInsituCompare::copyCounts(const MagfieldInsituCompare &other)
{
	numRequestedSamples			= other.numRequestedSamples;
	numAvailableSamplesSpeed	= other.numAvailableSamplesSpeed;
	numAvailableSamplesMag		= other.numAvailableSamplesMag;

	for(uint i=0; i<numBins; ++i)
	{
		numAvailableSamples[i]	= other.numAvailableSamples[i];
		numCorrPolarity[i]		= other.numCorrPolarity[i];
		numFalsePolarity[i]		= other.numFalsePolarity[i];
		bins[i]					= other.bins[i];
	}
}

void MagfieldInsituCompare::addSample(const MagfieldInsituCompareSample &sample)
{
	++numRequestedSamples;
	const hcFloat speed	= sample.speed;
	const Vec3D magInsitu	= sample.magInsitu;
	const Vec3D magFoot	= sample.magFoot;

	auto owned		= std::make_unique<MagfieldInsituCompareSample>(sample);	// the bin's copy
	if(speed==0.0 || magInsitu.length() == 0.0 || magFoot.length() == 0.0)
	{
		bins[numBins].insertElement(*owned.release());
		++(numAvailableSamples[numBins]);

		if(speed != 0.0)				++numAvailableSamplesSpeed;
		if(magInsitu.length() != 0.0)	++numAvailableSamplesMag;

		return;
	}

	uint binNum		= 0;

	for(uint i=0; i<numBins; ++i)
		if(i==numBins-1 || speed < binUpperBounds[i])
		{
			binNum = i;
			break;
		}

	const bool correct = owned->correctPolarity();
	bins[binNum].insertElement(*owned.release());
	++(numAvailableSamples[binNum]);
	++numAvailableSamplesSpeed;
	++numAvailableSamplesMag;

	if(correct)							++(numCorrPolarity[binNum]);
	else								++(numFalsePolarity[binNum]);
}

string MagfieldInsituCompare::dump() const
{
	const uint numComparedSamples	= numRequestedSamples - numAvailableSamples[numBins];
	uint numCorr			= 0;
	uint numFalse			= 0;

	for(uint i=0; i<numBins; ++i)
	{
		numCorr		+= numCorrPolarity[i];
		numFalse	+= numFalsePolarity[i];
	}

	hcDate now;
	now.setFromSystemTime();
	stringstream retval;

	retval << "----------------------------------------------------------------------------------------------------------\n";
	retval << "Comparison of insitu with backtracked magnetic field on spacecraft " << getStringFromSpacecraftID(instMag->spacecraft->id) << "\n";
	retval << "----------------------------------------------------------------------------------------------------------\n\n";
	retval << "analysis done at:       " << now.toSpiceString()													<< "\n";
 	retval << "start date:             " << start.toString() << " (CR " << start.getCarringtonRotationNum() 	<< ")\n";
	retval << "end date:               " << end.toString()	<< " (CR " << end.getCarringtonRotationNum() 		<< ")\n";
	retval << "sample period (s):      " << samplePeriod														<< "\n";
	retval << "method:                 " << (method==METH_SHC?"SHC":(method==METH_NUMERIC?"Spheric Grid":"Elliptic grid")) << "\n";
	if(method==METH_SHC)		retval << "maximal SHC order:      " << shcOrder 								<< "\n";
	if(method==METH_ELLIPTICAL)	retval << "ellipticity:            " << ellipticity								<< "\n";
	retval << "grid resolution(r/t/p): " << compResR << "x" <<compResTheta << "x" << compResPhi 				<< "\n";
	retval << "numReqPoints:           " << numRequestedSamples													<< "\n";
	retval << "numComparedPoints:      " << numComparedSamples													<< "\n";
	retval << "numCorrPolarity:        " << numCorr			 													<< "\n";
	retval << "numFalsePolarity:       " << numFalse															<< "\n";
	retval << "fraction correct:       " << static_cast<hcFloat>(numCorr) / numComparedSamples					<< "\n\n";

	retval << "                        " << setw(20) << setfill(' ') << left << "instrument";
	retval << setw(24) << setfill(' ') << left << "sample period (s)";
	retval << setw(24) << setfill(' ') << left << "# samples loaded";
	retval << setw(24) << setfill(' ') << left << "# samples analyzed" << "\n";
	retval << "                     ------------------------------------------------------------------------------\n";
	retval << "magnetometer:           " 	 << setw(20) << setfill(' ') << left << getStringFromInstrumentID(instMag->id);
	retval << setw(24) << setfill(' ') << left << instMag->samplePeriod;
	retval << setw(24) << setfill(' ') << left << instMag->observations.numElements;
	retval << setw(24) << setfill(' ') << left << numAvailableSamplesMag 	<< "\n";
	retval << "speedometer:            " 	 << setw(20) << setfill(' ') << left << getStringFromInstrumentID(instSpeed->id);
	retval << setw(24) << setfill(' ') << left << instSpeed->samplePeriod;
	retval << setw(24) << setfill(' ') << left << instSpeed->observations.numElements;
	retval << setw(24) << setfill(' ') << left << numAvailableSamplesSpeed 	<< "\n\n";

	retval << "-----------------------\n";
	retval << "Detailed analysis:\n";
	retval << "-----------------------\n\n";
	for(uint i=0; i<numBins+1; ++i)
	{
		if(i==numBins-1)	retval << "v > " << setw(3) << binUpperBounds[i-1]*1E-3 << "         ";
		else if(i==0)		retval << "v < " << setw(3) << binUpperBounds[0]*1E-3 << "         ";
		else if(i==numBins)	retval << "all\n";
		else				retval << setw(3) << binUpperBounds[i-1]*1E-3 << " < v < " << setw(3) << binUpperBounds[i]*1E-3 << "   ";
	}

	retval << "---------------------------------------------------------------------------------\n";
	for(uint i=0; i<numBins; ++i)
		retval << setw(15) << setfill(' ') << left << bins[i].numElements << " ";
	retval << numComparedSamples << "\n";

	for(uint i=0; i<numBins; ++i)
		retval << setw(15) << setfill(' ') << left << static_cast<hcFloat>(numCorrPolarity[i])/bins[i].numElements << " ";
	retval << static_cast<hcFloat>(numCorr) / numComparedSamples << "\n";
	retval << "----------------------------------------------------------------------------------------------------------\n";
	retval << "----------------------------------------------------------------------------------------------------------\n";

	return retval.str();
}



//------------------------------------------------------------------------------------------------------------
//------------------------------------------------------------------------------------------------------------
//------------------------------------------------------------------------------------------------------------
//
//                          XuBorovskyCompare
//
//------------------------------------------------------------------------------------------------------------
//------------------------------------------------------------------------------------------------------------
//------------------------------------------------------------------------------------------------------------

XuBorovskyCompare::XuBorovskyCompare(InstrumentMagnetometer *magnetometer, InstrumentXuBorovsky *plasma,
		const hcDate &periodStart, const hcDate &periodEnd, std::span<const uint> excluded, methodID model, hcFloat ell,
		hcFloat ssRadius, uint order, uint shells, uint latitudes, uint longitudes, std::string streamList,
		std::span<const uint> rotations) :
	instMag(magnetometer),
	instXB(plasma),
	start(periodStart),
	end(periodEnd),
	samplePeriod(magnetometer->samplePeriod),			// no magnetometer: a null read (XB1, deferred)
	method(model),
	ellipticity(ell),
	sourceSurfaceRadius(ssRadius),
	shcOrder(order),
	compResR(shells),
	compResTheta(latitudes),
	compResPhi(longitudes),
	icmeFN(std::move(streamList)),
	numRequestedSamples(rotations.size(), 0),
	numValidSamples(rotations.size(), 0),
	CRnumbers(rotations.begin(), rotations.end()),
	excludedRot(excluded.begin(), excluded.end()),
	numThreads(analysisThreads),
	bins(rotations.size()),
	numCorrPolarity(rotations.size(), std::array<uint, 4>{}),
	numFalsePolarity(rotations.size(), std::array<uint, 4>{})
{}

// copies nothing: the copy is a compare of nothing (XB2, deferred)
XuBorovskyCompare::XuBorovskyCompare(const XuBorovskyCompare &other)
{
	operator=(other);
}

XuBorovskyCompare &XuBorovskyCompare::operator=(const XuBorovskyCompare &other)
{
	if(this == &other)
		return *this;

	PRINTERR("ass op not implemented");

	return *this;
}

void XuBorovskyCompare::addSample(const XuBorovskySample &sample)
{
	const uint CRnum		= sample.CRnum;
	const uint numCR	= static_cast<uint>(CRnumbers.size());

	// the range is checked, not the list: an unlisted rotation counts for the first, an empty list is read past (XB8,
	// deferred)
	if(CRnum < CRnumbers[0] || CRnum > CRnumbers[numCR-1])
	{
		PRINTERR("CRnum (" + to_string(CRnum) + ") is outside of analyzed time frame [" + to_string(CRnumbers[0]) + ", "
				 + to_string(CRnumbers[numCR-1]) + "]");
		return;
	}

	uint idCR		= 0;

	for(uint i=0; i<numCR; ++i)
		if(CRnumbers[i] == CRnum)
		{
			idCR = i;
			break;
		}

	++numRequestedSamples[idCR];

	auto owned	= std::make_unique<XuBorovskySample>(sample);		// the bin's copy
	const uint binNum = owned->getType();
	const bool correct = owned->correctPolarity();
	bins[idCR][binNum].insertElement(*owned.release());
	if(binNum == 4)	return;// sample invalid

	++numValidSamples[idCR];

	if(correct)		++(numCorrPolarity[idCR][binNum]);
	else			++(numFalsePolarity[idCR][binNum]);
}

void XuBorovskyCompare::excludeSample()
{
	++numExcludedSamples;
}

namespace {

// the four kinds' columns, as the dump heads them
constexpr std::array<const char *, 4> kindColumns = {"ejecta          ", "coronal-hole    ", "sector-rev.     ", "streamer-belt   "};

// sorted as the bubble sort it replaces sorted: a nan never moves, the values between two nans are sorted among themselves
void sortBetweenNaNs(std::vector<hcFloat> &values)
{
	auto first = values.begin();
	while(first != values.end())
	{
		const auto last = std::find_if(first, values.end(), [](hcFloat value){ return std::isnan(value); });
		std::sort(first, last);
		first = last == values.end() ? last : last + 1;
	}
}

/*!	\brief the leave-one-out cross-validation over the rotations, of one kind or of all four	*/
struct CrossValidation
{
	std::vector<hcFloat> fraction;	/*!< \brief the fraction of correct polarities without rotation i					*/
	hcFloat median	= 0.0;			/*!< \brief "ave. corr.": the fractions' median, one element high (XB6, deferred)	*/
	hcFloat spread	= 0.0;			/*!< \brief "std. error": their standard deviation about the median				*/
};

CrossValidation crossValidate(const std::vector<uint> &correct, const std::vector<uint> &samples)
{
	const uint numCR = static_cast<uint>(samples.size());
	CrossValidation cv;
	cv.fraction.resize(numCR);

	// a rotation without samples, an excluded one, is a fold of the whole set (XB7, deferred)
	for(uint i=0; i<numCR; ++i)
	{
		uint numSamples	= 0;
		uint numCorrect	= 0;
		for(uint j=0; j<numCR; ++j)
		{
			if(j==i) continue;
			numSamples	+= samples[j];
			numCorrect	+= correct[j];
		}
		cv.fraction[i] = static_cast<hcFloat>(numCorrect) / numSamples;
	}

	// the element above the median, and past the end for up to two rotations (XB6, deferred)
	std::vector<hcFloat> sorted = cv.fraction;
	sortBetweenNaNs(sorted);
	const bool even	= numCR % 2 == 0;
	cv.median		= even ? (sorted[numCR/2] + sorted[numCR/2+1])/2.0 : sorted[numCR/2+1];

	for(uint i=0; i<numCR; ++i)
		cv.spread += (cv.fraction[i] - cv.median) * (cv.fraction[i] - cv.median);
	cv.spread = sqrt(cv.spread / (numCR-1));

	return cv;
}

}	// namespace

string XuBorovskyCompare::dump() const
{
	const uint numCR		= static_cast<uint>(CRnumbers.size());

	// per rotation, the samples and the correct ones of each kind and of all four
	std::array<std::vector<uint>, 4> samplesOf;
	std::array<std::vector<uint>, 4> correctOf;
	std::vector<uint> samplesAll(numCR, 0);
	std::vector<uint> correctAll(numCR, 0);
	std::vector<uint> falseAll(numCR, 0);
	for(uint k=0; k<4; ++k)
	{
		samplesOf[k].assign(numCR, 0);
		correctOf[k].assign(numCR, 0);
	}
	for(uint i=0; i<numCR; ++i)
		for(uint k=0; k<4; ++k)
		{
			samplesOf[k][i]	= bins[i][k].numElements;
			correctOf[k][i]	= numCorrPolarity[i][k];
			samplesAll[i]	+= bins[i][k].numElements;
			correctAll[i]	+= numCorrPolarity[i][k];
			falseAll[i]		+= numFalsePolarity[i][k];
		}

	const auto sum = [](const std::vector<uint> &values){ return std::accumulate(values.begin(), values.end(), 0u); };
	const uint numAllRequested	= sum(numRequestedSamples);				// over all rotations
	const uint numAllValid		= sum(numValidSamples);
	const uint numAllCorr		= sum(correctAll);
	const uint numAllFalse		= sum(falseAll);

	std::array<CrossValidation, 5> cv;									// the kinds', then all four's
	for(uint k=0; k<4; ++k)
		cv[k]	= crossValidate(correctOf[k], samplesOf[k]);
	cv[4]		= crossValidate(correctAll, samplesAll);

	hcDate now;
	now.setFromSystemTime();
	stringstream retval;

	const auto kinds = [&retval]
	{
		for(const char *column : kindColumns)
			retval << column;
		retval << "all\n";
	};
	const auto crossValidationRows = [&retval, &cv](const char *last)
	{
		retval << "ave. corr.      ";
		for(uint k=0; k<5; ++k)
			retval << setw(15) << setfill(' ') << left << cv[k].median << (k < 4 ? " " : "\n");
		retval << "std. error      ";
		for(uint k=0; k<5; ++k)
			retval << setw(15) << setfill(' ') << left << cv[k].spread << (k < 4 ? " " : last);
	};

	retval << "----------------------------------------------------------------------------------------------------------\n";
	retval << " Xu-Borovsky analysis on spacecraft " << getStringFromSpacecraftID(instMag->spacecraft->id) 		<< "\n";
	retval << "----------------------------------------------------------------------------------------------------------\n\n";
	retval << "analysis done at:       " << now.toSpiceString()													<< "\n";
	retval << "number of threads:      " <<	numThreads															<< "\n";
	retval << "analysis time:          " << compTime 															<< " s\n\n";
 	retval << "start date:             " << start.toString() << " (CR " << start.getCarringtonRotationNum() 	<< ")\n";
	retval << "end date:               " << end.toString()	<< " (CR " << end.getCarringtonRotationNum() 		<< ")\n";
	retval << "sample period (s):      " << samplePeriod														<< "\n";
	retval << "method:                 " << (method==METH_SHC?"SHC":(method==METH_NUMERIC?"Spheric Grid":"Elliptic grid")) << "\n";
	if(method==METH_SHC)
	retval << "maximal SHC order:      " << shcOrder 															<< "\n";
	retval.precision(2);
	if(method==METH_ELLIPTICAL)
	retval << "ellipticity:            " << fixed << ellipticity												<< "\n";
	retval << "SS radius:              " << fixed << sourceSurfaceRadius										<< "\n";
	retval.precision(6);
	retval << "grid resolution(r/t/p): " << compResR << "x" <<compResTheta << "x" << compResPhi 				<< "\n";
	retval << "excluded Carrington rot:";
	for(const uint rot : excludedRot) retval << rot << ",";
	retval << "\n";
	retval << "exclude ICMEs:          " << icmeFN																<< "\n";
	retval << "numRequestedSamples:    " << numAllRequested														<< "\n";
	retval << "numExcludedSamples:     " << numExcludedSamples													<< "\n";
	retval << "numValidSamples:        " << numAllValid															<< "\n";
	retval << "numCorrPolarity:        " << numAllCorr		 													<< "\n";
	retval << "numFalsePolarity:       " << numAllFalse															<< "\n";
	retval << "fraction correct:       " << static_cast<hcFloat>(numAllCorr) / numAllValid						<< "\n\n";
	retval << "                        " << setw(20) << setfill(' ') << left << "instrument";
	retval << setw(24) << setfill(' ') << left << "sample period (s)";
	retval << setw(24) << setfill(' ') << left << "# samples loaded"<< "\n";
	retval << "                        ----------------------------------------------------------------\n";
	retval << "magnetometer:           " 	 << setw(20) << setfill(' ') << left << getStringFromInstrumentID(instMag->id);
	retval << setw(24) << setfill(' ') << left << instMag->samplePeriod;
	retval << setw(24) << setfill(' ') << left << instMag->observations.numElements << "\n";
	retval << "Xu-Borovsky device:     " 	 << setw(20) << setfill(' ') << left << getStringFromInstrumentID(instXB->id);
	retval << setw(24) << setfill(' ') << left << instXB->samplePeriod;
	retval << setw(24) << setfill(' ') << left << instXB->observations.numElements << "\n\n";
	retval << "------------------------------------------------------------------------------------------------\n";
	retval << "All CRs         ";
	kinds();
	retval << "------------------------------------------------------------------------------------------------\n";
	retval << "# samples       ";
	for(uint k=0; k<4; ++k)
		retval << setw(15) << setfill(' ') << left << sum(samplesOf[k]) << " ";
	retval << numAllValid << "\n";
	retval << "frac. of all    ";
	for(uint k=0; k<4; ++k)
		retval << setw(15) << setfill(' ') << left << static_cast<hcFloat>(sum(samplesOf[k]))/numAllValid << " ";
	retval << "1.0\n";
	retval << "frac. corr.     ";
	for(uint k=0; k<4; ++k)
	{
		const uint numSamples = sum(samplesOf[k]);
		retval << setw(15) << setfill(' ') << left << (numSamples == 0 ? 0.0 : static_cast<hcFloat>(sum(correctOf[k]))/numSamples) << " ";
	}
	retval << static_cast<hcFloat>(numAllCorr) / numAllValid << "\n";
	crossValidationRows("\n\n\n");

	for(uint i=0; i<numCR; ++i)
	{
		retval << "------------------------------------------------------------------------------------------------\n";
		retval << "CR" << CRnumbers[i] << "          ";
		kinds();

		retval << "------------------------------------------------------------------------------------------------\n";
		retval << "num. samples    ";
		for(uint j=0; j<4; ++j)
			retval << setw(15) << setfill(' ') << left << bins[i][j].numElements << " ";
		retval << numValidSamples[i] << "\n";

		retval << "frac. of all    ";
		for(uint j=0; j<4; ++j)
			retval << setw(15) << setfill(' ') << left << static_cast<hcFloat>(bins[i][j].numElements)/numValidSamples[i] << " ";
		retval << "1.0\n";

		retval << "frac. corr.     ";
		for(uint j=0; j<4; ++j)
		{
			const hcFloat frac = bins[i][j].numElements == 0 ? 0.0 : static_cast<hcFloat>(numCorrPolarity[i][j])/bins[i][j].numElements;
			retval << setw(15) << setfill(' ') << left << frac << " ";
		}
		retval << static_cast<hcFloat>(correctAll[i]) / numValidSamples[i] << "\n\n\n";
	}

	retval << "------------------------\n";
	retval << "Cross-validation scheme:\n";
	retval << "------------------------\n\n";

	retval << "                ";
	kinds();
	retval << "------------------------------------------------------------------------------------------------\n";
	crossValidationRows("\n\n");

	for(uint i=0; i<numCR; ++i)
	{
		retval << "w/o CR" << CRnumbers[i] << "      ";
		for(uint k=0; k<5; ++k)
			retval << setw(15) << setfill(' ') << left << cv[k].fraction[i] << (k < 4 ? " " : "\n");
	}

	return retval.str();
}

//------------------------------------------------------------------------------------------------------------
//------------------------------------------------------------------------------------------------------------
//------------------------------------------------------------------------------------------------------------
//
//                          the analysis
//
//------------------------------------------------------------------------------------------------------------
//------------------------------------------------------------------------------------------------------------
//------------------------------------------------------------------------------------------------------------

namespace {

bool skipRotation(uint numExcluded, const uint *excludedRot, uint crNum)
{
	return std::find(excludedRot, excludedRot + numExcluded, crNum) != excludedRot + numExcluded;
}

// the PFSS solution of a rotation, its configuration file under inDir; only whether there is one if checkOnly
bool loadSolution(PFSSsolution *solution, const string &inDir, uint crNum, methodID method,
		hcFloat rss, hcFloat ellipticity, uint shcOrder, uint compResR, uint compResTheta, uint compResPhi, bool checkOnly)
{
	const PFSSsolutionInfo info(	SynopticInfo((crNum <=2104 ? ORIGIN_SOHOMDI : ORIGIN_SDOHMI), 0.0, crNum, 0),
								sizeof(hcFloat), MODEL_PFSS, method, GROUP_KIEL, rss,
								ellipticity, shcOrder, compResR, compResTheta, compResPhi);
	stringstream filename;
	filename << inDir << "/" << info.CRnum << "/" << getFilename_pfssSolutionConfig(info);

	if(!doesFileExist(filename.str()))
	{
		cout << __FILE__ << ":" << __LINE__ << " File\n'" << filename.str() << "'\ndoes not exist.\n\n";
		return false;
	}

	if(!checkOnly && !solution->load(filename.str()))
	{
		PRINTERR("Solution '" + filename.str() + "' cannot not be loaded");
		return false;
	}
	return true;
}

// the heliographic position (spherical) a craft's position maps back to along the Parker spiral, on the source surface - in
// the grid's elliptical coordinates when the method is elliptical: where the line from the Sun's centre to the craft
// crosses the elliptical source surface, mapped back from that height. An "old approach", intersecting the line through
// the back-mapped point instead, was computed only for a debug string nobody printed; it went with its exit(1)
Vec3D getPosBM_HGC_s(const PFSSsolution &solution, methodID method, const Vec3D &posSC_HAE_s, const hcDate &time, hcFloat ellipticity, hcFloat ss,
					hcFloat swSpeed)
{
	if(method != METH_ELLIPTICAL)
	{
		const Vec3D posBM_HAE_s	= parkerBackmapHAE_s(posSC_HAE_s, time, ellipticity*ss*r_sol, swSpeed);	// position on boundingsphere
		return HAE2HGC_c(posBM_HAE_s.convCoordSpher2Cart(), time).convCoordCart2Spher();
	}

	const auto &ellGrid			= static_cast<const EllipticalGrid &>(*solution.solver.grid);		// known to be one now
	const bool prolate 			= ellGrid.prolate;
	const hcFloat e				= prolate ? 1.0 / ellipticity : ellipticity;
	const Vec3D posSC_HGC_c		= HAE2HGC_c(posSC_HAE_s.convCoordSpher2Cart(), time);
	const hcFloat x				= posSC_HGC_c[0] / r_sol;
	const hcFloat y				= posSC_HGC_c[1] / r_sol;
	const hcFloat z				= posSC_HGC_c[2] / r_sol;
	const hcFloat lambda		= ss * (prolate ? sqrt(1/(x*x + y*y + z*z/(e*e))) : sqrt(1/(x*x/(e*e) + y*y/(e*e) + z*z)));
	const Vec3D intersect		= lambda * posSC_HGC_c;
	const hcFloat r				= intersect.length();

	return convCoordSpher2Ell(parkerBackmapHGC_s(posSC_HGC_c.convCoordCart2Spher(), time, r, swSpeed), ellGrid);
}

// parked (kept at the gate): writes, per kind, the field's spiral angle and its turn from the sample before to the files
// CR<start>-<end>_<kind> - its call in analyzeXuBorovsky is commented out. A kind without a sample in the first rotation
// is read through a null (XB12, deferred)
[[maybe_unused]] bool histogramSWstreams(	const hcDate &start, const hcDate &end, XuBorovskyCompare &compXB, const InstrumentMagnetometer *instrMag, const InstrumentXuBorovsky *instrXB,
							SWregime *regime, bool excludeRegime, uint numExcluded, const uint *excludedRot, hcFloat ss)
{
	cout << "SW stream analysis.\n";
	fflush(stdout);
	const hcFloat samplePeriod	= instrMag->samplePeriod;

	hcDate time = start - static_cast<int128>(samplePeriod * hcDate::facSec);
	uint crNum	= 0;

	while(time < end)
	{
		time += static_cast<int128>(samplePeriod * hcDate::facSec);
		if(time >= end) break;

		if(time.getCarringtonRotationNum() != crNum)
			crNum 		= time.getCarringtonRotationNum();
		if(skipRotation(numExcluded, excludedRot, crNum))	continue;

		const SWstream *stream		= (regime == nullptr ? nullptr : regime->getStreamAt(time));
		const bool includeSample 		=  regime == nullptr
								||(stream != nullptr && !excludeRegime)
								||(stream == nullptr &&  excludeRegime);

		if(!includeSample)
		{
			compXB.excludeSample();
			continue;
		}

		const Vec3D posSC_HAE_c		= instrMag->spacecraft->getPos(time);
		const Vec3D B_insitu_HAE_c	= instrMag->getB(time);
		const Vec3D B_insitu_HAE_s	= B_insitu_HAE_c.convVecCart2Spher(posSC_HAE_c);
		const hcFloat swSpeed			= instrXB->getSpeed(time);
		const hcFloat density			= instrXB->getDensity(time);
		const hcFloat temperature		= instrXB->getTemperature(time);

		if(swSpeed == 0.0 || B_insitu_HAE_s[0] == 0.0)
		{
			compXB.addSample(XuBorovskySample(time, Vec3D(0.0, 0.0, 0.0), B_insitu_HAE_s, swSpeed, density, temperature, crNum));
			continue;
		}

		const Vec3D B_insitu_SW		= B_insitu_HAE_c.convVecHAE2SW(posSC_HAE_c, swSpeed, ss*r_sol, time);
		const Vec3D B					= Vec3D(1.0, 0.0, 0.0);

		compXB.addSample(XuBorovskySample(time, B, B_insitu_SW, swSpeed, density, temperature, crNum));
	}

	int128 timeStart = 1E20;

	for (uint k=0; k<4;++k)
		if(compXB.bins[0][k].elements[0]->date.getUnixTime() < timeStart)
			timeStart = compXB.bins[0][k].elements[0]->date.getUnixTime();

	for (uint k=0; k<4;++k)
	{
		cout << "Analyze type " << k << "\n";
		const string type = k==0 ? "ej" : (k==1 ? "ch" : (k==2 ? "sr" : "sb"));
		stringstream fn;
		fn << "CR" << start.getCarringtonRotationNum() << "-" << end.getCarringtonRotationNum() << "_" << type;
		std::ofstream outfile(fn.str());
		for (uint j=start.getCarringtonRotationNum(); j<end.getCarringtonRotationNum(); ++j)
		{
			const uint idCR		= j-start.getCarringtonRotationNum();
			// parked (kept at the gate): the other output - each sample's spiral angle alone
			/*
			for (uint i=0; i<compXB.bins[idCR][k].numElements;++i)
			{
				XuBorovskySample &sample = *compXB.bins[idCR][k].elements[i];
				Vec3D B 		= sample.magInsitu;
				B				= B.normalize();
				B = B.convCoordCart2Spher();
				hcFloat angle	= B[2];
				hcDate date 	= sample.date;
				int128 time		= date.getUnixTime();

				outfile << int((time-timeStart)/hcDate::facSec) << "\t" << angle*rad2deg << "\n";
			}
			*/
			for (uint i=1; i<compXB.bins[idCR][k].numElements;++i)
			{
				const XuBorovskySample &sample = *compXB.bins[idCR][k].elements[i];
				const XuBorovskySample &sample_m = *compXB.bins[idCR][k].elements[i-1];
				const hcDate date 	= sample.date;
				Vec3D B 		= sample.magInsitu;
				Vec3D B_m 		= sample_m.magInsitu;
				B				= B.normalize();
				B_m				= B_m.normalize();
				const Vec3D Bc 		= B.convCoordCart2Spher();
				const Vec3D Bc_m 		= B_m.convCoordCart2Spher();
				hcFloat spirang	= Bc[2]*rad2deg;
				hcFloat spirang_m= Bc_m[2]*rad2deg;
				if(spirang > 270)   spirang   -= 360;
				if(spirang_m > 270) spirang_m -= 360;
				const hcFloat pol		= (spirang > 90 	? -1.0 : 1.0);
				const hcFloat pol_m	= (spirang_m > 90 	? -1.0 : 1.0);
				const hcFloat sp		= B*B_m;
				const hcFloat angle	= acos(sp);
				const int128 unixTime	= date.getUnixTime();
				const hcFloat phi		= Bc[2];
				const hcFloat phi_m	= Bc_m[2];
				const hcFloat diff	= fabs(phi-phi_m-2*PI) < fabs(phi-phi_m) ? phi-phi_m-2*PI : phi-phi_m;
				outfile << int((unixTime-timeStart)/hcDate::facSec) << "\t" << spirang << "\t" << diff*rad2deg << "\t" << angle*rad2deg << "\t" << pol << "\t" << pol-pol_m << "\n";
			}
		}
		outfile.close();
	}

	cout << "Done"; fflush(stdout);
	return  true;
}

/*! \brief the analysis of a block of samples: from start, one per magnetometer sample period, before end; each rotation's
 * 	PFSS solution loaded into solution as the samples reach it, the compare under its mutex
 */
bool analyzeXuBorovsky_ST(	const hcDate &start, const hcDate &end, XuBorovskyCompare &compXB, PFSSsolution &solution, const InstrumentMagnetometer *instrMag, const InstrumentXuBorovsky *instrXB,
							SWregime *regime, bool excludeRegime, uint numExcluded, const uint *excludedRot,
							const string &inDir, hcFloat ss, hcFloat ellipticity, uint shcOrder, uint compResR, uint compResTheta, uint compResPhi, std::mutex &mutexStruct)
{
	const methodID method = shcOrder > 0 ? METH_SHC : (ellipticity == 1.0 ? METH_NUMERIC : METH_ELLIPTICAL);
	const hcFloat samplePeriod	= instrMag->samplePeriod;

	hcDate time = start - static_cast<int128>(samplePeriod * hcDate::facSec);
	uint crNum	= 0;

	// parked (kept at the gate): a file of each rotation's footpoints, opened below, written per sample
	//std::ofstream footpointFile;

	while(time < end)
	{
		time += static_cast<int128>(samplePeriod * hcDate::facSec);
		if(time >= end) break;

		if(time.getCarringtonRotationNum() != crNum)			// need to load new Carrington rotation (TODO: Threaded: optimize here, loading the same rotation for different threads is expensive)
		{
			crNum 		= time.getCarringtonRotationNum();
			if(skipRotation(numExcluded, excludedRot, crNum))	continue;
			stringstream sstream;sstream << __FILE__ << ":" << __LINE__ << ":  load new solution for rot " << crNum << "\n";cout << sstream.str();fflush(stdout);
			const bool retval = loadSolution(&solution, inDir, crNum, method, ss*r_sol, ellipticity, shcOrder, compResR, compResTheta, compResPhi, false);
			if(!retval)
			{
				const std::lock_guard lock(mutexStruct);		// the threads wrote it without the mutex
				compXB.valid	= false;
				return false;
			}

			//const string strXB = getStringFromInstrumentID(instrXB->id);
			//stringstream footpointFN;
			//footpointFN.precision(4);
			//footpointFN << "CR" << crNum << "_ell" << ellipticity << "_" << strXB;
			//footpointFile.close();
			//footpointFile.open(footpointFN.str());
			//footpointFile.precision(4);
		}
		if(skipRotation(numExcluded, excludedRot, crNum))	continue;

		const SWstream *stream		= (regime == nullptr ? nullptr : regime->getStreamAt(time));
		const bool includeSample 		=  regime == nullptr
								||(stream != nullptr && !excludeRegime)
								||(stream == nullptr &&  excludeRegime);

		if(!includeSample)
		{
			const std::lock_guard lock(mutexStruct);
			compXB.excludeSample();
			continue;
		}

		const Vec3D posSC_HAE_c		= instrMag->spacecraft->getPos(time);
		const Vec3D posSC_HAE_s		= posSC_HAE_c.convCoordCart2Spher();
		const Vec3D B_insitu_HAE_c	= instrMag->getB(time);
		const Vec3D B_insitu_HAE_s	= B_insitu_HAE_c.convVecCart2Spher(posSC_HAE_c);
		const hcFloat swSpeed			= instrXB->getSpeed(time);
		const hcFloat density			= instrXB->getDensity(time);
		const hcFloat temperature		= instrXB->getTemperature(time);

		if(swSpeed == 0.0 || B_insitu_HAE_s[0] == 0.0)
		{
			const std::lock_guard lock(mutexStruct);
			compXB.addSample(XuBorovskySample(time, Vec3D(0.0, 0.0, 0.0), B_insitu_HAE_s, swSpeed, density, temperature, crNum));
			continue;
		}

		Vec3D posBM_HGC_s		= getPosBM_HGC_s(solution, method, posSC_HAE_s, time, ellipticity, ss, swSpeed);
		const Vec3D B_insitu_SW		= B_insitu_HAE_c.convVecHAE2SW(posSC_HAE_c, swSpeed, ss*r_sol, time);

		unsigned char error;
		Vec3D B;
		const bool intbool = solution.solver.grid->getInterpolatedB(B, posBM_HGC_s, error, false);

		if(!intbool)
		{
			const SphericalGrid *gr 	= solution.solver.grid;
			const bool elliptical		= gr->isElliptical();
			const Vec3D hiPos			= gr->getPos(gr->getIndex(gr->numR-1, 0, 0), elliptical);
			const hcFloat diff 		= (posBM_HGC_s[0] -  hiPos[0])/posBM_HGC_s[0];
			cout.precision(6);
			cout << __FILE__ << "/" << __LINE__ << " " << posBM_HGC_s[0] << "(" << gr->upperR << ")" << " - " << fabs(posBM_HGC_s[0] - gr->upperR) << " diff: " << diff << "\n";
		}

		const XuBorovskySample sampleXB(time, B, B_insitu_SW, swSpeed, density, temperature, crNum);

		//footpointFile << posBM_HGC_s[1] << "\t" << posBM_HGC_s[2] << "\t" << B[0] << "\t" << B[1] << "\t" << B[2] << "\t" << B_insitu_SW[0] << "\t" << B_insitu_SW[1] << "\t" << B_insitu_SW[2] << "\t";
		//footpointFile << sampleXB.correctPolarity() << "\t" << sampleXB.getType() << "\t" << swSpeed << "\t" << density << "\t" << temperature << "\t" << (int)(sampleXB.date.getUnixTime()/hcDate::facSec) << "\n";
		const std::lock_guard lock(mutexStruct);
		compXB.addSample(sampleXB);
	}

	return  true;
}

/*! \brief the analysis of a period in blocks of 5000 samples on a pool of NUMTHREADS threads (one without it), each
 * 	block with a PFSS solution of its own, the compare shared under a mutex. The pthreads it replaces read and wrote their
 * 	counters without the mutex, spun while every thread ran, polled the last ones once a second and could exit(1)
 */
void analyzeXuBorovsky_MT(	const hcDate &start, const hcDate &end, XuBorovskyCompare &compXB, InstrumentMagnetometer *instrMag, InstrumentXuBorovsky *instrXB,
							SWregime *regime, bool excludeRegime, uint numExcluded, const uint *excludedRot,
							const string &inDir, hcFloat ss, hcFloat ellipticity, uint shcOrder, uint compResR, uint compResTheta, uint compResPhi)
{
	const uint numThreads			= analysisThreads;
	cout << "Started multi-threaded XuBorovsky analysis with " << numThreads << " threads.\n";fflush(stdout);

	const hcFloat samplePeriod		= instrMag->samplePeriod;
	const uint numSamplesPerThread	= 5000;
	const uint numBlocks			= static_cast<uint>(static_cast<hcFloat>((end-start)/hcDate::facSec)/samplePeriod/numSamplesPerThread+1);

	std::mutex mutexStruct;
	std::atomic<uint> next{0};
	const auto worker = [&]
	{
		for(uint i = next++; i < numBlocks; i = next++)
		{
			const hcDate threadStart	= start + static_cast<int128>(numSamplesPerThread * samplePeriod*hcDate::facSec * i);
			const hcDate threadEnd	= i<numBlocks-1 ? threadStart + static_cast<int128>(samplePeriod*hcDate::facSec * numSamplesPerThread) : end;
			PFSSsolution solution;

			const bool retval = analyzeXuBorovsky_ST(	threadStart, threadEnd, compXB, solution, instrMag, instrXB, regime, excludeRegime, numExcluded,
												excludedRot, inDir, ss, ellipticity, shcOrder, compResR, compResTheta, compResPhi, mutexStruct);
			if(!retval)
			{
				stringstream sstream;
				sstream << __FILE__ << ":" << __LINE__ << ": analyzeXuBorovsky_ST gave error\n";
				sstream << "ret: " << retval << " block: " << i << " finished " << threadStart.toSpiceString() << "/" << threadEnd.toSpiceString() << "\n";
				cout << sstream.str();
				fflush(stdout);
			}
		}
	};

	std::vector<std::thread> threads;
	for(uint t=0; t<numThreads; ++t)
		threads.emplace_back(worker);
	for(std::thread &t : threads)
		t.join();
}

bool paramValidityCheck(const hcDate &start, const hcDate &end, const InstrumentMagnetometer *instrMag, const InstrumentXuBorovsky *instrXB,
						const SWregime *regime)
{
	if(end <= start)
	{
		PRINTERR("start date (" + start.toString() + ") not before end date (" + end.toString() + ")");
		return false;
	}

	// the plasma instrument tested twice, the magnetometer not - its spacecraft is read through a null (XB10, deferred)
	if(instrXB == nullptr)
	{
		PRINTERR("Magnetometer instrument = NULL");
		return false;
	}

	if(instrXB == nullptr)
	{
		PRINTERR("Speed instrument = NULL");
		return false;
	}

	const bool analyzeRegime 	= regime != nullptr;
	const spacecraftID scID	= instrMag->spacecraft->id;

	if(analyzeRegime && regime->spacecraft != scID)
	{
		PRINTERR("SWregime to be excluded/included is for sc " + getStringFromSpacecraftID(regime->spacecraft)
				 + " but instrument is mounted on " + getStringFromSpacecraftID(scID));
		return false;
	}

	return true;
}

// whether every rotation of the period, but the excluded ones, has its PFSS solution; the rotations, the excluded ones
// too, into CRnumbers
bool checkCRavailability(const hcDate &start, const hcDate &end, hcFloat ss, hcFloat ellipticity, uint shcOrder, methodID method, const string &inDir,
						std::vector<uint> &CRnumbers,
						uint numExcluded, const uint *excludedRot, uint compResR, uint compResTheta, uint compResPhi)
{
	hcDate time 	= start - 86400 * hcDate::facSec;
	uint crNum		= 0;

	cout << "Checking available solutions...";fflush(stdout);
	while(time < end)
	{
		time += 86400 * hcDate::facSec;
		if(time >= end) break;

		if(time.getCarringtonRotationNum() != crNum)
		{
			crNum 				= time.getCarringtonRotationNum();
			CRnumbers.push_back(crNum);
			if(skipRotation(numExcluded, excludedRot, crNum))	continue;

			if(!loadSolution(nullptr, inDir, crNum, method, ss*r_sol, ellipticity, shcOrder, compResR, compResTheta, compResPhi, true))
				return false;
		}
	}
	cout << "all found.\n";fflush(stdout);
	return true;
}

// loads both instruments' period, resamples them to samplePeriod (0: the longer of their periods) and smooths the
// magnetometer with a moving average of fifteen samples. The average is ACE's: every record is cast to ACE's MAG record,
// another magnetometer's is read through a null; its records are put over the instrument's without freeing those; and
// it is written under the name of the instrument's compilations, which the next run may read as raw and average again
// (XB11, deferred)
bool loadAndAverage(const hcDate &start, const hcDate &end, hcFloat samplePeriod, InstrumentMagnetometer *instrMag, InstrumentXuBorovsky *instrXB)
{
	cout << "Load mag observations " << getStringFromInstrumentID(instrMag->id)  << "...\n";fflush(stdout);
	instrMag->loadObservations(start, end);
	cout << "Load XB observations " << getStringFromInstrumentID(instrXB->id)  << "...\n";fflush(stdout);
	instrXB->loadObservations(start, end);
	cout << "Loaded    " 	<< instrMag->observations.numElements 	<< " magnetic observations (cadance = " << instrMag->samplePeriod << "s) and ";
	cout 					<< instrXB->observations.numElements 	<< " XB observations (cadance = " << instrXB->samplePeriod << "s)\n";fflush(stdout);

	if(instrMag->observations.numElements == 0 || instrXB->observations.numElements == 0)
	{
		PRINTERR("one or both instruments cannot be loaded");
		return false;
	}

	if(samplePeriod == 0.0) 					samplePeriod = max(instrMag->samplePeriod, instrXB->samplePeriod);
	if(samplePeriod != instrMag->samplePeriod)	instrMag->resample(samplePeriod);
	if(samplePeriod !=  instrXB->samplePeriod)	instrXB->resample(samplePeriod);

	if(samplePeriod <= 0.0)
	{
		PRINTERR("SamplePeriod is <= zero. No analysis possible");
		return false;
	}

	cout << "Resampled " 	<< instrMag->observations.numElements 	<< " magnetic observations (cadance = " << instrMag->samplePeriod << "s) and ";
	cout 					<< instrXB->observations.numElements 	<< " XB observations (cadance = " << instrXB->samplePeriod << "s) \n";fflush(stdout);

	cout << "TODO: creating moving average...\n";
	const uint ww 	= 7;
	const uint num 	= instrMag->observations.numElements;

	hcSortedListStorage<Observation> copy;
	copy.init(num);

	for(uint i=0; i<num; ++i)
	{
		ObsACE_MAG_4min *obs = new ObsACE_MAG_4min();
		*obs = *(dynamic_cast<ObsACE_MAG_4min*>(&instrMag->observations[i]));

		if(i < ww || i > num - ww -1)
		{
			copy.elements[i] = obs;
			continue;
		}

		for(uint k=1; k<=ww; ++k)
		{
			*obs += instrMag->observations[i+k];
			*obs += instrMag->observations[i-k];
		}
		*obs /= 2*ww+1;
		copy.elements[i] = obs;
	}

	for (uint i=0; i<num; ++i)
		instrMag->observations.elements[i] = copy.elements[i];

	const hcDate start_i 	= instrMag->observations[0].date;
	const hcDate end_i	= instrMag->observations[num-1].date;
	stringstream filename;
	filename.precision(2);
	filename << fixed;
	filename << instrMag->directory << "/compilations/" << start_i.toString() << "_to_" << end_i.toString() << "_cad" << samplePeriod;
	std::filesystem::remove(filename.str());
	instrMag->exportBinary(filename.str());
	cout << "\n\nMoving average done\n\n\n";

	return true;
}

}	// namespace

void analyzeXuBorovsky(	const string &inDir, const string &outDir, InstrumentMagnetometer *instrMag, InstrumentXuBorovsky *instrXB,
						hcDate start, hcDate end, uint numExcluded, const uint *excludedRot, hcFloat samplePeriod,
						hcFloat ellipticity, hcFloat ss, SWregime *regime, bool excludeRegime)
{
	if(!paramValidityCheck(start, end, instrMag, instrXB, regime))	return;

	const uint shcOrder 		= 0;	// TODO function parameter
	const spacecraftID scID	= instrMag->spacecraft->id;
	const uint crStart		= start.getCarringtonRotationNum();
	const uint crEnd			= end.getCarringtonRotationNum();
	start				= start.getCarringtonRotStartDate();
	end					= end.getCarringtonRotEndDate();
	const uint compResR		= 35;
	const methodID method		= shcOrder > 0 ? METH_SHC : (ellipticity == 1.0 ? METH_NUMERIC : METH_ELLIPTICAL);

	// --------------------------------------------------------------------------------------------------------------------
	// create information output
	// --------------------------------------------------------------------------------------------------------------------
	hcDate startAna, endAna;
	startAna.setFromSystemTime();

	stringstream order;
	order << setw(2) << setfill('0') << right << shcOrder;

	cout << "---------------------------------------------------------------------\n";
	cout << "Analyze quality of PFSS prediction\n";
	cout << "---------------------------------------------------------------------\n";
	cout << "Spacecraft:          " << getStringFromSpacecraftID(scID)												<< "\n";
	cout << "InstrumentMag:       " << getStringFromInstrumentID(instrMag->id)										<< "\n";
	cout << "InstrumentXB:        " << getStringFromInstrumentID(instrXB->id)										<< "\n";
	cout << "Analysis start date: " << start.toSpiceString() << "(CR" << crStart << ")"	<< "\n";
	cout << "Analysis end date:   " << end.toSpiceString()	 << "(CR" << crEnd   << ")"	<< "\n";
	cout << "SolutionType:        " << getStringFromMethodID(method);
	if(method==METH_SHC) 		cout 		<< "(order: " 			<< order.str() 	<< ")";
	if(method==METH_ELLIPTICAL) cout 		<< "(ellipticity: " 	<< ellipticity 	<< ")";
	cout << "\nSS radius:           " << ss << " r_sol\n";

	// --------------------------------------------------------------------------------------------------------------------
	// check if analysis has already been done
	// --------------------------------------------------------------------------------------------------------------------
	const string outFilenameXB	= getFilenameAnalysisXB(outDir, instrMag->spacecraft->id, crStart, crEnd, instrMag->id, instrXB->id,
														ss, method, ellipticity);

	cout << "Filename:            " << outFilenameXB	 															<< "\n";
	cout << "Analysis started at: " << startAna.toSpiceString() 													<< "\n\n";
	fflush(stdout);

	if(doesFileExist(outFilenameXB))
	{
		cout << "-----> Analysis file does already exist. Skip recomputation.\n";
		cout << "-----> Filename: " << outFilenameXB << "\n\n";
		return;
	}

	if(!createFolderStructureTo(outFilenameXB.c_str()))
	{
		PRINTERR("directory " + outDir + " could not be created");
		return;
	}

	// --------------------------------------------------------------------------------------------------------------------
	// check if PFSS solutions are available
	// --------------------------------------------------------------------------------------------------------------------
	uint compResTheta = 0;
	uint compResPhi = 0;
	hcFloat geomFactor = 0.0;
	SphericalGrid::getOptimalGridParameters(compResR, r_sol, ss*r_sol, geomFactor, compResTheta, compResPhi);

	std::vector<uint> CRnumbers;
	if(!checkCRavailability(start, end, ss, ellipticity, shcOrder, method, inDir, CRnumbers, numExcluded, excludedRot,
							compResR, compResTheta, compResPhi))
		return;

	// --------------------------------------------------------------------------------------------------------------------
	// load Instrument data
	// --------------------------------------------------------------------------------------------------------------------

	const uint nMag 	= instrMag->observations.numElements;
	const uint nXB	= instrXB->observations.numElements;

	if(nMag == 0 || nXB == 0)		// only do the following if function was called with empty instruments, otherwise checks have already been performed
	{
		const bool retval = (nMag == 0 && nXB == 0 ? loadAndAverage(start, end, samplePeriod, instrMag, instrXB) : false );
		// 	                                   both instruments not loaded, try loading them				 one instrument loaded, the other cannot be loaded, return false

		if(!retval)
			return;
	}

	// --------------------------------------------------------------------------------------------------------------------
	// create data structs for analysis
	// --------------------------------------------------------------------------------------------------------------------

	const string icmeFN	= regime != nullptr ? regime->filename : "";

	XuBorovskyCompare compXB(instrMag, instrXB, start, end, std::span<const uint>(excludedRot, numExcluded), method, ellipticity, ss,
							shcOrder, compResR, compResTheta, compResPhi, icmeFN, CRnumbers);

	// --------------------------------------------------------------------------------------------------------------------
	// do analysis
	// --------------------------------------------------------------------------------------------------------------------
	startAna.setFromSystemTime();

	// parked (kept at the gate): the solar wind streams' histograms instead
	//histogramSWstreams(start, end, compXB, instrMag, instrXB, regime, excludeRegime, numExcluded, excludedRot, ss);
	analyzeXuBorovsky_MT(	start, end, compXB, instrMag, instrXB, regime, excludeRegime, numExcluded, excludedRot, inDir,
							ss, ellipticity, shcOrder, compResR, compResTheta, compResPhi);

	// --------------------------------------------------------------------------------------------------------------------
	// write results to file
	// --------------------------------------------------------------------------------------------------------------------

	endAna.setFromSystemTime();
	const uint diff 		= static_cast<uint>((endAna-startAna)/hcDate::facSec);
	compXB.compTime	= diff;
	if(compXB.valid)
	{
		std::ofstream outFile(outFilenameXB);
		outFile << compXB.dump();
		outFile.close();
	}
	else
		cout << __FILE__ << ":" << __LINE__ << ": analysis is invalid, no file written.\n";
	cout << "Analysis took " << diff << " seconds.\n\n";fflush(stdout);
}

void batchXuBorovsky(	const string &dirdata, const string &dirout,
						InstrumentMagnetometer *instMag, InstrumentXuBorovsky *instXB,
						SWregime &regime, const hcDate &start, const hcDate &end, uint numExcludedRot, const uint *excludedRot)
{
	cout << "BatchXuBorovsky started...\n";fflush(stdout);

	const std::array<hcFloat, 18> ss_arr	= {1.3, 1.4, 1.5, 1.6, 1.7, 1.8, 1.9, 2.0, 2.1, 2.2, 2.3, 2.4, 2.5, 2.6, 2.7, 2.8, 2.9, 3.0};
	const std::array<hcFloat, 23> ell_arr	= {1.1, 1.2, 1.3, 1.4, 1.5, 1.6, 1.7, 1.8, 1.9, 2.0, 4.0,
											   1.0/1.1, 1.0/1.2, 1.0/1.3, 1.0/1.4, 1.0/1.5, 1.0/1.6, 1.0/1.7, 1.0/1.8, 1.0/1.9,
											   1.0/2.0, 1.0/4.0, 1.0};

	const hcFloat samplePeriod = 0.0;				// the instruments' longer one

	// parked (kept at the gate): hourly samples, and two single runs in place of the batch
	/*
	hcFloat samplePeriod = 3600.0;

	hcFloat ell = 1.67;
	hcFloat ss = 2.5;
	analyzeXuBorovsky(dirdata, dirout, instMag, instXB, start, end, numExcludedRot, excludedRot, 0.0, ell, ss, &regime, true);
	return;

	ell = 1.5;
	ss = 2.5;
	analyzeXuBorovsky(dirdata, dirout, instMag, instXB, start, end, numExcludedRot, excludedRot, 0.0, ell, ss, &regime, true);
	exit(1);
	*/

	for(const hcFloat ss : ss_arr)
		for(const hcFloat ell : ell_arr)
			analyzeXuBorovsky(dirdata, dirout, instMag, instXB, start, end, numExcludedRot, excludedRot, samplePeriod, ell, ss, &regime, true);
}

namespace {

// the five numbers after a row's two-word head ("ave. corr.", "std. error", "frac. corr."): the four kinds', then all's
std::array<hcFloat, 5> rowValues(const string &line)
{
	std::array<hcFloat, 5> values{};
	for(uint k=0; k<5; ++k)
		values[k] = strtof(strParser(line, " ", k + 2).data(), nullptr);
	return values;
}

}	// namespace

bool createXBplotFile(const string &indir, const string &outdir, uint crStart, uint crEnd)
{
	/*!	\brief a spacecraft and the instruments of its analyses	*/
	struct Craft
	{
		spacecraftID id;				/*!< \brief the spacecraft							*/
		instrumentID magnetometer;		/*!< \brief its magnetometer							*/
		instrumentID plasma;			/*!< \brief its solar wind instrument (the speed)		*/
	};
	constexpr std::array<Craft, 3> crafts = {{	{SC_ACE,		INST_ACE_MAG4MIN,		INST_ACE_SWESWI},
												{SC_STEREOA,	INST_STEREO_MAG1MIN,	INST_STEREO_PLASTIC},
												{SC_STEREOB,	INST_STEREO_MAG1MIN,	INST_STEREO_PLASTIC}}};
	constexpr std::array<hcFloat, 20> ss_arr	= {	2.0, 2.1, 2.2, 2.3, 2.4, 2.5, 2.6, 2.7, 2.8, 2.9, 3.0, 3.1, 3.25,
													1.3, 1.4, 1.5, 1.6, 1.7, 1.8, 1.9};
	// a table's rows: 0.9 stands for the SHC model, 1.0 for the spherical grid
	constexpr std::array<hcFloat, 32> ell_arr	= {	0.9, 1.0, 1.0/1.1, 1.0/1.2, 1.0/1.3, 1.0/1.35, 1.0/1.4, 1.0/1.45, 1.0/1.5,
													1.0/1.55, 1.0/1.6, 1.0/1.65, 1.0/1.7, 1.0/1.75, 1.0/1.8, 1.0/1.9, 1.0/2.0,
													1.1, 1.2, 1.3, 1.35, 1.4, 1.45, 1.5, 1.55, 1.6, 1.65, 1.7, 1.75, 1.8, 1.9, 2.0};
	static const regex patternFrac("ave\\. corr\\..*", std::regex_constants::icase);
	static const regex patternErr("std\\. error.*", std::regex_constants::icase);

	for(const Craft &craft : crafts)
		for(const hcFloat ss : ss_arr)
		{
			stringstream tableName;
			tableName.precision(2);
			tableName << outdir << "/" << getStringFromSpacecraftID(craft.id) << "_CR" << crStart << "-" << crEnd << "_"
					  << fixed << ss;
			ofstream table(tableName.str());
			if(!table)
			{
				PRINTERR("the table " + tableName.str() + " cannot be written");
				return false;
			}
			table << "#Xu-Borovsky analysis file for spacecraft " << getStringFromSpacecraftID(craft.id) << ":"
				  << getStringFromInstrumentID(craft.magnetometer) << "/" << getStringFromInstrumentID(craft.plasma)
				  << "\n#\n";
			table << "#ellipticity\tfracCorrEJ\tfracCorrCH\tfracCorrSR\tfracCorrSB\tfracCorrAll";
			table << "\terrEJ\t\terrCH\t\terrSR\t\terrSB\t\terrAll\n";
			PRINTMSG(2, "gathering " + tableName.str());

			uint rows = 0;
			for(const hcFloat ell : ell_arr)
			{
				const methodID method	= ell == 0.9 ? METH_SHC : (ell == 1.0 ? METH_NUMERIC : METH_ELLIPTICAL);
				const string filename	= getFilenameAnalysisXB(indir, craft.id, crStart, crEnd, craft.magnetometer,
																craft.plasma, ss, method, ell);
				if(!doesFileExist(filename))
					continue;

				// the cross-validation's two rows, XuBorovskyCompare::dump()'s: the fractions, then their errors
				std::optional<std::array<hcFloat, 5>> fractions, errors;
				ifstream analysis(filename);
				string line;
				while(!errors && getline(analysis, line))
				{
					if(regex_search(line, patternFrac))	fractions	= rowValues(line);
					if(regex_search(line, patternErr))	errors		= rowValues(line);
				}

				if(!errors)
				{
					PRINTERR(filename + ": no \"std. error\" row: left out");
					continue;
				}
				if(!fractions)											// MA3
				{
					PRINTERR(filename + ": no \"ave. corr.\" row before its \"std. error\": left out");
					continue;
				}

				table.precision(2);
				table << fixed << ell << "\t\t\t\t";
				table.precision(6);
				for(const hcFloat value : *fractions)	table << fixed << value << "\t";
				for(const hcFloat value : *errors)		table << fixed << value << "\t";
				table << "\n";
				++rows;
			}
			table.close();

			if(rows == 0)												// MA4: removed without a shell
			{
				PRINTMSG(2, tableName.str() + " is empty: removed");
				std::error_code removal;
				if(!std::filesystem::remove(tableName.str(), removal))
					PRINTERR("the empty table " + tableName.str() + " could not be removed: " + removal.message());
			}
		}
	return true;
}

void createSingleRotXBanalysisFile(const string &dir, const string &sc, uint crStart, uint crEnd)
{
	constexpr std::array<hcFloat, 18> rss	= {	1.3, 1.4, 1.5, 1.6, 1.7, 1.8, 1.9, 2.0, 2.1, 2.2, 2.3, 2.4, 2.5, 2.6, 2.7,
												2.8, 2.9, 3.0};
	constexpr std::array<hcFloat, 21> ell	= {	1.0/2.0, 1.0/1.9, 1.0/1.8, 1.0/1.7, 1.0/1.6, 1.0/1.5, 1.0/1.4, 1.0/1.3,
												1.0/1.2, 1.0/1.1, 1.0, 1.1, 1.2, 1.3, 1.4, 1.5, 1.6, 1.7, 1.8, 1.9, 2.0};
	constexpr std::array<const char *, 5> kinds = {"ej", "ch", "sr", "sb", "all"};	// the tables, as the rows' columns
	using Table = std::array<std::array<hcFloat, ell.size()>, rss.size()>;

	const string instMag	= sc == "ACE" ? "MAG_4min"	: "MAG_1min";
	const string instXB		= sc == "ACE" ? "SWESWI"	: "PLASTIC";
	static const regex rotationHead("^CR([0-9]{4}).*", std::regex_constants::icase);

	for(uint cr=crStart; cr<=crEnd; ++cr)
	{
		std::array<Table, kinds.size()> score{};						// MA2: each rotation's tables start empty

		for(uint j=0; j<rss.size(); ++j)
			for(uint k=0; k<ell.size(); ++k)
			{
				stringstream fn;
				fn.precision(2);
				fn << fixed << dir << "/XuBorovsky_" << sc << "_CR" << crStart << "-CR" << crEnd << "_" << instMag << "_"
				   << instXB << "_rss" << rss[j] << "_";
				if(ell[k] == 1.0)	fn << "Spheric";
				else				fn << "Elliptic_ell" << ell[k];
				if(!doesFileExist(fn.str()))
				{
					PRINTMSG(3, "no analysis " + fn.str());
					continue;
				}

				// a rotation's block, as XuBorovskyCompare::dump() writes it: its head, a rule, the samples, their
				// fractions of all, then the correct fractions - four lines below the head
				ifstream file(fn.str());
				string line;
				while(getline(file, line))
				{
					smatch what;
					if(!regex_search(line, what, rotationHead) || strtoul(what[1].str().data(), nullptr, 10) != cr)
						continue;
					for(uint skip=0; skip<4; ++skip)
						getline(file, line);
					const std::array<hcFloat, 5> values = rowValues(line);
					for(uint m=0; m<kinds.size(); ++m)
						score[m][j][k] = values[m];
				}
			}

		for(uint m=0; m<kinds.size(); ++m)
		{
			ofstream table(dir + "/" + sc + "_" + to_string(cr) + "_" + kinds[m]);
			table.precision(6);
			table << fixed;
			for(const auto &row : score[m])
			{
				for(const hcFloat value : row)
					table << value << "\t";
				table << "\n";
			}
		}
	}
}
