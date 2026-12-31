#include "src/footpointData.h"

#include "engine/hcSortedList.h"
#include "engine/hcConstants.h"
#include "engine/hcTools.h"

#include <charconv>
#include <cmath>
#include <filesystem>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <iterator>
#include <memory>
#include <sstream>
#include <vector>

using namespace std;

namespace {

// the fields of a record's line, as toString() writes them: the wavelength, the solution's ten, the map's and the
// EUV map's nine, then five statistics of 22 fields each
enum Field : size_t {
	fWavelength, fCR, fMethod, fObservatory, fRss, fEll, fOrderSHC, fNumR, fNumTheta, fNumPhi, fMaxSinLat,
	fMapNumTheta, fMapNumPhi, fMapMaxSinLat, fLatThresh, fEUVnumTheta, fEUVnumPhi, fEUVnumInvalid, fRatioRand, fRatioOC,
	fStatsEUV = 20, fStatsFoot = 42, fStatsOpen = 64, fStatsClosed = 86, fStatsRand = 108, numFields = 130
};
constexpr size_t statsHead	= 3;		// a statistics' pixels, mean and standard deviation, before its 19 percentiles
constexpr hcFloat sameWithin	= 1E-6;		// two records' maximum sine latitudes and thresholds the same this close

// a whole number, a field of the line, as atoi() read it: 0 where there is none
uint wholeNumber(const string &field)
{
	uint value = 0;
	from_chars(field.data(), field.data() + field.size(), value);
	return value;
}

// a decimal, a field of the line, as atof() read it ("inf" too): 0 where there is none
hcFloat decimal(const string &field)
{
	hcFloat value = 0.0;
	from_chars(field.data(), field.data() + field.size(), value);
	return value;
}

// the statistics whose 22 fields begin at a field: pixels, mean, standard deviation, the 19 percentiles
ImageStatistics statisticsAt(const vector<string> &fields, size_t first)
{
	const auto p = [&](size_t i) -> const string & { return fields[first + statsHead + i]; };
	return ImageStatistics(percentiles(p(0), p(1), p(2), p(3), p(4), p(5), p(6), p(7), p(8), p(9), p(10), p(11), p(12),
									   p(13), p(14), p(15), p(16), p(17), p(18)),
						   wholeNumber(fields[first]), decimal(fields[first + 1]), decimal(fields[first + 2]));
}

/*!	\brief a record file as read: its records, sorted, and the lines that are none, in the order read; blank lines
 * 		   are skipped
 */
struct RecordFile
{
	hcSortedListStorage<FootpointData> records;		/*!< \brief the records, sorted; owned					*/
	vector<string> damaged;							/*!< \brief the lines that are no record, as they were	*/
};

void readRecords(const string &fn, RecordFile &file)
{
	std::ifstream stream(fn);
	string line;
	while(getline(stream, line))
	{
		if(line.find_first_not_of(" \t\r") == string::npos)	continue;		// a blank line
		auto data = make_unique<FootpointData>();
		if(data->fromString(line))	file.records.insertElement(*data.release());	// the list takes it over
		else						file.damaged.push_back(line);
	}
}

// the records, then the lines that are none, as they were
void writeRecords(const string &fn, const RecordFile &file)
{
	std::filesystem::remove(fn);
	std::ofstream outfile(fn);
	for(uint i=0; i<file.records.numElements; ++i)
		outfile << file.records.elements[i]->toString() << "\n";
	for(const string &kept : file.damaged)
		outfile << kept << "\n";
}

}	// namespace

void clearDuplicateEntriesFromFootpointFile(const std::string &fn)
{
	RecordFile file;
	readRecords(fn, file);
	hcSortedListStorage<FootpointData> &list = file.records;

	for(uint i=0; i<list.numElements; ++i)
	{
		const FootpointData *el = list.elements[i];
		uint j=i+1;
		while(j<list.numElements)
		{
			FootpointData *el2 = list.elements[j];
			if(*el2 == *el)
			{
				printf("Duplicate data found!\n");
				el->dump();
				el2->dump();
				list.removeElement(*list.elements[j]);
			}
			else
				++j;
		}
	}

	writeRecords(fn, file);
}

void sortFootpointFile(const std::string &fn)
{
	RecordFile file;
	readRecords(fn, file);
	writeRecords(fn, file);
}

//------------------------------------------------------------------------------------------------------------
//------------------------------------------------------------------------------------------------------------
//------------------------------------------------------------------------------------------------------------
//
//                          FootpointData
//
//------------------------------------------------------------------------------------------------------------
//------------------------------------------------------------------------------------------------------------
//------------------------------------------------------------------------------------------------------------

FootpointData::FootpointData(const std::string &line)
{
	(void)fromString(line);						// reported when no record: the defaults stay
}

FootpointData::FootpointData(	const PFSSsolutionInfo &info, const ImageStatistics &euv, const ImageStatistics &footpoints,
								const ImageStatistics &open, const ImageStatistics &closed, const ImageStatistics &random,
								uint mapTheta, uint mapPhi, hcFloat mapSinLatMax, hcFloat threshold, euvID wl,
								uint euvTheta, uint euvPhi, uint invalidPixels, hcFloat randomRatio, hcFloat openClosedRatio) :
	solutionInfo(info),
	statsEUVcopy(euv),
	statsFoot(footpoints),
	statsOpen(open),
	statsClosed(closed),
	statsRandMean(random),
	mapNumTheta(mapTheta),
	mapNumPhi(mapPhi),
	mapMaxSinLat(mapSinLatMax),
	latThresh(threshold),
	wavelength(wl),
	euvNumTheta(euvTheta),
	euvNumPhi(euvPhi),
	euvNumInvalidPixels(invalidPixels),
	ratioRand(randomRatio),
	ratioOC(openClosedRatio)
{}

bool FootpointData::operator==(const FootpointData &other) const
{
	bool retval = true;
	retval &= solutionInfo			== other.solutionInfo;
	retval &= mapNumTheta			== other.mapNumTheta;
	retval &= mapNumPhi				== other.mapNumPhi;
	retval &= std::fabs(mapMaxSinLat-other.mapMaxSinLat) < sameWithin;
	retval &= (std::isinf(latThresh) ? std::isinf(other.latThresh) : std::fabs(latThresh-other.latThresh) < sameWithin);
	retval &= wavelength			== other.wavelength;

	return retval;
}

bool FootpointData::operator>(const FootpointData &other) const
{
	if(		solutionInfo > other.solutionInfo)	return true;
	else if(solutionInfo < other.solutionInfo)	return false;

	if(		mapNumTheta > other.mapNumTheta)	return true;
	else if(mapNumTheta < other.mapNumTheta)	return false;

	if(		mapNumPhi > other.mapNumPhi)		return true;
	else if(mapNumPhi < other.mapNumPhi)		return false;

	if(		mapMaxSinLat > other.mapMaxSinLat)	return true;
	else if(mapMaxSinLat < other.mapMaxSinLat)	return false;

	if(		latThresh > other.latThresh)		return true;
	else if(latThresh < other.latThresh)		return false;

	if(		wavelength > other.wavelength)		return true;
	else if(wavelength < other.wavelength)		return false;

	return false;
}

bool FootpointData::operator<(const FootpointData &other) const
{
	return !(operator >(other) || operator ==(other));
}

bool FootpointData::operator<=(const FootpointData &other) const
{
	return (operator <(other) || operator ==(other));
}

bool FootpointData::operator>=(const FootpointData &other) const
{
	return (operator >(other) || operator ==(other));
}

bool FootpointData::fromString(const std::string &line)
{
	istringstream stream(line);
	const vector<string> fields{istream_iterator<string>(stream), istream_iterator<string>()};

	if(fields.size() < numFields)
	{
		PRINTERR("not a footpoint record (" + to_string(fields.size()) + " of " + to_string(numFields) + " fields): '" + line
				 + "'");
		return false;
	}

	wavelength 			= getEUVidFromString(fields[fWavelength]);

	solutionInfo		= PFSSsolutionInfo(	SynopticInfo(getOriginIDfromString(fields[fObservatory]), decimal(fields[fMaxSinLat]), wholeNumber(fields[fCR])),
											sizeof(hcFloat), MODEL_PFSS, getMethodIDfromString(fields[fMethod]), GROUP_KIEL,
											decimal(fields[fRss])*r_sol, decimal(fields[fEll]), wholeNumber(fields[fOrderSHC]),
											wholeNumber(fields[fNumR]), wholeNumber(fields[fNumTheta]), wholeNumber(fields[fNumPhi]));

	mapNumTheta			= wholeNumber(fields[fMapNumTheta]);
	mapNumPhi			= wholeNumber(fields[fMapNumPhi]);
	mapMaxSinLat		= decimal(fields[fMapMaxSinLat]);
	latThresh			= decimal(fields[fLatThresh]);
	euvNumTheta			= wholeNumber(fields[fEUVnumTheta]);
	euvNumPhi			= wholeNumber(fields[fEUVnumPhi]);
	euvNumInvalidPixels	= wholeNumber(fields[fEUVnumInvalid]);
	ratioRand			= decimal(fields[fRatioRand]);
	ratioOC				= decimal(fields[fRatioOC]);

	statsEUVcopy		= statisticsAt(fields, fStatsEUV);
	statsFoot			= statisticsAt(fields, fStatsFoot);
	statsOpen			= statisticsAt(fields, fStatsOpen);
	statsClosed			= statisticsAt(fields, fStatsClosed);
	statsRandMean		= statisticsAt(fields, fStatsRand);
	return true;
}

std::string FootpointData::toString() const
{
	stringstream retval;
	retval.precision(4);
	retval << getStringFromEUVid(wavelength)												<< " "; // 0
	retval << solutionInfo.toString()														<< " "; // 1-10
	retval << setw(4) 	<< setfill(' ') << mapNumTheta  									<< " ";
	retval << setw(4) 	<< setfill(' ') << mapNumPhi										<< " ";
	retval << setw(6) 	<< fixed << mapMaxSinLat											<< " ";
	retval << setw(6) 	<< fixed << latThresh												<< " ";
	retval << setw(4) 	<< setfill(' ') << euvNumTheta										<< " ";	// 15
	retval << setw(4) 	<< setfill(' ') << euvNumPhi										<< " ";
	retval << setw(6) 	<< setfill(' ') << euvNumInvalidPixels								<< " ";
	retval << setw(6) 	<< fixed << ratioRand												<< " ";
	retval << setw(6) 	<< fixed << ratioOC													<< " ";	// 19
	retval << statsEUVcopy.toString()														<< " ";	// 20-41
	retval << statsFoot.toString()															<< " ";	// 42-63
	retval << statsOpen.toString()															<< " ";	// 64-85
	retval << statsClosed.toString()														<< " ";	// 86-107
	retval << statsRandMean.toString()														<< " ";	// 108-

	return retval.str();
}

void FootpointData::dump() const
{
	cout << "Dumping FootpointData:\n";
	solutionInfo.dump();
	cout << "StatsEUV:\n";statsEUVcopy.dump();cout << "\n";
	cout << "StatsFootpoints:\n";statsFoot.dump();cout << "\n";
	cout << "StatsOpen:\n";statsOpen.dump();cout << "\n";
	cout << "StatsClosed:\n";statsClosed.dump();cout << "\n";
	cout << "StatsRandMean:\n";statsRandMean.dump();cout << "\n";
	cout << setw(20) << setfill(' ') << "mapNumTheta:" 			<< mapNumTheta 						<< "\n";
	cout << setw(20) << setfill(' ') << "mapNumPhi:" 			<< mapNumPhi						<< "\n";
	cout << setw(20) << setfill(' ') << "mapMaxSinLat:" 		<< mapMaxSinLat						<< "\n";
	cout << setw(20) << setfill(' ') << "latThresh:" 			<< latThresh						<< "\n";
	cout << setw(20) << setfill(' ') << "wavelength:" 			<< getStringFromEUVid(wavelength) 	<< "\n";
	cout << setw(20) << setfill(' ') << "mean/stddev/median:"	<< statsEUVcopy.mean << "/" << statsEUVcopy.stddev << "/" << statsEUVcopy.perc.perc50()	<< "\n";
	cout << setw(20) << setfill(' ') << "numFootpoints:" 		<< statsFoot.numPixels				<< "\n";
	cout << setw(20) << setfill(' ') << "euvnumtheta:"			<< euvNumTheta						<< "\n";
	cout << setw(20) << setfill(' ') << "euvNumPhi:"			<< euvNumPhi						<< "\n";
	cout << setw(20) << setfill(' ') << "euvNumInvalidPixels:" 	<< euvNumInvalidPixels				<< "\n";
	cout << setw(20) << setfill(' ') << "ratioRand:"			<< ratioRand						<< "\n";
	cout << setw(20) << setfill(' ') << "ratioOC:"				<< ratioOC							<< "\n";
}
