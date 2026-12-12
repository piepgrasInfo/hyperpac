#include "engine/math/hcCoordTransform.h"
#include "engine/hcTrajectory.h"
#include "engine/hcConstants.h"
#include "engine/hcTools.h"

#include "engine/spice.h"

#include <algorithm>
#include <cctype>
#include <cmath>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <iomanip>
#include <limits>
#include <regex>
#include <sstream>
#include <utility>
#include <vector>

using namespace std;

namespace {

// the significant digits a position is written with: enough for every double to read back as itself
constexpr int positionDigits = std::numeric_limits<double>::max_digits10;

// one data line of a trajectory file: a date, then the range, latitude and longitude, each read as a double; false
// unless all four are there
bool readFix(const string &line, hcDate &date, hcFloat &hrange, hcFloat &heclat, hcFloat &heclon)
{
	const auto number = [&line](uint field, hcFloat &value)
	{
		const string text	= strParser(line, " \t", field);
		char *end			= nullptr;
		value				= std::strtod(text.c_str(), &end);
		return end != text.c_str() && std::all_of(static_cast<const char *>(end), text.c_str() + text.size(),
												  [](char c){ return std::isspace(static_cast<unsigned char>(c)) != 0; });
	};
	return line.find_first_not_of(" \t") != string::npos && date.setFromTimeStamp(strParser(line, " \t", 0))
		   && number(1, hrange) && number(2, heclat) && number(3, heclon);
}

// one line of a STEREO HEEQ position file: year, day of year, second of day, a flag, then x, y and z in km; the date
// read in TT; false unless all seven are there
bool readHEEQ(const string &line, hcDate &date, Vec3D &posHEEQ)
{
	std::istringstream in(line);
	long year			= 0;
	double dayOfYear	= 0.0;
	uint secondOfDay	= 0;
	string flag;
	double x = 0.0, y = 0.0, z = 0.0;
	if(!(in >> year >> dayOfYear >> secondOfDay >> flag >> x >> y >> z) || dayOfYear < 1.0)
		return false;

	const uint minutes	= secondOfDay / 60;
	posHEEQ				= Vec3D(x, y, z) * 1000;
	return date.set(year, static_cast<uint>(dayOfYear) - 1, minutes / 60, minutes % 60, secondOfDay % 60);
}

// a position in HAE (J2000, cartesian) as a line of the project's format: date, range, latitude, longitude
void writeFix(std::ostream &out, const hcDate &date, const Vec3D &posHAE)
{
	const Vec3D spherical = posHAE.convCoordCart2Spher();
	out << std::setprecision(positionDigits) << date.toString() << " " << spherical[0] << " " << PI/2.0 - spherical[1] << " " << spherical[2] << "\n";
}

}	// namespace

//------------------------------------------------------------------------------------------------------------
//------------------------------------------------------------------------------------------------------------
//------------------------------------------------------------------------------------------------------------
//
//                          hcDTrajectory
//
//------------------------------------------------------------------------------------------------------------
//------------------------------------------------------------------------------------------------------------
//------------------------------------------------------------------------------------------------------------
#ifdef GUI
hcDTrajectory::hcDTrajectory(const hcDTrajectory &other) :
	hcDLineStrip3D(other),
	hcTrajectory(other),											// an owner's data; a wrapper's own is empty
	wrapped(other.ownsData ? this : other.wrapped),
	ownsData(other.ownsData),
	posFirst(other.posFirst),
	posLast(other.posLast)
{}

hcDTrajectory::hcDTrajectory(hcDTrajectory &&other) noexcept :
	hcDLineStrip3D(std::move(other)),
	hcTrajectory(std::move(other)),			// NOLINT(bugprone-use-after-move): each base is moved from once
	wrapped(other.ownsData ? this : other.wrapped),
	ownsData(other.ownsData),
	posFirst(other.posFirst),
	posLast(other.posLast)
{}

hcDTrajectory::hcDTrajectory()
{
	showAll();
}

hcDTrajectory::hcDTrajectory(const string &filename, trajectoryFileID fileID) :
	hcTrajectory(filename, fileID)
{
	PRINTMSG(3, "std constructor");
	showAll();
}

hcDTrajectory::hcDTrajectory(hcTrajectory &trajectory) :
	wrapped(&trajectory),
	ownsData(false)
{
	PRINTMSG(3, "reference constructor");
	showAll();
}

hcDTrajectory &hcDTrajectory::operator=(const hcDTrajectory &other)
{
	if(this == &other)
		return *this;

	hcTrajectory::operator =(other);								// an owner's data; a wrapper's own is empty
	hcDLineStrip3D::operator =(other);
	wrapped		= other.ownsData ? this : other.wrapped;
	ownsData	= other.ownsData;
	posFirst	= other.posFirst;
	posLast		= other.posLast;

	return *this;
}

hcDTrajectory &hcDTrajectory::operator=(hcDTrajectory &&other) noexcept
{
	if(this == &other)
		return *this;

	hcTrajectory::operator =(std::move(other));
	hcDLineStrip3D::operator =(std::move(other));	// NOLINT(bugprone-use-after-move): each base is moved from once
	wrapped		= other.ownsData ? this : other.wrapped;
	ownsData	= other.ownsData;
	posFirst	= other.posFirst;
	posLast		= other.posLast;

	return *this;
}

void hcDTrajectory::showAll()
{
	posFirst	= 0;
	posLast		= getNumDataPoints() > 0 ? getNumDataPoints()-1 : 0;
	initDrawables();
}

bool hcDTrajectory::update(const hcDate &date)
{
	if(getNumDataPoints() == 0)
	{
		PRINTERR("Trajectory has no data points.");
		return false;
	}

	constexpr int128 tolerance	= 10 * secondsPerDay;
	constexpr int128 tDist		= 365 * secondsPerDay;

	// whole seconds from a point to the date and from the date to a point, signed: negative when the point is on the
	// other side
	const auto secondsSince	= [this, &date](uint index){ return (date - getDate(index)) / hcDate::facSec; };
	const auto secondsUntil	= [this, &date](uint index){ return (getDate(index) - date) / hcDate::facSec; };

	if(date < getDate(posFirst))
		posFirst	= 0;

	if(date > getDate(posLast))
		posLast		= getNumDataPoints()-1;

	const bool firstTooYoung	= secondsSince(posFirst) + tolerance < tDist;
	const bool firstTooOld		= secondsSince(posFirst) - tolerance > tDist;
	const bool lastTooYoung		= secondsUntil(posLast) - tolerance > tDist;
	const bool lastTooOld		= secondsUntil(posLast) + tolerance < tDist;

	const bool firstChangable	= !((posFirst == 0						&& (date < getDate(posFirst) || firstTooYoung))
								 || (posFirst == getNumDataPoints()-1	&& (date > getDate(posFirst) || firstTooOld)));
	const bool lastChangable	= !((posLast == getNumDataPoints()-1	&& (date > getDate(posLast) || lastTooOld))
								 || (posLast == 0						&& (date < getDate(posLast) || lastTooYoung)));

	if(((firstTooOld || firstTooYoung) && firstChangable) || ((lastTooOld || lastTooYoung) && lastChangable))
	{
		while(secondsSince(posFirst) > tDist && posFirst < getNumDataPoints()-1 && date - getDate(posFirst) > 0)
			++posFirst;

		while(secondsSince(posFirst) < tDist && posFirst > 0)
			--posFirst;

		while(secondsUntil(posLast) > tDist && posLast > 0 && getDate(posLast) - date > 0)
			--posLast;

		while(secondsUntil(posLast) < tDist && posLast < getNumDataPoints()-1)
			++posLast;

		initDrawables();

		return true;
	}

	return false;
}

void hcDTrajectory::initDrawables()
{
	if(getNumDataPoints() == 0 || posLast < posFirst)
	{
		PRINTERR("trajectory contains no data points in [" + to_string(posFirst) + ", " + to_string(posLast)
				 + "]: no line");
		hcDLineStrip3D::init(0, nullptr);
		return;
	}

	std::vector<Vec3D> posData;
	posData.reserve(posLast - posFirst + 1);
	for(uint i=posFirst;i<=posLast;++i)
    {
        posData.push_back(evaluateAtIndex(i));
        posData.back().scale(drawScale);
    }

	hcDLineStrip3D::init(static_cast<uint>(posData.size()), posData.data(), char2RGBA8(150, 130, 130, 255));
}

// -------------------
// delegators
// -------------------
bool hcDTrajectory::save(const string &filename) const
{
	return wrapped->hcTrajectory::save(filename);
}

bool hcDTrajectory::changeCadance(uint cadance)
{
	return wrapped->hcTrajectory::changeCadance(cadance);
}

Vec3D hcDTrajectory::evaluateAtIndex(uint index) const
{
	return wrapped->hcTrajectory::evaluateAtIndex(index);
}

Vec3D hcDTrajectory::evaluateAt(const hcDate &date) const
{
	return wrapped->hcTrajectory::evaluateAt(date);
}

uint hcDTrajectory::getNumDataPoints() const
{
	return wrapped->hcTrajectory::getNumDataPoints();
}

hcDate hcDTrajectory::getDate(uint index) const
{
	return wrapped->hcTrajectory::getDate(index);
}

#endif

//------------------------------------------------------------------------------------------------------------
//------------------------------------------------------------------------------------------------------------
//------------------------------------------------------------------------------------------------------------
//
//                          hcTrajectory
//
//------------------------------------------------------------------------------------------------------------
//------------------------------------------------------------------------------------------------------------
//------------------------------------------------------------------------------------------------------------

hcTrajectory::hcTrajectory(const std::string &filename, trajectoryFileID fileID)
{
    if(!filename.empty() && !read(filename, fileID))
    	PRINTERR(filename + " does not contain any valid data points or does not exist.");
}

bool hcTrajectory::convertACE(const string &filename_in, const string &filename_out, uint cadance)
{
	PRINTMSG(0, " Create UniKiel trajectory file for ACE...");
	std::ifstream infile(filename_in);
	std::ofstream outfile(filename_out);
	string line;

	while (getline(infile, line))
	{
		if(line[0] == '#')  continue;

		// year, day of year, second of day (the positions are daily: unused), a flag, the position in GSE and in
		// J2000 GCI (km)
		const auto field	= [&line](uint n){ return strParser(line, " \t", n); };
		const auto number	= [&field](uint n) -> hcFloat { return std::strtod(field(n).c_str(), nullptr); };
		if(field(3) != "0") 	continue; // invalid data point

		const auto year		= static_cast<uint>(std::strtol(field(0).c_str(), nullptr, 10));
		const auto doy		= static_cast<uint>(std::strtol(field(1).c_str(), nullptr, 10) - 1);
		const hcDate date(year, doy, 0, 0, 0, HC_UTC, HC_GREGORIAN);
		const Vec3D posGSE	= Vec3D(number(4), number(5), number(6)) * 1000;
		writeFix(outfile, date, GSE2HAE(posGSE, date));
	}
	infile.close();
	outfile.close();

	hcTrajectory traj(filename_out, TRAJ_UK);
	if(cadance > 0) traj.changeCadance(cadance);
	traj.save(filename_out);

	return true;
}

bool hcTrajectory::convertSOHO(const string &filename_in, const string &filename_out, uint cadance)
{
	PRINTMSG(0, "Create UniKiel trajectory file for SOHO...");

	// the days of the files in the directory, SO_OR_PRE_YYYYMMDD.DAT
	std::vector<hcDate> days;
	bool anyLine = false;
	const regex pattern(".*([0-9]{4})([0-9]{2})([0-9]{2}).DAT$", regex::icase);
	for(const std::filesystem::directory_entry &entry : std::filesystem::directory_iterator(filename_in))
	{
		const string fn = entry.path().string();
		smatch what;
		if(regex_search(fn, what, pattern))
		{
			const auto number = [&what](uint n){ return static_cast<uint>(std::strtol(what[n].str().c_str(), nullptr, 10)); };
			days.emplace_back(number(1), number(2) - 1, number(3) - 1, 0, 0, 0);
			anyLine = anyLine || (entry.is_regular_file() && entry.file_size() > 0);
		}
	}

	if(!anyLine)
	{
		PRINTERR("No trajectory files found in directory '" + filename_in + "'");
		return false;
	}

	std::ofstream outfile(filename_out);

	std::sort(days.begin(), days.end());
	for(const hcDate &day : days)
	{
		const auto twoDigits	= [](uint n){ return (n < 10 ? "0" : "") + to_string(n); };
		const string fn			= filename_in + "/SO_OR_PRE_" + to_string(day.year) + twoDigits(day.month + 1)
								  + twoDigits(day.dom + 1) + ".DAT";
		std::ifstream infile(fn);
		string line;

		while (getline(infile, line))
		{
			// 2 year, 3 day of year, 4 millisecond of day, then the position and velocity in GCI, GSE and GSM, the Sun
			// in GCI, 26-28 the position in HEC (km), its velocity, the Carrington rotations and the heliographic
			// coordinates of the Earth and the Sun
			const auto field	= [&line](uint n){ return strParser(line, " ", n); };
			const auto number	= [&field](uint n) -> hcFloat { return std::strtod(field(n).c_str(), nullptr); };
			const auto year		= static_cast<uint>(std::strtol(field(2).c_str(), nullptr, 10));
			const auto doy		= static_cast<uint>(std::strtol(field(3).c_str(), nullptr, 10) - 1);
			const auto ms		= static_cast<uint>(std::strtol(field(4).c_str(), nullptr, 10));
			const uint hour		= ms/1000/3600;
			const uint minute	= (ms - hour*3600000)/1000/60;
			const uint second	= (ms - hour*3600000 - minute*60000)/1000;

			const hcDate dateIn(year, doy, hour, minute, second, HC_TAI, HC_GREGORIAN); // SOHO data measured in TAI time format
			const Vec3D posHEC(number(26)*1000, number(27)*1000, number(28)*1000);

			if(dateIn.year < 3000 && dateIn.year >= 1995)	// some lines are corrupted
				writeFix(outfile, dateIn, posHEC);
		}
	}
	outfile.close();

	hcTrajectory traj(filename_out, TRAJ_UK);
	if(cadance > 0) traj.changeCadance(cadance);
	traj.save(filename_out);

	return true;
}

bool hcTrajectory::convertUlysses(const string &filename_in, const string &filename_out, uint cadance)
{
	PRINTMSG(0, " Create UniKiel trajectory file for Ulysses...");

	std::ifstream infile(filename_in);
	std::ofstream outfile(filename_out);
	string line;

	if(!infile.is_open())
	{
		PRINTERR("Input file '" + filename_in + "' cannot be opened");
		return false;
	}

	if(!outfile.is_open())
	{
		PRINTERR("Output file '" + filename_out + "' cannot be opened");
		return false;
	}

	while (getline(infile, line))
	{
		if(line[0] == '#')  continue;

		// comma-separated: 0-2 year, month, day of month, 3-4 year, day of year, 5 Julian date, 6-8 hour, minute,
		// second, 9-11 the Earth-probe-Sun, Sun-probe-Earth and Sun-Earth-probe angles (deg), 12-13 the heliocentric
		// range (AU, km), 14 its rate (km/s), 15 the speed (km/s), 16 the heliographic latitude (deg), 17-18 the
		// heliocentric right ascension and declination (deg), 19-20 the heliographic longitude from the Earth's and the
		// spacecraft's (deg). The position is taken at midnight
		const auto field	= [&line](uint n){ return strParser(line, ",", n); };
		const auto number	= [&field](uint n){ return std::strtod(field(n).c_str(), nullptr); };
		const auto year		= static_cast<uint>(std::strtol(field(0).c_str(), nullptr, 10));
		const auto doy		= static_cast<uint>(std::strtol(field(4).c_str(), nullptr, 10));

		const hcDate date(year, doy-1, 0, 0, 0, HC_UTC, HC_GREGORIAN);
		const hcFloat hrange	= number(13) * 1000;
		const hcFloat hglat		= number(16) * deg2rad;
		const hcFloat hglon		= number(20) * deg2rad;

		const Vec3D posHGC_c	= Vec3D(hrange, PI/2.0 - hglat, hglon).convCoordSpher2Cart();
		const Vec3D posHAE_s	= HGC2HAE_c(posHGC_c, date).convCoordCart2Spher();

		outfile << std::setprecision(positionDigits) << date.toString() << " " << hrange << " " << PI/2.0 - posHAE_s[1] << " "
				<< posHAE_s[2] << "\n";
	}

    infile.close();
    outfile.close();

	hcTrajectory traj(filename_out, TRAJ_UK);
	if(cadance > 0) traj.changeCadance(cadance);
	traj.save(filename_out);

	return true;
}

bool hcTrajectory::convertStereo(const string &filename_in, const string &filename_out, uint cadance)
{
	PRINTMSG(0, " Create UniKiel trajectory file for STEREO...");
	std::ifstream infile(filename_in);
	std::ofstream outfile(filename_out);

	if(!infile.is_open())
	{
		PRINTERR("Input file '" + filename_in + "' cannot be opened");
		return false;
	}

	if(!outfile.is_open())
	{
		PRINTERR("Output file '" + filename_out + "' cannot be opened");
		return false;
	}

	string line;
	hcDate date;
	Vec3D posHEEQ;
	while(getline(infile, line))
		if(readHEEQ(line, date, posHEEQ))
			writeFix(outfile, date, HEEQ2HAE(posHEEQ, date));

	infile.close();
	outfile.close();

	hcTrajectory traj(filename_out, TRAJ_UK);
	if(cadance > 0) traj.changeCadance(cadance);
	traj.save(filename_out);

	return true;
}

bool hcTrajectory::read(const string &filename, trajectoryFileID fileID)
{
	PRINTMSG(3, "read started");

    if(filename.empty())
    {	return false;}

	if(!checkFileEx(filename.data(), "hcTrajectory::read"))
	{	return false;}

	if(fileID != TRAJ_UK)
	{	return false;}

	std::ifstream infile(filename);
	string line;
	DataPoint point;
	uint lineNumber = 0;
	while(getline(infile, line))
	{
		++lineNumber;
		if(line[0] == '#') continue;	// ignore comment lines
		if(readFix(line, point.date, point.hrange, point.heclat, point.heclon))
			points.push_back(point);
		else
			PRINTERR("line " + to_string(lineNumber) + " of '" + filename + "' is not a date and three numbers: skipped");
	}
	PRINTMSG(1, "Load trajectory file '" + filename + "' with " + std::to_string(points.size()) + " positions");

    return !points.empty();
}

bool hcTrajectory::createFromSpice(const std::vector<string> &kernels, const string &target,
		const hcDate &start, const hcDate &end, const string &filename, uint timeIncrement)
{
	for(const string &kernel : kernels)
	{
		if(!Spicer::loadKernel(kernel))
			return false;
	}

	if(!createFolderStructureTo(filename.data()))
	{
		PRINTERR("Folder structure to file " + filename + " cannot be created");
		return false;
	}

	// the leap seconds and the planets, relative to the working directory (bin/) as Spicer::initialize() loads them
	Spicer::loadKernel("../data/kernels/latest_leapseconds.tls");
	Spicer::loadKernel("../data/kernels/de430.bsp");

	std::ofstream file(filename);
	if(!file.is_open())
	{
		PRINTERR("File '" + filename + "' cannot be opened.");
		return false;
	}
	file << std::scientific << std::uppercase << std::setprecision(positionDigits - 1);	// printf's %E, every digit

	string name	= target;
	for(hcDate date = start; date < end; date += timeIncrement*hcDate::facSec)
	{
		const Vec3D cartPos = Spicer::getPosHAE_J2000(date, name);
		if(cartPos[0] != 0.0 || cartPos[1] != 0.0 || cartPos[2] != 0.0)
		{
			const Vec3D spherPos = cartPos.convCoordCart2Spher();
			file << date.toSpiceString() << "\t" << spherPos[0] << "\t" << PI/2.0 - spherPos[1] << "\t" << spherPos[2] << "\n";
		}
	}

	file.close();

	const hcTrajectory test(filename, TRAJ_UK);

	if(test.getNumDataPoints() == 0)
	{
		PRINTERR("Trajectory for target " + target + " contains no data points. Maybe you loaded the wrong kernels?");
		return false;
	}
	return true;
}
// --------
// delegators
// --------

bool hcTrajectory::save(const string &filename) const
{
	PRINTMSG(3, "save started");
	std::ofstream outfile(filename);

	if(!outfile.is_open())
	{
		PRINTERR("File '" + filename + "' cannot be opened.");
		return false;
	}

	if(points.empty())
	{
		PRINTERR("Trajectory does not contain data");
		return false;
	}

	outfile << "# Trajectory file created by HyperpaC version " << VERSION_MAJOR << "." << VERSION_MINOR << "\n";
	outfile << "# contains " << points.size() << " data points\n";
	outfile << "# sizeof(uint)=" << sizeof(uint) << ", sizeof(hcFloat):" << sizeof(hcFloat) << ", sizeof(hcDate): " << sizeof(hcDate) <<"\n";
	outfile << "# first data point: " << points.front().date.toString() << "\n";
	outfile << "# last data point:  " << points.back().date.toString() << "\n";

	outfile << std::setprecision(positionDigits);
	for(const DataPoint &point : points)
		outfile << point.date.toString() << " " << point.hrange << " " << point.heclat << " " << point.heclon << "\n";

	outfile.close();
	PRINTMSG(3, "save ended");
	return true;
}

bool hcTrajectory::changeCadance(uint cadance)
{
	PRINTMSG(3, "change cadance started");
	if(points.empty())
	{
		PRINTERR("trajectory object empty");
		return false;
	}

	// the first and last data points will always be preserved
	std::vector<DataPoint> kept{points.front()};
	for(size_t i=1; i<points.size(); ++i)
		if((points[i].date - kept.back().date) / hcDate::facSec >= cadance || i == points.size()-1)
			kept.push_back(points[i]);
	points = std::move(kept);

	PRINTMSG(3, "changeCadance done");
	return true;
}

Vec3D hcTrajectory::evaluateAtIndex(uint index) const
{
	if(index >= points.size())
	{
		PRINTERR("index (" + to_string(index) + ") out of scope, numDataPoints=" + to_string(points.size()));
		return Vec3D(INFINITY, INFINITY, INFINITY);
	}
	const DataPoint &point = points[index];
	return Vec3D(point.hrange, PI/2 - point.heclat, point.heclon).convCoordSpher2Cart();
}

Vec3D hcTrajectory::evaluateAt(const hcDate &date) const
{
    if(points.empty())
    {
    	PRINTERR("there are no data points stored in this");
    	return Vec3D(0.0, 0.0, 0.0);
    }

    if(date - points.front().date < 0)
        return Vec3D(-INFINITY, -INFINITY, -INFINITY);

    if(points.back().date - date < 0)
        return Vec3D(INFINITY, INFINITY, INFINITY);

    // the first point after the date
    const auto next = std::find_if(points.begin(), points.end(), [&date](const DataPoint &point){ return point.date - date > 0; });
    if(next == points.end())          // the last date itself
        return evaluateAtIndex(static_cast<uint>(points.size() - 1));
    const DataPoint &p0 = *(next - 1), &p1 = *next;

    const auto dt   = static_cast<double>((p1.date - p0.date) / hcDate::facSec);
    const auto dt_m = static_cast<double>((   date - p0.date) / hcDate::facSec);
    const double frac = dt_m / dt;

    const Vec3D pos0 = Vec3D(p0.hrange, PI/2 - p0.heclat, p0.heclon).convCoordSpher2Cart();
    const Vec3D pos1 = Vec3D(p1.hrange, PI/2 - p1.heclat, p1.heclon).convCoordSpher2Cart();

    return (1 - frac) * pos0 + frac * pos1;
}

uint hcTrajectory::getNumDataPoints() const
{
	return static_cast<uint>(points.size());
}

hcDate hcTrajectory::getDate(uint index) const
{
	return index < points.size() ? points[index].date : hcDate(2000, 0, 0, 12, 0, 0, HC_UTC, HC_GREGORIAN);
}

bool createSTEREOtrajectoryFromHEEQ(const string &dir, const string &trajectoryFile)
{
	// the year files, *YYYY_HEEQ*, in the order of their years
	std::vector<std::pair<uint, string>> files;
	const regex pattern(".*([0-9]{4})_HEEQ.*", std::regex_constants::icase);
	for(const std::filesystem::directory_entry &entry : std::filesystem::directory_iterator(dir))
	{
		const string name = entry.path().filename().string();
		smatch what;
		if(entry.is_regular_file() && regex_search(name, what, pattern))
			files.emplace_back(std::stoul(what[1].str()), entry.path().string());
	}
	std::sort(files.begin(), files.end());

	std::ofstream out(trajectoryFile);
	if(!out.is_open())
	{
		PRINTERR("File '" + trajectoryFile + "' cannot be opened.");
		return false;
	}

	uint numPositions = 0;
	for(const auto &[year, filename] : files)
	{
		PRINTMSG(0, "Working on file '" + filename + "'");
		std::ifstream in(filename);
		string line;
		hcDate date;
		Vec3D posHEEQ;
		while(getline(in, line))
			if(readHEEQ(line, date, posHEEQ))
			{
				writeFix(out, date, HEEQ2HAE(posHEEQ, date));
				++numPositions;
			}
	}

	if(numPositions == 0)
	{
		PRINTERR("No STEREO positions found in '" + dir + "'");
		return false;
	}
	return true;
}

void reduceTrajectory(const string &infile, const string &outfile, uint timeIncrement)
{
	const hcTrajectory traj(infile, TRAJ_UK);
	const uint numDataPoints = traj.getNumDataPoints();

	if(numDataPoints == 0)
	{
		PRINTERR("Trajectory file " + infile + " does not contain valid trajectory data");
		return;
	}

	const hcDate end 		= traj.getDate(numDataPoints-1);

	std::ofstream out(outfile);
	for(hcDate date = traj.getDate(0); date <= end; date += timeIncrement*hcDate::facSec)
		writeFix(out, date, traj.evaluateAt(date));
}


