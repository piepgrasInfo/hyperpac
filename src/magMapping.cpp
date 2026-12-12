/*!	\file
 * 	\brief MagMapping's tracing, files and images, the text-map converter and the ecliptic; the projected view's canvas
 */

#include "src/magMapping.h"
#include "src/ellipticalGrid.h"
#include "src/filenames.h"

#include "engine/hcImage.h"
#include "engine/hcProgress.h"
#include "engine/hcTime.h"

#include <array>
#include <atomic>
#include <fstream>
#include <system_error>
#include <thread>
#include <utility>
#include <vector>
#include <cmath>
#include <iostream>
#include <string>
#include <filesystem>
#include <regex>

#include <iomanip>
#include <sstream>

using namespace std;

#ifdef GUI
#include "engine/math/hcCoordTransform.h"
#endif

bool convertMagMap2bmp(const std::string &path)
{
	if(!doesFileExist(path))
	{
		PRINTERR("magnetic map '" + path + "' does not exist");
		return false;
	}

	// a pixel's line: r, theta, phi, its polarity flag, then the rest
	const regex pixel("[0-9]\\.[0-9]{6}E[-+][0-9]{2} ([0-9]\\.[0-9]{6}E[-+][0-9]{2}) ([NPCI]).*", std::regex_constants::icase);

	ifstream file(path);
	vector<char> flags;
	uint numPhi		= 0;
	string line;
	while(getline(file, line))
	{
		if(line.empty() || line[0] == '#')
			continue;

		smatch what;
		if(!regex_search(line, what, pixel))	// MM10: its group was read unmatched - bad_lexical_cast
		{
			PRINTERR("magnetic map '" + path + "': '" + line + "' is no pixel");
			return false;
		}
		if(stod(what.str(1)) == 0.0 && !flags.empty() && numPhi == 0)	// the second row starts at longitude 0
			numPhi = static_cast<uint>(flags.size());
		flags.push_back(what.str(2)[0]);
	}

	const auto n = static_cast<uint>(flags.size());
	if(n == 0)						// MM9: the rows were divided by no longitudes per row
	{
		PRINTERR("magnetic map '" + path + "' holds no pixels");
		return false;
	}
	if(numPhi == 0)	numPhi = n;		// one row: it never wraps to longitude 0
	if(n % numPhi != 0)				// MM12: the pixels past the last full row were written below the image
	{
		PRINTERR("magnetic map '" + path + "': " + to_string(n) + " pixels are no rows of " + to_string(numPhi));
		return false;
	}
	const uint numTheta	= n / numPhi;

	hcImageRGBA image(numPhi, numTheta);
	for(uint i=0; i<n; ++i)
	{
		const uint x	= i % numPhi;
		const uint row	= numTheta - i / numPhi - 1;	// MM11: north up, as exportImagePolarity has it (it was the bottom row)
		const char id	= flags[i];
		if(id=='I')			image(x, row) = char2RGBA8(0,  0,  0,  255);
		else if(id=='C')	image(x, row) = char2RGBA8(0,  0,  255,255);
		else if(id=='N')	image(x, row) = char2RGBA8(255,0,  0,  255);
		else if(id=='P')	image(x, row) = char2RGBA8(0,  255,0,  255);
	}

	image.save(path + ".bmp");
	return true;
}

#ifdef GUI
void drawEcliptic(hcImageRGBA &img, hcFloat maxSinLat, bool sinLatFormat, uint crNum)
{
	const uint cr							= 0;
	const uint cg							= 0;
	const uint cb							= 0;
	const hcFloat d						= 1 * deg2rad;
	const hcFloat dSinLat					= 2*maxSinLat 		/ (img.height - 1);
	const hcFloat dLat					= 2*asin(maxSinLat)	/ (img.height - 1);

	hcDate time;

	for(uint x=0; x<img.width; ++x)
	{
		const hcFloat phi			= x * 2 * PI / img.width;
		const hcFloat carrTime	= 360 * crNum - phi*rad2deg;

		time.setFromCarringtonTime(carrTime);

		for(uint y=0; y<img.height; ++y)
		{
			const hcFloat theta		= sinLatFormat ? PI/2 - asin(maxSinLat - y * dSinLat) : PI/2-asin(maxSinLat) + y*dLat;
			const Vec2D posHGC		= Vec2D(phi, PI/2.0 - theta);
			const Vec2D posECL		= hcTFcelHGC2ECL(posHGC, time);

			if(fabs(posECL[1]) < d)
			{
				const hcFloat factor 	= fabs(fabs(posECL[1]) - d)/d;
				unsigned char img_r = 0, img_g = 0, img_b = 0, img_a = 0;
				RGBA82char(img(x, img.height-y-1), img_r, img_g, img_b, img_a);
				const auto r			= static_cast<unsigned char>(factor * cr + (1-factor) * img_r);
				const auto g			= static_cast<unsigned char>(factor * cg + (1-factor) * img_g);
				const auto b			= static_cast<unsigned char>(factor * cb + (1-factor) * img_b);
				img(x, img.height-y-1) = char2RGBA8(r,g,b,255);
			}
		}
	}
}
#endif

MagMapping::MagMapping(const PFSSsolutionInfo &infoIn, bool sinLatFormatIn, bool compCoordsIn, hcFloat maxSinLatIn, uint numThetaIn,
		uint numPhiIn, hcFloat heightIn)
{
    init(infoIn, sinLatFormatIn, compCoordsIn, maxSinLatIn, numThetaIn, numPhiIn, heightIn);
}

Magline &MagMapping::operator()(uint indTheta, uint indPhi)
{
    if(maglines.empty())							// MM5: it ended the program
    {
        PRINTERR("a mapping without lines asked for pixel " + to_string(indTheta) + ", " + to_string(indPhi) + ": an empty line given");
        static Magline none;
        none = Magline();							// empty again, whatever a caller did to it
        return none;
    }
    return const_cast<Magline &>(as_const(*this)(indTheta, indPhi));
}

const Magline &MagMapping::operator()(uint indTheta, uint indPhi) const
{
    if(maglines.empty())
    {
        PRINTERR("a mapping without lines asked for pixel " + to_string(indTheta) + ", " + to_string(indPhi) + ": an empty line given");
        const static Magline none;
        return none;
    }

    if(indTheta >= numTheta || indPhi >= numPhi)
    {
        PRINTERR("pixel " + to_string(indTheta) + " / " + to_string(numTheta) + ", " + to_string(indPhi) + " / " + to_string(numPhi) + " out of bounds: the first line given");
        return maglines[0];
    }

    return maglines[index(indTheta, indPhi)];
}


void MagMapping::init(const PFSSsolutionInfo &infoIn, bool sinLatFormatIn, bool compCoordsIn, hcFloat maxSinLatIn, uint numThetaIn,
		uint numPhiIn, hcFloat heightIn)
{
    info			= infoIn;
    sinLatFormat	= sinLatFormatIn;
    maxSinLat		= maxSinLatIn;
    numTheta		= numThetaIn;
    numPhi			= numPhiIn;
    height			= heightIn;
    compCoords		= compCoordsIn;
    const hcFloat dLat		= 2*asin(maxSinLat) / (numTheta-1);	// MM17: 0 - every row at the northernmost latitude

    maglines.assign(static_cast<size_t>(numTheta) * numPhi, Magline());
    coords.assign(static_cast<size_t>(numTheta) * numPhi, Vec3D());

    const hcFloat dSinLat		= 2*maxSinLat/(numTheta-1);

    for(uint j=0; j<numTheta; ++j)
        for(uint k=0; k<numPhi; ++k)
        {
        	const hcFloat theta		= sinLatFormat ? PI/2 - asin(maxSinLat - j * dSinLat) : PI/2-asin(maxSinLat) + j*dLat;
			const hcFloat phi         = k * 2 * PI / numPhi;
			coords[index(j, k)] = Vec3D(height, theta, phi);
        }
}

uint MagMapping::index(uint indTheta, uint indPhi) const
{
	return indTheta * numPhi + indPhi;
}

bool MagMapping::isComputed() const
{
	return !maglines.empty();
}

bool MagMapping::checkComputed() const
{
	if(!isComputed())
	{
		PRINTERR("magmapping not computed");
		return false;
	}
	return true;
}

bool MagMapping::checkExportedFile(const string &filename)
{
	if(doesFileExist(filename))
	{
		PRINTMSG(0, "file '" + filename + "' does already exist, do not export");
		return false;
	}

	if(!createFolderStructureTo(filename.c_str()))
	{
		PRINTERR("file '" + filename + "' cannot be created");
		return false;
	}

	return true;
}

uint MagMapping::getNumTheta() const
{
    return numTheta;
}

uint MagMapping::getNumPhi() const
{
    return numPhi;
}

Vec3D MagMapping::getCoords(uint j, uint k) const
{
	return coords[index(j,k)];
}

bool MagMapping::setCoords(uint j, uint k, const Vec3D &coord)
{
	if(j>=numTheta || k>=numPhi)
	{
		PRINTERR("pixel index out of bounds, theta: " + to_string(j) + "/" + to_string(numTheta) + " phi: " + to_string(k) + "/" + to_string(numPhi));
		return false;
	}

	coords[index(j,k)] = coord;
	return true;
}

hcFloat MagMapping::getHeight() const
{
	return height;
}

bool MagMapping::exportBinary(const string &filename)
{
    if(!createFolderStructureTo(filename.data()) || std::filesystem::is_directory(filename.data()))
    {
        PRINTERR("file '" + filename + "' cannot not be created");
        return false;
    }

    bool retval 		= true;
    uint sizeofFloat 	= sizeof(hcFloat);
    std::ofstream file;
    file.open(filename, std::ios::out | std::ios::binary);

    file.write(reinterpret_cast<char*>(&sizeofFloat),	sizeof(uint));
    retval &= info.exportBinary(file);
    file.write(reinterpret_cast<char*>(&sinLatFormat),	sizeof(bool));
    file.write(reinterpret_cast<char*>(&maxSinLat),		sizeofFloat);
    file.write(reinterpret_cast<char*>(&compCoords),	sizeof(bool));
    file.write(reinterpret_cast<char*>(&numTheta),		sizeof(uint));
    file.write(reinterpret_cast<char*>(&numPhi),		sizeof(uint));
    file.write(reinterpret_cast<char*>(&height),		sizeofFloat);

    for(uint i=0; i<numTheta*numPhi; ++i)
    {
    	file.write(reinterpret_cast<char*>(&coords[i](0)),sizeofFloat);
        file.write(reinterpret_cast<char*>(&coords[i](1)),sizeofFloat);
        file.write(reinterpret_cast<char*>(&coords[i](2)),sizeofFloat);
    }

    for(uint j=0; j<numTheta; ++j)
        for(uint k=0; k<numPhi; ++k)
        	retval &= operator ()(j, k).exportBinary(file);
    file.close();

    return retval;
}

bool MagMapping::importBinary(const string &filename)
{
	if(!doesFileExist(filename)) return false;

    PFSSsolutionInfo inf;
    ifstream stream(filename, std::ios::in | std::ios::binary);
    bool retval 		= true;
    uint sizeoffloat	= 0;
	stream.read(reinterpret_cast<char*>(&sizeoffloat),	sizeof(uint));
	if(sizeoffloat != 4 && sizeoffloat != 8) return false;

	// MM1: each float was read into a new float or double, deleted through a char * (new-delete-type-mismatch), and the
	// stream never asked
	const auto value = [&stream, sizeoffloat]() -> hcFloat
	{
		if(sizeoffloat == 4)
		{
			float single = 0.0f;
			stream.read(reinterpret_cast<char*>(&single), sizeof(float));
			return single;
		}
		double twice = 0.0;
		stream.read(reinterpret_cast<char*>(&twice), sizeof(double));
		return static_cast<hcFloat>(twice);
	};

    // MM14: read into the mapping itself, a header cut off left it claiming the file's sizes over its own lines
    bool fileSinLatFormat	= false;
    bool fileCompCoords		= false;
    uint fileNumTheta		= 0;
    uint fileNumPhi			= 0;
    retval &= inf.importBinary(stream);
    stream.read(reinterpret_cast<char*>(&fileSinLatFormat),	sizeof(bool));
    const hcFloat fileMaxSinLat = value();
    stream.read(reinterpret_cast<char*>(&fileCompCoords),	sizeof(bool));
    stream.read(reinterpret_cast<char*>(&fileNumTheta),		sizeof(uint));
    stream.read(reinterpret_cast<char*>(&fileNumPhi),		sizeof(uint));
    const hcFloat mapHeight = value();
    if(!stream)
    {
    	PRINTERR("the mapping '" + filename + "' is cut off in its header: not read");
    	return false;
    }

    init(inf, fileSinLatFormat, fileCompCoords, fileMaxSinLat, fileNumTheta, fileNumPhi, mapHeight);

    for(uint i=0; i<numTheta*numPhi; ++i)
    {
        coords[i](0) = value();
        coords[i](1) = value();
        coords[i](2) = value();
    }

    for(uint j=0; j<numTheta; ++j)
        for(uint k=0; k<numPhi; ++k)
        	retval &= operator ()(j, k).importBinary(stream);

    if(!stream)
    {
    	PRINTERR("the mapping '" + filename + "' is cut off: not read");
    	return false;
    }
    return retval;
}

hcFloat MagMapping::diffFootpoints(const MagMapping &other) const
{
	hcFloat retval = 0.0;

	if(this->numPhi != other.numPhi || this->numTheta != other.numTheta)
	{
		PRINTERR("the mappings' sizes differ: " + to_string(numTheta) + " x " + to_string(numPhi) + " and " + to_string(other.numTheta) + " x " + to_string(other.numPhi));
		return retval;
	}

	for(uint t=0; t<numTheta; ++t)
		for(uint p=0; p<numPhi; ++p)
		{
			const uint ind 		= index(t, p);
			const Magline &magl0 	= this->operator()(t, p);
			const Magline &magl1 	= other.operator()(t, p);

			if(!magl0.valid || !magl1.valid)		continue;

			const hcFloat theta0 	= this->coords[ind][1];		// MM4: [0] and [1] - the height and theta - were compared
			const hcFloat theta1 	= other.coords[ind][1];
			const hcFloat phi0 	= this->coords[ind][2];
			const hcFloat phi1 	= other.coords[ind][2];

			if(theta0 != theta1 || phi0 != phi1)
			{
				PRINTERR("pixel " + to_string(t) + ", " + to_string(p) + " lies elsewhere in the other mapping: theta " + toStr(theta0) + " / " + toStr(theta1) + ", phi " + toStr(phi0) + " / " + toStr(phi1));
				return 0.0;
			}

			const hcFloat t0		= magl0.posdata[0][1];
			const hcFloat p0		= magl0.posdata[0][2];

			const hcFloat t1 		= magl1.posdata[0][1];
			const hcFloat p1 		= magl1.posdata[0][2];

			const hcFloat dt		= fabs(t0-t1);
			const hcFloat dp		= min(fabs(p0-p1), 2*PI - fabs(p0-p1));	// MM19: fabs(p0-p1-2*PI) - wrapped one way only

			const hcFloat dist 	= dt*dt + dp*dp;

			retval += dist;
		}

	retval /= (numTheta * numPhi);

	return retval;
}

hcFloat MagMapping::getOpenFlux() const
{
	// MM4: the pixels' coordinates were read as (theta, phi) - they are (r, theta, phi) since they were a Vec2D: the
	// height was taken for a theta, no line matched its pixel, the flux came out 0
	hcFloat retval 			= 0.0;
	const hcFloat maxSL		= sin(PI/2.0 - coords[index(0,0)][1]);
	const hcFloat dSinTheta	= 2*maxSL/(numTheta-1);

	for(uint t=0; t<numTheta; ++t)
		for(uint p=0; p<numPhi; ++p)
		{
			const Magline &magl 	= this->operator()(t, p);
			if(magl.closed || !magl.valid) continue;										// consider only maglines that are open

			const Vec3D &pos		= coords[index(t,p)];
			const hcFloat upperPixBound	= PI/2.0 - asin(maxSL - (t-1.0/2.0) * dSinTheta);
			const hcFloat lowerPixBound	= PI/2.0 - asin(maxSL - (t+1.0/2.0) * dSinTheta);
			const hcFloat dTheta	= lowerPixBound - upperPixBound;
			const hcFloat dPhi		= 2 * PI / numPhi;
			const hcFloat area		= height*height * dTheta * dPhi;

			// MM3: new[]'d for each pixel and leaked on both skips below
			array<Vec3D, MAGLINE_NUM_POSITIONS> posArr;
			array<Vec3D, MAGLINE_NUM_POSITIONS> magArr;
			const auto num			= static_cast<uint>(magl.getAllValuesAtHeight(height, posArr.data(), magArr.data()));

			if(num == 0)
			{
				PRINTMSG(0, "no intersection points found, this message should not be possible");
				continue;
			}

			uint k = 0;															// the crossing through this pixel
			for(; k<num; ++k)
			{
				const hcFloat dT	= fabs(pos[1] - posArr[k][1]);
				const hcFloat dP	= min(fabs(pos[2]-posArr[k][2]), fabs(2*PI-fabs(pos[2]-posArr[k][2])));
				if(dT < 1E-4 && dP < 1E-4)	break;
			}

			if(k == num)
			{
				PRINTMSG(0, "position " + toStr(pos[1]) + "/" + toStr(pos[2]) + " does not coincide with its line's crossings");
				continue;
			}

			retval += fabs(magArr[k][0] * area);									// that crossing's - the first one's before
		}

	return retval;
}

bool MagMapping::createAtHeight(const PFSSsolutionInfo &infoIn, LaplaceSolver &solver, hcFloat heightIn, uint numThetaIn, uint numPhiIn,
                                hcFloat maxSinLatIn, bool sinLatFormatIn, bool compCoordsIn)
{
	return createAtHeightReporting(infoIn, solver, heightIn, numThetaIn, numPhiIn, maxSinLatIn, sinLatFormatIn, compCoordsIn,
								   nullptr);
}

bool MagMapping::createAtHeightReporting(const PFSSsolutionInfo &infoIn, LaplaceSolver &solver, hcFloat heightIn, uint numThetaIn,
										 uint numPhiIn, hcFloat maxSinLatIn, bool sinLatFormatIn, bool compCoordsIn,
										 hcProgress *progress)
{
	PRINTMSG(0, "started mapping with NUMTHREADS=" + to_string(NUMTHREADS));

	if(!solver.solutionComputed)
	{
		PRINTERR("solver has not been used for computation");
		return false;
	}

	hcDate timeStart, timeStop;
	timeStart.setFromSystemTime();		// MM2: never set - the time reported since J2000

	const uint rows				= numThetaIn == 0 ? solver.grid->numTheta 	: numThetaIn;
	const uint columns			= numThetaIn == 0 ? solver.grid->numPhi		: numPhiIn;
	const hcFloat northSinLat	= numThetaIn == 0 ? solver.grid->maxSinLat	: maxSinLatIn;
	const bool sinLatGrid		= numThetaIn == 0 ? solver.grid->sinLatGrid	: sinLatFormatIn;
	bool retval 		= false;

#if NUMTHREADS > 1
		retval = createAtHeight_MP(infoIn, solver, heightIn, rows, columns, northSinLat, sinLatGrid, compCoordsIn, progress);
#else
		retval = createAtHeight_SP(infoIn, solver, heightIn, rows, columns, northSinLat, sinLatGrid, compCoordsIn, progress);
#endif

	if(!retval)
	{
		PRINTMSG(0, "the mapping was stopped: its lines are not all traced");
		return false;
	}

	if(solver.grid->isElliptical())
	{
		const auto *eGrid = static_cast<const EllipticalGrid *>(solver.grid);
		eGrid->convertMagMapping(*this);
	}

	timeStop.setFromSystemTime();
	const string message 	= "took " + toStr(static_cast<hcFloat>(timeStop-timeStart)/hcDate::facSec) + " s to map with NUMTHREADS=" + to_string(NUMTHREADS);
	PRINTMSG(0, message);
	return retval;
}

bool MagMapping::createAtHeight_SP(const PFSSsolutionInfo &infoIn, LaplaceSolver &solver, hcFloat heightIn, uint numThetaIn, uint numPhiIn,
                                hcFloat maxSinLatIn, bool sinLatFormatIn, bool compCoordsIn, hcProgress *progress)
{
    init(infoIn, sinLatFormatIn, compCoordsIn, maxSinLatIn, numThetaIn, numPhiIn, heightIn);

	const hcFloat dSinLat = 2*maxSinLat		/ (numTheta - 1);
	const hcFloat dLat	= 2*asin(maxSinLat)	/ (numTheta - 1);

    for(uint j=0; j<numTheta; ++j)
        for(uint k=0; k<numPhi; ++k)
        {
        	if(progress != nullptr)
        	{
        		if(progress->stopRequested())
        			return false;
        		progress->set(static_cast<double>(index(j, k)) / (numTheta * numPhi));
        	}
            Magline &magline	= operator()(j, k);
            const hcFloat theta		= sinLatFormat ? PI/2 - asin(maxSinLat - j * dSinLat) : PI/2-asin(maxSinLat) + j*dLat;
            const hcFloat phi         =  k * 2 * PI / numPhi;
            const Vec3D pos			= Vec3D(height, theta, phi);
            const Vec3D posSpher		= solver.grid->isElliptical() ? convCoordSpher2Ell(pos, *(dynamic_cast<EllipticalGrid*>(solver.grid))) : pos;
            const Vec3D posComp		= compCoords ? pos : posSpher;
            coords[index(j, k)] = posComp;
            magline.createMaglineThroughPos(*solver.grid, posComp, false);
        }

    return true;
}

// MM6: NUMTHREADS - 1 workers and the calling thread take the lines from one atomic counter until none is left. It was
// a loop on the main thread that spun over volatile ints shared without atomics, started a detached pthread per line,
// slept a second after the last, and ended the program when a thread could not be started.
bool MagMapping::createAtHeight_MP(const PFSSsolutionInfo &infoIn, LaplaceSolver &solver, hcFloat heightIn, uint numThetaIn, uint numPhiIn,
                                hcFloat maxSinLatIn, bool sinLatFormatIn, bool compCoordsIn, hcProgress *progress)
{
	init(infoIn, sinLatFormatIn, compCoordsIn, maxSinLatIn, numThetaIn, numPhiIn, heightIn);

	const uint numMaglines			= numTheta * numPhi;
	SphericalGrid *grid				= solver.grid;
	const EllipticalGrid *egrid			= dynamic_cast<EllipticalGrid*>(grid);
	const hcFloat dSinLat					= 2*maxSinLat 		/ (numTheta - 1);
	const hcFloat dLat					= 2*asin(maxSinLat)	/ (numTheta - 1);

	for(uint i=0;i<numMaglines;++i)
	{
		const uint nPhi			= i 		 	% numPhi;
		const uint nTheta			= (i - nPhi) 	/ numPhi;
		const hcFloat theta		= sinLatFormat ? PI/2 - asin(maxSinLat - nTheta * dSinLat) : PI/2-asin(maxSinLat) + nTheta*dLat;
		const hcFloat phi			= nPhi    		* 2 * PI / numPhi;
		const Vec3D pos			= Vec3D(height, theta, phi);
		const Vec3D posSpher		= grid->isElliptical() ? convCoordSpher2Ell(pos, *egrid) : pos;
		coords[i]			= compCoords ? pos : posSpher;
	}

	std::atomic<uint> next{0};
	std::atomic<uint> traced{0};			// the lines done, for the progress
	const auto stopped = [progress]{ return progress != nullptr && progress->stopRequested(); };
	const auto trace = [&]()
	{
		for(uint i = next++; i < numMaglines && !stopped(); i = next++)
		{
			maglines[i].createMaglineThroughPos(*grid, coords[i], false);
			if(progress != nullptr)
				progress->set(static_cast<double>(++traced) / numMaglines);
		}
	};

	std::vector<std::thread> workers;
	const uint numWorkers = NUMTHREADS > 1 ? static_cast<uint>(NUMTHREADS) - 1 : 0;
	for(uint w=0; w<numWorkers; ++w)
	{
		try
		{
			workers.emplace_back(trace);
		}
		catch(const std::system_error &e)
		{
			PRINTERR("a mapping thread could not be started (" + string(e.what()) + "): the others trace its lines");
			break;
		}
	}
	trace();
	for(std::thread &worker : workers)
		worker.join();

	return !stopped();
}

namespace {

/*!	\brief a value as printf's %E writes it: one digit, six decimals, an exponent of at least two digits	*/
string sci(hcFloat value)
{
	ostringstream out;
	out << uppercase << scientific << setprecision(6) << value;
	return out.str();
}

/*!	\brief the keys the field and expansion-factor images share: who wrote them and when, the solution's parameters,
 * 	and the world coordinates of the sine-latitude lattice
 * 	\param	img		the image, saved
 * 	\param	map		the mapping it shows
 * 	\param	now		when it was written
 * 	\param	unit	the pixels' unit, BUNIT; none if empty
 */
void writeImageKeys(hcImageFITS &img, const MagMapping &map, const hcDate &now, const string &unit)
{
	const hcFloat dSinLat	= 2*map.maxSinLat 	/ (map.numTheta - 1);
	const hcFloat dLong		= 2 * PI / map.numPhi * 360/ 2.0 / PI;
	const hcFloat crpix1	= (map.numPhi) 		/ 2.0;
	const hcFloat crpix2	= (map.numTheta+1) 	/ 2.0;
	const hcFloat crval1	= 180;
	const hcFloat crval2	= 0;
	const hcFloat nullval	= 0.0;

	stringstream comment;
	comment << "This file was generated by the PFSS program (version: " << PFSS_VER_MAJ << ":" << PFSS_VER_MIN << ") developed at IEAP, Kiel university, Author: Martin A. Kruse (martin@piepgras.info), File generated: " << now.toString() << " ";
	img.writeKeyComment(comment.str());
	img.writeKeyComment(map.getExpansionFactorComment());

	// parked (refactored at the gate): the sine-latitude spacing as a key of its own
	//img.writeKeyFloat("DSINLAT", "Spacing in Sine-Latitude direction", dSinLat);
	img.writeKeyFloat("MAXSL", "max(sin(latitude)), northern sin(latitude) of image boundary", map.maxSinLat);
	img.writeKeyString("CTYPE1", "longitude", "CRLN-CEA");
	img.writeKeyString("CTYPE2", "sine latitude", "CRLT-CEA");
	// parked (refactored at the gate): helioprojective axes, for the two above
	//img.writeKeyString("CTYPE1", "", "HPLN-TAN");
	//img.writeKeyString("CTYPE2", "", "HPLT-TAN");
	img.writeKeyFloat("CDELT1", "coordinate increment along axis 1", dLong);
	img.writeKeyFloat("CDELT2", "coordinate increment along axis 2", dSinLat);
	img.writeKeyFloat("CRPIX1", "coord. system reference pixel 1", crpix1);
	img.writeKeyFloat("CRPIX2", "coord. system reference pixel 2", crpix2);
	img.writeKeyFloat("CRVAL1", "coordinate at ref. pixel 1", crval1);
	img.writeKeyFloat("CRVAL2", "coordinate at ref. pixel 2", crval2);
	img.writeKeyFloat("CROTA1", "coord. system rotation angle 1", nullval);
	img.writeKeyFloat("CROTA2", "coord. system rotation angle 2", nullval);
	if(!unit.empty())
		img.writeKeyString("BUNIT", "unit of pixel values", unit);
	img.writeKeyString("CUNIT1", "coordinate unit 1", "degree");
	img.writeKeyString("CUNIT2", "coordinate unit 2", "sinlat");
	img.writeKeyString("WCSNAME", "World Coordinate system name", "Heliographic");
}

}	// namespace

string MagMapping::createMappingHeader(hcFloat baseHeight, const hcFloat *otherHeights, uint numHeights, hcFloat lowerR, hcFloat upperR) const
{
	hcDate now;
	now.setFromSystemTime();

	ostringstream header;
	header << "# pfss version " << PFSS_VER_MAJ << "." << PFSS_VER_MIN << "\n";
	header << "# author:\t\tMartin A. Kruse (martin@piepgras.info)\n#\n";
	header << "# time stamp: " << now.toString() << "\n#\n";

	header << "# magnetic configuration map\n";
	header << "# format:\n#\n";
	header << "#\tr(height) theta(height) phi(height) X theta(phot) phi(phot) theta(ss) phi(ss) theta(height1) phi(height1) ....\n#\n";	// MM15: r was not named
	header << "# where X is the polarity flag (P positive, N negative, C closed, I invalid)\n";
	header << "# in case of closed field lines, the coordinates theta(ss) and phi(ss) give the coordinates of the second\n";
	header << "# footpoint on the photosphere. A '-' at some coordinate position means that the magnetic field line\n";
	header << "# does not extend to that specific height\n#\n";

	header << "# sinLatFormat: " << (sinLatFormat ? 1 : 0) << " (0 - theta spacing linear in latitude, 1 - linear in sine(latitude))\n";
	header << "# computationalCoordinates: " << (compCoords ? 1 : 0) << " (0 - height in world coordinates, 1 - height in computational coordinates)\n";	// MM7: sinLatFormat was printed

	header << "# height of map (m):\t\t" << sci(baseHeight) << "\n# number of intermed. height levels: " << numHeights << "\n# height levels (m):\n#\n";
	header << "# 0\t" << sci(baseHeight) << " (base height of this map - m)\n";
	header << "# 1\t" << sci(lowerR) << " (height of lower boundary - m)\n";
	header << "# 2\t" << sci(upperR) << " (height of source sourface - m)\n";
	for(uint i=0; i<numHeights; ++i)
		header << "# " << i+3 << "\t" << sci(otherHeights[i]) << "\n";

	header << "#\n# each line thus has the following format:\n#\n";
	header << "# r(height) theta(height) phi(height) X theta(phot) phi(phot) theta(ss) phi(ss) ";
	for(uint i=0; i<numHeights; ++i)
		header << "theta(" << sci(otherHeights[i]) << ") phi(" << sci(otherHeights[i]) << ") ";
	header << "\n#\n";
	return header.str();
}

string MagMapping::getExpansionFactorComment() const
{
	// MM13: the image exports read these back from the file's name - its daily ID, computation time and date lost
	stringstream comment;
	if(info.method == METH_ELLIPTICAL)
	{
		if(compCoords)
		{
			comment << "WARNING: This map uses computational coordinates in an elliptical grid. ";
			comment << "World coordinates presented in this file have to be transformed using the coordinate transformations from elliptic to cartesian/spheric coordinates. ";
		}
		comment << "The elliptical PFSS solver and its data products have not been thoroughly reviewed. ";
	}
	comment << "Parameters of the PFSS solution: Model: " << getStringFromModelID(info.model) << ", group: " << getStringFromGroupID(info.group) << ", method: " << getStringFromMethodID(info.method);
	comment << ", rss: " << info.rss / r_sol << " r_sol, ellipticity: " << info.ell << ", SHC order: " << info.orderSHC << ", numR: " << info.numR << ", numTheta: " << info.numTheta << ", numPhi: " << info.numPhi;
	comment << ", dailyID: " << info.dailyID << ", computation time: " << info.computationTime << ", date computed: " << info.dateComputed.toString();
	return comment.str();
}

bool MagMapping::exportImagePolarity() const
{
	const string fn = getFilename_magMappingImg(info, height, sinLatFormat, compCoords, numTheta, numPhi);
	if(!checkComputed())		return false;
	if(!checkExportedFile(fn))	return false;

	hcImageRGBA img(numPhi, numTheta);

	for(uint j=0; j<numTheta; ++j)
		for(uint k=0; k<numPhi; ++k)
		{
			const uint xi			= k;
			const uint yi			= numTheta - j - 1;
			const Magline &magL	= maglines[index(j, k)];                       	// magline considered

			if(!magL.valid)				img(xi, yi) = Magline::colorInvalid;	// determine pixel colors
			else
			{
				if(magL.closed)			img(xi, yi)	= Magline::colorClosed;
				else
				{
					if(magL.polarity)	img(xi, yi) = Magline::colorPositive;
					else				img(xi, yi)	= Magline::colorNegative;
				}
			}
		}

	return img.save(fn);
}

bool MagMapping::exportImageMagfield() const
{
	const string fn_r = getFilename_magMappingMagfield_r(info, height, sinLatFormat, compCoords, numTheta, numPhi);
	const string fn_t = getFilename_magMappingMagfield_t(info, height, sinLatFormat, compCoords, numTheta, numPhi);
	const string fn_p = getFilename_magMappingMagfield_p(info, height, sinLatFormat, compCoords, numTheta, numPhi);
	if(!checkComputed())																	return false;
	if(!checkExportedFile(fn_r) && !checkExportedFile(fn_t) && !checkExportedFile(fn_p))	return false;

	hcImageFITS img_r(numPhi, numTheta);
	hcImageFITS img_t(numPhi, numTheta);
	hcImageFITS img_p(numPhi, numTheta);

	EllipticalGrid egr;												// an elliptical solution's grid must be one
	if(info.method == METH_ELLIPTICAL
	   && !egr.init(info.sinLatFormat, info.maxSinLat, -info.maxSinLat, r_sol, info.rss, info.numR, info.ell))
		return false;													// init() reports why

	for(uint j=0; j<numTheta; ++j)
		for(uint k=0; k<numPhi; ++k)
		{
			const Magline &magl 	= operator()(j, k);
			if(!magl.valid)
			{
				img_r(k, numTheta - j - 1) = 0.0;
				img_t(k, numTheta - j - 1) = 0.0;
				img_p(k, numTheta - j - 1) = 0.0;
				continue;
			}

			hcFloat val_r = 0.0;
			hcFloat val_t = 0.0;
			hcFloat val_p = 0.0;

			for(uint m=0; m<magl.numSamples; ++m)
				if((magl.posdata[m] - coords[index(j,k)]).length() < 1E-3)
				{
					val_r	= magl.magdata[m][0];
					val_t	= magl.magdata[m][1];
					val_p	= magl.magdata[m][2];
					break;
				}

			img_r(k, numTheta - j - 1) = val_r;
			img_t(k, numTheta - j - 1) = val_t;
			img_p(k, numTheta - j - 1) = val_p;
		}
	bool retval 	= true;

	retval &= img_r.save(fn_r);
	retval &= img_t.save(fn_t);
	retval &= img_p.save(fn_p);

	const hcDate now = hcDate::now();
	for(hcImageFITS *img : {&img_r, &img_t, &img_p})
		writeImageKeys(*img, *this, now, "GAUSS");
	return retval;
}

bool MagMapping::exportImageFootpoint(const string &filename) const
{
	if(!checkComputed())	return false;

	if(!createFolderStructureTo(filename.c_str()))
	{
		PRINTERR("requested file '" + filename + "' cannot be created");
		return false;
	}

	hcImageRGBA imgFoot(numPhi, numTheta);									// debug footpoint image at photosphere

	for(uint j=0; j<numTheta; ++j)											// initialize footpoint img black
		for(uint k=0; k<numPhi; ++k)
			imgFoot(k,j) = char2RGBA8(0,0,0,255);

	const hcFloat northSinLat	= sin(PI/2.0 - coords[index(0, 0)][1]);				// MM4: [0], the height, was read
	const hcFloat southSinLat	= sin(PI/2.0 - coords[index(numTheta-1, 0)][1]);	// the band's southern edge
	const hcFloat tfX			= numPhi	/ (2*PI);								// MM8: (numPhi-1) - two longitudes in one column
	const hcFloat tfY			= (numTheta-1) 	/ (northSinLat - southSinLat);

	for(uint j=0; j<numTheta; ++j)
		for(uint k=0; k<numPhi; ++k)
		{
			const Magline &magL	= maglines[index(j, k)];                        // magline considered
			const Vec2D foot		= Vec2D(magL.posdata[0][1], magL.posdata[0][2]);// footpoint on photosphere (one of them if magline closed)
			const uint x	= static_cast<uint>(round(foot[1]*tfX)) % numPhi;	// img position of footpoint; 2 pi is 0
			const long row			= lround((sin(PI/2.0-foot[0])-southSinLat)*tfY);	// MM18: cast to uint first - negative, undefined

			if(magL.valid && row >= 0 && row < static_cast<long>(numTheta))
			{
				const auto y		= static_cast<uint>(row);
				if(magL.closed)			imgFoot(x, y) 	= Magline::colorClosed;
				else
				{
					if(magL.polarity)	imgFoot(x,y) 	= Magline::colorPositive;
					else				imgFoot(x,y)	= Magline::colorNegative;
				}
			}
		}

	return imgFoot.save(filename);
}

bool MagMapping::exportASCII(const string &filename, const hcFloat *heights, uint numHeights, hcFloat lowerR, hcFloat sourceSurfaceR) const
{
	if(!checkComputed())	return false;

	if(!createFolderStructureTo(filename.c_str()))
	{
		PRINTERR("requested file '" + filename + "' cannot be created");
		return false;
	}

	ofstream output(filename);
	if(!output)				// MM16: written through - a directory by the name ended the program
	{
		PRINTERR("file '" + filename + "' cannot be opened for writing");
		return false;
	}

	output << createMappingHeader(height, heights, numHeights, lowerR, sourceSurfaceR);

	for(uint j=0; j<numTheta; ++j)
		for(uint k=0; k<numPhi; ++k)
		{
			const Magline &magL	= maglines[index(j, k)];							// magline considered
			const Vec3D &coord	= coords[index(j, k)];								// pivot coordinates of magline
			output << sci(coord[0]) << " " << sci(coord[1]) << " " << sci(coord[2]) << " ";

			if(!magL.valid)
			{
				output << "I - - / - -\n";
				continue;
			}

			output << (magL.closed ? "C " : (magL.polarity ? "P " : "N "));
			const Vec3D &lower	= magL.posdata[0];
			const Vec3D &upper	= magL.posdata[magL.numSamples - 1];
			output << sci(lower[1]) << " " << sci(lower[2]) << " / " << sci(upper[1]) << " " << sci(upper[2]) << " ";

			for(uint i=0; i<numHeights; ++i)
			{
				array<Vec3D, MAGLINE_NUM_POSITIONS> pos;
				array<Vec3D, MAGLINE_NUM_POSITIONS> mag;
				const auto numPos = static_cast<uint>(magL.getAllValuesAtHeight(heights[i], pos.data(), mag.data()));
				if(numPos == 0)
					output << "/ 0 ; - - ";
				else
				{
					output << "/ " << numPos << " ";
					for(uint l=0; l<numPos; ++l)
						output << "; " << sci(pos[l][1]) << " " << sci(pos[l][2]) << " ";
				}
			}
			output << "\n";
		}

	return true;
}


bool MagMapping::exportExpansionFactorImage() const
{
	const string fn = getFilename_magMappingExpansion(info, height, sinLatFormat, compCoords, numTheta, numPhi);
	if(!checkComputed())		return false;
	if(!checkExportedFile(fn))	return false;

	hcImageFITS expansion(numPhi, numTheta);

	for(uint j=0; j<numTheta; ++j)
		for(uint k=0; k<numPhi; ++k)
		{
			const Magline &magl 	= operator()(j, k);
			if(magl.closed || !magl.valid)
			{
				expansion(k, numTheta - j - 1) = 0.0;
				continue;
			}

			const hcFloat rl		= magl.posdata[0][0];
			const hcFloat ru		= magl.posdata[magl.numSamples-1][0];
			const hcFloat bl		= magl.magdata[0].length();
			const hcFloat bu		= magl.magdata[magl.numSamples-1].length();
			const hcFloat factor 	= bl * rl * rl / (bu * ru * ru);
			expansion(k, numTheta - j - 1)	= factor;
		}
	bool retval 	= true;

	retval &= expansion.save(fn);

	// parked (refactored at the gate): a bitmap of the expansion factor, from 1 to 10000 on a log scale, for debugging
	//const hcFloat valMax	= 10000;
	//const hcFloat valMin	= 1;
	//const hcFloat conv		= 255 / log10(valMax/valMin);
	//hcImageRGBA bitmap(numPhi, numTheta);
	//for(uint x=0; x<numPhi; ++x)
	//	for(uint y=0; y<numTheta; ++y)
	//	{
	//		const hcFloat value	= clamp<hcFloat>(expansion.content(x, y), valMin, valMax);
	//		const auto grey		= static_cast<unsigned char>(conv * log10(value/valMin));
	//		bitmap(x, y)		= char2RGBA8(grey, grey, grey, 255);
	//	}
	//retval &= bitmap.save(fn + ".bmp");

	writeImageKeys(expansion, *this, hcDate::now(), "");
	return retval;
}

void MagMapping::dump(uint indent) const
{
	uint numValid = 0;
	for(uint i=0; i<numTheta; ++i)
		for(uint j=0; j<numPhi; ++j)
			if(operator()(i,j).valid) ++numValid;

	const ios::fmtflags flags	= cout.flags();		// MM20: the dump's alignment, not the program's
	const char fill				= cout.fill();
	stringstream ind;
	if(indent > 0) ind << setw(static_cast<int>(indent)) << setfill(' ') << " ";
	cout << ind.str() << "Dumping MagMapping:\n";
	info.dump(indent+1);
	cout << ind.str() << setw(20) << setfill(' ' ) << std::left << "numTheta:" 	<< numTheta << "\n";
	cout << ind.str() << setw(20) << setfill(' ' ) << "numPhi:" 				<< numPhi 	<< "\n";
	cout << ind.str() << setw(20) << setfill(' ' ) << "numValid:"				<< numValid << "\n";
	cout.flags(flags);
	cout.fill(fill);
}

#ifdef GUI

namespace {

/*!	\brief the canvas of a projected view: a near plane before the Sun, its pixels spread over it, and the world
 * 	projected onto it as the imager's images are drawn on it (Imager::drawImage)
 */
struct ProjectedCanvas
{
	Vec3D pos;					/*!< \brief the camera (m, cartesian)											*/
	Vec3D lookDir;				/*!< \brief towards the Sun's centre, normalised									*/
	Vec3D up;					/*!< \brief the camera's up, normalised											*/
	Vec3D right;				/*!< \brief lookDir x up, normalised												*/
	hcFloat distCam		= 0.0;	/*!< \brief from the camera to the Sun's centre (m)								*/
	hcFloat clipRadius	= 0.0;	/*!< \brief how far before and behind the Sun's centre the view reaches (m)		*/
	hcFloat near		= 0.0;	/*!< \brief from the camera to the near plane (m)								*/
	hcFloat dh			= 0.0;	/*!< \brief half the canvas's width in the near plane (m)						*/
	hcFloat dv			= 0.0;	/*!< \brief half its height (m)													*/
	uint width			= 0;	/*!< \brief pixels per row														*/
	uint height			= 0;	/*!< \brief rows																*/

	/*!	\brief a column's offset in the near plane from its centre, along right (m) \param x the column \return it	*/
	[[nodiscard]] hcFloat planeX(uint x) const { return x * 2.0*dh / (width - 1)  - dh; }
	/*!	\brief a row's offset in the near plane from its centre, along up (m) \param y the row \return it			*/
	[[nodiscard]] hcFloat planeY(uint y) const { return y * 2.0*dv / (height - 1) - dv; }

	/*!	\brief a pixel's point in the near plane (m, cartesian)												*/
	[[nodiscard]] Vec3D pixel(uint x, uint y) const { return pos + near*lookDir + planeX(x)*right + planeY(y)*up; }

	/*!	\brief a point projected: x and y -1 to 1 across the canvas, z its depth, -1 a clip radius before the Sun's
	 * 	centre, 0 at it, 1 a clip radius behind; points behind the camera get a depth below -1 and are not drawn
	 */
	[[nodiscard]] Vec3D project(const Vec3D &world) const
	{
		const Vec3D rel		= world - pos;
		const hcFloat depth	= rel.sp(lookDir);
		const hcFloat z		= (depth - distCam) / clipRadius;
		if(depth <= 0.0)	return {0.0, 0.0, -2.0};
		return {rel.sp(right) * near/depth / dh, rel.sp(up) * near/depth / dv, z};
	}
};

/*!	\brief draws a projected segment where it is nearer than what is drawn, a pixel per step along its longer axis
 * 	\param	img		the canvas
 * 	\param	zbuf	the depth drawn so far, of the canvas's size
 * 	\param	color	packed RGBA8
 * 	\param	start	as ProjectedCanvas::project() gives it
 * 	\param	end		likewise
 */
void plotLine(hcImageRGBA &img, hcImageFloat &zbuf, uint color, const Vec3D &start, const Vec3D &end)
{
	if(start[2] < -1.0 || end[2] < -1.0)	return;

	const hcFloat tfx	= (img.width  - 1) / 2.0;
	const hcFloat tfy	= (img.height - 1) / 2.0;
	const hcFloat x0	= (start[0] + 1.0) * tfx;
	const hcFloat y0	= (start[1] + 1.0) * tfy;
	const hcFloat dx	= (end[0] - start[0]) * tfx;
	const hcFloat dy	= (end[1] - start[1]) * tfy;
	const hcFloat dz	= end[2] - start[2];

	// the part of the segment on the canvas (Liang-Barsky), so a segment far off it takes no steps
	hcFloat t0 = 0.0, t1 = 1.0;
	const std::array<hcFloat, 4> p = {-dx, dx, -dy, dy};
	const std::array<hcFloat, 4> q = {x0 + 0.5, img.width - 0.5 - x0, y0 + 0.5, img.height - 0.5 - y0};
	for(uint i=0; i<4; ++i)
	{
		if(p[i] == 0.0)
		{
			if(q[i] < 0.0)	return;
			continue;
		}
		const hcFloat t = q[i] / p[i];
		if(p[i] < 0.0)	t0 = max(t0, t);
		else			t1 = min(t1, t);
	}
	if(t0 > t1)	return;

	const auto steps = static_cast<uint>(std::ceil(max(fabs(dx), fabs(dy)) * (t1 - t0)));
	for(uint i=0; i<=steps; ++i)
	{
		const hcFloat t	= t0 + (steps == 0 ? 0.0 : (t1 - t0) * i / steps);
		const auto x	= static_cast<int>(std::lround(x0 + t*dx));
		const auto y	= static_cast<int>(std::lround(y0 + t*dy));
		if(x < 0 || y < 0 || x >= static_cast<int>(img.width) || y >= static_cast<int>(img.height))	continue;

		const auto z	= static_cast<float>(start[2] + t*dz);
		const auto px	= static_cast<uint>(x);
		const auto py	= static_cast<uint>(y);
		if(z < zbuf(px, py))
		{
			zbuf(px, py)	= z;
			img(px, py)		= color;
		}
	}
}

/*!	\brief marks the pixels within a radius of the near plane's centre, or those outside it
 * 	\param	occ		the occulter, of the canvas's size
 * 	\param	canvas	the canvas
 * 	\param	radius	in the near plane (m)
 * 	\param	inside	true marks those within, false those outside
 */
void createOcculterMap(hcImageBool &occ, const ProjectedCanvas &canvas, hcFloat radius, bool inside)
{
	for(uint x=0; x<occ.width; ++x)
		for(uint y=0; y<occ.height; ++y)
			occ(x,y) = (std::hypot(canvas.planeX(x), canvas.planeY(y)) < radius) == inside;
}

}	// namespace

bool MagMapping::createProjectedView(const string &fn, Imager &imager, Imager &photImg, const hcObliquity &solarRotAxis,
		const hcDate &date) const
{
	if(!checkComputed())	return false;

	constexpr uint viewWidth			= 2000;		// pixels
	constexpr uint viewHeight			= 1000;
	constexpr hcFloat viewRadius		= 5.0;		// solar radii around the Sun's centre
	constexpr hcFloat photosphereRadius	= 1.2;		// within it the photosphere's image

	ProjectedCanvas canvas;
	canvas.width		= viewWidth;
	canvas.height		= viewHeight;
	canvas.clipRadius	= viewRadius*r_sol;
	canvas.pos			= imager.getPos(date);
	canvas.distCam		= canvas.pos.length();
	canvas.near			= canvas.distCam - canvas.clipRadius;
	canvas.dh			= canvas.near * tan(asin(canvas.clipRadius/canvas.distCam));
	canvas.dv			= canvas.dh * canvas.height / canvas.width;
	imager.getBaseVectors(canvas.lookDir, canvas.up, canvas.right, date, canvas.clipRadius);

	hcImageRGBA img(canvas.width, canvas.height, char2RGBA8(0, 0, 0, 255));
	hcImageFloat zbuf(canvas.width, canvas.height, 1.0f);
	hcImageBool occ(canvas.width, canvas.height);

	// the coronagraph's image, and within 1.2 solar radii the photosphere's, where they are found
	const hcFloat sizeHor	= 2*canvas.dh;
	const hcFloat sizeVert	= 2*canvas.dv;
	string obsFN;
	createOcculterMap(occ, canvas, 2*canvas.clipRadius, true);
	imager.drawImage(img, occ, sizeHor, sizeVert, date, canvas.clipRadius, obsFN);
	createOcculterMap(occ, canvas, photosphereRadius*r_sol, true);
	const bool photDrawn	= photImg.drawImage(img, occ, sizeHor, sizeVert, date, canvas.clipRadius, obsFN);

	// the Sun hides what is behind it; grey where the photosphere's image is missing
	for(uint x=0; x<canvas.width; ++x)
		for(uint y=0; y<canvas.height; ++y)
		{
			Vec3D dir			= canvas.pixel(x, y) - canvas.pos;	dir.normalize();
			const hcFloat b		= dir.sp(canvas.pos);
			const hcFloat disc	= b*b - (canvas.pos.sp(canvas.pos) - r_sol*r_sol);
			if(disc < 0.0)	continue;

			const Vec3D surface	= canvas.pos + (-b - sqrt(disc))*dir;
			zbuf(x,y)			= static_cast<float>(canvas.project(surface)[2]);
			if(!photDrawn)	img(x,y) = char2RGBA8(150, 150, 150, 255);
		}

	// the field lines, turned from the Sun's frame into the camera's
	const Matrix4x4 solarOrientation = solarRotAxis.getOrientation(date);
	for(uint j=0; j<numTheta; ++j)
		for(uint k=0; k<numPhi; ++k)
		{
			const Magline &magl	= operator()(j,k);
			const uint color	=  !magl.valid 		? Magline::colorInvalid 	:
									(magl.closed 	? Magline::colorClosed 		:
									(!magl.polarity	? Magline::colorNegative	:
													  Magline::colorPositive));
			Vec3D previous;
			for(uint i=0; i<magl.numSamples; ++i)
			{
				const Vec3D cart	= magl.posdata[i].convCoordSpher2Cart();
				const Vec4D world	= solarOrientation * Vec4D(cart[0], cart[1], cart[2], 1.0);
				const Vec3D current	= canvas.project(Vec3D(world[0], world[1], world[2]));
				if(i > 0)	plotLine(img, zbuf, color, previous, current);
				previous			= current;
			}
		}

	if(!img.save(fn))
	{
		PRINTERR("projected view '" + fn + "' cannot be written");
		return false;
	}
	return true;
}

#endif // GUI
