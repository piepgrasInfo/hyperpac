#include "src/instrumentsACE.h"

#include "engine/math/hcCoordTransform.h"

#include <charconv>
#include <fstream>
#include <memory>
#include <regex>
#include <iomanip>
#include <sstream>
#include <iostream>

using namespace std;

namespace {

/*!	\brief a dump's format, not the program's: cout's flags and fill as they were when it ends - the dumps left cout
 * 	left-aligned (AC6, as IN14)
 *
 * 	A scope guard: neither copied nor moved. Not thread-safe, as cout's format is not.
 */
class CoutFormat
{
	const std::ios::fmtflags flags	= cout.flags();		/*!< \brief cout's flags when the dump began	*/
	const char fill					= cout.fill();		/*!< \brief its fill character then			*/

public:
	CoutFormat() = default;
	CoutFormat(const CoutFormat &) = delete;
	CoutFormat(CoutFormat &&) = delete;
	CoutFormat &operator=(const CoutFormat &) = delete;
	CoutFormat &operator=(CoutFormat &&) = delete;
	/*!	\brief restores cout's flags and fill	*/
	~CoutFormat()
	{
		cout.flags(flags);
		cout.fill(fill);
	}
};

// the number at the start of a field, 0 if there is none (as atof and strtol gave); a leading '+' allowed
template<class T>
T numberOf(const std::string &field)
{
	const char *first	= field.data();
	const char *last	= first + field.size();
	if(first != last && *first == '+')
		++first;
	T value{};
	std::from_chars(first, last, value);
	return value;
}

constexpr hcFloat plasmaFill	= -9999.9;		// the plasma files' value for none
constexpr hcFloat magFill		= -999.9;		// the magnetometer's

// a field of a line, scaled to SI; the fill value is none, 0
hcFloat valueOf(const std::string &line, uint field, hcFloat factor = 1.0)
{
	const hcFloat value = numberOf<double>(strParser(line, " ", field));
	return value == plasmaFill ? 0.0 : value * factor;
}

// three fields from field on, scaled to SI; one fill value makes the vector none, zero
Vec3D vectorOf(const std::string &line, uint field, hcFloat factor, hcFloat fill)
{
	const hcFloat x = numberOf<double>(strParser(line, " ", field));
	const hcFloat y = numberOf<double>(strParser(line, " ", field+1));
	const hcFloat z = numberOf<double>(strParser(line, " ", field+2));
	return x == fill || y == fill || z == fill ? Vec3D(0.0, 0.0, 0.0) : Vec3D(Vec3D(x, y, z) * factor);
}

// when a line was taken: its fractional year (field 5), UT
hcDate dateOf(const std::string &line)
{
	return hcDate(numberOf<double>(strParser(line, " ", 5)), HC_UTC, HC_GREGORIAN);
}

// the 27 columns of SWEPAM's lines, which SWESWI's begin with (the two records were this twice)
template<class Record>
void readPlasma(Record &record, const std::string &line)
{
	record.ACEepoch			= numberOf<double>(strParser(line, " ", 7));
	record.densProton		= valueOf(line, 8, 1E6);					// 1/cm^3
	record.tempProton		= valueOf(line, 9);
	record.ratioHE4toProt	= valueOf(line, 10);
	record.speedProt		= valueOf(line, 11, 1E3);					// km/s
	record.velProton_GSE	= vectorOf(line, 12, 1E3, plasmaFill);
	record.velProton_RTN	= vectorOf(line, 15, 1E3, plasmaFill);
	record.velProton_GSM	= vectorOf(line, 18, 1E3, plasmaFill);
	record.posGSE			= vectorOf(line, 21, 1E3, plasmaFill);		// km
	record.posGSM			= vectorOf(line, 24, 1E3, plasmaFill);

	// TODO AC1 (deferred: velocity-at-1977.pdf): the velocity is turned before the date is set - at 1977's frame
	const Vec3D posHAE		= GSE2HAE(record.posGSE, record.date);
	record.velocity			= HGRTN2HAE(record.velProton_RTN, posHAE, record.date);
	record.speed			= record.speedProt;
	record.date				= dateOf(line);
}

// a sum of two values, none (0) if either is none
void sumOrNone(hcFloat &mine, hcFloat theirs)
{
	mine = mine == 0.0 || theirs == 0.0 ? 0.0 : mine + theirs;
}

// a sum of two vectors, none (zero) if either is none
void sumOrNone(Vec3D &mine, const Vec3D &theirs)
{
	const Vec3D none(0.0, 0.0, 0.0);
	mine = mine == none || theirs == none ? none : Vec3D(mine + theirs);
}

// adds another record's plasma columns, for averaging; the ACE epoch is left (TODO AC4, deferred:
// epoch-and-cut-records.pdf - the division divides it)
template<class Record>
void addPlasma(Record &record, const Record &other)
{
	sumOrNone(record.speed, other.speed);
	sumOrNone(record.velocity, other.velocity);
	sumOrNone(record.densProton, other.densProton);
	sumOrNone(record.tempProton, other.tempProton);
	sumOrNone(record.posGSE, other.posGSE);
	sumOrNone(record.posGSM, other.posGSM);
	sumOrNone(record.ratioHE4toProt, other.ratioHE4toProt);
	sumOrNone(record.speedProt, other.speedProt);
	sumOrNone(record.velProton_GSE, other.velProton_GSE);
	sumOrNone(record.velProton_GSM, other.velProton_GSM);
	sumOrNone(record.velProton_RTN, other.velProton_RTN);
}

// divides the summed plasma columns
template<class Record>
void dividePlasma(Record &record, uint num)
{
	record.speed			/= num;
	record.velocity			/= num;
	record.densProton		/= num;
	record.tempProton		/= num;
	record.ACEepoch			/= num;
	record.posGSE			/= num;
	record.posGSM			/= num;
	record.ratioHE4toProt	/= num;
	record.speedProt		/= num;
	record.velProton_GSE	/= num;
	record.velProton_GSM	/= num;
	record.velProton_RTN	/= num;
}

// writes a plasma record: the density and the velocity records, then the record's own values
template<class Record>
bool exportPlasma(const Record &record, std::ofstream &stream)
{
	bool retval = true;
	retval &= record.ObservationXuBorovsky::exportBinary(stream);
	retval &= record.ObservationVelocity::exportBinary(stream);
	for(const hcFloat value : {record.speedProt, record.ACEepoch, record.ratioHE4toProt})
		stream.write(reinterpret_cast<const char *>(&value), sizeof(hcFloat));
	retval &= record.velProton_GSM.exportBinary(stream);
	retval &= record.velProton_GSE.exportBinary(stream);
	retval &= record.velProton_RTN.exportBinary(stream);
	retval &= record.posGSM.exportBinary(stream);
	retval &= record.posGSE.exportBinary(stream);
	return retval;
}

// reads what exportPlasma() wrote; TODO AC17 (deferred: epoch-and-cut-records.pdf): the own values are read unchecked
template<class Record>
bool importPlasma(Record &record, std::ifstream &stream, uint sizeofFloat)
{
	if(sizeofFloat != sizeof(hcFloat))
	{
		PRINTERR("records of " + to_string(sizeofFloat) + "-byte floats cannot be read into " + to_string(sizeof(hcFloat)) + "-byte ones");
		return false;
	}
	bool retval = true;
	retval &= record.ObservationXuBorovsky::importBinary(stream, sizeofFloat);
	retval &= record.ObservationVelocity::importBinary(stream, sizeofFloat);
	for(hcFloat *value : {&record.speedProt, &record.ACEepoch, &record.ratioHE4toProt})
		stream.read(reinterpret_cast<char *>(value), sizeof(hcFloat));
	retval &= record.velProton_GSM.importBinary(stream, sizeofFloat);
	retval &= record.velProton_GSE.importBinary(stream, sizeofFloat);
	retval &= record.velProton_RTN.importBinary(stream, sizeofFloat);
	retval &= record.posGSM.importBinary(stream, sizeofFloat);
	retval &= record.posGSE.importBinary(stream, sizeofFloat);
	return retval;
}

// prints a plasma record's columns
template<class Record>
void dumpPlasma(const Record &record, const std::string &title)
{
	cout << setw(24) << setfill(' ') << left << title													<< "\n";
	record.ObservationVelocity::dump();
	record.ObservationXuBorovsky::dump();
	const auto row = [](const std::string &label, const auto &value)
		{ cout << setw(24) << setfill(' ') << left << label << value << "\n"; };
	const auto vector = [](const std::string &label, const Vec3D &v)
		{ cout << setw(24) << setfill(' ') << left << label << v[0] << "/" << v[1] << "/" << v[2] << "\n"; };
	row("Observation time:  ", record.date.toString());
	row("ACEepoch:          ", record.ACEepoch);
	row("proton speed:      ", record.speedProt);
	row("ratio HE4 to prot: ", record.ratioHE4toProt);
	vector("vel GSE:           ", record.velProton_GSE);
	vector("vel GSM:           ", record.velProton_GSM);
	vector("vel RTN:           ", record.velProton_RTN);
	vector("pos GSE:           ", record.posGSE);
	vector("pos GSM:           ", record.posGSM);
}

// a line's fields counted: the check asked strParser for an empty one, which it never gives - a short line became a
// record (AC8, UL15's bug). numTabEntries loops on an empty line: that first, quietly
bool isRecord(const std::string &line, uint fields, const std::string &kind)
{
	if(line.empty())
		return false;
	if(numTabEntries(line, " ") < fields)
	{
		PRINTERR("line '" + line + "' is no " + kind + " record");
		return false;
	}
	return true;
}

// the records of a period from an instrument's files: those whose name ends with a year of the period, each read
// from its "BEGIN DATA" line until a record is after the period - then no later file either. make(line, date) makes a
// line's record. The three loaders were this loop three times, a regex made per file
template<class Make>
void loadPeriod(Instrument &instrument, const hcDate &start, const hcDate &end, Make make)
{
	static const regex yearInName(".*([0-9]{4})$", std::regex_constants::icase);
	for(uint i=0; i<instrument.observationFiles.numElements; ++i)
	{
		const string &file = instrument.observationFiles[i];
		smatch what;
		if(!regex_search(file, what, yearInName))
			continue;
		const long year = numberOf<int>(what[1].str());
		if(year < start.year || year > end.year)
			continue;

		std::ifstream in(file);
		string line;
		while(std::getline(in, line) && line != "BEGIN DATA")
			;
		PRINTMSG(2, "reading " + file);

		while(std::getline(in, line))
		{
			if(line.empty())
				continue;								// quietly: strParser reported every empty line
			const hcDate date = dateOf(line);
			if(date < start)
				continue;
			if(date > end)
				return;
			instrument.observations.insertElement(*make(line, date).release());	// the list owns it
		}
	}
}

}	// namespace

//------------------------------------------------------------------------------------------------------------
//------------------------------------------------------------------------------------------------------------
//------------------------------------------------------------------------------------------------------------
//
//                          ObsACE_SWEPAM_full
//
//------------------------------------------------------------------------------------------------------------
//------------------------------------------------------------------------------------------------------------
//------------------------------------------------------------------------------------------------------------

ObsACE_SWEPAM_full::ObsACE_SWEPAM_full(const std::string &line)
{
	if(!isRecord(line, 27, "SWEPAM"))
		return;
	readPlasma(*this, line);
	instrument = INST_ACE_SWEPAM_full;
}

ObsACE_SWEPAM_full &ObsACE_SWEPAM_full::operator+=(const Observation &other)
{
	// the same kind: another throws - the pointer cast's null was dereferenced (AC5, UL18's bug)
	addPlasma(*this, dynamic_cast<const ObsACE_SWEPAM_full &>(other));
	return *this;
}

ObsACE_SWEPAM_full &ObsACE_SWEPAM_full::operator /=(uint num)
{
	dividePlasma(*this, num);
	return *this;
}

ObsACE_SWEPAM_full *ObsACE_SWEPAM_full::clone() const
{
	return new ObsACE_SWEPAM_full(*this);			// the caller owns it
}

Vec3D ObsACE_SWEPAM_full::getPos() const
{
	return GSE2HAE(posGSE, date);
}

bool ObsACE_SWEPAM_full::exportBinary(std::ofstream &stream) const
{
	return exportPlasma(*this, stream);
}

bool ObsACE_SWEPAM_full::importBinary(std::ifstream &stream, uint sizeofFloat)
{
	return importPlasma(*this, stream, sizeofFloat);
}

void ObsACE_SWEPAM_full::dump() const
{
	const CoutFormat keep;
	dumpPlasma(*this, "ObservationSWEPAM:");
}

//------------------------------------------------------------------------------------------------------------
//------------------------------------------------------------------------------------------------------------
//------------------------------------------------------------------------------------------------------------
//
//                          ObsACE_SWESWI
//
//------------------------------------------------------------------------------------------------------------
//------------------------------------------------------------------------------------------------------------
//------------------------------------------------------------------------------------------------------------

ObsACE_SWESWI::ObsACE_SWESWI(const std::string &line)
{
	if(!isRecord(line, 30, "SWESWI"))					// SWEPAM's 27 columns and three more
		return;
	readPlasma(*this, line);
	n64			= numberOf<int>(strParser(line, " ", 27));
	swicsflag	= numberOf<int>(strParser(line, " ", 28)) != 0;
	qualflag	= numberOf<int>(strParser(line, " ", 29)) != 0;
	instrument	= INST_ACE_SWESWI;
}

ObsACE_SWESWI &ObsACE_SWESWI::operator+=(const Observation &other)
{
	const auto &oth	= dynamic_cast<const ObsACE_SWESWI &>(other);	// the same kind: another throws (AC5)
	addPlasma(*this, oth);
	n64			+= oth.n64;
	swicsflag	|= oth.swicsflag;
	qualflag	|= oth.qualflag;
	return *this;
}

ObsACE_SWESWI &ObsACE_SWESWI::operator /=(uint num)
{
	dividePlasma(*this, num);
	return *this;
}

ObsACE_SWESWI *ObsACE_SWESWI::clone() const
{
	return new ObsACE_SWESWI(*this);			// the caller owns it
}

Vec3D ObsACE_SWESWI::getPos() const
{
	return GSE2HAE(posGSE, date);
}

bool ObsACE_SWESWI::exportBinary(std::ofstream &stream) const
{
	const bool retval = exportPlasma(*this, stream);
	stream.write(reinterpret_cast<const char*>(&n64), 			sizeof(int));
	stream.write(reinterpret_cast<const char*>(&swicsflag),	 	sizeof(bool));
	stream.write(reinterpret_cast<const char*>(&qualflag),	 	sizeof(bool));
	return retval;
}

bool ObsACE_SWESWI::importBinary(std::ifstream &stream, uint sizeofFloat)
{
	const bool retval = importPlasma(*this, stream, sizeofFloat);
	if(sizeofFloat != sizeof(hcFloat))
		return false;
	stream.read(reinterpret_cast<char*>(&n64), 				sizeof(int));		// unchecked: AC17, as above
	stream.read(reinterpret_cast<char*>(&swicsflag), 		sizeof(bool));
	stream.read(reinterpret_cast<char*>(&qualflag), 		sizeof(bool));
	return retval;
}

void ObsACE_SWESWI::dump() const
{
	const CoutFormat keep;
	dumpPlasma(*this, "ObsACE_SWESWI:     ");
	cout << setw(24) << setfill(' ') << left << "n64:               " << n64				<< "\n";
	cout << setw(24) << setfill(' ') << left << "swicsflag:         " << swicsflag			<< "\n";
	cout << setw(24) << setfill(' ') << left << "qualflag:          " << qualflag			<< "\n";
}

string ObsACE_SWESWI::toString() const
{
	stringstream retval;
	retval.precision(4);

	const Vec3D posHAE = GSE2HAE(posGSE, date);
	const Vec3D posHGC = HAE2HGC_c(posHAE, date);

	retval << date.year << "\t" << date.doy << "\t" << date.hour << "\t" << date.minute << "\t" << date.second << "\t" << ACEepoch << "\t" << speedProt << "\t" << ratioHE4toProt;
	retval << "\t" << velProton_GSE[0] << "\t" << velProton_GSE[1] << "\t" << velProton_GSE[2] << "\t" << velProton_GSM[0] << "\t" << velProton_GSM[1] << "\t" << velProton_GSM[2] << "\t" << velProton_RTN[0] << "\t" << velProton_RTN[1] << "\t" << velProton_RTN[2] << "\t" << posGSE[0] << "\t" << posGSE[1] << "\t" << posGSE[2] << "\t" << posGSM[0] << "\t" << posGSM[1] << "\t" << posGSM[2];
	retval << "\t" << posHAE[0] << "\t" << posHAE[1] << "\t" << posHAE[2] << "\t" << posHGC[0] << "\t" << posHGC[1] << "\t" << posHGC[2];

	return retval.str();
}

//------------------------------------------------------------------------------------------------------------
//------------------------------------------------------------------------------------------------------------
//------------------------------------------------------------------------------------------------------------
//
//                          ObsACE_MAG_4min
//
//------------------------------------------------------------------------------------------------------------
//------------------------------------------------------------------------------------------------------------
//------------------------------------------------------------------------------------------------------------

ObsACE_MAG_4min::ObsACE_MAG_4min(const std::string &line, const Vec3D &posSC_HAE)
{
	if(!isRecord(line, 12, "MAG"))
		return;
	date		= dateOf(line);
	B			= HGRTN2HAE(vectorOf(line, 9, 1E-9, magFill), posSC_HAE, date);	// nT, in RTN
	instrument	= INST_ACE_MAG4MIN;
}

ObsACE_MAG_4min &ObsACE_MAG_4min::operator+=(const Observation &other)
{
	ObservationMagnetometer::operator +=(other);
	return *this;
}

ObsACE_MAG_4min &ObsACE_MAG_4min::operator /=(uint num)
{
	ObservationMagnetometer::operator /=(num);
	return *this;
}

ObsACE_MAG_4min *ObsACE_MAG_4min::clone() const
{
	return new ObsACE_MAG_4min(*this);			// the caller owns it
}

bool ObsACE_MAG_4min::exportBinary(std::ofstream &stream) const
{
	return ObservationMagnetometer::exportBinary(stream);
}

bool ObsACE_MAG_4min::importBinary(std::ifstream &stream, uint sizeofFloat)
{
	return ObservationMagnetometer::importBinary(stream, sizeofFloat);
}

void ObsACE_MAG_4min::dump() const
{
	const CoutFormat keep;
	cout << setw(24) << setfill(' ') << left << "ObservationMag4min:"	<< "\n";
	ObservationMagnetometer::dump();
}

//------------------------------------------------------------------------------------------------------------
//------------------------------------------------------------------------------------------------------------
//
//                          InstACE_SWEPAM_full
//
//------------------------------------------------------------------------------------------------------------
//------------------------------------------------------------------------------------------------------------
//------------------------------------------------------------------------------------------------------------

InstACE_SWEPAM_full::InstACE_SWEPAM_full(const std::string &dataDirectory, hcSpacecraft *mount) :
	Instrument(		  		INST_ACE_SWEPAM_full, 0.0, dataDirectory, mount),		// TODO: the sample period: 0,
	InstrumentSpeed(  		INST_ACE_SWEPAM_full, 0.0, dataDirectory, mount),		// the getters take six hours
	InstrumentXuBorovsky(	INST_ACE_SWEPAM_full, 0.0, dataDirectory, mount),
	InstrumentVelocity(  	INST_ACE_SWEPAM_full, 0.0, dataDirectory, mount)
{}

std::unique_ptr<Observation> InstACE_SWEPAM_full::newObservation() const
{
	return std::make_unique<ObsACE_SWEPAM_full>();
}

void InstACE_SWEPAM_full::loadObservationsVirtual(const hcDate &start, const hcDate &end)
{
	loadPeriod(*this, start, end, [](const string &line, const hcDate &)
		{ return make_unique<ObsACE_SWEPAM_full>(line); });
}

Vec3D InstACE_SWEPAM_full::getPos(const hcDate &date) const
{
	const auto *obs = dynamic_cast<const ObsACE_SWEPAM_full *>(getObservation(date, samplePeriod*1.5));
	return obs != nullptr ? obs->getPos() : Vec3D(0.0, 0.0, 0.0);
}

void InstACE_SWEPAM_full::dump() const
{
	cout << "InstACE_SWEPAM_full:\n";
	InstrumentXuBorovsky::dump();		// through its parent: it skipped it
}

//------------------------------------------------------------------------------------------------------------
//------------------------------------------------------------------------------------------------------------
//
//                          InstACE_SWESWI
//
//------------------------------------------------------------------------------------------------------------
//------------------------------------------------------------------------------------------------------------
//------------------------------------------------------------------------------------------------------------

InstACE_SWESWI::InstACE_SWESWI(const std::string &dataDirectory, hcSpacecraft *mount) :
	Instrument(		  		INST_ACE_SWESWI, 720.0, dataDirectory, mount),
	InstrumentSpeed(  		INST_ACE_SWESWI, 720.0, dataDirectory, mount),
	InstrumentXuBorovsky(	INST_ACE_SWESWI, 720.0, dataDirectory, mount),
	InstrumentVelocity(  	INST_ACE_SWESWI, 720.0, dataDirectory, mount)
{}

std::unique_ptr<Observation> InstACE_SWESWI::newObservation() const
{
	return std::make_unique<ObsACE_SWESWI>();
}

void InstACE_SWESWI::loadObservationsVirtual(const hcDate &start, const hcDate &end)
{
	loadPeriod(*this, start, end, [](const string &line, const hcDate &)
		{ return make_unique<ObsACE_SWESWI>(line); });
}

Vec3D InstACE_SWESWI::getPos(const hcDate &date) const
{
	const auto *obs = dynamic_cast<const ObsACE_SWESWI *>(getObservation(date, samplePeriod*1.5));
	return obs != nullptr ? obs->getPos() : Vec3D(0.0, 0.0, 0.0);
}

void InstACE_SWESWI::dump() const
{
	cout << "InstACE_SWESWI:\n";
	InstrumentXuBorovsky::dump();		// through its parent: it skipped it
}

//------------------------------------------------------------------------------------------------------------
//------------------------------------------------------------------------------------------------------------
//
//                          InstACE_MAG_4min
//
//------------------------------------------------------------------------------------------------------------
//------------------------------------------------------------------------------------------------------------
//------------------------------------------------------------------------------------------------------------

InstACE_MAG_4min::InstACE_MAG_4min(const std::string &dataDirectory, hcSpacecraft *mount) :
	Instrument(				INST_ACE_MAG4MIN, 240.0, dataDirectory, mount),
	InstrumentMagnetometer(	INST_ACE_MAG4MIN, 240.0, dataDirectory, mount)
{}

std::unique_ptr<Observation> InstACE_MAG_4min::newObservation() const
{
	return std::make_unique<ObsACE_MAG_4min>();
}

void InstACE_MAG_4min::loadObservationsVirtual(const hcDate &start, const hcDate &end)
{
	loadPeriod(*this, start, end, [this](const string &line, const hcDate &date)
		{ return make_unique<ObsACE_MAG_4min>(line, getPos(date)); });		// the craft's position, its trajectory's
}

void InstACE_MAG_4min::dump() const
{
	cout << "InstrumentMag4min:\n";
	InstrumentMagnetometer::dump();		// through its parent: it skipped it
}
