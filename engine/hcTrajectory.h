#ifndef HCTRAJECTORY_H
#define HCTRAJECTORY_H

/*!	\file
 * 	\brief a spacecraft's positions over time, read from the project's trajectory files, and a line that draws them
 *
 * 	hcSpacecraft places a craft by hcTrajectory::evaluateAt() every frame, and hcDSpacecraft draws its path as an
 * 	hcDTrajectory from a year before the date to a year after: the pink line of Ulysses in scene 2. The rest are
 * 	offline tools, called only from commented-out lines in main.cpp, that make the trajectory files: from ACE's,
 * 	SOHO's, Ulysses' and STEREO's own formats, from SPICE kernels, and by thinning a trajectory. The two findings once
 * 	deferred are fixed as their pages beside the unit's plan propose (refactor/units/engine/hcTrajectory/): the
 * 	positions' precision (TR14, positions-precision.pdf) and the line's window after 136 years (TR6, window-wrap.pdf).
 */

#include "engine/hcTime.h"
#include "engine/hcDFragment3D.h"
#include "engine/math/hcVec.h"

#include <string>
#include <vector>

/*!	\brief a trajectory file's format. Only TRAJ_UK, the project's own, is read; the converters turn ACE's, SOHO's,
 * 		   Ulysses' and STEREO's into it
 */
enum trajectoryFileID {
	ULYSSES_HELIO,		/*!< \brief Ulysses' heliocentric positions; not read				*/
	TRAJ_VOYAGER,		/*!< \brief the Voyagers' positions; not read						*/
	TRAJ_J2000_CRUDE,	/*!< \brief year, day, range and ecliptic angles; not read			*/
	TRAJ_STEREO_HEEQ,	/*!< \brief STEREO's positions in HEEQ: convertStereo()				*/
	TRAJ_STEREO_HEE,	/*!< \brief STEREO's positions in HEE; not read						*/
	TRAJ_SOHO,			/*!< \brief SOHO's daily orbit files: convertSOHO()					*/
	TRAJ_ACE,			/*!< \brief ACE's daily positions: convertACE()						*/
	TRAJ_UK				/*!< \brief the project's own format, which hcTrajectory reads		*/
};

/*!	\brief a spacecraft's positions at a series of dates, in HAE J2000, read from a file of the project's format
 *
 * 	**The format** (TRAJ_UK; "UniKiel" in the tools' messages): a line a point, `date range latitude longitude`,
 * 	separated by spaces or tabs. The date is as hcDate::toString() or hcDate::toSpiceString() writes it, read as UTC.
 * 	The range is heliocentric, in metres; the latitude and longitude are ecliptic, in radians. The frame is HAE J2000,
 * 	SPICE's ECLIPJ2000 centred on the Sun. Lines starting with '#' are comments; any other line that is not a date and
 * 	three numbers is reported and skipped.
 *
 * 	The points are kept in the order of the file, which must be the order of time. evaluateAt() interpolates between
 * 	the two points around a date, linearly in cartesian coordinates. The positions are read as doubles, and every
 * 	writer here gives them 17 significant digits, enough for each double to read back as itself.
 *
 * 	A value type: copies are deep. The trajectory functions are virtual so that an hcDTrajectory, which may show a
 * 	trajectory that lives elsewhere, answers for that one. Not synchronised.
 */
class hcTrajectory{
public:

	hcTrajectory() = default;									/*!< \brief no points								*/

	/*!	\brief the trajectory in a file
	 * 	\param	filename	a file of the project's format; empty for no points
	 * 	\param	fileID		its format: any but TRAJ_UK gives no points, reported
	 *
	 * 	A file that is missing or has no point is reported, and gives no points.
	 */
	explicit hcTrajectory(const std::string &filename, trajectoryFileID fileID=TRAJ_UK);

	/*!	\brief copies the points
	 * 	\param	other	the trajectory to copy
	 */
	hcTrajectory(const hcTrajectory &other) = default;

	/*!	\brief takes the points
	 * 	\param	other	the trajectory moved from, left without points
	 */
	hcTrajectory(hcTrajectory &&other) noexcept = default;

	virtual ~hcTrajectory() = default;							/*!< \brief virtual: a base of hcDTrajectory		*/

	/*!	\brief copies the points
	 * 	\param	other	the trajectory to copy
	 * 	\return	this trajectory
	 */
	hcTrajectory &operator=(const hcTrajectory &other) = default;

	/*!	\brief takes the points
	 * 	\param	other	the trajectory moved from
	 * 	\return	this trajectory
	 */
	hcTrajectory &operator=(hcTrajectory &&other) noexcept = default;

	// --------
	// the tools: other formats into the project's
	// --------

	/*!	\brief ACE's daily positions (www.srl.caltech.edu/ACE/ASC/orbit.html) into a trajectory file
	 * 	\param	filename_in		the ACE file: per line the year, day of year, second of day, a flag (0 valid), and the
	 * 							position in GSE and in J2000 GCI (km); '#' lines are comments
	 * 	\param	filename_out	the trajectory file to write
	 * 	\param	cadance			the least time between two points kept, seconds; 0 keeps every point (changeCadance())
	 * 	\return	true, without checking the files
	 *
	 * 	Each valid line is a point at midnight UTC of its day, turned from GSE into HAE J2000 through SPICE (GSE2HAE()).
	 */
	[[nodiscard]] bool static convertACE(const std::string &filename_in, const std::string &filename_out, uint cadance);

	/*!	\brief SOHO's daily orbit files into a trajectory file
	 * 	\param	filename_in		the directory of the files, SO_OR_PRE_YYYYMMDD.DAT: per line, among 38 fields separated
	 * 							by spaces, the year, day of year and millisecond of day in TAI (fields 2 to 4), and the
	 * 							position in HEC (fields 26 to 28, km)
	 * 	\param	filename_out	the trajectory file to write
	 * 	\param	cadance			the least time between two points kept, seconds; 0 keeps every point (changeCadance())
	 * 	\return	false, reported, if no file of that name has a line
	 *
	 * 	The files are read in the order of their dates. A line whose year is not in [1995, 3000) is corrupted, and
	 * 	skipped.
	 */
	[[nodiscard]] bool static convertSOHO(const std::string &filename_in, const std::string &filename_out, uint cadance);

	/*!	\brief Ulysses' daily heliocentric data into a trajectory file
	 * 	\param	filename_in		the CSV file: the day of year in field 4, the range in field 13 (km), the heliographic
	 * 							latitude and longitude in fields 16 and 20 (degrees); '#' lines are comments
	 * 	\param	filename_out	the trajectory file to write
	 * 	\param	cadance			the least time between two points kept, seconds; 0 keeps every point (changeCadance())
	 * 	\return	false, reported, if a file cannot be opened
	 *
	 * 	Each line is a point at midnight UTC of its day, turned from HGC into HAE J2000 (HGC2HAE_c()).
	 */
	[[nodiscard]] bool static convertUlysses(const std::string &filename_in, const std::string &filename_out, uint cadance);

	/*!	\brief a STEREO HEEQ position file into a trajectory file
	 * 	\param	filename_in		the HEEQ file: per line the year, day of year, second of day (TT), a flag, and the
	 * 							position in HEEQ (km); other lines are skipped
	 * 	\param	filename_out	the trajectory file to write
	 * 	\param	cadance			the least time between two points kept, seconds; 0 keeps every point (changeCadance())
	 * 	\return	false, reported, if a file cannot be opened
	 *
	 * 	Each position is turned from HEEQ into HAE J2000 through SPICE (HEEQ2HAE()). createSTEREOtrajectoryFromHEEQ()
	 * 	joins a directory of such files, one a year.
	 */
	[[nodiscard]] bool static convertStereo(const std::string &filename_in, const std::string &filename_out, uint cadance);

	/*!	\brief a body's trajectory file from SPICE kernels
	 * 	\param	kernels			kernels to load first, e.g. the craft's; the leap seconds and the planets (de430) are
	 * 							loaded from ../data/kernels/ besides
	 * 	\param	target			the body's SPICE name
	 * 	\param	start			the first point's date
	 * 	\param	end				the date before which to stop
	 * 	\param	filename		the trajectory file to write; its directories are made
	 * 	\param	timeIncrement	the time between points, seconds; six hours by default
	 * 	\return	false, reported, if a kernel cannot be loaded, the file cannot be written, or no point was found
	 *
		 * 	The positions are the body's relative to the Sun in ECLIPJ2000, written with 17 significant digits as printf's
	 * 	%E writes them, the dates as hcDate::toSpiceString() writes them. Where SPICE gives the origin (no data), there
	 * 	is no point.
	 */
	[[nodiscard]] static bool createFromSpice(const std::vector<std::string> &kernels, const std::string &target,
			const hcDate &start, const hcDate &end, const std::string &filename, uint timeIncrement = 86400/4);

	// --------
	// the trajectory
	// --------

	/*!	\brief writes the trajectory in the project's format
	 * 	\param	filename	the file
	 * 	\return	false, reported, if the file cannot be opened, or there are no points (the file is then empty)
	 *
	 * 	Five comment lines (the version, the number of points, the sizes of the types, the first and last dates), then
	 * 	a line a point with 17 significant digits: read back, the trajectory is the same, bit for bit.
	 */
	virtual bool save(const std::string &filename) const;

	/*!	\brief thins the trajectory: the first point, then each point at least \p cadance after the last one kept, and
	 * 		   the last point
	 * 	\param	cadance		the least time between two points kept, seconds; 0 keeps every point
	 * 	\return	false, reported, for a trajectory without points
	 *
	 * 	It only thins: between the points, evaluateAt() interpolates.
	 */
	virtual bool changeCadance(uint cadance);

	/*!	\brief a point's position
	 * 	\param	index	the point, from 0
	 * 	\return	cartesian, in metres, HAE J2000; infinite in every component, reported, past the last point
	 */
	[[nodiscard]] virtual Vec3D evaluateAtIndex(uint index) const;

	/*!	\brief where the craft is at a date: on the chord between the two points around it; at a point's date, there
	 * 	\param	date	the date
	 * 	\return	cartesian, in metres, HAE J2000; minus infinity before the first point, infinity after the last, and
	 * 			the origin, reported, without points
	 */
	[[nodiscard]] virtual Vec3D evaluateAt(const hcDate &date) const;

	/*!	\brief how many points there are
	 * 	\return	the number of points
	 */
	[[nodiscard]] virtual uint getNumDataPoints() const;

	/*!	\brief a point's date
	 * 	\param	index	the point, from 0
	 * 	\return	its date; past the last point, 2000-01-01 12:00 UTC
	 */
	[[nodiscard]] virtual hcDate getDate(uint index) const;

private:

	/*!	\brief one point: when, and where in spherical HAE J2000	*/
	struct DataPoint{
		hcDate date;						/*!< \brief when												*/
		hcFloat hrange = 0.0;				/*!< \brief the heliocentric range, metres						*/
		hcFloat heclat = 0.0;				/*!< \brief the ecliptic latitude, radians						*/
		hcFloat heclon = 0.0;				/*!< \brief the ecliptic longitude, radians						*/
	};

	std::vector<DataPoint> points;			/*!< \brief the points, in the order of the file				*/

	/*!	\brief appends the points of a file of the project's format
	 * 	\param	filename	the file
	 * 	\param	fileID		its format; any but TRAJ_UK reads nothing
	 * 	\return	whether there are points
	 */
	bool read(const std::string &filename, trajectoryFileID fileID);
};

#ifdef GUI
/*!	\brief a trajectory drawn as a line strip, from a year before a date to a year after
 *
 * 	**What it shows.** The line either wraps a trajectory that lives elsewhere, which must outlive it — hcDSpacecraft
 * 	wraps its own —, or owns one, read from a file: it owns exactly when it wraps itself. The trajectory functions
 * 	answer for the trajectory shown. A copy of an owner owns a copy of the data, and a copy of a wrapper wraps the
 * 	same trajectory; assignment and moves alike.
 *
 * 	**The window.** The points drawn are [firstShown(), lastShown()], at first the whole trajectory. update() moves
 * 	the window to the last point at least 365 days before the date and the first at least 365 days after, once an end
 * 	is more than 10 days off, and redraws. The distances are signed seconds: no wrap, however far the date (TR6).
 *
 * 	**The line.** Its vertices are the positions times the global drawScale, in one colour (150, 130, 130). A
 * 	trajectory without points has no line, reported.
 */
class hcDTrajectory final : public hcDLineStrip3D, public hcTrajectory{
public:

	hcDTrajectory();											/*!< \brief an owner of no points: no line, reported	*/

	/*!	\brief an owner of the trajectory in a file, drawn whole
	 * 	\param	filename	a file of the project's format
	 * 	\param	fileID		its format, as hcTrajectory reads it
	 */
	explicit hcDTrajectory(const std::string &filename, trajectoryFileID fileID=TRAJ_UK);

	/*!	\brief a line of a trajectory that lives elsewhere, drawn whole
	 * 	\param	trajectory	the trajectory; it must outlive the line
	 */
	explicit hcDTrajectory(hcTrajectory &trajectory);

	/*!	\brief a copy: of an owner, owning a copy of the data; of a wrapper, wrapping the same trajectory
	 * 	\param	other	the line to copy, with its window
	 */
	hcDTrajectory(const hcDTrajectory &other);

	/*!	\brief as the copy, taking the other's data and line
	 * 	\param	other	the line moved from
	 */
	hcDTrajectory(hcDTrajectory &&other) noexcept;

	~hcDTrajectory() override = default;						/*!< \brief the line and any owned data go			*/

	/*!	\brief as the copy constructor
	 * 	\param	other	the line to copy, with its window
	 * 	\return	this line
	 */
	hcDTrajectory &operator=(const hcDTrajectory &other);

	/*!	\brief as the move constructor
	 * 	\param	other	the line moved from
	 * 	\return	this line
	 */
	hcDTrajectory &operator=(hcDTrajectory &&other) noexcept;

	/*!	\brief moves the window to a date, and redraws, once an end is more than 10 days off
	 * 	\param	date	the date
	 * 	\return	whether the line was redrawn; false, reported, without points
	 */
	[[nodiscard]] bool update(const hcDate &date);

	/*!	\brief the trajectory shown
	 * 	\return	its own when it owns one, else the wrapped
	 */
	[[nodiscard]] const hcTrajectory &trajectory() const	{ return *wrapped; }

	/*!	\brief whether it owns the trajectory shown
	 * 	\return	true for a line of a file
	 */
	[[nodiscard]] bool ownsTrajectory() const				{ return ownsData; }

	/*!	\brief the window's first point
	 * 	\return	its index
	 */
	[[nodiscard]] uint firstShown() const					{ return posFirst; }

	/*!	\brief the window's last point
	 * 	\return	its index
	 */
	[[nodiscard]] uint lastShown() const					{ return posLast; }

	// --------
	// the trajectory shown
	// --------

	/*!	\brief hcTrajectory::save() of the trajectory shown
	 * 	\param	filename	the file
	 * 	\return	false, reported, if the file cannot be opened, or there are no points
	 */
	bool save(const std::string &filename) const override;

	/*!	\brief hcTrajectory::changeCadance() of the trajectory shown; the line is not redrawn
	 * 	\param	cadance		the least time between two points kept, seconds
	 * 	\return	false, reported, for a trajectory without points
	 */
	bool changeCadance(uint cadance) override;

	/*!	\brief hcTrajectory::evaluateAtIndex() of the trajectory shown
	 * 	\param	index	the point, from 0
	 * 	\return	cartesian, in metres, HAE J2000
	 */
	[[nodiscard]] Vec3D evaluateAtIndex(uint index) const override;

	/*!	\brief hcTrajectory::evaluateAt() of the trajectory shown
	 * 	\param	date	the date
	 * 	\return	cartesian, in metres, HAE J2000
	 */
	[[nodiscard]] Vec3D evaluateAt(const hcDate &date) const override;

	/*!	\brief hcTrajectory::getNumDataPoints() of the trajectory shown
	 * 	\return	the number of points
	 */
	[[nodiscard]] uint getNumDataPoints() const override;

	/*!	\brief hcTrajectory::getDate() of the trajectory shown
	 * 	\param	index	the point, from 0
	 * 	\return	its date
	 */
	[[nodiscard]] hcDate getDate(uint index) const override;

private:

	hcTrajectory *wrapped = this;	/*!< \brief the trajectory shown: this one's own when it owns, else elsewhere	*/
	bool ownsData = true;			/*!< \brief whether it owns the trajectory shown: wrapped is this				*/

	uint posFirst = 0;				/*!< \brief the window's first point											*/
	uint posLast = 0;				/*!< \brief the window's last point												*/

	void showAll();					/*!< \brief the window over the whole trajectory, drawn							*/
	void initDrawables();			/*!< \brief the line made anew from the window									*/
};
#endif

/*!	\brief a directory of STEREO HEEQ files, one a year, joined into one trajectory file
 * 	\param	dir				the directory: the files named *YYYY_HEEQ*, in the format convertStereo() reads, are read
 * 							once each, in the order of their years; others are left out
 * 	\param	trajectoryFile	the file to write, in the project's format without comment lines, nor thinned
 * 	\return	false, reported, if the file cannot be opened or no position was read
 */
[[nodiscard]] bool createSTEREOtrajectoryFromHEEQ(const std::string &dir, const std::string &trajectoryFile);

/*!	\brief a trajectory file evaluated at regular steps, from its first date to its last at most
 * 	\param	infile			a file of the project's format
 * 	\param	outfile			the file to write, in the project's format without comment lines
 * 	\param	timeIncrement	the time between steps, seconds
 *
 * 	A file without points is reported, and nothing is written.
 */
void reduceTrajectory(const std::string &infile, const std::string &outfile, uint timeIncrement);

#endif // HCTRAJECTORY_H
