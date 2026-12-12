#ifndef MAGMAPPING_H
#define MAGMAPPING_H

#include "src/magline.h"
#include "src/laplaceSolver.h"
#include "src/pfssSolutionInfo.h"

#include <string>
#include <vector>

#ifdef GUI
#include "src/instrument.h"
#include "engine/hcOrbit.h"
#include "engine/hcImage.h"
#include "engine/hcTime.h"
#include "engine/math/hcVec.h"
#endif

/*!	\file
 * 	\brief a magnetic mapping: a field line traced through a PFSS solution from every pixel of a lattice at one height,
 * 	stored in binary and exported as images and text
 *
 * 	Made, stored and exported by PFSSsolution; loaded by DPFSSsolution and the heliospheric field; read by the EUV
 * 	images and converted by EllipticalGrid; drawn by DMagMapping, which derives from it. The plan and the report are
 * 	under refactor/units/src/magMapping/.
 */

/*!	\brief a text mapping (MagMapping::exportASCII()) as a polarity bitmap, \<path\>.bmp: a pixel per line, north up,
 * 	red negative, green positive, blue closed, black invalid
 * 	\param	path	the text mapping; its rows are told by the longitude returning to 0
 * 	\return	whether the file exists and holds full rows of pixels (reported if not); the bitmap's writing is not asked
 */
bool convertMagMap2bmp(const std::string &path);

#ifdef GUI
/*!	\brief blends black into a synoptic image where it is within a degree of the ecliptic, as the Earth saw the Sun in a
 * 	Carrington rotation: each column at the time its longitude faced the Earth
 * 	\param	img				the image, a column per longitude from 0, its top row northernmost
 * 	\param	maxSinLat		the sine of its northernmost latitude, the southernmost its negative
 * 	\param	sinLatFormat	rows spaced in sine latitude (true) or in latitude
 * 	\param	crNum			the rotation
 */
void drawEcliptic(hcImageRGBA &img, hcFloat maxSinLat, bool sinLatFormat, uint crNum);
#endif

class SphericalGrid;
class hcProgress;

/*!	\brief a magnetic mapping: a field line traced through a PFSS solution from every pixel of a lattice at one height
 *
 * 	**Lattice.** numTheta rows from north to south, from latitude asin(maxSinLat) to its negative, spaced in sine
 * 	latitude (sinLatFormat) or in latitude; numPhi columns from longitude 0 eastward, 2 pi / numPhi apart. Pixel (j, k)
 * 	is row j, column k; its coordinates are (r, theta, phi), r the mapping's height (m) and theta the colatitude.
 *
 * 	**Coordinates.** createAtHeight() traces in the solver grid's computational coordinates: the height is in them
 * 	(compCoords) or in world coordinates, converted for an elliptical grid; an elliptical grid's mapping is converted
 * 	to spherical coordinates after tracing (EllipticalGrid::convertMagMapping()). The lines' samples are as Magline
 * 	keeps them.
 *
 * 	**Binary file** (exportBinary(), importBinary()): sizeof(hcFloat) as a uint; the solution's PFSSsolutionInfo
 * 	record; sinLatFormat (bool), maxSinLat (float of that size), compCoords (bool), numTheta and numPhi (uint), the
 * 	height (float); the pixels' coordinates, r, theta, phi each, row by row; then the lines as Magline::exportBinary()
 * 	writes them, row by row. Files of either float size are read.
 *
 * 	**Public data.** The solution's description, the lattice and the lines are public, as the callers read them;
 * 	init() keeps the invariant maglines.size() == numTheta * numPhi, which writing the sizes directly breaks. The
 * 	coordinates and the height are private: setCoords() checks the pixel.
 *
 * 	**Value type.** Copied and moved with its lines; virtual for DMagMapping. createAtHeight_MP() traces the lines on
 * 	NUMTHREADS threads, each line by one; the mapping itself is not thread-safe.
 */
class MagMapping{
public:

	PFSSsolutionInfo info;			/*!< \brief the solution the lines are traced through						*/
	bool sinLatFormat	= true;		/*!< \brief rows spaced in sine latitude (true) or in latitude					*/
	hcFloat maxSinLat	= 0.0;		/*!< \brief the sine of the northernmost row's latitude; the southernmost's is its negative	*/
	bool compCoords		= true;		/*!< \brief the height in the grid's computational coordinates (true) or in world coordinates	*/
    uint numTheta		= 0;		/*!< \brief rows, north to south												*/
	uint numPhi			= 0;		/*!< \brief columns, eastward from longitude 0									*/
	std::vector<Magline> maglines;	/*!< \brief a line a pixel, row by row; empty until computed or read			*/

    MagMapping() = default;			/*!< \brief no pixels, not computed												*/

    /*!	\brief a copy, with its own lines
     * 	\param	other	the mapping
     */
    MagMapping(const MagMapping &other) = default;

    /*!	\brief takes the lines over
     * 	\param	other	the mapping, left valid
     */
    MagMapping(MagMapping &&other) noexcept = default;

    /*!	\brief a lattice of untraced lines, as init() makes it
     * 	\param	infoIn			the solution
     * 	\param	sinLatFormatIn	rows spaced in sine latitude (true) or in latitude
     * 	\param	compCoordsIn	the height in computational coordinates
     * 	\param	maxSinLatIn		the sine of the northernmost row's latitude
     * 	\param	numThetaIn		rows
     * 	\param	numPhiIn		columns
     * 	\param	heightIn		r of every pixel (m)
     */
    MagMapping(	const PFSSsolutionInfo &infoIn,
    			bool sinLatFormatIn,
    			bool compCoordsIn,
    			hcFloat maxSinLatIn,
    			uint numThetaIn,
    			uint numPhiIn,
    			hcFloat heightIn);

    virtual ~MagMapping() = default;	/*!< \brief virtual for DMagMapping										*/

    /*!	\brief becomes a copy, with its own lines
     * 	\param	other	the mapping
     * 	\return	this
     */
    MagMapping &operator=(const MagMapping &other) = default;

    /*!	\brief takes the lines over
     * 	\param	other	the mapping, left valid
     * 	\return	this
     */
    MagMapping &operator=(MagMapping &&other) noexcept = default;

    /*!	\brief a pixel's line
     * 	\param	indTheta	the row
     * 	\param	indPhi		the column
     * 	\return	the line; out of the lattice the first one, reported; without lines an empty line, reported, emptied
     * 			again at each such call
     */
    Magline &operator()(uint indTheta, uint indPhi);

    /*!	\brief a pixel's line
     * 	\param	indTheta	the row
     * 	\param	indPhi		the column
     * 	\return	the line; out of the lattice the first one, reported; without lines an empty line, reported
     */
    const Magline &operator()(uint indTheta, uint indPhi) const;

    /*!	\brief becomes a lattice of untraced lines, its pixels' coordinates set
     * 	\param	infoIn			the solution
     * 	\param	sinLatFormatIn	rows spaced in sine latitude (true) or in latitude
     * 	\param	compCoordsIn	the height in computational coordinates
     * 	\param	maxSinLatIn		the sine of the northernmost row's latitude
     * 	\param	numThetaIn		rows, at least 2
     * 	\param	numPhiIn		columns
     * 	\param	heightIn		r of every pixel (m)
     */
    void init(	const PFSSsolutionInfo &infoIn,
    			bool sinLatFormatIn,
    			bool compCoordsIn,
    			hcFloat maxSinLatIn,
    			uint numThetaIn,
    			uint numPhiIn,
    			hcFloat heightIn);

    [[nodiscard]] bool isComputed() const;	/*!< \brief whether it has lines \return true when traced, read, or made by init()	*/

    [[nodiscard]] uint getNumTheta() const;	/*!< \brief the rows \return numTheta									*/
    [[nodiscard]] uint getNumPhi() const;	/*!< \brief the columns \return numPhi									*/

    /*!	\brief a pixel's coordinates
     * 	\param	j	the row, in the lattice
     * 	\param	k	the column, in the lattice
     * 	\return	r (m), theta, phi
     */
    [[nodiscard]] Vec3D getCoords(uint j, uint k) const;

    /*!	\brief sets a pixel's coordinates
     * 	\param	j		the row
     * 	\param	k		the column
     * 	\param	coord	r (m), theta, phi
     * 	\return	whether the pixel is in the lattice; reported if not
     */
    bool setCoords(uint j, uint k, const Vec3D &coord);

    [[nodiscard]] hcFloat getHeight() const;	/*!< \brief the pixels' r \return the height (m)						*/

    /*!	\brief writes the binary file (class documentation), its folders made
     * 	\param	filename	the file, replaced
     * 	\return	whether its folders could be made and the solution's record and every line were written
     */
    bool exportBinary(const std::string &filename);

    /*!	\brief becomes the mapping of a binary file (class documentation), in either float size
     * 	\param	filename	the file
     * 	\return	whether it exists and was read whole; cut off in its header the mapping is left as it was, cut off after
     * 			it the mapping holds what was read (both reported)
     */
    bool importBinary(const std::string &filename);

    /*!	\brief how far the photospheric footpoints of two mappings of one lattice lie apart: meant for mappings from
     * 	the source surface down
     * 	\param	other	the other mapping
     * 	\return	the squared distance of the lines' lowest samples, (d theta)^2 + (d phi)^2 with d phi the shorter way
     * 			round, summed over the pixels valid in both and divided by all pixels (rad^2); 0 when the lattices
     * 			differ in size or in a pixel's coordinates (reported)
     */
    [[nodiscard]] hcFloat diffFootpoints(const MagMapping &other) const;

    /*!	\brief the open magnetic flux through the mapping's height: per open line, |B_r| where it crosses its pixel
     * 	times the pixel's area, r^2 d theta d phi, the row's bounds halfway to its neighbours in sine latitude
     * 	\return	the flux, in the field's unit times m^2; the lines that do not cross their pixel are left out (reported)
     */
    [[nodiscard]] hcFloat getOpenFlux() const;

    /*!	\brief traces the lattice through a solution, on NUMTHREADS threads if more than one, and reports how long
     * 	it took
     * 	\param	infoIn			the solution's description
     * 	\param	solver			its solver, computed
     * 	\param	heightIn		r of every pixel (m)
     * 	\param	numThetaIn		rows; 0 takes the grid's rows, columns, northernmost sine latitude and spacing
     * 	\param	numPhiIn		columns
     * 	\param	maxSinLatIn		the sine of the northernmost row's latitude
     * 	\param	sinLatFormatIn	rows spaced in sine latitude (true) or in latitude
     * 	\param	compCoordsIn	the height in the grid's computational coordinates (true) or in world coordinates
     * 	\return	false when the solver has not computed (reported); else true
     */
    virtual bool createAtHeight(	const PFSSsolutionInfo &infoIn,LaplaceSolver &solver, hcFloat heightIn,
    								uint numThetaIn, uint numPhiIn, hcFloat maxSinLatIn, bool sinLatFormatIn, bool compCoordsIn);

    /*!	\brief createAtHeight(), telling a progress the share of the lines traced and asking it, before each line,
     * 	whether to stop
     * 	\param	infoIn			the solution's description
     * 	\param	solver			its solver, computed
     * 	\param	heightIn		r of every pixel (m)
     * 	\param	numThetaIn		rows; 0 takes the grid's rows, columns, northernmost sine latitude and spacing
     * 	\param	numPhiIn		columns
     * 	\param	maxSinLatIn		the sine of the northernmost row's latitude
     * 	\param	sinLatFormatIn	rows spaced in sine latitude (true) or in latitude
     * 	\param	compCoordsIn	the height in the grid's computational coordinates (true) or in world coordinates
     * 	\param	progress		whom to tell and ask; none: createAtHeight()
     * 	\return	false when the solver has not computed (reported) or the tracing was stopped - the mapping then
     * 			holds lines that were not traced and is not to be used; else true
     */
    bool createAtHeightReporting(const PFSSsolutionInfo &infoIn, LaplaceSolver &solver, hcFloat heightIn,
    							 uint numThetaIn, uint numPhiIn, hcFloat maxSinLatIn, bool sinLatFormatIn, bool compCoordsIn,
    							 hcProgress *progress);

    /*!	\brief traces the lattice on the calling thread; as createAtHeight() with the lattice given, without the
     * 	elliptical grid's conversion
     * 	\param	infoIn			the solution's description
     * 	\param	solver			its solver, computed
     * 	\param	heightIn		r of every pixel (m)
     * 	\param	numThetaIn		rows
     * 	\param	numPhiIn		columns
     * 	\param	maxSinLatIn		the sine of the northernmost row's latitude
     * 	\param	sinLatFormatIn	rows spaced in sine latitude (true) or in latitude
     * 	\param	compCoordsIn	the height in computational coordinates
     * 	\param	progress		as createAtHeightReporting() takes it
     * 	\return	false when stopped; else true
     */
    bool createAtHeight_SP(const PFSSsolutionInfo &infoIn, LaplaceSolver &solver, hcFloat heightIn, uint numThetaIn, uint numPhiIn,
               	   	   	   hcFloat maxSinLatIn, bool sinLatFormatIn, bool compCoordsIn, hcProgress *progress = nullptr);

    /*!	\brief traces the lattice on NUMTHREADS threads, the calling one among them, each taking the next line from a
     * 	shared counter; a thread that cannot be started is reported and its lines taken by the others
     * 	\param	infoIn			the solution's description
     * 	\param	solver			its solver, computed
     * 	\param	heightIn		r of every pixel (m)
     * 	\param	numThetaIn		rows
     * 	\param	numPhiIn		columns
     * 	\param	maxSinLatIn		the sine of the northernmost row's latitude
     * 	\param	sinLatFormatIn	rows spaced in sine latitude (true) or in latitude
     * 	\param	compCoordsIn	the height in computational coordinates
     * 	\param	progress		as createAtHeightReporting() takes it
     * 	\return	false when stopped; else true
     */
    bool createAtHeight_MP(const PFSSsolutionInfo &infoIn, LaplaceSolver &solver, hcFloat heightIn, uint numThetaIn, uint numPhiIn,
                           hcFloat maxSinLatIn, bool sinLatFormatIn, bool compCoordsIn, hcProgress *progress = nullptr);

    /*!	\brief the text export's header: the program, the time, the columns and the heights
     * 	\param	baseHeight		the mapping's height (m)
     * 	\param	otherHeights	the further heights a line's crossings are listed at (m)
     * 	\param	numHeights		how many
     * 	\param	lowerR			the photosphere's r (m)
     * 	\param	upperR			the source surface's r (m)
     * 	\return	its lines, each starting with '#'
     */
    [[nodiscard]] std::string createMappingHeader(hcFloat baseHeight, const hcFloat *otherHeights, uint numHeights, hcFloat lowerR, hcFloat upperR) const;

    /*!	\brief the solution's parameters as the field and expansion-factor images' FITS comment, an elliptical
     * 	solution's warnings first
     * 	\return	the comment
     */
    [[nodiscard]] std::string getExpansionFactorComment() const;

    /*!	\brief writes the polarity bitmap, a pixel per line, north up, in the line kinds' colours (Magline), under
     * 	the name getFilename_magMappingImg() gives
     * 	\return	whether it has lines and the file did not exist (reported) and was written
     */
    bool exportImagePolarity() const;

    /*!	\brief writes a bitmap of the lattice's size with each valid line's lowest sample - its photospheric foot -
     * 	at its longitude and sine latitude, in the line's kind's colour; feet outside the lattice's band are left out
     * 	\param	filename	the file, its folders made
     * 	\return	whether it has lines and the file was written
     */
    bool exportImageFootpoint(const std::string &filename) const;

    /*!	\brief writes the text mapping: the header, then a line per pixel, row by row - its coordinates, its line's
     * 	kind (P, N, C, I), the line's ends' theta and phi, and for each further height the line's crossings
     * 	\param	filename		the file, its folders made, replaced
     * 	\param	heights			the further heights (m); null with numHeights 0
     * 	\param	numHeights		how many
     * 	\param	lowerR			the photosphere's r, for the header (m)
     * 	\param	sourceSurfaceR	the source surface's r, for the header (m)
     * 	\return	whether it has lines and the file could be opened (reported if not)
     */
    bool exportASCII(const std::string &filename, const hcFloat *heights, uint numHeights, hcFloat lowerR, hcFloat sourceSurfaceR) const;

    /*!	\brief writes the FITS image of the lines' expansion factors, B r^2 at the lower end over B r^2 at the upper,
     * 	0 for closed and invalid lines, north up, with the solution's comment and sine-latitude world coordinates,
     * 	under the name getFilename_magMappingExpansion() gives
     * 	\return	whether it has lines and the file did not exist (reported) and was saved
     */
    bool exportExpansionFactorImage() const;

    /*!	\brief writes three FITS images of the field at the pixels - B_r, B_theta, B_phi in Gauss, the field at the
     * 	line's sample at its pixel, 0 for invalid lines - with the solution's comment and sine-latitude world
     * 	coordinates, under the names getFilename_magMappingMagfield_r() and its siblings give
     * 	\return	whether it has lines, not all three files existed (reported), an elliptical solution's grid can be made,
     * 			and the three were saved
     */
    bool exportImageMagfield() const;

    /*!	\brief prints the solution's description, the lattice's size and the valid lines' count to stdout
     * 	\param	indent	spaces before each line
     */
    void dump(uint indent=0) const;

#ifdef GUI
    /*!	\brief writes a 2000 x 1000 bitmap of the Sun as the coronagraph sees it: its image, within 1.2 solar radii
     * 	the photosphere's image, the Sun - grey where the photosphere's image is missing - and the lines in their kinds'
     * 	colours, turned into the ecliptic by the Sun's orientation, those behind the Sun hidden; the view reaches five
     * 	solar radii around the Sun's centre
     * 	\param	fn				the file
     * 	\param	imager			the coronagraph, which places the camera
     * 	\param	photImg			the photosphere's imager
     * 	\param	solarRotAxis	the Sun's orientation
     * 	\param	date			when
     * 	\return	whether it has lines and the file was written (reported if not); images not found are reported and
     * 			left out
     */
    bool createProjectedView(const std::string &fn, Imager &imager, Imager &photImg, const hcObliquity &solarRotAxis, const hcDate &date) const;
#endif
private:

    std::vector<Vec3D> coords;	/*!< \brief each pixel's r (m), theta, phi, row by row						*/
    hcFloat height = 0.0;     	/*!< \brief the pixels' r (m)													*/

    /*!	\brief a pixel's place in maglines and coords
     * 	\param	indTheta	the row
     * 	\param	indPhi		the column
     * 	\return	indTheta * numPhi + indPhi
     */
    [[nodiscard]] uint index(uint indTheta, uint indPhi) const;

    /*!	\brief whether it has lines, reported if not \return isComputed()										*/
    [[nodiscard]] bool checkComputed() const;

    /*!	\brief whether a file may be exported: it does not exist (reported if it does) and its folders can be made
     * 	\param	filename	the file
     * 	\return	whether
     */
    static bool checkExportedFile(const std::string &filename);
};

#endif // MAGMAPPING_H
