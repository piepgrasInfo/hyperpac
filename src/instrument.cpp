#include "src/instrument.h"
#include "engine/hcSpacecraft.h"	// Instrument::getPos asks its spacecraft
#include "src/magline.h"
#include "src/ellipticalGrid.h"

#include <filesystem>
#include <fstream>
#include <spawn.h>
#include <sys/wait.h>
#include <unistd.h>
#include <atomic>
#include <charconv>
#include <iomanip>
#include <memory>
#include <thread>
#include <vector>
#include <regex>
#include <sstream>
#include <iostream>

using namespace std;

namespace {

constexpr uint maxDirectoryLength = 1 << 16;	// a compilation's directory name longer than this is no compilation's

static_assert(sizeof(instrumentID) == sizeof(int), "a compilation stores the instrument's id in an int");

// the instrument's observation at a date, within one and a half sample periods, if it is of kind T
template<class T>
const T *observationOf(const Instrument &instrument, const hcDate &date)
{
	return dynamic_cast<const T *>(instrument.getObservation(date, instrument.samplePeriod*1.5));
}

// the number at the start of a text, 0 if there is none (as strtol and strtof gave)
template<class T>
T numberOf(const std::string &text)
{
	T value{};
	std::from_chars(text.data(), text.data() + text.size(), value);
	return value;
}

// when an image was taken: its date, and TIME-OBS from its header (hh:mm:ss.sss), which FITS gives in UTC; read as TT,
// the default, it named the files about a minute early (IN13)
hcDate observedAt(uint year, uint month, uint day, const std::string &timeObs)
{
	const uint hour		= numberOf<uint>(strParser(timeObs, ":", 0));
	const uint minute	= numberOf<uint>(strParser(timeObs, ":", 1));
	const uint second	= static_cast<uint>(numberOf<double>(strParser(timeObs, ":", 2)));
	return hcDate(year, month-1, day-1, hour, minute, second, HC_UTC);
}

/*!	\brief a dump's format, not the program's: cout's flags and fill as they were when it ends - every dump left cout
 * 	left-aligned (IN14, as IS2 and CR6)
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

}	// namespace

#ifdef GUI
namespace {

/*!	\brief what every pixel of a magnetic line-of-sight image needs: the canvas, the occulter, the view, the field
 *
 * 	The pointers are the drawing's arguments, not owned; the threads read it, each writing its own pixels.
 */
struct LOSview
{
	SphericalGrid *grid			= nullptr;	/*!< \brief the field										*/
	uint width					= 0;		/*!< \brief the canvas's width (pixels)					*/
	uint height					= 0;		/*!< \brief its height (pixels)							*/
	hcImageFITS *canvas			= nullptr;	/*!< \brief the map drawn									*/
	hcImageBool *occ			= nullptr;	/*!< \brief the occulter: true where it hides				*/
	hcFloat radiusAroundTarget	= 0.0;		/*!< \brief the planes' distance from the Sun's centre (m)	*/
	hcFloat sizeHor				= 0.0;		/*!< \brief the canvas's width in the near plane (m)		*/
	hcFloat sizeVert			= 0.0;		/*!< \brief its height (m)									*/
	hcCamera3D cam;							/*!< \brief the imager's view								*/
	Vec3D pos;								/*!< \brief the imager's position (m, HAE)					*/
};

void magneticLOSpixel(const LOSview &param, uint ind);

}	// namespace
#endif

//------------------------------------------------------------------------------------------------------------
//------------------------------------------------------------------------------------------------------------
//------------------------------------------------------------------------------------------------------------
//
//                          Observation
//
//------------------------------------------------------------------------------------------------------------
//------------------------------------------------------------------------------------------------------------
//------------------------------------------------------------------------------------------------------------

Observation::Observation(const hcDate &when, instrumentID which) :
	date(when),
	instrument(which)
{}

bool Observation::operator==(const Observation &other) const
{
	return date == other.date;
}

std::strong_ordering Observation::operator<=>(const Observation &other) const
{
	return date <=> other.date;
}

Observation *Observation::clone() const
{
	return new Observation(*this);			// the caller owns it
}

std::string Observation::toString() const
{
	stringstream retval;
	const string instr = getStringFromInstrumentID(instrument);
	retval << date.toString() << "\t" << instr;		// it computed the name and returned "" (IN8)
	return retval.str();
}

bool Observation::exportBinary(std::ofstream &stream) const
{
	bool retval = true;
	retval &= date.exportBinary(stream);
	stream.write(reinterpret_cast<const char*>(&instrument),sizeof(int));
	return retval;
}

bool Observation::importBinary(std::ifstream &stream, [[maybe_unused]] uint sizeofFloat)
{
	bool retval = true;
	retval &= date.importBinary(stream);
	stream.read(reinterpret_cast<char*>(&instrument),sizeof(int));
	return retval && stream.good();				// a record cut short is not read (IN5)
}

void Observation::dump() const
{
	const CoutFormat keep;
	cout << setw(24) << setfill(' ') << left << "Observation:"													<< "\n";
	cout << setw(24) << setfill(' ') << left << "Instrument:" 		<< getStringFromInstrumentID(instrument) 	<< "\n";
	cout << setw(24) << setfill(' ') << left << "Observation time:" << date.toSpiceString()						<< "\n";
}

//------------------------------------------------------------------------------------------------------------
//------------------------------------------------------------------------------------------------------------
//------------------------------------------------------------------------------------------------------------
//
//                          ObservationMagnetometer
//
//------------------------------------------------------------------------------------------------------------
//------------------------------------------------------------------------------------------------------------
//------------------------------------------------------------------------------------------------------------

ObservationMagnetometer::ObservationMagnetometer(const hcDate &when, instrumentID which) :
	Observation(when, which)
{}

ObservationMagnetometer &ObservationMagnetometer::operator+=(const Observation &other)
{
	const ObservationMagnetometer &oth	= dynamic_cast<const ObservationMagnetometer&>(other);	// the same kind: another throws
	const Vec3D zero						= Vec3D(0.0, 0.0, 0.0);
	B								= B == zero || oth.B == zero ? zero : Vec3D(B + oth.B);

	return *this;
}

ObservationMagnetometer &ObservationMagnetometer::operator /=(uint num)
{
	this->B	/= num;

	return *this;
}

ObservationMagnetometer *ObservationMagnetometer::clone() const
{
	return new ObservationMagnetometer(*this);			// the caller owns it
}

Vec3D ObservationMagnetometer::getB() const
{
	return B;
}

bool ObservationMagnetometer::exportBinary(std::ofstream &stream) const
{
	bool retval = true;
	retval &= Observation::exportBinary(stream);
	retval &= B.exportBinary(stream);
	return retval;
}

bool ObservationMagnetometer::importBinary(std::ifstream &stream, uint sizeofFloat)
{
	bool retval = true;
	retval &= Observation::importBinary(stream, sizeofFloat);
	retval &= B.importBinary(stream, sizeofFloat);
	return retval && stream.good();				// a record cut short is not read (IN5)
}

void ObservationMagnetometer::dump() const
{
	const CoutFormat keep;
	cout << setw(24) << setfill(' ') << left << "ObservationMagnetometer:"					<< "\n";
	Observation::dump();
	cout << setw(24) << setfill(' ') << left << "B:" << B[0] << "/" << B[1] << "/" << B[2] 	<< "\n";
}

//------------------------------------------------------------------------------------------------------------
//------------------------------------------------------------------------------------------------------------
//------------------------------------------------------------------------------------------------------------
//
//                          ObservationSpeed
//
//------------------------------------------------------------------------------------------------------------
//------------------------------------------------------------------------------------------------------------
//------------------------------------------------------------------------------------------------------------

ObservationSpeed::ObservationSpeed(const hcDate &when, instrumentID which) :
	Observation(when, which)
{}

ObservationSpeed &ObservationSpeed::operator+=(const Observation &other)
{
	const ObservationSpeed &oth	= dynamic_cast<const ObservationSpeed&>(other);	// the same kind: another throws

	speed					= speed == 0.0 || oth.speed == 0.0 ? 0.0 : speed + oth.speed;

	return *this;
}

ObservationSpeed &ObservationSpeed::operator /=(uint num)
{
	this->speed	/= num;

	return *this;
}

ObservationSpeed *ObservationSpeed::clone() const
{
	return new ObservationSpeed(*this);			// the caller owns it
}

hcFloat ObservationSpeed::getSpeed() const
{
	return speed;
}

bool ObservationSpeed::exportBinary(std::ofstream &stream) const
{
	bool retval = true;
	retval &= Observation::exportBinary(stream);
	stream.write(reinterpret_cast<const char*>(&speed), sizeof(hcFloat));
	return retval;
}

bool ObservationSpeed::importBinary(std::ifstream &stream, uint sizeofFloat)
{
	bool retval = true;
	if(sizeofFloat != sizeof(hcFloat))
	{
		PRINTERR("records of " + to_string(sizeofFloat) + "-byte floats cannot be read into " + to_string(sizeof(hcFloat)) + "-byte ones");
		return false;
	}

	retval &= Observation::importBinary(stream, sizeofFloat);
	stream.read(reinterpret_cast<char*>(&speed), sizeof(hcFloat));
	return retval && stream.good();				// a record cut short is not read (IN5)
}

void ObservationSpeed::dump() const
{
	const CoutFormat keep;
	cout << setw(24) << setfill(' ') << left << "ObservationSpeed:"	<< "\n";
	Observation::dump();
	cout << setw(24) << setfill(' ') << left << "speed:" << speed 	<< "\n";
}

//------------------------------------------------------------------------------------------------------------
//------------------------------------------------------------------------------------------------------------
//------------------------------------------------------------------------------------------------------------
//
//                          ObservationXuBorovsky
//
//------------------------------------------------------------------------------------------------------------
//------------------------------------------------------------------------------------------------------------
//------------------------------------------------------------------------------------------------------------

ObservationXuBorovsky::ObservationXuBorovsky(const hcDate &when, instrumentID which) :
	Observation(		when, which),
	ObservationSpeed(	when, which)
{}

ObservationXuBorovsky &ObservationXuBorovsky::operator+=(const Observation &other)
{
	const ObservationXuBorovsky &oth	= dynamic_cast<const ObservationXuBorovsky&>(other);	// the same kind: another throws

	ObservationSpeed::operator +=(other);
	densProton	= densProton == 0.0 || oth.densProton == 0.0 ? 0.0 : densProton + oth.densProton;
	tempProton	= tempProton == 0.0 || oth.tempProton == 0.0 ? 0.0 : tempProton + oth.tempProton;

	return *this;
}

ObservationXuBorovsky &ObservationXuBorovsky::operator /=(uint num)
{
	ObservationSpeed::operator /=(num);
	densProton	/= num;
	tempProton	/= num;

	return *this;
}

ObservationXuBorovsky *ObservationXuBorovsky::clone() const
{
	return new ObservationXuBorovsky(*this);			// the caller owns it
}

hcFloat ObservationXuBorovsky::getDensity() const
{
	return densProton;
}

hcFloat ObservationXuBorovsky::getTemperature() const
{
	return tempProton;
}

bool ObservationXuBorovsky::exportBinary(std::ofstream &stream) const
{
	bool retval = true;
	retval &= ObservationSpeed::exportBinary(stream);
	stream.write(reinterpret_cast<const char*>(&densProton), sizeof(hcFloat));
	stream.write(reinterpret_cast<const char*>(&tempProton), sizeof(hcFloat));
	return retval;
}

bool ObservationXuBorovsky::importBinary(std::ifstream &stream, uint sizeofFloat)
{
	bool retval = true;
	if(sizeofFloat != sizeof(hcFloat))
	{
		PRINTERR("records of " + to_string(sizeofFloat) + "-byte floats cannot be read into " + to_string(sizeof(hcFloat)) + "-byte ones");
		return false;
	}

	retval &= ObservationSpeed::importBinary(stream, sizeofFloat);
	stream.read(reinterpret_cast<char*>(&densProton), sizeof(hcFloat));
	stream.read(reinterpret_cast<char*>(&tempProton), sizeof(hcFloat));
	return retval && stream.good();				// a record cut short is not read (IN5)
}

void ObservationXuBorovsky::dump() const
{
	const CoutFormat keep;
	cout << setw(24) << setfill(' ') << left << "ObservationXuBorovsky:" 		<< "\n";
	ObservationSpeed::dump();
	cout << setw(24) << setfill(' ') << left << "density:" 		<< densProton 	<< "\n";
	cout << setw(24) << setfill(' ') << left << "temperature:" 	<< tempProton 	<< "\n";
}

//------------------------------------------------------------------------------------------------------------
//------------------------------------------------------------------------------------------------------------
//------------------------------------------------------------------------------------------------------------
//
//                          ObservationVelocity
//
//------------------------------------------------------------------------------------------------------------
//------------------------------------------------------------------------------------------------------------
//------------------------------------------------------------------------------------------------------------

ObservationVelocity::ObservationVelocity(const hcDate &when, instrumentID which) :
	Observation(		when, which),
	ObservationSpeed(	when, which)
{}

ObservationVelocity &ObservationVelocity::operator+=(const Observation &other)
{
	const ObservationVelocity &oth	= dynamic_cast<const ObservationVelocity&>(other);	// the same kind: another throws
	const Vec3D zero					= Vec3D(0.0, 0.0, 0.0);

	ObservationSpeed::operator+=(other);
	velocity					= velocity == zero	|| oth.velocity == zero	? zero : Vec3D(velocity + oth.velocity);

	return *this;
}

ObservationVelocity &ObservationVelocity::operator /=(uint num)
{
	ObservationSpeed::operator /=(num);
	this->velocity	/= num;

	return *this;
}

ObservationVelocity *ObservationVelocity::clone() const
{
	return new ObservationVelocity(*this);			// the caller owns it
}

Vec3D ObservationVelocity::getVelocity() const
{
	return velocity;
}

hcFloat ObservationVelocity::getSpeed() const
{
	const Vec3D vel = getVelocity();	// velocity in m/s
	return vel.length();
}

bool ObservationVelocity::exportBinary(std::ofstream &stream) const
{
	bool retval = true;
	retval &= ObservationSpeed::exportBinary(stream);
	retval &= velocity.exportBinary(stream);
	return retval;
}

bool ObservationVelocity::importBinary(std::ifstream &stream, uint sizeofFloat)
{
	bool retval = true;
	if(sizeofFloat != sizeof(hcFloat))
	{
		PRINTERR("records of " + to_string(sizeofFloat) + "-byte floats cannot be read into " + to_string(sizeof(hcFloat)) + "-byte ones");
		return false;
	}

	retval &= ObservationSpeed::importBinary(stream, sizeofFloat);
	retval &= velocity.importBinary(stream, sizeofFloat);
	return retval && stream.good();				// it returned true, whatever was read (IN5)
}

void ObservationVelocity::dump() const
{
	const CoutFormat keep;
	cout << setw(24) << setfill(' ') << left << "ObservationVelocity:"												<< "\n";
	ObservationSpeed::dump();
	cout << setw(24) << setfill(' ') << left << "vel:" << velocity[0] << "/" << velocity[1] << "/" << velocity[2] 	<< "\n";
}

//------------------------------------------------------------------------------------------------------------
//------------------------------------------------------------------------------------------------------------
//------------------------------------------------------------------------------------------------------------
//
//                          ObservationImage
//
//------------------------------------------------------------------------------------------------------------
//------------------------------------------------------------------------------------------------------------
//------------------------------------------------------------------------------------------------------------


ObservationImage::ObservationImage(const hcDate &when, instrumentID which, std::string file) :
	Observation(when, which),
	filename(std::move(file))
{}

ObservationImage::ObservationImage(const std::string &line)
{
	// three fields - date, file, instrument: strParser gives "\n" past the last field, never "", so the length test
	// let every line through (IN9)
	if(numTabEntries(line, "\t") < 3)
	{
		PRINTERR("line '" + line + "' is no image observation (date, file, instrument)");
		return;
	}

	const string dateStr 	= strParser(line, "\t", 0);
	const string file	= strParser(line, "\t", 1);
	const string instr	= strParser(line, "\t", 2);
	instrument		= getInstrumentIDfromString(instr);
	date.setFromTimeStamp(dateStr);
	filename		= file;
}

ObservationImage *ObservationImage::clone() const
{
	return new ObservationImage(*this);			// the caller owns it
}

std::string ObservationImage::toString() const
{
	stringstream retval;
	const string instr = getStringFromInstrumentID(instrument);
	retval << date.toString() << "\t" << filename << "\t" << instr;
	return retval.str();
}

void ObservationImage::dump() const
{
	cout << "ImageObs: Instrument: " << getStringFromInstrumentID(instrument) << "\n";
	cout << "Observation time: " << date.toString() << "\n";
	cout << "Filename: '" << filename << "'\n";
}


//------------------------------------------------------------------------------------------------------------
//------------------------------------------------------------------------------------------------------------
//------------------------------------------------------------------------------------------------------------
//
//                          Instrument
//
//------------------------------------------------------------------------------------------------------------
//------------------------------------------------------------------------------------------------------------
//------------------------------------------------------------------------------------------------------------

Instrument::Instrument(instrumentID which, hcFloat period, const std::string &dataDirectory, hcSpacecraft *mount) :
	id(which),
	samplePeriod(period),
	directory(dataDirectory),
	spacecraft(mount)
{
	listFiles();
}

Instrument::Instrument(const Instrument &other) :
	id(other.id),
	samplePeriod(other.samplePeriod),
	observationFiles(other.observationFiles),
	directory(other.directory),
	spacecraft(other.spacecraft)
{
	// a copy, not a new look at the directory: it scanned the directory again and copied no observation (IN7)
	for(uint i=0; i<other.observations.numElements; ++i)
		observations.insertElement(*other.observations.elements[i]->clone());	// of their kind, the list's
}

Instrument &Instrument::operator=(const Instrument &other)
{
	if(this == &other)
		return *this;

	id					= other.id;
	samplePeriod		= other.samplePeriod;
	directory			= other.directory;
	spacecraft			= other.spacecraft;
	observationFiles	= other.observationFiles;
	observations.clear();
	for(uint i=0; i<other.observations.numElements; ++i)
		observations.insertElement(*other.observations.elements[i]->clone());	// of their kind, the list's

	return *this;
}

void Instrument::init(instrumentID which, hcFloat period, const std::string &dataDirectory, hcSpacecraft *mount)
{
	// what it is, with or without a mount: it returned before setting anything without one (IN1)
	id				= which;
	samplePeriod	= period;
	directory		= dataDirectory;
	spacecraft		= mount;
	listFiles();
}

void Instrument::listFiles()
{
	observationFiles.init(1024);

	if(directory.empty())
		return;

	if(!directoryExists(directory))
	{
		PRINTERR("directory '" + directory + "' does not exist");
		return;
	}

	static const regex info(".*info$", std::regex_constants::icase);
	static const regex config(".*config$", std::regex_constants::icase);
	const std::filesystem::directory_iterator end_iter;

	for(std::filesystem::directory_iterator dir_iter(directory); dir_iter != end_iter; ++dir_iter)
	{
		const string filename = dir_iter->path().string();

		// exclude directories and info/config files
		if(std::filesystem::is_directory(filename) || regex_search(filename, info) || regex_search(filename, config))
			continue;

		observationFiles.insertElement(*make_unique<string>(filename).release());	// the list owns it
	}
}

Vec3D Instrument::getPos(const hcDate &date) const
{
	if(spacecraft == nullptr)
	{
		PRINTERR("instrument " + getStringFromInstrumentID(id) + " has no spacecraft: no position");
		return Vec3D(0.0, 0.0, 0.0);
	}
	return spacecraft->getPos(date);
}

std::unique_ptr<Observation> Instrument::newObservation() const
{
	return nullptr;
}

bool Instrument::loadObservations(const hcDate &start, const hcDate &end)
{
	bool retval = true;
	observations.init(1024*1024);
	stringstream filename;
	filename.precision(2);
	filename << fixed;
	filename << directory << "/compilations/" << start.toString() << "_to_" << end.toString() << "_cad" << samplePeriod;

	// a compilation that cannot be read - of shorter records, written before a record kept its own fields - is made
	// again from the data: loading took nothing (UL2)
	if(doesFileExist(filename.str()) && importBinary(filename.str(), spacecraft))
		PRINTMSG(2, "compilation " + filename.str() + " read");
	else
	{
		PRINTMSG(2, "compilation " + filename.str() + " made from the data");
		loadObservationsVirtual(start, end);
		retval &= exportBinary(filename.str());
	}

	retval 	&= observations.numElements > 0;			// it said false when it had loaded (IN3)
	return retval;
}

Observation *Instrument::getObservation(const hcDate &date, hcFloat withinSeconds) const
{
	constexpr hcFloat sixHours	= 6 * 3600.0;
	const hcFloat within		= withinSeconds == 0.0 ? sixHours : withinSeconds;
	const uint numElements	= observations.numElements;

	if(numElements == 0 || observations[0].date > date)
		return nullptr;

	// the last observation not after the date: the search gave the one before at a sample's own time, and nothing
	// after the last sample (IN2)
	uint l = 0;
	uint h = numElements;
	while(h - l > 1)
	{
		const uint m = l + (h - l)/2;
		if(observations[m].date <= date)	l = m;
		else								h = m;
	}

	Observation &obs	= observations[l];

	if(fabs(static_cast<double>((obs.date - date) / hcDate::facSec)) > within)	// ignore data older than within seconds
		return nullptr;

	return &obs;
}

// parked: the mean sample period, data gaps skipped - nothing asks for it
/*
hcFloat Instrument::getSamplePeriod()
{
	hcFloat retval	= 0.0;
	for(uint i=1; i<observations.numElements; ++i)
	{
		Observation &obs_l	= observations[i-1];
		Observation &obs_h	= observations[i];
		hcFloat diff		= (obs_h.date - obs_l.date)/hcDate::facSec;

		if(i==1)
			retval = diff;
		else
		{
			if(diff < 2*retval)						// try to exclude data gaps
				retval = (retval * (i-1) + diff)/i;
		}
	}

	return retval;
}//*/

bool Instrument::exportBinary(const std::string &filename) const
{
	if(observations.numElements == 0)
	{
		PRINTERR("no observations to export");
		return false;
	}

	if(!createFolderStructureTo(filename))
	{
		PRINTERR("the directories to '" + filename + "' cannot be made");
		return false;
	}

	std::ofstream stream(filename, std::ios::out | std::ios::binary);

	uint sizeofFloat	= sizeof(hcFloat);
	uint len			= static_cast<uint>(directory.length());
	uint numEl			= observations.numElements;

	stream.write(reinterpret_cast<const char*>(&sizeofFloat),		sizeof(uint));
	stream.write(reinterpret_cast<const char*>(&id),				sizeof(int));
	stream.write(reinterpret_cast<const char*>(&samplePeriod),	sizeof(hcFloat));
	stream.write(reinterpret_cast<const char*>(&len),				sizeof(uint));
	stream.write(directory.data(),							len);	// the name itself: a char[1000] over-read a longer one (IN4)
	stream.write(reinterpret_cast<const char*>(&numEl),			sizeof(uint));

	bool retval = true;
	for(uint i=0; i<numEl; ++i)
		retval &= observations[i].exportBinary(stream);

	stream.close();

	return retval;
}

bool Instrument::importBinary(const std::string &filename, hcSpacecraft *mount)
{
	std::ifstream stream(filename, std::ios::in | std::ios::binary);
	if(stream.fail())
	{
		PRINTERR("'" + filename + "' cannot be opened");
		return false;
	}

	// the header and the records first, checked, then the instrument changed - the list was sized before the id
	// was checked, the name read into a char[1000], the stream never asked (IN4)
	uint sizeofFloat = 0, len = 0, numEl = 0;
	instrumentID fileID		= INST_NONE;
	hcFloat filePeriod		= 0.0;
	stream.read(reinterpret_cast<char*>(&sizeofFloat),	sizeof(uint));
	stream.read(reinterpret_cast<char*>(&fileID),		sizeof(int));
	stream.read(reinterpret_cast<char*>(&filePeriod),	sizeof(hcFloat));
	stream.read(reinterpret_cast<char*>(&len),			sizeof(uint));

	if(!stream.good() || sizeofFloat != sizeof(hcFloat) || len > maxDirectoryLength)
	{
		PRINTERR("'" + filename + "' is no compilation of this program's floats");
		return false;
	}

	string dir(len, '\0');
	stream.read(dir.data(), len);
	stream.read(reinterpret_cast<char*>(&numEl), sizeof(uint));

	// this instrument's own compilation, its records of the kind it makes: the base made every kind by the file's
	// id, and so included the derived instruments' headers
	if(!stream.good() || fileID != id || newObservation() == nullptr)
	{
		PRINTERR("'" + filename + "' is no compilation of instrument " + getStringFromInstrumentID(id));
		return false;
	}

	hcSortedListStorage<Observation> read;
	for(uint i=0; i<numEl; ++i)
	{
		std::unique_ptr<Observation> obs = newObservation();
		if(!obs->importBinary(stream, sizeofFloat))
		{
			PRINTERR("'" + filename + "' ends before its " + to_string(numEl) + " records");
			return false;
		}
		read.insertElement(*obs.release());		// the list owns it
	}

	init(id, filePeriod, dir, mount);
	observations = std::move(read);
	return true;
}

bool Instrument::resample(hcFloat period)
{
	if(period < samplePeriod)
	{
		PRINTERR("the new sample period (" + to_string(period) + " s) is shorter than the old (" + to_string(samplePeriod) + " s)");
		return false;
	}

	if(observations.numElements == 0)
	{
		PRINTERR("no observations to resample");
		return false;
	}

	const hcDate start 	= observations[0].date;
	const hcDate end		= observations[observations.numElements-1].date;

	bool retval = true;
	stringstream filename;
	filename.precision(2);
	filename << fixed;
	filename << directory << "/compilations/" << start.toString() << "_to_" << end.toString() << "_cad" << period;

	if(doesFileExist(filename.str()) && importBinary(filename.str(), spacecraft))		// else made again (UL2)
	{
		PRINTMSG(2, "resampled compilation " + filename.str() + " read");
		return true;
	}

	PRINTMSG(2, "resampled compilation " + filename.str() + " made from the observations");

	const uint numObs				= observations.numElements;
	uint i					= 0;

	hcDate sampleStartTime, sampleEndTime;

	hcSortedListStorage<Observation> newList;		// the bins: the instrument's list when done

	while(i < numObs)
	{
		sampleStartTime 	= observations[i].date;
		sampleEndTime		= sampleStartTime + static_cast<int128>(period*hcDate::facSec);

		uint num			= 1;
		std::unique_ptr<Observation> obs(observations[i].clone());

		while(++i<numObs && observations[i].date < sampleEndTime)
		{
			*obs 			+= observations[i];
			++num;
		}

		obs->date	= sampleStartTime;	// a bin is dated by its first sample (parked: by its middle)
		*obs 		/= num;
		newList.insertElement(*obs.release());		// the list owns it
	}

	// the bins become the list: they went into a list of 2^20 entries by index, past its end beyond that (IN6)
	observations 				= std::move(newList);
	samplePeriod		 		= period;

	retval &= exportBinary(filename.str());

	return retval;
}

void Instrument::dump() const
{
	const CoutFormat keep;
	cout << setw(24) << setfill(' ') << left << "Instrument:" 		<< getStringFromInstrumentID(id) 				<< "\n";
	cout << setw(24) << setfill(' ') << left <<  "Directory:" 		<< directory 									<< "\n";
	cout << setw(24) << setfill(' ') << left <<  "# obs:" 			<< observations.numElements 					<< "\n";
	cout << setw(24) << setfill(' ') << left <<  "samplePeriod:"	<< samplePeriod 								<< "\n";
}

//------------------------------------------------------------------------------------------------------------
//------------------------------------------------------------------------------------------------------------
//------------------------------------------------------------------------------------------------------------
//
//                          InstrumentMagnetometer
//
//------------------------------------------------------------------------------------------------------------
//------------------------------------------------------------------------------------------------------------
//------------------------------------------------------------------------------------------------------------

InstrumentMagnetometer::InstrumentMagnetometer(instrumentID which, hcFloat period, const std::string &dataDirectory, hcSpacecraft *mount) :
	Instrument(which, period, dataDirectory, mount)
{}

Vec3D InstrumentMagnetometer::getB(const hcDate &date) const
{
	const auto *obs = observationOf<ObservationMagnetometer>(*this, date);
	return obs != nullptr ? obs->getB() : Vec3D(0.0, 0.0, 0.0);
}

void InstrumentMagnetometer::dump() const
{
	const CoutFormat keep;
	cout << setw(24) << setfill(' ') << left << "InstrumentMagnetometer:\n";
	Instrument::dump();
}

//------------------------------------------------------------------------------------------------------------
//------------------------------------------------------------------------------------------------------------
//------------------------------------------------------------------------------------------------------------
//
//                          InstrumentSpeed
//
//------------------------------------------------------------------------------------------------------------
//------------------------------------------------------------------------------------------------------------
//------------------------------------------------------------------------------------------------------------

InstrumentSpeed::InstrumentSpeed(instrumentID which, hcFloat period, const std::string &dataDirectory, hcSpacecraft *mount) :
	Instrument(which, period, dataDirectory, mount)
{}

hcFloat InstrumentSpeed::getSpeed(const hcDate &date) const
{
	const auto *obs = observationOf<ObservationSpeed>(*this, date);
	return obs != nullptr ? obs->getSpeed() : 0.0;
}

void InstrumentSpeed::dump() const
{
	const CoutFormat keep;
	cout << setw(24) << setfill(' ') << left << "InstrumentSpeed:\n";
	Instrument::dump();
}

//------------------------------------------------------------------------------------------------------------
//------------------------------------------------------------------------------------------------------------
//------------------------------------------------------------------------------------------------------------
//
//                          InstrumentVelocity
//
//------------------------------------------------------------------------------------------------------------
//------------------------------------------------------------------------------------------------------------
//------------------------------------------------------------------------------------------------------------

InstrumentVelocity::InstrumentVelocity(instrumentID which, hcFloat period, const std::string &dataDirectory, hcSpacecraft *mount) :
	Instrument(		which, period, dataDirectory, mount),
	InstrumentSpeed(which, period, dataDirectory, mount)
{}

hcFloat InstrumentVelocity::getSpeed(const hcDate &date) const
{
	const auto *obs = observationOf<ObservationVelocity>(*this, date);
	return obs != nullptr ? obs->getSpeed() : 0.0;
}

Vec3D InstrumentVelocity::getVelocity(const hcDate &date) const
{
	const auto *obs = observationOf<ObservationVelocity>(*this, date);
	return obs != nullptr ? obs->getVelocity() : Vec3D(0.0, 0.0, 0.0);
}

void InstrumentVelocity::dump() const
{
	const CoutFormat keep;
	cout << setw(24) << setfill(' ') << left << "InstrumentVelocity:\n";
	InstrumentSpeed::dump();
}


//------------------------------------------------------------------------------------------------------------
//------------------------------------------------------------------------------------------------------------
//------------------------------------------------------------------------------------------------------------
//
//                          InstrumentXuBorovsky
//
//------------------------------------------------------------------------------------------------------------
//------------------------------------------------------------------------------------------------------------
//------------------------------------------------------------------------------------------------------------

InstrumentXuBorovsky::InstrumentXuBorovsky(instrumentID which, hcFloat period, const std::string &dataDirectory, hcSpacecraft *mount) :
	Instrument(		which, period, dataDirectory, mount),
	InstrumentSpeed(which, period, dataDirectory, mount)
{}

hcFloat InstrumentXuBorovsky::getDensity(const hcDate &date) const
{
	const auto *obs = observationOf<ObservationXuBorovsky>(*this, date);
	return obs != nullptr ? obs->getDensity() : 0.0;
}

hcFloat InstrumentXuBorovsky::getTemperature(const hcDate &date) const
{
	const auto *obs = observationOf<ObservationXuBorovsky>(*this, date);
	return obs != nullptr ? obs->getTemperature() : 0.0;
}

void InstrumentXuBorovsky::dump() const
{
	const CoutFormat keep;
	cout << setw(24) << setfill(' ') << left << "InstrumentXuBorovsky:\n";
	InstrumentSpeed::dump();
}

//------------------------------------------------------------------------------------------------------------
//------------------------------------------------------------------------------------------------------------
//------------------------------------------------------------------------------------------------------------
//
//                          Imager
//
//------------------------------------------------------------------------------------------------------------
//------------------------------------------------------------------------------------------------------------
//------------------------------------------------------------------------------------------------------------
#ifdef GUI
Imager::Imager(hcFloat fieldOfView, const std::string &configFN, hcSpacecraft *mount) :
	fov(fieldOfView)
{
	readConfig(configFN, mount);
}

void Imager::init(hcFloat fieldOfView, const std::string &configFN, hcSpacecraft *mount)
{
	fov		= fieldOfView;
	target	= Vec3D(0.0f, 0.0f, 0.0f);
	readConfig(configFN, mount);
}

void Imager::readConfig(const std::string &configFN, hcSpacecraft *mount)
{
	if(!std::filesystem::is_regular_file(std::filesystem::path(configFN)))
	{
		PRINTERR("config file '" + configFN + "' does not exist");
		return;
	}

	// the images the config lists, skipping a line that is none (it became an image of 1977 without a file);
	// the directory the config's (it was "Imager::init TODO") (IN9)
	bool first = true;
	std::ifstream config(configFN);
	for (string line; getline(config, line);)
	{
		auto image = std::make_unique<ObservationImage>(line);
		if(image->filename.empty())
			continue;									// reported by the line's constructor

		if(first)
		{
			Instrument::init(image->instrument, 0.0, std::filesystem::path(configFN).parent_path().string(), mount);
			first = false;
		}
		observations.insertElement(*image.release());	// the list owns it
	}
}

bool Imager::renameObservations(const std::string &inDir, const std::string &outDir, const std::string &regexFN, const std::string &prefix)
{
	if(!std::filesystem::is_directory(std::filesystem::path(inDir)) || !std::filesystem::is_directory(std::filesystem::path(outDir)))
	{		// it checked inDir twice: a missing outDir threw from the copy (IN11)
		PRINTERR("inDir (" + inDir + ") or outDir (" + outDir + ") does not exist");
		return false;
	}

	const regex pattern(regexFN, std::regex_constants::icase);
	static const regex patternID(".*[0-9]{4}[0-9]{2}[0-9]{2}_([0-9]*).fits", std::regex_constants::icase);	// LASCO C1/C2/C3 only
	hcImageFITS img;
	const std::filesystem::directory_iterator end_iter;

	for (std::filesystem::directory_iterator dir_iter(inDir); dir_iter != end_iter; ++dir_iter)
	{
		const string filename = dir_iter->path().string();
		smatch what;

		if(regex_search(filename, what, pattern))
		{
			const uint year 	= numberOf<uint>(what[1]);
			const uint month 	= numberOf<uint>(what[2]);
			const uint day  	= numberOf<uint>(what[3]);

			if(img.load(filename))
			{
				string timeStr;
				smatch what2;
				string origID;

				if(regex_search(filename, what2, patternID))
					origID =  what2[1].str();

				if(img.readKeyString("TIME-OBS", timeStr))
				{
					const hcDate date = observedAt(year, month, day, timeStr);
					stringstream toFN;
					toFN << outDir << "/" << prefix << "_" << date.toString() << (origID.empty() ? "" : "_") << origID << ".fits";
					const std::filesystem::path from(filename);
					const std::filesystem::path to(toFN.str());
					std::error_code failed;
					std::filesystem::copy_file(from, to, std::filesystem::copy_options::overwrite_existing, failed);
					if(failed)
					{
						PRINTERR("'" + filename + "' not copied to '" + toFN.str() + "': " + failed.message());
						return false;
					}
				}
			}

		}
	}

	return true;
}

bool Imager::createConfigFile(const std::string &inDir, instrumentID id)
{
	if(!std::filesystem::is_directory(std::filesystem::path(inDir)))
	{
		PRINTERR("inDir (" + inDir + ") does not exist");
		return false;
	}

	static const regex pattern(".*([0-9]{4}-[0-9]{2}-[0-9]{2}T[0-9]{2}[0-9]{2}[0-9]{2}Z).*", std::regex_constants::icase);
	const std::filesystem::directory_iterator end_iter;
	hcSortedListStorage<ObservationImage> obs;

	for (std::filesystem::directory_iterator dir_iter(inDir); dir_iter != end_iter; ++dir_iter)
	{
		const string filename = dir_iter->path().string();
		smatch what;

		if(regex_search(filename, what, pattern))
		{
			hcDate date;
			date.setFromTimeStamp(what[1].str());
			obs.insertElement(*make_unique<ObservationImage>(date, id, filename).release());	// the list owns it
		}
	}

	if(obs.numElements==0)
	{
		PRINTERR("directory '" + inDir + "' holds no time-stamped observations");
		return false;
	}

	std::ofstream config(inDir + "/config");

	for(uint i=0; i<obs.numElements; ++i)
		config << obs.elements[i]->toString() << "\n";

	return true;
}

ObservationImage *Imager::getObservation(const hcDate &date, uint withinSeconds) const
{
	// the nearest within the window: it gave the first, and withinSeconds+1 wrapped at UINT_MAX (IN9)
	ObservationImage *retval	= nullptr;
	double minDist				= static_cast<double>(withinSeconds);

	for(uint i=0; i<observations.numElements; ++i)
	{
		const double dist = fabs(static_cast<double>((observations.elements[i]->date - date) / hcDate::facSec));
		if(dist <= minDist)
		{
			minDist	= dist;
			retval	= static_cast<ObservationImage*>(observations.elements[i]);
		}
	}

	return retval;
}

hcCamera3D Imager::getView(const hcDate &date, hcFloat radiusAroundTarget)
{
	const uint within			= 86400;								// TODO: let the user decide, how far off the image is allowed to be
	const Vec3D pos			= getPos(date);
	const hcFloat distTarg	= (Vec3D(0.0, 0.0, 0.0) - pos).length();
	const hcFloat d			= (distTarg - radiusAroundTarget) * tan(fov/2.0);
	const hcFloat near		=  distTarg - radiusAroundTarget;
	const hcFloat far			=  distTarg + radiusAroundTarget;
	hcFloat ratio		= 1.0;
	hcFloat dv			= 1.0;
	hcFloat dh			= 1.0;

	ObservationImage	 *obs	= getObservation(date, within);

	if(obs == nullptr)
		PRINTERR("no observation at " + date.toString() + " within " + to_string(within) + " s: the target's standard view");
	else
	{
		const hcImageFITS obsImg(obs->filename.data());
		ratio 			= obsImg.width == obsImg.height ? 1.0 : static_cast<hcFloat>(obsImg.width)/obsImg.height;
		dv				= ratio > 1.0 ? d/ratio 	: d;
		dh				= ratio > 1.0 ? d			: d*ratio;
	}

	const hcPerspectiveProjection3D proj(static_cast<float>(near), static_cast<float>(far), static_cast<float>(-dh),
										 static_cast<float>(dh), static_cast<float>(-dv), static_cast<float>(dv));
	view				= hcCamera3D(proj, pos);
	view.lookat(Vec3D(0.0f, 0.0f, 0.0f));
	return view;
}

void Imager::getBaseVectors(Vec3D &lookDir, Vec3D &up, Vec3D &right, const hcDate &date, hcFloat radiusAroundTarget)
{
	const hcCamera3D cam	= getView(date, radiusAroundTarget);
	const Vec3D pos		= getPos(date);

	lookDir = target - pos;		lookDir.normalize();
	up		= cam.up; 			up.normalize();
	right	= lookDir.cp(up); 	right.normalize();
}

// parked: the view's target - the Sun's centre, which getBaseVectors() reads directly
//Vec3D Imager::getTarget(const hcDate &date)
//{
//	return target;
//}

bool Imager::drawMagneticLOS(hcImageFITS &canvas, hcImageBool &occ, hcFloat sizeHor, hcFloat sizeVert,
		const hcDate &date, hcFloat radiusAroundTarget, SphericalGrid &grid)
{
	const uint width 								= canvas.width;
	const uint height 							= canvas.height;

	const hcCamera3D cam							= getView(date, radiusAroundTarget);
	const Vec3D pos								= getPos(date);

	Vec3D lookDir 							= Vec3D(0.0, 0.0, 0.0) - pos;	lookDir.normalize();
	Vec3D up								= cam.up; 						up.normalize();
	Vec3D right								= lookDir.cp(up); 				right.normalize();

	const hcPerspectiveProjection3D &projImager	= cam.projection;

	const hcFloat distCam							= (Vec3D(0.0, 0.0, 0.0) - pos).length();
	const hcFloat near							= distCam - radiusAroundTarget;
	const hcFloat far								= distCam + radiusAroundTarget;
	const hcFloat tfX								= sizeHor	/ (width -1);
	const hcFloat tfY								= sizeVert	/ (height-1);

	const hcPlane3D nearPlane(pos + near*lookDir, pos + near*lookDir + sizeVert/2.0*up, pos + near*lookDir + sizeHor/2.0*right);
	const hcPlane3D farPlane( pos + far *lookDir, pos + far *lookDir + sizeVert/2.0*up, pos + far *lookDir + sizeHor/2.0*right);

	const uint numPoints							= 100;

	for(uint x=0; x<width; ++x)
		for(uint y=0; y<height; ++y)
		{
			const hcFloat posX	= x*tfX-sizeHor /2.0;
			const hcFloat posY	= y*tfY-sizeVert/2.0;
			const hcFloat posZ	= near;
			const Vec3D posPix	= pos + posZ*lookDir + posX*right + posY*up;	// in world coordinates

			const hcLine3D dir(pos, posPix);
			uint resN = 0;
			const Vec3D nearIntersect	= dir.intersectsPlane3D(nearPlane, resN);
			const Vec3D farIntersect	= dir.intersectsPlane3D(farPlane,  resN);

			Vec3D dirVec	= farIntersect-nearIntersect;
			const hcFloat dist	= dirVec.length();
			dirVec.normalize();

			hcFloat pixVal	= 0.0;
			const hcFloat step	= dist / (numPoints-1);

			for(uint i=0; i<numPoints; ++i)
			{
				const Vec3D point		= nearIntersect + i * step * dirVec;
				const hcFloat helioDist	= point.length();						// from the Sun's centre
				const Vec4D posHom		= Vec4D(point[0], point[1], point[2], 1.0);
				Vec4D projC2		= projImager * cam * posHom;
				projC2				/= projC2[3];

				if(helioDist > grid.upperR || helioDist < grid.lowerR || (occ(x,y) && projC2[2]>0.0))	// TODO: elliptical grids, as magneticLOSpixel
					continue;

				Magline magline;
				magline.createMaglineThroughPos(grid, point.convCoordCart2Spher(), true, false);
				if(magline.valid && magline.closed)
					pixVal	+= 0.1;
			}
			canvas(x,y) = pixVal;
		}

	return true;
}

#ifdef NUMTHREADS
bool Imager::drawMagneticLOS_MP(hcImageFITS &canvas, hcImageBool &occ, hcFloat sizeHor, hcFloat sizeVert,
		const hcDate &date, hcFloat radiusAroundTarget, SphericalGrid &grid)
{
	LOSview los;
	los.grid				= &grid;
	los.width				= canvas.width;
	los.height				= canvas.height;
	los.canvas				= &canvas;
	los.occ				= &occ;
	los.radiusAroundTarget	= radiusAroundTarget;
	los.sizeHor			= sizeHor;
	los.sizeVert			= sizeVert;
	los.cam				= getView(date, radiusAroundTarget);
	los.pos				= getPos(date);

	PRINTMSG(2, "magnetic line of sight on " + to_string(NUMTHREADS) + " threads");

	// a pool of NUMTHREADS, each taking the next pixel until none is left, joined: the pthreads read and wrote their
	// counters without the mutex, re-scanned every pixel per dispatch, could destroy the mutex under a worker, and
	// called exit(1) (IN10). Each pixel is written by one thread
	const uint numPixels = los.width * los.height;
	std::atomic<uint> next{0};
	const auto worker = [&los, &next, numPixels]
	{
		for(uint i = next++; i < numPixels; i = next++)
			magneticLOSpixel(los, i);
	};

	std::vector<std::thread> threads;
	for(uint t=0; t<NUMTHREADS; ++t)
		threads.emplace_back(worker);
	for(std::thread &t : threads)
		t.join();

	return true;
}
#endif


namespace {

// one pixel of a magnetic line-of-sight image (the multi-threaded version's weighting)
void magneticLOSpixel(const LOSview &param, uint ind)
{
	SphericalGrid &grid			= *param.grid;
	const bool isElliptic				= grid.isElliptical();
	const EllipticalGrid *eGrid		= isElliptic ? static_cast<EllipticalGrid*>(param.grid) : nullptr;	// cast once known

	const uint x						= ind 		% param.width;
	const uint y						= (ind - x)	/ param.width;
	const uint width					= param.width;
	const uint height					= param.height;
	hcImageFITS &canvas			= *param.canvas;
	hcImageBool &occ			= *param.occ;
	const hcFloat radiusAroundTarget	= param.radiusAroundTarget;
	const hcFloat sizeHor				= param.sizeHor;
	const hcFloat sizeVert			= param.sizeVert;
	const hcCamera3D cam				= param.cam;
	const Vec3D pos					= param.pos;

	Vec3D lookDir 				= Vec3D(0.0, 0.0, 0.0) - pos;	lookDir.normalize();
	Vec3D up					= cam.up; 						up.normalize();
	Vec3D right					= lookDir.cp(up); 				right.normalize();

	const hcFloat distCam				= (Vec3D(0.0, 0.0, 0.0) - pos).length();
	const hcFloat near				= distCam - radiusAroundTarget;
	const hcFloat far					= distCam + radiusAroundTarget;
	const hcFloat tfX					= sizeHor	/ (width -1);
	const hcFloat tfY					= sizeVert	/ (height-1);

	const uint numPoints				= 100;
	const hcFloat posX				= x*tfX-sizeHor /2.0;
	const hcFloat posY				= y*tfY-sizeVert/2.0;
	const hcFloat posZ				= near;
	const Vec3D posPix				= pos + posZ*lookDir + posX*right + posY*up;	// in world coordinates

	const hcLine3D dir(pos, posPix);
	uint resN = 0;
	const hcPlane3D nearPlane(pos + near*lookDir, pos + near*lookDir + sizeVert/2.0*up, pos + near*lookDir + sizeHor/2.0*right);
	const hcPlane3D farPlane( pos + far *lookDir, pos + far *lookDir + sizeVert/2.0*up, pos + far *lookDir + sizeHor/2.0*right);
	const Vec3D nearIntersect			= dir.intersectsPlane3D(nearPlane, resN);
	const Vec3D farIntersect			= dir.intersectsPlane3D(farPlane,  resN);

	Vec3D dirVec				= farIntersect-nearIntersect;
	const hcFloat dist				= dirVec.length();
	dirVec.normalize();

	hcFloat pixVal				= 0.0;
	const hcFloat step				= dist / (numPoints-1);

	if(x==width/2)
	{
		const hcFloat ellipticity = isElliptic ? eGrid->getEllA(eGrid->getIndex(eGrid->numR-1,0,0)) : 1.0;
		PRINTMSG(3, "x/y: " + to_string(x) + " " + to_string(y) + " pos: " + to_string(posPix[0]) + " " + to_string(posPix[1]) + " "
				+ to_string(posPix[2]) + " " + to_string(ellipticity));
	}

	for(uint i=0; i<numPoints; ++i)
	{
		const Vec3D point		= nearIntersect + i * step * dirVec;
		Vec3D posComp		= isElliptic ? convCoordCart2Ell(point, *eGrid) : point.convCoordCart2Spher();

		if(posComp[0] > grid.upperR || posComp[0] < grid.lowerR || occ(x,y))
			continue;

		Magline magline;
		magline.init();
		magline.createMaglineThroughPos(grid, posComp, true, false);

		Vec3D B;
		unsigned char err = 0;
		grid.getInterpolatedB(B, posComp, err);
		const Vec3D Bc 		= B.convVecSpher2Cart(point);
		const hcFloat theta	= acos((Bc * dirVec) / (Bc.length() * dirVec.length()));

		// the weight: the field's sine to the line of sight. Parked, the weights tried before it - a fit to
		// f(r) = a * r^(-b) of the distance from the Sun's centre, helioDist = point.length():
		//	irr = 5.410885e+03 * pow(helioDist * 99.1/6.955E8, -1.254382e+00);
		//	irr = Bc.length();
		//	irr = 1.0;
		//	irr = sin(theta) * Bc.length();
		// and closed lines only:
		//	if(magline.valid && magline.closed) pixVal += 0.1 * irr;
		const hcFloat irr	= sin(theta);

		if(magline.valid)
			pixVal += (magline.closed ? 1.0 : 0.2) * irr;
	}
	canvas(x,y) = pixVal;
}

}	// namespace
#endif //GUI

//------------------------------------------------------------------------------------------------------------
//------------------------------------------------------------------------------------------------------------
//------------------------------------------------------------------------------------------------------------
//
//                          helper functions
//
//------------------------------------------------------------------------------------------------------------
//------------------------------------------------------------------------------------------------------------
//------------------------------------------------------------------------------------------------------------


namespace {

// the links of a saved search page
std::vector<std::string> linksOf(const std::string &html)
{
	static const regex href("href=\"(.*?)\"");
	std::vector<std::string> links;
	for(sregex_iterator it(html.begin(), html.end(), href), end; it != end; ++it)
		links.push_back((*it)[1]);
	return links;
}

// a saved search page from a file; false, reported, if it cannot be read
bool readPage(const std::string &filename, std::string &html)
{
	if(!checkFileEx(filename, "readPage"))
		return false;
	const std::ifstream in(filename);
	stringstream page;
	page << in.rdbuf();
	html = page.str();
	return true;
}

// runs a program with these arguments and no shell between: what a web page names stays an argument (IN11);
// true if it ran and exited with 0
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

// downloads a file with wget; false, reported, if it did not
bool download(const Download &file)
{
	createFolderStructureTo(file.file);
	if(!run({"wget", "-q", "-O", file.file, "--", file.url}))
	{
		PRINTERR("'" + file.url + "' not downloaded");
		return false;
	}
	return true;
}

}	// namespace

std::vector<Download> findLASCOdownloads(const std::string &html, const std::string &directory)
{
	// the whole link: a search let a link that only contained the address through, shell and all (IN11)
	static const regex lasco("https://seal\\.nascom\\.nasa\\.gov//archive/soho/private/data/processed/lasco/level_([0-9]{2})/([0-9]{2})([0-9]{2})([0-9]{2})/c([0-9])/([0-9]+)\\.fts");
	std::vector<Download> retval;
	for(const string &link : linksOf(html))
	{
		smatch what;
		if(!regex_match(link, what, lasco))
			continue;
		const string level = what[1], month = what[3], day = what[4], camera = what[5], number = what[6];
		const uint num		= static_cast<uint>(stoul(what[2]));
		const string yr 	= (num > 50 ? "19" : num < 10 ? "200" : "20") + to_string(num);
		retval.push_back({link, directory + "/c" + camera + "/c" + camera + "_level" + level + "_" + yr + month + day + "_" + number + ".fits"});
	}
	return retval;
}

std::vector<Download> findEITdownloads(const std::string &html, const std::string &directory)
{
	// any month: it took January's only (IN11)
	static const regex eit("https://seal\\.nascom\\.nasa\\.gov//archive/soho/private/data/processed/eit/lz/([0-9]{4})/([0-9]{2})/efz([0-9]{4})([0-9]{2})([0-9]{2})\\.([0-9]+)");
	std::vector<Download> retval;
	for(const string &link : linksOf(html))
	{
		smatch what;
		if(regex_match(link, what, eit))
			retval.push_back({link, directory + "/" + what[3].str() + what[4].str() + what[5].str() + "_" + what[6].str() + ".fits"});
	}
	return retval;
}

bool downloadLASCOimages(const std::string &fn, const std::string &directory)
{
	string html;
	if(!readPage(fn, html))
		return false;

	const std::vector<Download> downloads = findLASCOdownloads(html, directory);
	bool retval	= true;
	uint count	= 0;
	for(const Download &file : downloads)
	{
		cout << "Downloading " << count++ << "/" << downloads.size() << ": " << file.file << "\n";
		retval &= download(file);
	}
	return retval;
}

bool downloadEITimages(const std::string &fn, const std::string &directory)
{
	string html;
	if(!readPage(fn, html))
		return false;

	const std::vector<Download> downloads = findEITdownloads(html, directory);
	bool retval	= true;
	uint count	= 0;
	for(const Download &file : downloads)
	{
		cout << "Downloading " << count++ << "/" << downloads.size() << ": " << file.file << endl;
		if(!download(file))
		{
			retval = false;
			continue;
		}
		const std::string name = std::filesystem::path(file.file).stem().string();	// yyyymmdd_number
		const hcImageFITS img(file.file);
		string timeStr;
		img.readKeyString("TIME-OBS", timeStr);
		const hcDate fileDate = observedAt(numberOf<uint>(name.substr(0, 4)), numberOf<uint>(name.substr(4, 2)), numberOf<uint>(name.substr(6, 2)), timeStr);
		string wavelength;
		img.readKeyString("WAVELNTH", wavelength);
		const string newFN = directory + "/" + wavelength + "_" + fileDate.toString() + ".fits";
		cout << newFN << "\n";
		std::error_code failed;
		std::filesystem::rename(file.file, newFN, failed);
		if(failed)
		{
			PRINTERR("'" + file.file + "' not renamed to '" + newFN + "': " + failed.message());
			retval = false;
		}
	}
	return retval;
}
