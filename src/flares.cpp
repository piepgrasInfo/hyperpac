#include "src/flares.h"
#include "engine/hcConstants.h"
#include "engine/hcTools.h"
#include "engine/math/hcMatrix.h"
#include "engine/math/hcMath.h"

#include <charconv>
#include <cstdio>
#include <fstream>
#include <iterator>
#include <memory>
#include <optional>
#include <sstream>
#include <string_view>

namespace {

constexpr uint		dateColumn			= 5;			// a record's date, YYMMDD: the 6th to the 11th character
constexpr uint		dateLength			= 6;
constexpr uint		locationLength		= 6;			// N15W32
constexpr uint		sunsSlot			= 20;			// the flares' part in the Sun's compound
constexpr double	dotWidth			= 0.03;			// a flare's dot: this fraction of the image's half width
constexpr double	widthPerMagnitude	= (10.0 - 1.0) / (99.0 - 1.0);	// an arrow's width, times its magnitude (12: C1.2)

// the number a field begins with, as atoi() read it: 0 where there is none
uint number(std::string_view field)
{
	uint value = 0;
	std::from_chars(field.data(), field.data() + field.size(), value);
	return value;
}

// a value's place between lo and hi, from -1 to 1, as posTransform() computes it (in float)
double onImage(double lo, double hi, double value)
{
	return posTransform(static_cast<float>(lo), static_cast<float>(hi), -1.0f, 1.0f, static_cast<float>(value));
}

// the flare of one line of a GOES X-ray event report, or none: the date at columns 6 to 11 (YYMMDD), then,
// separated by blanks, the start, stop and maximum (HHMM, UT, the stop and maximum the next day when earlier
// than the start), the location (N15W32: degrees north or south, west or east of the central meridian; missing
// for a flare without one), the class (C) and the magnitude (12: C1.2). A line without them is reported
std::optional<Flare> readRecord(const std::string &line)
{
	std::istringstream in(line);
	const std::vector<std::string> fields{std::istream_iterator<std::string>(in), std::istream_iterator<std::string>()};
	if(fields.empty())
		return std::nullopt;													// a blank line

	const bool located	= fields.size() > 4 && (fields[4][0] == 'N' || fields[4][0] == 'S');
	const size_t type	= located ? 5 : 4;										// the class's field
	if(line.size() < dateColumn + dateLength || fields.size() < type + 2 || (located && fields[4].size() < locationLength)
			|| fields[1].size() < 4 || fields[2].size() < 4 || fields[3].size() < 4)
	{
		PRINTERR("not a flare record, skipped: '" + line + "'");
		return std::nullopt;
	}

	const std::string_view date(line.data() + dateColumn, dateLength);
	const uint yy		= number(date.substr(0, 2));
	const uint year		= yy > 70 ? 1900 + yy : 2000 + yy;
	const uint month	= number(date.substr(2, 2)) - 1;
	const uint day		= number(date.substr(4, 2)) - 1;
	const auto at		= [&](std::string_view hhmm){ return hcDate(year, month, day, number(hhmm.substr(0, 2)),
																	number(hhmm.substr(2, 2)), 0); };

	const hcDate timeStart	= at(fields[1]);
	hcDate timeStop			= at(fields[2]);
	hcDate timeMax			= at(fields[3]);
	const auto aDay			= 86400 * hcDate::facSec;
	if(timeStop.hour < timeStart.hour)
		timeStop += aDay;
	if(timeMax.hour < timeStart.hour)
		timeMax += aDay;

	int lat 	= 0;
	int longi 	= 0;
	if(located)
	{
		const std::string_view where = fields[4];
		lat		= static_cast<int>(number(where.substr(1, 2))) * (where[0] == 'N' ? 1 : -1);
		longi	= static_cast<int>(number(where.substr(4, 2))) * (where[3] == 'W' ? 1 : -1);
	}

	const hcFloat merid = timeStart.getCarringtonLongitude();		// L0, degrees: Carrington longitude L0 + west
	const Vec2D pos(cyclicPhi((merid + longi) * deg2rad), lat*deg2rad);

	return Flare(timeStart, timeStop, timeMax, pos, fields[type][0], number(std::string_view(fields[type + 1]).substr(0, 2)));
}

// the flares of a GOES X-ray event report, in the order read; none, reported, when there is no report
std::vector<Flare> readReport(const std::string &filename)
{
	std::vector<Flare> flares;

	if(!doesFileExist(filename))
	{
		PRINTERR("the flare report '" + filename + "' does not exist: no flares");
		return flares;
	}

	std::ifstream file(filename);
	std::string line;
	while(std::getline(file, line))
		if(const std::optional<Flare> flare = readRecord(line))
			flares.push_back(*flare);

	return flares;
}

}	// namespace

//------------------------------------------------------------------------------------------------------------
//------------------------------------------------------------------------------------------------------------
//------------------------------------------------------------------------------------------------------------
//
//                          Flare
//
//------------------------------------------------------------------------------------------------------------
//------------------------------------------------------------------------------------------------------------
//------------------------------------------------------------------------------------------------------------

Flare::Flare(const hcDate &start, const hcDate &stop, const hcDate &maximum, const Vec2D &position, char flareClass,
			 uint magnitude) :
	timeStart(start),
	timeStop(stop),
	timeMax(maximum),
	pos(position),
	type(flareClass),
	mag(magnitude)
{}

bool Flare::isInProgress(const hcDate &date) const
{
	return date > timeStart && date < timeStop;
}

uint Flare::color() const
{
	if(type == 'A')
		return colorA;
	else if(type == 'B')
		return colorB;
	else if(type == 'C')
		return colorC;
	else if(type == 'M')
		return colorM;
	else
		return colorX;
}

void Flare::dump() const
{
	printf("Dump Flare:\n");
	printf("Start time:\t%ld-%u-%u %u:%u:%u\n", timeStart.year, timeStart.month, timeStart.dom, timeStart.hour, timeStart.minute, timeStart.second);
	printf("Stop time:\t%ld-%u-%u %u:%u:%u\n", timeStop.year, timeStop.month, timeStop.dom, timeStop.hour, timeStop.minute, timeStop.second);
	printf("Max time:\t%ld-%u-%u %u:%u:%u\n", timeMax.year, timeMax.month, timeMax.dom, timeMax.hour, timeMax.minute, timeMax.second);
	printf("pos(deg):\t%E / %E\n", pos[0]*rad2deg, pos[1]*rad2deg);
	printf("class:\t\t%c\n", type);
	printf("magnitude:\t%u\n", mag);
}

//------------------------------------------------------------------------------------------------------------
//------------------------------------------------------------------------------------------------------------
//------------------------------------------------------------------------------------------------------------
//
//                          FlareScribble
//
//------------------------------------------------------------------------------------------------------------
//------------------------------------------------------------------------------------------------------------
//------------------------------------------------------------------------------------------------------------

FlareScribble::FlareScribble(const Flare &flare, hcImageRGBA &image, hcFloat minTheta, hcFloat maxTheta) :
	hcScribbleDot(flare.color(), dotWidth,
				  onImage(0.0, 2*PI, flare.pos[0]),							// longitude across
				  onImage(minTheta, maxTheta, PI/2 - flare.pos[1]),		// colatitude within the image's
				  &image),
	Flare(flare)
{}

//------------------------------------------------------------------------------------------------------------
//------------------------------------------------------------------------------------------------------------
//------------------------------------------------------------------------------------------------------------
//
//                          FlareContainer
//
//------------------------------------------------------------------------------------------------------------
//------------------------------------------------------------------------------------------------------------
//------------------------------------------------------------------------------------------------------------

FlareContainer::FlareContainer(const std::string &filename, hcDCompoundObject3D &target) :
	FlareContainer(readReport(filename), target)
{}

FlareContainer::FlareContainer(const std::vector<Flare> &flares, hcDCompoundObject3D &target) :
	hcDCompoundFragment3D(*arrowsOf(flares).release(), target)	// the part takes the object over
{
	uint n = 0;
	for(uint slot=0; slot<=object->lastOccSlot(); ++slot)		// the arrows, in the flares' order
		if(object->isOccupied(slot))
			entries.push_back({flares[n++], slot});

	target.appendCompoundFragAtPos(*this, sunsSlot);
}

uint FlareContainer::size() const
{
	return static_cast<uint>(entries.size());
}

const Flare &FlareContainer::operator [](uint n) const
{
	return entries.at(n).flare;
}

hcDFragmentND<3, 9> &FlareContainer::arrow(uint n)
{
	return object->fragmentAt(entries.at(n).arrow);
}

const FlareScribble *FlareContainer::dot(uint n) const
{
	return entries.at(n).dot;
}

std::unique_ptr<hcDObject3D> FlareContainer::arrowsOf(const std::vector<Flare> &flares)
{
	auto object = std::make_unique<hcDObject3D>();
	for(const Flare &flare : flares)
		object->appendElement(*arrowOf(flare).release());		// the object takes it over
	return object;
}

std::unique_ptr<hcDVector3D> FlareContainer::arrowOf(const Flare &flare)
{
	const Vec3D vector(0.0, 0.0, 0.1);
	const Vec3D dir = Vec3D(1.0, PI/2 - flare.pos[1], flare.pos[0]).convCoordSpher2Cart();
	auto vec = std::make_unique<hcDVector3D>(vector, flare.color());
	Matrix4x4 rotmat, scalemat;
	rotmat.rotateAtoB(vector, dir);
	const hcFloat scale = flare.mag * widthPerMagnitude;
	scalemat.loadIdentity();
	scalemat.scalex(scale);
	scalemat.scaley(scale);
	vec->TFfrag	= rotmat * scalemat * vec->TFfrag;
	vec->TFfrag.translate(dir);
	vec->drawOptions.visible = false;
	return vec;
}

void FlareContainer::addFlare(const hcDate &timeStart, const hcDate &timeStop, const hcDate &timeMax, const Vec2D &pos,
							  char type, uint mag)
{
	if(object == nullptr)							// the part cleared (hcDCompoundFragment3D::clear())
	{
		PRINTERR("the flares' object is gone: the flare is not added");
		return;
	}

	const Flare flare(timeStart, timeStop, timeMax, pos, type, mag);
	const int slot = object->appendElement(*arrowOf(flare).release());	// the object takes it over
	entries.push_back({flare, static_cast<uint>(slot)});
}

void FlareContainer::determineVisibility(const hcDate &date, bool shown, hcMenuScribbleImage &photIMG, hcFloat minTheta,
										 hcFloat maxTheta)
{
	// another image, or its latitudes changed (another solution's grid): the dots are placed anew
	const bool moved = &photIMG != dotImage || minTheta != dotMinTheta || maxTheta != dotMaxTheta;

	for(Entry &entry : entries)
	{
		const bool visible = shown && entry.flare.isInProgress(date);
		object->fragmentAt(entry.arrow).drawOptions.visible = visible;

		if(entry.dot != nullptr && (!visible || moved))
		{
			dotImage->removeScribble(*entry.dot);					// destroyed by the image
			entry.dot = nullptr;
		}

		if(visible && entry.dot == nullptr)
		{
			auto dot = std::make_unique<FlareScribble>(entry.flare, photIMG.original, minTheta, maxTheta);
			photIMG.appendScribble(*dot);
			entry.dot = dot.release();								// the image's now
		}
	}

	dotImage	= &photIMG;
	dotMinTheta	= minTheta;
	dotMaxTheta	= maxTheta;
}
