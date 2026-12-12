#ifndef SYNPHOTMAGFIELD_H
#define SYNPHOTMAGFIELD_H

#include "engine/hcTime.h"
#include "engine/hcImageFITS.h"

#include "src/carRotInfo.h"
#include "src/enum.h"

#include <compare>

class SphericalGrid;

/*!	\file
 * 	\brief a synoptic photospheric magnetogram - read from the observatories' files, in Gauss - and its record
 *
 * 	The PFSS solver's lower boundary (pfss, pfssSolution); every stored solution carries its SynopticInfo. The plan and
 * 	the report are under refactor/units/src/synPhotMagfield/.
 */

/*!	\brief a synoptic magnetogram's record: the rotation (crInfo), the instrument, the latitude format and range
 *
 * 	A value; ordered by rotation, instrument, latitude range, day and format (SP6). **Binary layout** (exportBinary(),
 * 	part of every stored solution through PFSSsolutionInfo): the float size (uint), crInfo's record, the instrument
 * 	and the day (uint each), the format (one byte), maxSinLat in the float size - 73 bytes for doubles.
 */
class SynopticInfo : public crInfo{
public:

	originID instrument = ORIGIN_UNKNOWN;		/*!< \brief the observatory, or ORIGIN_OWN for the program's own maps	*/
	uint dailyID = 0;							/*!< \brief a daily map's number - the file's for MDI, yyyymmdd for VER; 0 for a rotation's	*/
	bool sinLatFormat = true;					/*!< \brief rows equally spaced in sine latitude - every loader's	*/
	hcFloat maxSinLat = 1.0;					/*!< \brief sine latitude of the northern row's centre; the southern's is minus it	*/

	SynopticInfo() = default;					/*!< \brief an unknown instrument's full range, rotation 0				*/

	/*!	\brief a record
	 * 	\param	id			the instrument
	 * 	\param	maxSinLatIn	the northern row's sine latitude
	 * 	\param	CRnumIn		the Carrington rotation; its dates are looked up (crInfo)
	 * 	\param	dailyIDIn	a daily map's number, 0 for a rotation's
	 */
	SynopticInfo(originID id, hcFloat maxSinLatIn, uint CRnumIn, uint dailyIDIn=0);

	/*!	\brief the order: rotation, instrument, latitude range, day, format
	 * 	\param	other	the other record
	 * 	\return	the order; unordered for a NaN latitude
	 */
	std::partial_ordering operator<=>(const SynopticInfo &other) const;

	/*!	\brief equal in everything the order compares
	 * 	\param	other	the other record
	 * 	\return	whether they are equal
	 */
	bool operator==(const SynopticInfo &other) const;

	/*!	\brief the record in binary, as the class describes it
	 * 	\param	stream	the binary stream
	 * 	\return	whether crInfo's part was written
	 */
	bool exportBinary(std::ofstream &stream) const;

	/*!	\brief a record as exportBinary() wrote it, the latitude in either float size (SP1)
	 * 	\param	stream	the binary stream
	 * 	\return	false for a float size other than 4 or 8, or a record cut off
	 */
	bool importBinary(std::ifstream &stream);

	void clear();								/*!< \brief as a default record										*/

	/*!	\brief cleared, then set
	 * 	\param	id			the instrument
	 * 	\param	maxSinLatIn	the northern row's sine latitude
	 * 	\param	CRnumIn		the Carrington rotation
	 * 	\param	dailyIDIn	a daily map's number
	 */
	void init(originID id, hcFloat maxSinLatIn, uint CRnumIn, uint dailyIDIn);

	/*!	\brief the record to stdout
	 * 	\param	indent	spaces before each line
	 */
	void dump(uint indent=0) const;
};

/*!	\brief a synoptic photospheric magnetogram in Gauss (1 G = 1e-4 T = 100 uT): an hcImageFITS of the line-of-sight
 * 	field, columns in Carrington longitude, rows equally spaced in sine latitude between +-synInfo.maxSinLat
 *
 * 	**Loading.** load() tells the instrument from the file's name (filenames) and opens it: WSO's text charts
 * 	(converted through a FITS file next to them, removed after) and converted ones, NSO's KPVT and GONG, SOHO's MDI and
 * 	its daily maps, SDO's HMI, the VER daily maps, and the program's own. Each reads the rotation from the name, the
 * 	latitude range from the keys, and crops the rows nearest the poles (one to fifty, by instrument).
 *
 * 	**For the solver.** remeshImage() puts it on the solver's grid and removeMonopole() makes its net flux zero; save()
 * 	writes it as its own format, with the keys openOwnFormat() reads.
 *
 * 	Not copied (SP2: the copies ended the program). One map is not shared between threads: only hcImageFITS's file
 * 	access is locked, not the pixels.
 */
class SynPhotMagfield : public hcImageFITS{
public:

	SynopticInfo synInfo;							/*!< \brief the map's record						*/

    SynPhotMagfield() = default;                   	/*!< \brief no map									*/
    SynPhotMagfield(const SynPhotMagfield &other) = delete;	/*!< \brief not copied (SP2: it ended the program)	*/

    SynPhotMagfield &operator=(const SynPhotMagfield &other) = delete;	/*!< \brief not copied (SP2)		*/

    /*!	\brief a map, opened by the instrument its name tells
     * 	\param	path		the file
     * 	\return	whether it was opened; false, reported, for an unknown instrument
     */
    bool load(				const std::string &path) override;

    /*!	\brief an NSO KPVT map ("m<rotation>f.fits"): the full sine range, scaled by cos(latitude), a row cropped at each pole
     * 	\param	path		the file
     * 	\return	whether it was opened; false, reported, without BSCALE or BZERO
     */
    bool openKPVT(			const std::string &path);

    /*!	\brief a WSO text chart, converted to a FITS file next to it, opened, the FITS removed
     * 	\param	path		the chart ("WSO.<rotation>.F.txt")
     * 	\return	whether it was opened
     */
    bool openWSO(			const std::string &path);

    /*!	\brief a converted WSO chart ("WSO.<rotation>.F.txt.fits"): sine latitude to 14.5/15
     * 	\param	path		the file
     * 	\return	whether it was opened
     */
    bool openWSOconverted(	const std::string &path);

    /*!	\brief a SOHO MDI map ("*.<rotation>.fits"): scaled by BSCALE and BZERO, the range from CDELT2, 15 rows cropped
     * 	at each pole
     * 	\param	path		the file
     * 	\return	whether it was opened; false, reported, without CDELT2, BSCALE or BZERO
     */
    bool openSOHOMDI(		const std::string &path);

    /*!	\brief a daily SOHO MDI map ("mdisynop.<number>.fits"): shifted to its rotation's start by LON_LAST, 10 rows
     * 	cropped at each pole
     * 	\param	path		the file
     * 	\return	whether it was opened; false, reported, without CDELT2, LON_LAST or LON_FRST
     */
    bool openSOHOMDI_DAILY(	const std::string &path);

    /*!	\brief an NSO GONG map ("c<rotation>_*"): the range from CDELT2, a row cropped at each pole
     * 	\param	path		the file
     * 	\return	whether it was opened; false, reported, without CDELT2
     */
    bool openNSOGONG(		const std::string &path);

    /*!	\brief an SDO HMI map ("hmi.synoptic_ml*.<rotation>*.fits"): the range from CDELT2, 15 rows cropped at each pole
     * 	\param	path		the file
     * 	\return	whether it was opened; false, reported, without CDELT2
     */
    bool openSDOHMI(		const std::string &path);

    /*!	\brief a VER daily map ("verdaily<yyyymmdd>.fits"): the rotation of its noon, the full sine range, 50 rows
     * 	cropped at each pole
     * 	\param	path		the file
     * 	\return	whether it was opened
     */
    bool openVerDAILY(		const std::string &path);

    /*!	\brief one of the program's own maps ("*<rotation>_<instrument>_*.fits"), as save() wrote it
     * 	\param	path		the file
     * 	\return	whether it was opened; false, reported, without MAXSINLA and MINSINLA or for an unknown instrument
     */
    bool openOwnFormat(		const std::string &path);

    /*!	\brief parked: a line-of-sight map from a grid's lowest shell - unfinished, no caller
     * 	\param	grid	the grid
     * 	\return	true
     */
    bool createLOSfromGrid(const SphericalGrid &grid);

    /*!	\brief parked: an artificial dipole - a stub that writes zeros, no caller
     * 	\param	dipole		the dipole's strength, unused
     * 	\param	numTheta	the rows
     * 	\param	numPhi		the columns
     * 	\param	maxSinLat	the northern row's sine latitude; 0 for the rows' default
     * 	\param	minSinLat	the southern row's; 0 for the default
     * 	\return	false, reported, for a range beyond what the rows allow
     */
    bool loadDipole(hcFloat dipole, uint numTheta, uint numPhi,
    				hcFloat maxSinLat=0.0, hcFloat minSinLat=-0.0);

    /*!	\brief the net flux taken out: the mean, weighted by 1/sin(theta), subtracted from every pixel - only when built
     * 	with REMOVEMONOPOLE (the project's default)
     */
    void removeMonopole();

    /*!	\brief the map on a new grid, then its monopole removed
     * 	\param	newWidth	the columns
     * 	\param	newHeight	the rows
     * 	\param	scaleMethod	0 and 1: sine-latitude rescaling (not to be used); 2-7: box, bilinear, bicubic, B-spline,
     * 						Catmull-Rom, Lanczos3 filters
     * 	\return	false, reported, the map kept, for no map, a size of 0, another method or a failed rescale (SP3)
     */
    bool remeshImage(uint newWidth, uint newHeight, uint scaleMethod);

    /*!	\brief rows taken off at both poles, the sine-latitude spacing kept and the range narrowed
     * 	\param	numPixelsToCrop	the rows at each pole; refused, reported, when nothing would be left
     */
    void cropPolesFromImage(uint numPixelsToCrop);

    /*!	\brief a WSO text chart - 72 longitudes of 30 latitudes in micro Tesla, a "CT" line starting each - as a map in
     * 	Gauss, mirrored in both axes, saved as FITS (SP4: each number read as written)
     * 	\param	infile	the chart
     * 	\param	outfile	the FITS file written
     * 	\return	false, reported, when the chart cannot be opened
     */
    bool convertWSOtxtToWSOfits(const std::string &infile, const std::string &outfile);

    /*!	\brief the map as FITS with its keys: IMGMN01, IMGMIN01, IMGMAX01, CDELT1 (2 pi / width), CDELT2, MAXSINLA,
     * 	MINSINLA and BUNIT (GAUSS)
     * 	\param	path		the file
     * 	\return	false, reported, when it cannot be saved or a pixel is NaN (SP5; its keys then unwritten)
     */
    bool save(const std::string &path) override;

    void dump() const;								/*!< \brief the record and the size to stdout		*/
};

#endif
