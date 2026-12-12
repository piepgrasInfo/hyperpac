#include "src/instrumentsUlysses.h"

#include "engine/math/hcCoordTransform.h"

#include <algorithm>
#include <array>
#include <charconv>
#include <fstream>
#include <map>
#include <memory>
#include <regex>
#include <spawn.h>
#include <sys/wait.h>
#include <unistd.h>
#include <vector>
#include <iomanip>
#include <filesystem>
#include <sstream>
#include <iostream>

using namespace std;

namespace {

// SWICS's 24 values, in the file's order: each ion's density, speed and temperature
constexpr std::array<hcFloat ObsULYSSES_SWICS::*, 24> swicsValues = {
	&ObsULYSSES_SWICS::densAlpha,	&ObsULYSSES_SWICS::velAlpha,	&ObsULYSSES_SWICS::tempAlpha,
	&ObsULYSSES_SWICS::densC6,		&ObsULYSSES_SWICS::velC6,		&ObsULYSSES_SWICS::tempC6,
	&ObsULYSSES_SWICS::densO6,		&ObsULYSSES_SWICS::velO6,		&ObsULYSSES_SWICS::tempO6,
	&ObsULYSSES_SWICS::densNE8,		&ObsULYSSES_SWICS::velNE8,		&ObsULYSSES_SWICS::tempNE8,
	&ObsULYSSES_SWICS::densMG10,	&ObsULYSSES_SWICS::velMG10,		&ObsULYSSES_SWICS::tempMG10,
	&ObsULYSSES_SWICS::densSI9,		&ObsULYSSES_SWICS::velSI9,		&ObsULYSSES_SWICS::tempSI9,
	&ObsULYSSES_SWICS::densSI10,	&ObsULYSSES_SWICS::velSI10,		&ObsULYSSES_SWICS::tempSI10,
	&ObsULYSSES_SWICS::densFE11,	&ObsULYSSES_SWICS::velFE11,		&ObsULYSSES_SWICS::tempFE11};

// the number at the start of a field, 0 if there is none (as atoi, atof and strtol gave); a leading '+' allowed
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

// a year in two digits, as SWOOPS's and VHM/FGM's lines give it: 1911-1999 or 2000-2010 (the mission: 1990-2009)
uint twoDigitYear(uint year)
{
	return year > 10 ? year + 1900 : year + 2000;
}

// a year in a file's name: two digits as above, four as they are
uint fileYear(uint year)
{
	return year >= 100 ? year : twoDigitYear(year);
}

// when a SWICS line was taken: year, day of year (from 1), hour, minute, second after a blank; the files' UT
hcDate swicsDate(const std::string &line)
{
	return hcDate(numberOf<int>(strParser(line, " ", 1)), numberOf<uint>(strParser(line, " ", 2))-1,
				  numberOf<uint>(strParser(line, " ", 3)), numberOf<uint>(strParser(line, " ", 4)),
				  numberOf<uint>(strParser(line, " ", 5)), HC_UTC, HC_GREGORIAN);
}

// when a SWOOPS line was taken: the year in two digits, day of year (from 1), hour, minute, second after a blank; UT
hcDate swoopsDate(const std::string &line)
{
	return hcDate(twoDigitYear(numberOf<uint>(strParser(line, " \t", 1))), numberOf<uint>(strParser(line, " \t", 2))-1,
				  numberOf<uint>(strParser(line, " \t", 3)), numberOf<uint>(strParser(line, " \t", 4)),
				  numberOf<uint>(strParser(line, " \t", 5)), HC_UTC, HC_GREGORIAN);
}

// the first field of a VHM/FGM line: the lines may start with a blank
uint vhmFirst(const std::string &line)
{
	return !line.empty() && line[0] == ' ' ? 1 : 0;
}

// when a VHM/FGM line was taken: the year in two digits, the day of year (from 1) and the hour, each fractional; UT
hcDate vhmDate(const std::string &line)
{
	const uint first	= vhmFirst(line);
	const hcFloat doy	= numberOf<hcFloat>(strParser(line, " ", first+1));
	const hcFloat hour	= numberOf<hcFloat>(strParser(line, " ", first+2));
	return hcDate(twoDigitYear(numberOf<uint>(strParser(line, " ", first))), static_cast<uint>(trunc(doy))-1,
				  static_cast<uint>(trunc(hour)), static_cast<uint>(trunc((hour-trunc(hour))*60)), 0, HC_UTC, HC_GREGORIAN);
}

// the records of a period from an instrument's files: those whose name gives a year of the period (group 1 of
// yearInName), each read until a line is after the period; make(line, date) makes a line's record. The three loaders
// were this loop three times, a regex made per file
template<class Make>
void loadPeriod(Instrument &instrument, const regex &yearInName, hcDate (*dateOf)(const std::string &),
				const hcDate &start, const hcDate &end, Make make)
{
	for(uint i=0; i<instrument.observationFiles.numElements; ++i)
	{
		const string &file = instrument.observationFiles[i];
		smatch what;
		if(!regex_search(file, what, yearInName))
			continue;

		const long year = fileYear(numberOf<uint>(what[1].str()));
		if(year < start.year || year > end.year)
			continue;

		std::ifstream in(file);
		for(string line; std::getline(in, line);)
		{
			if(line.empty())
				continue;								// quietly: strParser reported every empty line
			const hcDate date = dateOf(line);
			if(date < start)
				continue;
			if(date > end)
				break;
			instrument.observations.insertElement(*make(line, date).release());	// the list owns it
		}
	}
}

// runs a program with these arguments and no shell between (as instrument's downloads); true if it ran and exited
// with 0
bool run(const std::vector<std::string> &args)
{
	std::vector<char *> argv;
	for(const string &arg : args)
		argv.push_back(const_cast<char *>(arg.data()));
	argv.push_back(nullptr);

	pid_t pid	= 0;
	if(posix_spawnp(&pid, argv[0], nullptr, nullptr, argv.data(), environ) != 0)
	{
		PRINTERR("'" + args[0] + "' could not be started");
		return false;
	}
	int status	= 0;
	return waitpid(pid, &status, 0) == pid && WIFEXITED(status) && WEXITSTATUS(status) == 0;
}

template<class T>
void write(std::ofstream &stream, const T &value)
{
	stream.write(reinterpret_cast<const char *>(&value), sizeof(T));
}

template<class T>
void read(std::ifstream &stream, T &value)
{
	stream.read(reinterpret_cast<char *>(&value), sizeof(T));
}

}	// namespace

//------------------------------------------------------------------------------------------------------------
//------------------------------------------------------------------------------------------------------------
//------------------------------------------------------------------------------------------------------------
//
//                          ObsULYSSES_SWICS
//
//------------------------------------------------------------------------------------------------------------
//------------------------------------------------------------------------------------------------------------
//------------------------------------------------------------------------------------------------------------

ObsULYSSES_SWICS::ObsULYSSES_SWICS(const std::string &line)
{
	// a blank, the date's five fields and 24 values: the check asked for an empty 30th field, which strParser never
	// gives - a short line became a record of zeros (UL15). numTabEntries loops on an empty line: that first
	if(line.empty())
		return;
	if(numTabEntries(line, " ") < 30)
	{
		PRINTERR("line '" + line + "' is no SWICS record");
		return;
	}

	densAlpha	= numberOf<hcFloat>(strParser(line, " ", 6))/1E6;
	velAlpha	= numberOf<hcFloat>(strParser(line, " ", 7))*1E3;
	tempAlpha	= numberOf<hcFloat>(strParser(line, " ", 8));
	densC6		= numberOf<hcFloat>(strParser(line, " ", 9));
	velC6		= numberOf<hcFloat>(strParser(line, " ", 10))*1E3;
	tempC6		= numberOf<hcFloat>(strParser(line, " ", 11));
	densO6		= numberOf<hcFloat>(strParser(line, " ", 12));
	velO6		= numberOf<hcFloat>(strParser(line, " ", 13))*1E3;
	tempO6		= numberOf<hcFloat>(strParser(line, " ", 14));
	densNE8		= numberOf<hcFloat>(strParser(line, " ", 15));
	velNE8		= numberOf<hcFloat>(strParser(line, " ", 16))*1E3;
	tempNE8		= numberOf<hcFloat>(strParser(line, " ", 17));
	densMG10	= numberOf<hcFloat>(strParser(line, " ", 18));
	velMG10		= numberOf<hcFloat>(strParser(line, " ", 19))*1E3;
	tempMG10	= numberOf<hcFloat>(strParser(line, " ", 20));
	densSI9		= numberOf<hcFloat>(strParser(line, " ", 21));
	velSI9		= numberOf<hcFloat>(strParser(line, " ", 22))*1E3;
	tempSI9		= numberOf<hcFloat>(strParser(line, " ", 23));
	densSI10	= numberOf<hcFloat>(strParser(line, " ", 24));
	velSI10		= numberOf<hcFloat>(strParser(line, " ", 25))*1E3;
	tempSI10	= numberOf<hcFloat>(strParser(line, " ", 26));
	densFE11	= numberOf<hcFloat>(strParser(line, " ", 27));
	velFE11		= numberOf<hcFloat>(strParser(line, " ", 28))*1E3;
	tempFE11	= numberOf<hcFloat>(strParser(line, " ", 29));

	speed		= velAlpha;	// TODO: the alpha particles' speed stands for the wind's (deferred: the plan)
	date		= swicsDate(line);		// the file's UT: it was read as TT (UL12)
	instrument	= INST_ULYSSES_SWICS;
}

ObsULYSSES_SWICS &ObsULYSSES_SWICS::operator+=(const Observation &other)
{
	// the same kind: another throws - the pointer cast's null was dereferenced once the base's part had passed
	const auto &oth = dynamic_cast<const ObsULYSSES_SWICS &>(other);
	ObservationSpeed::operator+=(other);
	for(const auto value : swicsValues)
		this->*value += oth.*value;
	return *this;
}

ObsULYSSES_SWICS &ObsULYSSES_SWICS::operator /=(uint records)
{
	ObservationSpeed::operator/=(records);
	for(const auto value : swicsValues)
		this->*value /= records;
	return *this;
}

ObsULYSSES_SWICS *ObsULYSSES_SWICS::clone() const
{
	return new ObsULYSSES_SWICS(*this);			// the caller owns it
}

// the records keep their own fields after their bases': they wrote the bases' only, and a compilation lost them (UL2)
bool ObsULYSSES_SWICS::exportBinary(std::ofstream &stream) const
{
	const bool retval = ObservationSpeed::exportBinary(stream);
	for(const auto value : swicsValues)
		write(stream, this->*value);
	return retval && stream.good();
}

bool ObsULYSSES_SWICS::importBinary(std::ifstream &stream, uint sizeofFloat)
{
	if(!ObservationSpeed::importBinary(stream, sizeofFloat))
		return false;
	for(const auto value : swicsValues)
		read(stream, this->*value);
	return stream.good();
}

string ObsULYSSES_SWICS::toString() const
{
	// its file's line, in the file's units: it returned "ObservationUSWICS::toString not implemented" (UL14)
	stringstream retval;
	retval << setfill('0') << " " << date.year << " " << setw(3) << date.doy+1 << " " << setw(2) << date.hour << " "
		   << setw(2) << date.minute << " " << setw(2) << date.second << setprecision(10);
	const std::array<std::array<hcFloat, 3>, 8> ions = {{{densAlpha*1E6, velAlpha, tempAlpha}, {densC6, velC6, tempC6}, {densO6, velO6, tempO6},
								{densNE8, velNE8, tempNE8}, {densMG10, velMG10, tempMG10}, {densSI9, velSI9, tempSI9},
								{densSI10, velSI10, tempSI10}, {densFE11, velFE11, tempFE11}}};
	for(const auto &ion : ions)
		retval << " " << ion[0] << " " << ion[1]*1E-3 << " " << ion[2];
	return retval.str();
}

void ObsULYSSES_SWICS::dump() const
{
	cout << "ObsULYSSES_SWICS:\n";
	ObservationSpeed::dump();
	cout << "Alpha: " << densAlpha 	<< "\t" << velAlpha << "\t" << tempAlpha 	<< "\n";
	cout << "C6:    " << densC6 	<< "\t" << velC6 	<< "\t" << tempC6 		<< "\n";
	cout << "O6:    " << densO6 	<< "\t" << velO6 	<< "\t" << tempO6 		<< "\n";
	cout << "NE8:   " << densNE8 	<< "\t" << velNE8 	<< "\t" << tempNE8		<< "\n";
	cout << "MG10:  " << densMG10 	<< "\t" << velMG10 	<< "\t" << tempMG10 	<< "\n";
	cout << "SI9:   " << densSI9 	<< "\t" << velSI9 	<< "\t" << tempSI9 		<< "\n";
	cout << "SI10:  " << densSI10 	<< "\t" << velSI10 	<< "\t" << tempSI10 	<< "\n";
	cout << "FE11:  " << densFE11 	<< "\t" << velFE11 	<< "\t" << tempFE11 	<< "\n";
}

//------------------------------------------------------------------------------------------------------------
//------------------------------------------------------------------------------------------------------------
//------------------------------------------------------------------------------------------------------------
//
//                          ObsULYSSES_SWOOPS
//
//------------------------------------------------------------------------------------------------------------
//------------------------------------------------------------------------------------------------------------
//------------------------------------------------------------------------------------------------------------

ObsULYSSES_SWOOPS::ObsULYSSES_SWOOPS(const std::string &line, const Vec3D &posSC_HAE)
{
	// a blank and 16 fields (UL15, as for SWICS)
	if(line.empty())
		return;
	if(numTabEntries(line, " \t") < 17)
	{
		PRINTERR("line '" + line + "' is no SWOOPS record");
		return;
	}

	const hcFloat rau		= numberOf<hcFloat>(strParser(line, " \t", 6))*AU;
	const hcFloat hlat	= numberOf<hcFloat>(strParser(line, " \t", 7));
	const hcFloat hlon	= numberOf<hcFloat>(strParser(line, " \t", 8));
	densProt		= numberOf<hcFloat>(strParser(line, " \t", 9))*1E6;		// 1/cm^3 to 1/m^3: it multiplied by 1E-6 (UL3)
	densAlpha		= numberOf<hcFloat>(strParser(line, " \t", 10))*1E6;
	tempLarge		= numberOf<hcFloat>(strParser(line, " \t", 11));
	tempSmall		= numberOf<hcFloat>(strParser(line, " \t", 12));
	const hcFloat vr		= numberOf<hcFloat>(strParser(line, " \t", 13))*1E3;
	const hcFloat vt		= numberOf<hcFloat>(strParser(line, " \t", 14))*1E3;
	const hcFloat vn		= numberOf<hcFloat>(strParser(line, " \t", 15))*1E3;
	condition		= numberOf<int>(strParser(line, " \t", 16)) != 0;

	posHG			= Vec3D(rau, hlat*deg2rad, hlon*deg2rad);
	velRTN			= Vec3D(vr, vt, vn);
	speed			= velRTN.length();				// it was taken from the velocity before that was set (UL4)
	date			= swoopsDate(line);		// the file's UT: it was read as TT (UL12)
	pos_HAE			= posSC_HAE;
	// the RTN frame at the craft's HAE position: it was built from the file's spherical position in degrees, read
	// as cartesian (UL5); without a position there is no HAE velocity
	velocity		= posSC_HAE == Vec3D(0.0, 0.0, 0.0) ? Vec3D(0.0, 0.0, 0.0) : HGRTN2HAE(velRTN, posSC_HAE, date);
	instrument		= INST_ULYSSES_SWOOPS;
}

ObsULYSSES_SWOOPS &ObsULYSSES_SWOOPS::operator+=(const Observation &other)
{
	const auto &oth	= dynamic_cast<const ObsULYSSES_SWOOPS &>(other);	// the same kind: another throws (as SWICS's)

	ObservationVelocity::operator+=(other);

	this->condition		&= oth.condition;
	this->densAlpha		+= oth.densAlpha;
	this->densProt		+= oth.densProt;
	this->pos_HAE		+= oth.pos_HAE;
	this->posHG			+= oth.posHG;
	this->velRTN		+= oth.velRTN;
	this->tempLarge		+= oth.tempLarge;
	this->tempSmall		+= oth.tempSmall;

	return *this;
}

ObsULYSSES_SWOOPS &ObsULYSSES_SWOOPS::operator /=(uint records)
{
	ObservationVelocity::operator/=(records);

	this->densAlpha		/= records;
	this->densProt		/= records;
	this->pos_HAE		/= records;
	this->posHG			/= records;
	this->velRTN		/= records;
	this->tempLarge		/= records;
	this->tempSmall		/= records;

	return *this;
}

ObsULYSSES_SWOOPS *ObsULYSSES_SWOOPS::clone() const
{
	return new ObsULYSSES_SWOOPS(*this);			// the caller owns it
}

bool ObsULYSSES_SWOOPS::exportBinary(std::ofstream &stream) const
{
	bool retval = ObservationVelocity::exportBinary(stream);
	retval &= pos_HAE.exportBinary(stream);
	retval &= posHG.exportBinary(stream);
	retval &= velRTN.exportBinary(stream);
	for(const hcFloat value : {densProt, densAlpha, tempLarge, tempSmall})
		write(stream, value);
	write(stream, static_cast<unsigned char>(condition));
	return retval && stream.good();
}

bool ObsULYSSES_SWOOPS::importBinary(std::ifstream &stream, uint sizeofFloat)
{
	if(!ObservationVelocity::importBinary(stream, sizeofFloat))
		return false;
	bool retval = pos_HAE.importBinary(stream, sizeofFloat);
	retval &= posHG.importBinary(stream, sizeofFloat);
	retval &= velRTN.importBinary(stream, sizeofFloat);
	for(hcFloat *value : {&densProt, &densAlpha, &tempLarge, &tempSmall})
		read(stream, *value);
	unsigned char cond = 0;
	read(stream, cond);
	condition = cond != 0;
	return retval && stream.good();
}

Vec3D ObsULYSSES_SWOOPS::getPos() const
{
	return pos_HAE;
}

string ObsULYSSES_SWOOPS::toString() const
{
	stringstream retval;
	retval << internal;		// the fill after the sign: "00-5" read back as 0 (UL16)
	retval << " ";
	retval << setfill('0') << setw(2) << date.year%100 		<< " ";
	retval << setfill('0') << setw(3) << date.doy+1 		<< " ";
	retval << setfill('0') << setw(2) << date.hour 			<< " ";
	retval << setfill('0') << setw(2) << date.minute 		<< " ";
	retval << setfill('0') << setw(2) << date.second 		<< " ";
	retval << setfill('0') << setw(5) << posHG[0]/AU 		<< " ";
	retval << setfill('0') << setw(5) << posHG[1]/deg2rad 	<< " ";
	retval << setfill('0') << setw(5) << posHG[2]/deg2rad 	<< " ";
	retval << setfill('0') << setw(5) << densProt*1E-6 		<< " ";		// 1/cm^3, as the file
	retval << setfill('0') << setw(6) << densAlpha*1E-6 		<< " ";
	retval << setfill('0') << setw(6) << tempLarge			<< " ";
	retval << setfill('0') << setw(6) << tempSmall 			<< " ";
	retval << setfill('0') << setw(4) << velRTN[0]*1E-3 	<< " ";	// the file's RTN: it wrote the HAE velocity, which a
	retval << setfill('0') << setw(4) << velRTN[1]*1E-3 	<< " ";	// reading turned again
	retval << setfill('0') << setw(4) << velRTN[2]*1E-3 	<< " ";
	retval << condition;

	return retval.str();
}

void ObsULYSSES_SWOOPS::dump() const
{
	cout << "ObsULYSSES_SWOOPS:\n";
	ObservationVelocity::dump();
	cout << "pos_HAE:  " << pos_HAE[0] 	<< "/" << pos_HAE[1] << "/" << pos_HAE[2] << "\n";
	cout << "densProt: " << densProt 	<< "\n";
	cout << "densAlpha:" << densAlpha 	<< "\n";
	cout << "tempL:    " << tempLarge 	<< "\n";
	cout << "tempS:    " << tempSmall 	<< "\n";
	cout << "cond:     " << condition 	<< "\n";
}

//------------------------------------------------------------------------------------------------------------
//------------------------------------------------------------------------------------------------------------
//------------------------------------------------------------------------------------------------------------
//
//                          Observation VHMFGM
//
//------------------------------------------------------------------------------------------------------------
//------------------------------------------------------------------------------------------------------------
//------------------------------------------------------------------------------------------------------------


ObsULYSSES_VHMFGM::ObsULYSSES_VHMFGM(const std::string &line, const Vec3D &posSC_HAE)
{
	// eight fields, after a blank if there is one (UL15, as for SWICS)
	if(line.empty())
		return;
	const uint t = vhmFirst(line);
	if(numTabEntries(line, " ") < 8 + t)
	{
		PRINTERR("line '" + line + "' is no VHM/FGM record");
		return;
	}

	const hcFloat Br		= numberOf<hcFloat>(strParser(line, " ", t+3));
	const hcFloat Bt		= numberOf<hcFloat>(strParser(line, " ", t+4));
	const hcFloat Bn		= numberOf<hcFloat>(strParser(line, " ", t+5));
	date					= vhmDate(line);			// UT (UL12)

	const Vec3D B_HGRTN	= Vec3D(Br, Bt, Bn)*1E-9;
	const Vec3D B_HAE		= HGRTN2HAE(B_HGRTN,posSC_HAE, date);
	B				= B_HAE;

	mag				= numberOf<hcFloat>(strParser(line, " ", t+6));
	num				= numberOf<uint>(strParser(line, " ", t+7));
	instrument		= INST_ULYSSES_VHMFGM;
}

ObsULYSSES_VHMFGM &ObsULYSSES_VHMFGM::operator+=(const Observation &other)
{
	const auto &oth	= dynamic_cast<const ObsULYSSES_VHMFGM &>(other);	// the same kind: another throws (as SWICS's)

	ObservationMagnetometer::operator+=(other);

	this->mag	+= oth.mag;
	this->num	+= oth.num;

	return *this;
}

ObsULYSSES_VHMFGM &ObsULYSSES_VHMFGM::operator /=(uint records)
{
	ObservationMagnetometer::operator /=(records);

	this->mag	/= records;
	// num counts the vectors behind the average: summed, not divided

	return *this;
}

ObsULYSSES_VHMFGM *ObsULYSSES_VHMFGM::clone() const
{
	return new ObsULYSSES_VHMFGM(*this);			// the caller owns it
}

bool ObsULYSSES_VHMFGM::exportBinary(std::ofstream &stream) const
{
	const bool retval = ObservationMagnetometer::exportBinary(stream);
	write(stream, mag);
	write(stream, num);
	return retval && stream.good();
}

bool ObsULYSSES_VHMFGM::importBinary(std::ifstream &stream, uint sizeofFloat)
{
	if(!ObservationMagnetometer::importBinary(stream, sizeofFloat) || sizeofFloat != sizeof(hcFloat))
		return false;
	read(stream, mag);
	read(stream, num);
	return stream.good();
}

void ObsULYSSES_VHMFGM::dump() const
{
	cout << "ObservationVHMFGM:\n";
	ObservationMagnetometer::dump();
	cout << "mag:\t\t" << mag << "\n";
	cout << "num:\t\t" << num << "\n";
}


//------------------------------------------------------------------------------------------------------------
//------------------------------------------------------------------------------------------------------------
//------------------------------------------------------------------------------------------------------------
//
//                          InstULYSSES_SWICS
//
//------------------------------------------------------------------------------------------------------------
//------------------------------------------------------------------------------------------------------------
//------------------------------------------------------------------------------------------------------------

InstULYSSES_SWICS::InstULYSSES_SWICS(const std::string &dataDirectory, hcSpacecraft *mount) :
	Instrument(		INST_ULYSSES_SWICS, 0.0, dataDirectory, mount),		// TODO: the sample period: 0, the getters
	InstrumentSpeed(INST_ULYSSES_SWICS, 0.0, dataDirectory, mount)		// take six hours (deferred: the plan)
{}

std::unique_ptr<Observation> InstULYSSES_SWICS::newObservation() const
{
	return std::make_unique<ObsULYSSES_SWICS>();
}

void InstULYSSES_SWICS::loadObservationsVirtual(const hcDate &start, const hcDate &end)
{
	static const regex yearInName(".*([0-9]{2}).dat", std::regex_constants::icase);
	loadPeriod(*this, yearInName, swicsDate, start, end, [](const string &line, const hcDate &)
		{ return make_unique<ObsULYSSES_SWICS>(line); });
}

void InstULYSSES_SWICS::dump() const
{
	cout << "InstULYSSES_SWICS:\n";
	InstrumentSpeed::dump();
}

//------------------------------------------------------------------------------------------------------------
//------------------------------------------------------------------------------------------------------------
//------------------------------------------------------------------------------------------------------------
//
//                          InstULYSSES_SWOOPS
//
//------------------------------------------------------------------------------------------------------------
//------------------------------------------------------------------------------------------------------------
//------------------------------------------------------------------------------------------------------------

InstULYSSES_SWOOPS::InstULYSSES_SWOOPS(const std::string &dataDirectory, hcSpacecraft *mount) :
	Instrument(			INST_ULYSSES_SWOOPS, 0.0, dataDirectory, mount),
	InstrumentSpeed(	INST_ULYSSES_SWOOPS, 0.0, dataDirectory, mount),
	InstrumentVelocity(	INST_ULYSSES_SWOOPS, 0.0, dataDirectory, mount)	// TODO: the sample period, as SWICS
{}

std::unique_ptr<Observation> InstULYSSES_SWOOPS::newObservation() const
{
	return std::make_unique<ObsULYSSES_SWOOPS>();
}

void InstULYSSES_SWOOPS::loadObservationsVirtual(const hcDate &start, const hcDate &end)
{
	static const regex yearInName("([0-9]{4})$", std::regex_constants::icase);
	loadPeriod(*this, yearInName, swoopsDate, start, end, [this](const string &line, const hcDate &date)
		{ return make_unique<ObsULYSSES_SWOOPS>(line, getPos(date)); });
}

void InstULYSSES_SWOOPS::dump() const
{
	cout << "InstULYSSES_SWOOPS:\n";
	InstrumentVelocity::dump();
}

//------------------------------------------------------------------------------------------------------------
//------------------------------------------------------------------------------------------------------------
//------------------------------------------------------------------------------------------------------------
//
//                          InstrumentVHMFGM
//
//------------------------------------------------------------------------------------------------------------
//------------------------------------------------------------------------------------------------------------
//------------------------------------------------------------------------------------------------------------

InstULYSSES_VHMFGM::InstULYSSES_VHMFGM(const std::string &dataDirectory, hcSpacecraft *mount) :
	Instrument(				INST_ULYSSES_VHMFGM, 0.0, dataDirectory, mount),	// the virtual base's: it was SWOOPS (UL13)
	InstrumentMagnetometer(	INST_ULYSSES_VHMFGM, 0.0, dataDirectory, mount)
{}

std::unique_ptr<Observation> InstULYSSES_VHMFGM::newObservation() const
{
	return std::make_unique<ObsULYSSES_VHMFGM>();
}

void InstULYSSES_VHMFGM::loadObservationsVirtual(const hcDate &start, const hcDate &end)
{
	static const regex yearInName(".*([0-9]{2}).dat", std::regex_constants::icase);
	loadPeriod(*this, yearInName, vhmDate, start, end, [this](const string &line, const hcDate &date)
		{ return make_unique<ObsULYSSES_VHMFGM>(line, getPos(date)); });
}

void InstULYSSES_VHMFGM::dump() const
{
	InstrumentMagnetometer::dump();
	cout << "InstrumentVHMFGM\n";
}

//------------------------------------------------------------------------------------------------------------
//------------------------------------------------------------------------------------------------------------
//------------------------------------------------------------------------------------------------------------
//
//                          support
//
//------------------------------------------------------------------------------------------------------------
//------------------------------------------------------------------------------------------------------------
//------------------------------------------------------------------------------------------------------------


bool unpackSWOOPS(const std::string &packedDir, const std::string &outDir)
{
	static const regex archive("bamion[0-9]{2}\\.zip", std::regex_constants::icase);
	static const regex daily("u([0-9]{2})[0-9]{3}bam\\.dat", std::regex_constants::icase);
	bool retval = true;

	// the archives unzipped, matched by their whole name and given to unzip as an argument: a search on the path
	// let a name that only contained an archive's through to the shell
	for(const auto &entry : std::filesystem::directory_iterator(packedDir))
	{
		const string name = entry.path().filename().string();
		if(!regex_match(name, archive))
			continue;
		PRINTMSG(2, "unzipping " + entry.path().string());
		if(!run({"unzip", "-o", "-q", entry.path().string(), "-d", packedDir}))
		{
			PRINTERR("'" + entry.path().string() + "' not unzipped");
			retval = false;
		}
	}

	// the daily files' records by year, each year in date order; a line that is no record skipped
	std::map<uint, std::vector<ObsULYSSES_SWOOPS>> years;
	for(const auto &entry : std::filesystem::directory_iterator(packedDir))
	{
		smatch what;
		const string name = entry.path().filename().string();
		if(!regex_match(name, what, daily))
			continue;
		std::ifstream in(entry.path());
		for(string line; std::getline(in, line);)
		{
			ObsULYSSES_SWOOPS record(line);
			if(record.instrument == INST_ULYSSES_SWOOPS)
				years[twoDigitYear(numberOf<uint>(what[1].str()))].push_back(std::move(record));
		}
	}

	// a file per year that has records: it wrote 1990 to 2009, empty or not
	for(auto &[year, records] : years)
	{
		std::stable_sort(records.begin(), records.end(), [](const ObsULYSSES_SWOOPS &a, const ObsULYSSES_SWOOPS &b)
				{ return a.date < b.date; });
		const string file = outDir + "/" + to_string(year);
		std::ofstream out(file);
		for(const ObsULYSSES_SWOOPS &record : records)
			out << record.toString() << "\n";
		if(!out.good())
		{
			PRINTERR("'" + file + "' not written");
			retval = false;
		}
	}
	return retval;
}
