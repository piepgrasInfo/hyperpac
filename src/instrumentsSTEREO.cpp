#include "src/instrumentsSTEREO.h"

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
 * 	left-aligned (as IN14, recorded by instrument's refactoring)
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

// when a PLASTIC line was taken: field 6, "YYYY-MM-DD/hh:mm:ss", UT
hcDate plasticDate(const std::string &line)
{
	const string time		= strParser(line, "\t", 6);
	const string ymd		= strParser(time, "/", 0);
	const string hms		= strParser(time, "/", 1);
	return hcDate(numberOf<int>(strParser(ymd, "-", 0)), numberOf<uint>(strParser(ymd, "-", 1))-1,
				  numberOf<uint>(strParser(ymd, "-", 2))-1, numberOf<uint>(strParser(hms, ":", 0)),
				  numberOf<uint>(strParser(hms, ":", 1)), numberOf<uint>(strParser(hms, ":", 2)), HC_UTC, HC_GREGORIAN);
}

// when a MAG line was taken: field 0 "DD-MM-YYYY", field 1 "hh:mm:ss.mmm" (the milliseconds dropped), UT; false if the
// time of day is none
bool magDate(const std::string &line, hcDate &date)
{
	static const regex timeOfDay("([0-9]{2})\\:([0-9]{2})\\:([0-9]{2})\\.([0-9]{3})");
	const string dmy	= strParser(line, " ", 0);
	const string hms	= strParser(line, " ", 1);
	smatch what;
	if(!regex_search(hms, what, timeOfDay))
		return false;
	date = hcDate(numberOf<int>(strParser(dmy, "-", 2)), numberOf<uint>(strParser(dmy, "-", 1))-1,
				  numberOf<uint>(strParser(dmy, "-", 0))-1, numberOf<uint>(what[1].str()), numberOf<uint>(what[2].str()),
				  numberOf<uint>(what[3].str()), HC_UTC, HC_GREGORIAN);
	return true;
}

}	// namespace

//------------------------------------------------------------------------------------------------------------
//------------------------------------------------------------------------------------------------------------
//------------------------------------------------------------------------------------------------------------
//
//                          ObsSTEREO_PLASTIC_1min
//
//------------------------------------------------------------------------------------------------------------
//------------------------------------------------------------------------------------------------------------
//------------------------------------------------------------------------------------------------------------
ObsSTEREO_PLASTIC_1min::ObsSTEREO_PLASTIC_1min(const std::string &line)
{
	// TODO ST11 (deferred: short-lines-and-bad-times.pdf): the check cannot fail - strParser gives "\n" past the last
	// field - and it asks for field 17 where the record reads to 39
	if(line.empty() || strParser(line, " \t", 17).empty())
		return;
	const double inv			= -1E31;
	const Vec3D zero			= Vec3D(0.0, 0.0, 0.0);


	const double vr			= numberOf<double>(strParser(line, "\t", 14));
	const double vt			= numberOf<double>(strParser(line, "\t", 15));
	const double vn			= numberOf<double>(strParser(line, "\t", 16));
	const double dens		= numberOf<double>(strParser(line, "\t", 8));
	const double temp		= numberOf<double>(strParser(line, "\t", 10));
	const double r			= numberOf<double>(strParser(line, "\t", 35));
	const double longHEEQ	= numberOf<double>(strParser(line, "\t", 38));
	const double latHEEQ		= numberOf<double>(strParser(line, "\t", 39));

	this->date			= plasticDate(line);
	instrument			= INST_STEREO_PLASTIC;

	densProton			= dens 		== inv 	? 0.0 	: dens 		* 1E6;
	tempProton			= temp		== inv	? 0.0	: temp;
	const Vec3D pos_HEEQ_s	= r  == inv || longHEEQ  == inv || latHEEQ  == inv ? zero	: Vec3D(r, PI/2.0 - latHEEQ*deg2rad, longHEEQ*deg2rad);
	const Vec3D pos_HEEQ_c	= pos_HEEQ_s.convCoordSpher2Cart() *1E3;
	pos_HAE				= HEEQ2HAE(pos_HEEQ_c, date);
	const Vec3D velRTN		= vr == inv || vt == inv || vn == inv ? zero 	: Vec3D(Vec3D(vr, vt, vn)*1E3);
	velocity			= HGRTN2HAE(velRTN, pos_HAE, ObservationVelocity::date);
	speed				= velocity.length();
}

ObsSTEREO_PLASTIC_1min &ObsSTEREO_PLASTIC_1min::operator+=(const Observation &other)
{
	// the same kind: another throws - the pointer cast's null was dereferenced (UL18's bug)
	const auto &oth	= dynamic_cast<const ObsSTEREO_PLASTIC_1min &>(other);

	// TODO ST2 (deferred: averages-with-gaps.pdf): plain sums - a missing value counts as 0

	this->velocity	+= oth.velocity;
	this->speed		+= oth.speed;
	this->densProton+= oth.densProton;
	this->tempProton+= oth.tempProton;
	this->pos_HAE	+= oth.pos_HAE;

	return *this;
}

ObsSTEREO_PLASTIC_1min &ObsSTEREO_PLASTIC_1min::operator /=(uint num)
{
	this->velocity	/= num;
	this->speed		/= num;
	this->densProton/= num;
	this->tempProton/= num;
	this->pos_HAE	/= num;

	return *this;
}

ObsSTEREO_PLASTIC_1min *ObsSTEREO_PLASTIC_1min::clone() const
{
	return new ObsSTEREO_PLASTIC_1min(*this);			// the caller owns it
}

hcFloat ObsSTEREO_PLASTIC_1min::getSpeed() const
{
	return speed;
}

bool ObsSTEREO_PLASTIC_1min::exportBinary(std::ofstream &stream) const
{
	bool retval = true;
	retval &= ObservationXuBorovsky::exportBinary(stream);
	retval &= ObservationVelocity::exportBinary(stream);
	retval &= pos_HAE.exportBinary(stream);
	return retval;
}

bool ObsSTEREO_PLASTIC_1min::importBinary(std::ifstream &stream, uint sizeofFloat)
{
	bool retval = true;
	if(sizeofFloat != sizeof(hcFloat))
	{
		PRINTERR("records of " + to_string(sizeofFloat) + "-byte floats cannot be read into " + to_string(sizeof(hcFloat)) + "-byte ones");
		return false;
	}

	// TODO ST13 (deferred: cut-records.pdf): the own values are read unchecked

	retval &= ObservationXuBorovsky::importBinary(stream, sizeofFloat);
	retval &= ObservationVelocity::importBinary(stream, sizeofFloat);
	retval &= pos_HAE.importBinary(stream, sizeofFloat);
	return retval;
}

void ObsSTEREO_PLASTIC_1min::dump() const
{
	const CoutFormat keep;
	cout << setw(24) << setfill(' ') << left << "ObsSTEREO_PLASTIC_1min:"	<< "\n";
	ObservationXuBorovsky::dump();
	ObservationVelocity::dump();
	cout << setw(24) << setfill(' ') << left << "pos_HAE:" 	<< pos_HAE[0] 	<< "/" << pos_HAE[1] << "/" << pos_HAE[2] << "\n";
}


//------------------------------------------------------------------------------------------------------------
//------------------------------------------------------------------------------------------------------------
//------------------------------------------------------------------------------------------------------------
//
//                          ObsSTEREO_PLASTIC_UCLA
//
//------------------------------------------------------------------------------------------------------------
//------------------------------------------------------------------------------------------------------------
//------------------------------------------------------------------------------------------------------------

// parked (kept at instrumentsSTEREO's gate): the record of UCLA's PLASTIC data, another source of the same plasma
/*
ObsSTEREO_PLASTIC_UCLA::ObsSTEREO_PLASTIC_UCLA(const ObsSTEREO_PLASTIC_UCLA &other)
	: ObservationXuBorovsky(other), ObservationVelocity(other)
{
	*this = other;
}

ObsSTEREO_PLASTIC_UCLA::ObsSTEREO_PLASTIC_UCLA(string line)
{
	if(line.length() == 0 || strParser(line, " \t", 17).length() == 0)
	{
		//cerr << __FILE__ << ":" << __LINE__ << " Line '" << line <<"' is no valid Observation string\n";
		return;
	}
	float inv		= 0.1E35;
	Vec3D zero		= Vec3D(0.0, 0.0, 0.0);
	char *endC;
	uint year 		= strtol(strParser(line, " ", 0).data(), &endC, 10);
	uint month 		= strtol(strParser(line, " ", 1).data(), &endC, 10);
	uint day 		= strtol(strParser(line, " ", 2).data(), &endC, 10);
	uint hour 		= strtol(strParser(line, " ", 3).data(), &endC, 10);
	uint minute		= strtol(strParser(line, " ", 4).data(), &endC, 10);
	uint second		= strtol(strParser(line, " ", 5).data(), &endC, 10);
	uint ms 		= strtol(strParser(line, " ", 6).data(), &endC, 10);

	hcFloat vr		= atof(strParser(line, " ", 7).data());
	hcFloat vt		= atof(strParser(line, " ", 8).data());
	hcFloat vn		= atof(strParser(line, " ", 9).data());
	hcFloat vp_rtn	= atof(strParser(line, " ", 10).data());
	hcFloat dens	= atof(strParser(line, " ", 11).data());
	hcFloat vel		= atof(strParser(line, " ", 12).data());
	hcFloat temp	= atof(strParser(line, " ", 13).data());
	hcFloat x		= atof(strParser(line, " ", 14).data())*AU;
	hcFloat y		= atof(strParser(line, " ", 15).data())*AU;
	hcFloat z		= atof(strParser(line, " ", 16).data())*AU;
	hcFloat rval	= atof(strParser(line, " ", 17).data());
	//this->r			= atof(strParser(line, " ", 17).data())*AU;

	//this->pos_HAE	= Vec3D(x,y,z);
	//Vec3D velRTN	= Vec3D(vr, vt, vn) * vp_rtn;

	//this->speed		= vp_rtn;
	this->date		= hcDate(year, month-1, day-1, hour, minute, second, HC_UTC, HC_GREGORIAN);
	this->date		+= ms * hcDate::facSec/1000;

	instrument		= INST_STEREO_PLASTIC;

	densProton		= dens 		== inv 	? 0.0 	: dens * 1E6;
	vp				= vel		== inv 	? 0.0 	: vel * 1E3;
	tempProton		= temp		== inv	? 0.0	: temp;
	r				= rval		== inv	? 0.0	: rval * AU;
	speed			= vp_rtn	== inv	? 0.0	: vp_rtn * 1E3;
	pos_HAE			= x  == inv || y  == inv || z  == inv ? zero	: Vec3D(x,y,z);
	Vec3D velRTN	= vr == inv || vt == inv || vn == inv ? zero 	: Vec3D(vr, vt, vn) * speed;
	velocity		= HGRTN2HAE(velRTN, pos_HAE, ObservationVelocity::date);

}

ObsSTEREO_PLASTIC_UCLA::~ObsSTEREO_PLASTIC_UCLA(){}

ObsSTEREO_PLASTIC_UCLA &ObsSTEREO_PLASTIC_UCLA::operator=(const ObsSTEREO_PLASTIC_UCLA &other)
{
	if(this == &other)
		return *this;

	ObservationVelocity::operator=(other);
	ObservationXuBorovsky::operator=(other);

	this->pos_HAE	= other.pos_HAE;
	this->r			= other.r;
	this->vp		= other.vp;

	return *this;
}

ObsSTEREO_PLASTIC_UCLA &ObsSTEREO_PLASTIC_UCLA::operator+=(Observation &other)
{
	ObsSTEREO_PLASTIC_UCLA *oth	= dynamic_cast<ObsSTEREO_PLASTIC_UCLA*>(&other);

	this->velocity	+= oth->velocity;
	this->speed		+= oth->speed;
	this->densProton+= oth->densProton;
	this->tempProton+= oth->tempProton;
	this->pos_HAE	+= oth->pos_HAE;
	this->r			+= oth->r;
	this->vp		+= oth->vp;

	return *this;
}

ObsSTEREO_PLASTIC_UCLA &ObsSTEREO_PLASTIC_UCLA::operator /=(uint num)
{
	this->velocity	/= num;
	this->speed		/= num;
	this->densProton/= num;
	this->tempProton/= num;
	this->pos_HAE	/= num;
	this->r			/= num;
	this->vp		/= num;

	return *this;
}

ObsSTEREO_PLASTIC_UCLA *ObsSTEREO_PLASTIC_UCLA::clone()
{
	ObsSTEREO_PLASTIC_UCLA *retval = new ObsSTEREO_PLASTIC_UCLA(*this);
	return retval;
}

hcFloat ObsSTEREO_PLASTIC_UCLA::getSpeed()
{
	return vp;
}

bool ObsSTEREO_PLASTIC_UCLA::exportBinary(std::ofstream &stream)
{
	bool retval = true;
	retval &= ObservationXuBorovsky::exportBinary(stream);
	retval &= ObservationVelocity::exportBinary(stream);
	stream.write(reinterpret_cast<char*>(&vp), 		sizeof(hcFloat));
	stream.write(reinterpret_cast<char*>(&r), 		sizeof(hcFloat));
	retval &= pos_HAE.exportBinary(stream);
	return retval;
}

bool ObsSTEREO_PLASTIC_UCLA::importBinary(std::ifstream &stream, uint sizeofFloat)
{
	bool retval = true;
	if(sizeofFloat != sizeof(hcFloat))
	{
		cerr << __FILE__ << ":" << __LINE__ << " sizeofFloat != sizeof(hcFloat) not supported\n";
		return false;
	}

	retval &= ObservationXuBorovsky::importBinary(stream, sizeofFloat);
	retval &= ObservationVelocity::importBinary(stream, sizeofFloat);
	stream.read(reinterpret_cast<char*>(&vp), 		sizeof(hcFloat));
	stream.read(reinterpret_cast<char*>(&r), 		sizeof(hcFloat));
	retval &= pos_HAE.importBinary(stream, sizeofFloat);
	return retval;
}

void ObsSTEREO_PLASTIC_UCLA::dump()
{
	cout << setw(24) << setfill(' ') << left << "ObsSTEREO_PLASTIC_UCLA:"	<< "\n";
	ObservationXuBorovsky::dump();
	ObservationVelocity::dump();
	cout << setw(24) << setfill(' ') << left << "vp:" 		<< vp			<< "\n";
	cout << setw(24) << setfill(' ') << left << "r:" 		<< r			<< "\n";
	cout << setw(24) << setfill(' ') << left << "pos_HAE:" 	<< pos_HAE[0] 	<< "/" << pos_HAE[1] << "/" << pos_HAE[2] << "\n";
}//*/

//------------------------------------------------------------------------------------------------------------
//------------------------------------------------------------------------------------------------------------
//------------------------------------------------------------------------------------------------------------
//
//                          ObsSTEREO_MAG_1min
//
//------------------------------------------------------------------------------------------------------------
//------------------------------------------------------------------------------------------------------------
//------------------------------------------------------------------------------------------------------------


ObsSTEREO_MAG_1min::ObsSTEREO_MAG_1min(const std::string &line)
{
	// TODO ST11 (deferred: short-lines-and-bad-times.pdf): the check cannot fail, and it asks for field 14 where the
	// record reads to 24
	if(line.empty() || strParser(line, " ", 14).empty())
		return;

	const double inv			= -1E30;
	const Vec3D zero			= Vec3D(0.0, 0.0, 0.0);

	if(!magDate(line, date))
	{
		PRINTERR("'" + strParser(line, " ", 1) + "' is no time of day");
		return;
	}

	const double babs		= numberOf<double>(strParser(line, " ", 2));
	const double br		= numberOf<double>(strParser(line, " ", 19));
	const double bt		= numberOf<double>(strParser(line, " ", 20));
	const double bn		= numberOf<double>(strParser(line, " ", 21));
	const double x		= numberOf<double>(strParser(line, " ", 22));
	const double y		= numberOf<double>(strParser(line, " ", 23));
	const double z		= numberOf<double>(strParser(line, " ", 24));

	pos_HAE			= x  == inv || y  == inv || z  == inv ? zero : Vec3D(Vec3D(x, y, z) 	* AU);
	const Vec3D B_HGRTN	= br == inv || bt == inv || bn == inv ? zero : Vec3D(Vec3D(br, bt, bn)* 1E-9);
	const Vec3D B_HAE		= B_HGRTN == zero ? zero : HGRTN2HAE(B_HGRTN, pos_HAE, date);
	B				= B_HAE;
	b_abs			= babs == inv ? 0.0 : babs*1E-9;

	instrument		= INST_STEREO_MAG1MIN;
}

ObsSTEREO_MAG_1min &ObsSTEREO_MAG_1min::operator+=(const Observation &other)
{
	const auto &oth	= dynamic_cast<const ObsSTEREO_MAG_1min &>(other);	// the same kind: another throws

	// TODO ST5 (deferred: averages-with-gaps.pdf): plain sums - a missing value counts as 0

	this->B			+= oth.B;
	this->b_abs		+= oth.b_abs;
	this->pos_HAE	+= oth.pos_HAE;

	return *this;
}

ObsSTEREO_MAG_1min &ObsSTEREO_MAG_1min::operator /=(uint num)
{
	this->B			/= num;
	this->b_abs		/= num;
	this->pos_HAE	/= num;

	return *this;
}

ObsSTEREO_MAG_1min *ObsSTEREO_MAG_1min::clone() const
{
	return new ObsSTEREO_MAG_1min(*this);			// the caller owns it
}

bool ObsSTEREO_MAG_1min::exportBinary(std::ofstream &stream) const
{
	bool retval = true;
	retval &= ObservationMagnetometer::exportBinary(stream);
	stream.write(reinterpret_cast<const char*>(&b_abs), sizeof(hcFloat));
	retval &= pos_HAE.exportBinary(stream);
	return retval;
}

bool ObsSTEREO_MAG_1min::importBinary(std::ifstream &stream, uint sizeofFloat)
{
	bool retval = true;
	if(sizeofFloat != sizeof(hcFloat))
	{
		PRINTERR("records of " + to_string(sizeofFloat) + "-byte floats cannot be read into " + to_string(sizeof(hcFloat)) + "-byte ones");
		return false;
	}

	// TODO ST13 (deferred: cut-records.pdf): the own values are read unchecked

	retval &= ObservationMagnetometer::importBinary(stream, sizeofFloat);
	stream.read(reinterpret_cast<char*>(&b_abs), sizeof(hcFloat));
	retval &= pos_HAE.importBinary(stream, sizeofFloat);
	return retval;
}

void ObsSTEREO_MAG_1min::dump() const
{
	const CoutFormat keep;
	cout << setw(24) << setfill(' ') << left << "ObsSTEREO_MAG_1min:"												<< "\n";
	ObservationMagnetometer::dump();
	cout << setw(24) << setfill(' ') << left << "babs:" 	<< b_abs 												<< "\n";
	cout << setw(24) << setfill(' ') << left << "pos_HAE:" 	<< pos_HAE[0] << "/" << pos_HAE[1] << "/" << pos_HAE[2] << "\n";
}


// parked (kept at the gate): an older MAG reader - another file format, a "DATA:" header and 0.1E35 for none
/*
ObsSTEREO_MAG_1min::ObsSTEREO_MAG_1min(const ObsSTEREO_MAG_1min &other)
	: ObservationMagnetometer(other)
{
	*this = other;
}

ObsSTEREO_MAG_1min::ObsSTEREO_MAG_1min(string line)
{
	if(line.length() == 0 || strParser(line, " ", 14).length() == 0)
	{
		//cerr << __FILE__ << ":" << __LINE__ << " Line '" << line <<"' is no valid Observation string\n";
		return;
	}
	char *endC;

	uint year 		= strtol(strParser(line, " ", 0).data(), &endC, 10);
	uint month 		= strtol(strParser(line, " ", 1).data(), &endC, 10);
	uint day 		= strtol(strParser(line, " ", 2).data(), &endC, 10);
	uint hour 		= strtol(strParser(line, " ", 3).data(), &endC, 10);
	uint minute		= strtol(strParser(line, " ", 4).data(), &endC, 10);
	uint second		= strtol(strParser(line, " ", 5).data(), &endC, 10);
	uint ms 		= strtol(strParser(line, " ", 6).data(), &endC, 10);

	hcFloat br		= atof(strParser(line, " ", 7).data());
	hcFloat bt		= atof(strParser(line, " ", 8).data());
	hcFloat bn		= atof(strParser(line, " ", 9).data());
	hcFloat btsc	= atof(strParser(line, " ", 10).data());
	hcFloat x		= atof(strParser(line, " ", 11).data());
	hcFloat y		= atof(strParser(line, " ", 12).data());
	hcFloat z		= atof(strParser(line, " ", 13).data());
	hcFloat ra		= atof(strParser(line, " ", 14).data());

	pos_HAE			= x    == (hcFloat)0.1E35 || y ==(hcFloat)0.1E35 || z ==(hcFloat)0.1E35 ? Vec3D(0.0, 0.0, 0.0) : Vec3D(x,y,z) * AU;
	date			= hcDate(year, month-1, day-1, hour, minute, second, HC_UTC, HC_GREGORIAN);
	Vec3D B_HGRTN	= br == (hcFloat)0.1E35 || bt == (hcFloat)0.1E35 || bn == (hcFloat)0.1E35 ? Vec3D(0.0,0.0,0.0) : Vec3D(br, bt, bn)*1E-9;
	Vec3D B_HAE		= HGRTN2HAE(B_HGRTN, pos_HAE, date);
	B				= B_HAE;
	b_abs			= btsc == (hcFloat)0.1E35 ? 0.0 : btsc*1E-9;
	r				= ra   == (hcFloat)0.1E35 ? 0.0 : ra*AU;
	instrument		= INST_STEREO_MAG1MIN;
}

ObsSTEREO_MAG_1min::~ObsSTEREO_MAG_1min(){}

ObsSTEREO_MAG_1min &ObsSTEREO_MAG_1min::operator=(const ObsSTEREO_MAG_1min &other)
{
	if(this == &other)
			return *this;

	ObservationMagnetometer::operator=(other);

	this->b_abs		= other.b_abs;
	this->pos_HAE	= other.pos_HAE;
	this->r			= other.r;

	return *this;
}

ObsSTEREO_MAG_1min &ObsSTEREO_MAG_1min::operator+=(Observation &other)
{
	ObsSTEREO_MAG_1min *oth	= dynamic_cast<ObsSTEREO_MAG_1min*>(&other);

	this->B			+= oth->B;
	this->b_abs		+= oth->b_abs;
	this->pos_HAE	+= oth->pos_HAE;
	this->r			+= oth->r;

	return *this;
}

ObsSTEREO_MAG_1min &ObsSTEREO_MAG_1min::operator /=(uint num)
{
	this->B			/= num;
	this->b_abs		/= num;
	this->pos_HAE	/= num;
	this->r			/= num;

	return *this;
}

ObsSTEREO_MAG_1min *ObsSTEREO_MAG_1min::clone()
{
	ObsSTEREO_MAG_1min *retval = new ObsSTEREO_MAG_1min(*this);
	return retval;
}

bool ObsSTEREO_MAG_1min::exportBinary(std::ofstream &stream)
{
	bool retval = true;
	retval &= ObservationMagnetometer::exportBinary(stream);
	stream.write(reinterpret_cast<char*>(&b_abs), sizeof(hcFloat));
	stream.write(reinterpret_cast<char*>(&r), sizeof(hcFloat));
	retval &= pos_HAE.exportBinary(stream);
	return retval;
}

bool ObsSTEREO_MAG_1min::importBinary(std::ifstream &stream, uint sizeofFloat)
{
	bool retval = true;
	if(sizeofFloat != sizeof(hcFloat))
	{
		cerr << __FILE__ << ":" << __LINE__ << " sizeofFloat != sizeof(hcFloat) not supported\n";
		return false;
	}

	retval &= ObservationMagnetometer::importBinary(stream, sizeofFloat);
	stream.read(reinterpret_cast<char*>(&b_abs), sizeof(hcFloat));
	stream.read(reinterpret_cast<char*>(&r), sizeof(hcFloat));
	retval &= pos_HAE.importBinary(stream, sizeofFloat);
	return retval;
}

void ObsSTEREO_MAG_1min::dump()
{
	cout << setw(24) << setfill(' ') << left << "ObsSTEREO_MAG_1min:"												<< "\n";
	ObservationMagnetometer::dump();
	cout << setw(24) << setfill(' ') << left << "babs:" 	<< b_abs 												<< "\n";
	cout << setw(24) << setfill(' ') << left << "pos_HAE:" 	<< pos_HAE[0] << "/" << pos_HAE[1] << "/" << pos_HAE[2] << "\n";
}//*/

//------------------------------------------------------------------------------------------------------------
//------------------------------------------------------------------------------------------------------------
//
//                          InstSTEREO_PLASTIC_UCLA
//
//------------------------------------------------------------------------------------------------------------
//------------------------------------------------------------------------------------------------------------
//------------------------------------------------------------------------------------------------------------

// parked (kept at the gate): the instrument of UCLA's PLASTIC data
/*
InstSTEREO_PLASTIC_UCLA::InstSTEREO_PLASTIC_UCLA(const string &directory, hcSpacecraft *spacecraft) :
	Instrument(				INST_STEREO_PLASTIC, directory, spacecraft),
	InstrumentSpeed(		INST_STEREO_PLASTIC, directory, spacecraft),
	InstrumentXuBorovsky(	INST_STEREO_PLASTIC, directory, spacecraft),
	InstrumentVelocity(		INST_STEREO_PLASTIC, directory, spacecraft)
{}

InstSTEREO_PLASTIC_UCLA::InstSTEREO_PLASTIC_UCLA(const InstSTEREO_PLASTIC_UCLA &other) :
	Instrument(other),
	InstrumentSpeed(other),
	InstrumentXuBorovsky(other),
	InstrumentVelocity(other)
{
	operator=(other);
}

InstSTEREO_PLASTIC_UCLA::~InstSTEREO_PLASTIC_UCLA()
{}

InstSTEREO_PLASTIC_UCLA &InstSTEREO_PLASTIC_UCLA::operator=(const InstSTEREO_PLASTIC_UCLA &other)
{
	if(this == &other)
		return *this;

	cerr << __FILE__ << ":" << __LINE__ << " InstrumentData ass operator not implemented!\n";

	return *this;
}

void InstSTEREO_PLASTIC_UCLA::loadObservationsVirtual(const hcDate &start, const hcDate &end)
{
	uint year_start	= start.year;
	uint year_end	= end.year;
	//observations.init(1024*1024);

	for(uint i=0; i<observationFiles.numElements; ++i)
	{
		bool breaker 	= false;
		string regexFN 	= ".*([0-9]{4})$";
		regex pattern(regexFN, std::regex_constants::icase);
		match_results<string::const_iterator> what;

		if(regex_search(observationFiles[i], what, pattern))
		{
			char *endC;
			uint year 	= strtol(what[1].str().data(), &endC, 10);

			if(year >= year_start && year <= year_end)
			{
				std::ifstream infile(observationFiles[i]);
				string line;

				while(std::getline(infile, line))
					if(line == "DATA:")
						break;

				while (std::getline(infile, line))
				{
					uint year 	= strtol(strParser(line, " ", 0).data(), &endC, 10);
					uint month 	= strtol(strParser(line, " ", 1).data(), &endC, 10);
					uint day 	= strtol(strParser(line, " ", 2).data(), &endC, 10);
					uint hour 	= strtol(strParser(line, " ", 3).data(), &endC, 10);
					uint minute	= strtol(strParser(line, " ", 4).data(), &endC, 10);
					uint second	= strtol(strParser(line, " ", 5).data(), &endC, 10);
					uint ms 	= strtol(strParser(line, " ", 6).data(), &endC, 10);

					hcDate date	= hcDate(year, month-1, day-1, hour, minute, second, HC_UTC, HC_GREGORIAN);

					if(date >= start)
					{
						if(date > end)
						{
							breaker = true;
							break;
						}
						ObsSTEREO_PLASTIC_UCLA *obs = new ObsSTEREO_PLASTIC_UCLA(line);
						observations.insertElement(*obs);
					}

					if(breaker)
						break;
				}
			}
		}
		if(breaker)
			break;
	}
}

void InstSTEREO_PLASTIC_UCLA::dump()
{
	cout << "InstSTEREO_PLASTIC_UCLA:\n";
	Instrument::dump();
}//*/

//------------------------------------------------------------------------------------------------------------
//------------------------------------------------------------------------------------------------------------
//
//                          InstSTEREO_PLASTIC_1min
//
//------------------------------------------------------------------------------------------------------------
//------------------------------------------------------------------------------------------------------------
//------------------------------------------------------------------------------------------------------------

InstSTEREO_PLASTIC_1min::InstSTEREO_PLASTIC_1min(const std::string &dataDirectory, hcSpacecraft *mount) :
	Instrument(				INST_STEREO_PLASTIC, 60.0, dataDirectory, mount),
	InstrumentSpeed(		INST_STEREO_PLASTIC, 60.0, dataDirectory, mount),
	InstrumentXuBorovsky(	INST_STEREO_PLASTIC, 60.0, dataDirectory, mount),
	InstrumentVelocity(		INST_STEREO_PLASTIC, 60.0, dataDirectory, mount)
{}

std::unique_ptr<Observation> InstSTEREO_PLASTIC_1min::newObservation() const
{
	return std::make_unique<ObsSTEREO_PLASTIC_1min>();
}

void InstSTEREO_PLASTIC_1min::loadObservationsVirtual(const hcDate &start, const hcDate &end)
{
	// the files whose name ends with a year of the period, each read until a record is after it - then no later file
	static const regex yearInName(".*([0-9]{4})$", std::regex_constants::icase);
	for(uint i=0; i<observationFiles.numElements; ++i)
	{
		smatch what;
		if(!regex_search(observationFiles[i], what, yearInName))
			continue;
		const long year = numberOf<int>(what[1].str());
		if(year < start.year || year > end.year)
			continue;

		std::ifstream in(observationFiles[i]);
		for(string line; std::getline(in, line);)
		{
			if(line.empty() || line[0] == '#')
				continue;
			const hcDate date = plasticDate(line);
			if(date < start)
				continue;
			if(date > end)
				return;
			observations.insertElement(*make_unique<ObsSTEREO_PLASTIC_1min>(line).release());	// the list owns it
		}
	}
}

void InstSTEREO_PLASTIC_1min::dump() const
{
	cout << "InstSTEREO_PLASTIC_1min:\n";
	InstrumentXuBorovsky::dump();		// through its parent: it skipped it
}

//------------------------------------------------------------------------------------------------------------
//------------------------------------------------------------------------------------------------------------
//
//                          InstSTEREO_MAG_1min
//
//------------------------------------------------------------------------------------------------------------
//------------------------------------------------------------------------------------------------------------
//------------------------------------------------------------------------------------------------------------

InstSTEREO_MAG_1min::InstSTEREO_MAG_1min(const std::string &dataDirectory, hcSpacecraft *mount) :
	Instrument(				INST_STEREO_MAG1MIN, 60.0, dataDirectory, mount),
	InstrumentMagnetometer(	INST_STEREO_MAG1MIN, 60.0, dataDirectory, mount)
{}

std::unique_ptr<Observation> InstSTEREO_MAG_1min::newObservation() const
{
	return std::make_unique<ObsSTEREO_MAG_1min>();
}

void InstSTEREO_MAG_1min::loadObservationsVirtual(const hcDate &start, const hcDate &end)
{
	// as PLASTIC's
	static const regex yearInName(".*([0-9]{4})$", std::regex_constants::icase);
	for(uint i=0; i<observationFiles.numElements; ++i)
	{
		smatch what;
		if(!regex_search(observationFiles[i], what, yearInName))
			continue;
		const long year = numberOf<int>(what[1].str());
		if(year < start.year || year > end.year)
			continue;

		std::ifstream in(observationFiles[i]);
		for(string line; std::getline(in, line);)
		{
			if(line.empty() || line[0] == '#')
				continue;
			hcDate date;
			if(!magDate(line, date))
			{
				// TODO ST6 (deferred: short-lines-and-bad-times.pdf): one bad time ends the whole load
				PRINTERR("'" + strParser(line, " ", 1) + "' is no time of day: the load ends here");
				return;
			}
			if(date < start)
				continue;
			if(date > end)
				return;
			observations.insertElement(*make_unique<ObsSTEREO_MAG_1min>(line).release());	// the list owns it
		}
	}
}

void InstSTEREO_MAG_1min::dump() const
{
	cout << "InstSTEREO_MAG_1min:\n";
	InstrumentMagnetometer::dump();		// through its parent: it skipped it
}

// parked (kept at the gate): the older MAG reader's instrument
/*
InstSTEREO_MAG_1min::InstSTEREO_MAG_1min(const string &directory, hcSpacecraft *spacecraft) :
	Instrument(				INST_STEREO_MAG1MIN, directory, spacecraft),
	InstrumentMagnetometer(	INST_STEREO_MAG1MIN, directory, spacecraft)
{}

InstSTEREO_MAG_1min::InstSTEREO_MAG_1min(const InstSTEREO_MAG_1min &other) :
	Instrument(other),
	InstrumentMagnetometer(other)
{
	operator=(other);
}

InstSTEREO_MAG_1min::~InstSTEREO_MAG_1min()
{}

InstSTEREO_MAG_1min &InstSTEREO_MAG_1min::operator=(const InstSTEREO_MAG_1min &other)
{
	if(this == &other)
		return *this;

	cerr << __FILE__ << ":" << __LINE__ << " InstrumentData ass operator not implemented!\n";

	return *this;
}

void InstSTEREO_MAG_1min::loadObservationsVirtual(const hcDate &start, const hcDate &end)
{
	uint year_start	= start.year;
	uint year_end	= end.year;

	for(uint i=0; i<observationFiles.numElements; ++i)
	{
		bool breaker 	= false;
		string regexFN 	= ".*([0-9]{4})$";
		regex pattern(regexFN, std::regex_constants::icase);
		match_results<string::const_iterator> what;

		if(regex_search(observationFiles[i], what, pattern))
		{
			char *endC;
			uint year 	= strtol(what[1].str().data(), &endC, 10);

			if(year >= year_start && year <= year_end)
			{
				std::ifstream infile(observationFiles[i]);
				string line;

				while(std::getline(infile, line))
					if(line == "DATA:")
						break;

				while (std::getline(infile, line))
				{
					uint year 	= strtol(strParser(line, " ", 0).data(), &endC, 10);
					uint month 	= strtol(strParser(line, " ", 1).data(), &endC, 10);
					uint day 	= strtol(strParser(line, " ", 2).data(), &endC, 10);
					uint hour 	= strtol(strParser(line, " ", 3).data(), &endC, 10);
					uint minute	= strtol(strParser(line, " ", 4).data(), &endC, 10);
					uint second	= strtol(strParser(line, " ", 5).data(), &endC, 10);
					uint ms 	= strtol(strParser(line, " ", 6).data(), &endC, 10);

					hcDate date	= hcDate(year, month-1, day-1, hour, minute, second, HC_UTC, HC_GREGORIAN);

					if(date >= start)
					{
						if(date > end)
						{
							breaker = true;
							break;
						}
						ObsSTEREO_MAG_1min *obs = new ObsSTEREO_MAG_1min(line);
						observations.insertElement(*obs);
					}

					if(breaker)
						break;
				}
			}
		}
		if(breaker)
			break;
	}
}

void InstSTEREO_MAG_1min::dump()
{
	cout << "InstSTEREO_MAG_1min:\n";
	Instrument::dump();
}//*/

//------------------------------------------------------------------------------------------------------------
//------------------------------------------------------------------------------------------------------------
//
//                          support
//
//------------------------------------------------------------------------------------------------------------
//------------------------------------------------------------------------------------------------------------
//------------------------------------------------------------------------------------------------------------

// parked (kept at the gate): unpacks CAU's PLASTIC archive into yearly files - it needs ObsSTEREO_PLASTIC_CAU, which
// no longer exists
/*
void unpackPlasticFiles(string sc)
{
	if(sc != "stereoa" && sc != "stereob")
	{
		cout << __FILE__ << ":" << __LINE__ << " sc string needs to be either 'stereoa' or 'stereob'\n";
		return;
	}

	stringstream directory, dirout;
	string idChar = (sc=="stereoa"?"A":"B");
	directory 	<< "../data/instruments/" << sc << "/plastic_cau/level0_ascii/" << idChar << "/";
	dirout 		<< "../data/instruments/" << sc << "/plastic_cau/unpacked";
	fs::directory_iterator end_iter, end_iter2;


	for(fs::directory_iterator dir_iter(directory.str()); dir_iter != end_iter; ++dir_iter)
	{
		string dirname = dir_iter->path().c_str();
		cout << "Working on directory " << dirname << "\n";fflush(stdout);

		regex pattern1("([0-9]{4})$", std::regex_constants::icase);
		match_results<string::const_iterator> what1, what2;

		if(regex_search(dirname, what1, pattern1))
		{
			stringstream pat;
			pat << "Apid325_reverse_moment_ST" << idChar << "_L1_PLA_([0-9]{4})([0-9]{2})([0-9]{2})_([0-9]{3})_V[0-9]{2}.bz2$";
			regex pattern2(pat.str(), std::regex_constants::icase);
			for(fs::directory_iterator dir_iter2(dirname); dir_iter2 != end_iter; ++dir_iter2)
			{
				string filename = dir_iter2->path().c_str();

				if(regex_search(filename, what2, pattern2))
				{
					//cout << "Working on file " << filename << "\n";fflush(stdout);
					char *endC;
					uint year 	= strtol(what2[1].str().data(), &endC, 10);
					uint month 	= strtol(what2[2].str().data(), &endC, 10);
					uint day 	= strtol(what2[3].str().data(), &endC, 10);
					uint doy 	= strtol(what2[4].str().data(), &endC, 10);

					stringstream outfilename;
					outfilename << std::setfill('0') << std::setw(2) << year <<std::setfill('0') << std::setw(2) << month <<std::setfill('0') << std::setw(2) << day << "_" <<std::setfill('0') << std::setw(3) << doy;
					//cout << "filename: " << outfilename.str() << "\n";
					stringstream command;
					command << "bunzip2 -c " << filename << "> " << dirout.str() << "/" << outfilename.str();
					std::system(command.str().c_str());
				}
			}
		}
	}

	directory.str("");
	directory << "../data/instruments/" << sc << "/plastic_cau/unpacked";
	dirout.str("");
	dirout << "../data/instruments/" << sc << "/plastic_cau";

	for(uint i=2008; i<2009; ++i)
	{
		hcSortedListStorage<ObsSTEREO_PLASTIC_CAU> obslist;
		stringstream fileout;
		fileout << dirout.str() << "/" << i;

		for(fs::directory_iterator dir_iter(directory.str()); dir_iter != end_iter; ++dir_iter)
		{
			string filename = dir_iter->path().c_str();
			cout << "Working on file " << filename << "\n";fflush(stdout);

			regex pattern("([0-9]{4})([0-9]{2})([0-9]{2})_([0-9]{3})$", std::regex_constants::icase);
			match_results<string::const_iterator> what;
			char *endC;

			if(regex_search(filename, what, pattern))
			{
				uint year 	= strtol(what[1].str().data(), &endC, 10);
				uint month 	= strtol(what[2].str().data(), &endC, 10);
				uint day 	= strtol(what[3].str().data(), &endC, 10);
				uint doy 	= strtol(what[4].str().data(), &endC, 10);

				if(year!=i)
					continue;

				std::ifstream infile(filename);
				string line;

				while (std::getline(infile, line))
				{
					char *endC;
					string entry0	= strParser(line, " \t", 0);

					if(!isdigit(line[0]))
						continue;

					uint yr 		= strtol(strParser(entry0,"-",0).data(), &endC, 10);
					//cout << "yr: " << yr << " line: " << line << "\n";

					if(year != yr)
						continue;

					ObsSTEREO_PLASTIC_CAU *obs = new ObsSTEREO_PLASTIC_CAU(line);
					obslist.insertElement(*obs);
				}
			}
		}

		std::ofstream outfile(fileout.str());
		for(uint i=0; i<obslist.numElements; ++i)
		{
			outfile << obslist[i].toString();
		}
	}
}//*/
