#ifndef FOOTPOINTDATA_H
#define FOOTPOINTDATA_H

#include "src/enum.h"
#include "src/pfssSolutionInfo.h"
#include "engine/imageStatistics.h"

#include <limits>
#include <string>

/*!	\file
 * 	\brief one record of the EUV footpoint analysis, a line of its record file, and the file's upkeep
 *
 * 	pfssSolution's EUV analysis (PFSSsolution::EUVanalysis) compares an EUV map with a solution: the brightness at
 * 	the footpoints of the open field lines (mapped back from the source surface), at the photosphere's open and
 * 	closed field lines (mapped forward), at as many random pixels, all within a latitude band. A FootpointData
 * 	holds one such comparison; a record file holds one per line (PFSSsolution::insertFootpointData). The plan and
 * 	report are under refactor/units/src/footpointData/.
 */

/*!	\brief clears a record file of duplicate records - the same key, FootpointData::operator==() - and sorts it;
 * 		   each duplicate is printed to stdout. Blank lines are dropped; a line that is no record is reported and
 * 		   kept as it is, after the records. Parked: nothing calls it
 * 	\param	fn	the record file, rewritten
 */
void clearDuplicateEntriesFromFootpointFile(const std::string &fn);

/*!	\brief sorts a record file's records, duplicates kept; blank lines dropped, a line that is no record reported
 * 		   and kept after the records. Parked: written when it was kept (it was empty)
 * 	\param	fn	the record file, rewritten
 */
void sortFootpointFile(const std::string &fn);

/*!	\brief one comparison of an EUV map with a PFSS solution: what was compared, and the brightness found
 *
 * 	**The key** - what makes two records the same, operator==() - is the solution, the mapping's resolution and
 * 	maximum sine latitude, the latitude threshold and the wavelength; the results are not part of it. Records sort
 * 	by the same fields, in that order.
 *
 * 	**The line** (toString(), fromString()): 130 fields separated by blanks - the wavelength; the solution's ten as
 * 	PFSSsolutionInfo::toString() writes them (rotation, method, observatory, source surface, ellipticity, SHC order,
 * 	grid points r, theta, phi, the magnetogram's maximum sine latitude); the mapping's points in theta and phi, its
 * 	maximum sine latitude, the threshold, the EUV map's pixels in theta and phi and its invalid pixels, the two
 * 	ratios; then five statistics of 22 fields (ImageStatistics::toString()): the EUV map, the footpoints, the open
 * 	and the closed field lines, the random pixels. Decimals have four places. The line holds neither the model nor
 * 	the group nor a daily ID: a record read back is PFSS's and Kiel's (FD2, refactor/BUGS.md, deferred).
 *
 * 	A value: copies are independent. The comparisons are not const: PFSSsolutionInfo's, which they use, are not yet.
 */
class FootpointData
{
public:

	PFSSsolutionInfo solutionInfo;		/*!< \brief the solution compared											*/
	ImageStatistics statsEUVcopy;		/*!< \brief the EUV map within the latitude band								*/
	ImageStatistics statsFoot;			/*!< \brief the EUV map at the open field lines' footpoints					*/
	ImageStatistics statsOpen;			/*!< \brief the EUV map at the photosphere's open field lines				*/
	ImageStatistics statsClosed;		/*!< \brief the EUV map at the photosphere's closed field lines				*/
	ImageStatistics statsRandMean;		/*!< \brief the EUV map at as many random pixels as footpoints, averaged over runs	*/
	uint mapNumTheta			= 0;	/*!< \brief the mapping's points in theta									*/
	uint mapNumPhi				= 0;	/*!< \brief the mapping's points in phi										*/
	hcFloat mapMaxSinLat		= 1.0;	/*!< \brief the grid's maximum sine latitude									*/
	hcFloat latThresh			= std::numeric_limits<hcFloat>::infinity();
										/*!< \brief the latitude band, |latitude| up to this, rad; infinity: none		*/
	euvID wavelength			= WUNKNOWN;	/*!< \brief the EUV map's wavelength									*/
	uint euvNumTheta			= 0;	/*!< \brief the EUV map's pixels in theta (its height)						*/
	uint euvNumPhi				= 0;	/*!< \brief the EUV map's pixels in phi (its width)							*/
	uint euvNumInvalidPixels	= 0;	/*!< \brief the EUV map's pixels without data, whatever their latitude		*/
	hcFloat ratioRand			= 0.0;	/*!< \brief the footpoints' mean brightness over the random pixels'			*/
	hcFloat ratioOC				= 0.0;	/*!< \brief the open field lines' mean brightness over the closed ones'		*/

	FootpointData() = default;			/*!< \brief no solution, no wavelength, no latitude band						*/

	/*!	\brief a record from its line
	 * 	\param	line	as toString() writes it; a line that is no record is reported, and the defaults stay
	 */
	explicit FootpointData(const std::string &line);

	/*!	\brief a record of an analysis
	 * 	\param	info			the solution
	 * 	\param	euv				the EUV map's statistics within the band
	 * 	\param	footpoints		at the open field lines' footpoints
	 * 	\param	open			at the photosphere's open field lines
	 * 	\param	closed			at its closed field lines
	 * 	\param	random			at random pixels
	 * 	\param	mapTheta		the mapping's points in theta
	 * 	\param	mapPhi			the mapping's points in phi
	 * 	\param	mapSinLatMax	the grid's maximum sine latitude
	 * 	\param	threshold		the latitude band, rad
	 * 	\param	wl				the wavelength
	 * 	\param	euvTheta		the EUV map's pixels in theta
	 * 	\param	euvPhi			the EUV map's pixels in phi
	 * 	\param	invalidPixels	the EUV map's pixels without data
	 * 	\param	randomRatio		the footpoints' mean over the random pixels'
	 * 	\param	openClosedRatio	the open field lines' mean over the closed ones'
	 */
	FootpointData(	const PFSSsolutionInfo &info, const ImageStatistics &euv, const ImageStatistics &footpoints,
					const ImageStatistics &open, const ImageStatistics &closed, const ImageStatistics &random,
					uint mapTheta, uint mapPhi, hcFloat mapSinLatMax, hcFloat threshold, euvID wl,
					uint euvTheta, uint euvPhi, uint invalidPixels, hcFloat randomRatio, hcFloat openClosedRatio);

	/*!	\brief whether two records are of the same analysis: the key (the class's description); the maximum sine
	 * 		   latitudes and thresholds within 1E-6
	 * 	\param	other	the other record
	 * 	\return	whether the keys are the same
	 */
	bool operator==(const FootpointData &other) const;

	/*!	\brief whether this record sorts after another: by solution, the mapping's points in theta and phi, its
	 * 		   maximum sine latitude, the threshold, the wavelength - each compared exactly
	 * 	\param	other	the other record
	 * 	\return	whether it sorts after
	 */
	bool operator>(const FootpointData &other) const;

	/*!	\brief whether this record sorts before another: neither after it nor the same
	 * 	\param	other	the other record
	 * 	\return	whether it sorts before
	 */
	bool operator<(const FootpointData & other) const;

	/*!	\brief after another, or the same
	 * 	\param	other	the other record
	 * 	\return	operator>() or operator==()
	 */
	bool operator>=(const FootpointData &other) const;

	/*!	\brief before another, or the same
	 * 	\param	other	the other record
	 * 	\return	operator<() or operator==()
	 */
	bool operator<=(const FootpointData & other) const;

	/*!	\brief reads the record from its line (the class's description), model PFSS and group Kiel
	 * 	\param	line	the line; fields after the 130th are ignored
	 * 	\return	whether it was a record; if not it is reported and nothing changes
	 */
	[[nodiscard]] bool fromString(const std::string &line);

	/*!	\brief the record's line (the class's description)
	 * 	\return	the line, without a newline
	 */
	[[nodiscard]] std::string toString() const;

	void dump() const;		/*!< \brief prints the record to stdout												*/
};

#endif
