#ifndef MAGLINE_H
#define MAGLINE_H

#include "engine/math/hcVec.h"
#include "src/grids.h"

#include <vector>

/*!	\file
 * 	\brief a magnetic field line traced through a grid's field, sampled into positions and fields
 *
 * 	Traced by the magnetic mappings (MagMapping), the instruments, the interpolated field and the flux tubes; drawn by
 * 	Magline3D; stored in the mappings' files; read at heights by the mappings and the field-line triangulations. The
 * 	plan and the report are under refactor/units/src/magline/.
 */

inline constexpr uint maxNumPointsPerMagline	= 1000;	/*!< \brief the most samples a line holds, both halves together	*/
inline constexpr uint MAGLINE_NUM_POSITIONS		= 10;	/*!< \brief the most crossings of a height getAllValuesAtHeight() reports	*/

/*!	\brief a magnetic field line: followed through a grid's field from a point, down and up to the grid's boundaries,
 * 	and kept as samples - positions and fields - lowest first
 *
 * 	**Tracing.** createMaglineThroughPos() follows the field both ways from the point with an adaptive Runge-Kutta-
 * 	Fehlberg 4(5) integrator in cartesian coordinates, each half ending where it crosses a boundary - at the
 * 	intersection with the boundary sphere - or after maxNumPointsPerMagline samples. The halves are joined and the
 * 	samples put lowest first. (A CUDA version was tried for speed and did not work, the original note says.)
 *
 * 	**Samples.** \c posdata holds positions in the grid's computational coordinates - spherical (r in m, theta, phi), or
 * 	elliptical for an elliptical grid - and \c magdata the field there in the grid's basis and units; \c numSamples
 * 	of them count, the vectors have room for maxNumPointsPerMagline after init().
 *
 * 	**Kinds.** A valid line reaches the photosphere at one end at least: closed when both ends are on it, open when
 * 	the other is on the source surface; a line between two source-surface points is invalid. Its polarity is the
 * 	sign of B_r at its lowest sample.
 *
 * 	**Value type.** Copied and moved with its samples; virtual for Magline3D, which draws it. Tracing reads the grid
 * 	only: lines can be traced concurrently over one grid (MagMapping does). The colours are shared, set once.
 */
class Magline{
public:

	inline static uint colorInvalid		= 0;	/*!< \brief an invalid line's colour (RGBA8): white - black under PRESENTATION	*/
	inline static uint colorClosed		= 0;	/*!< \brief a closed line's: cyan							*/
	inline static uint colorPositive	= 0;	/*!< \brief an open line out of the photosphere: blue		*/
	inline static uint colorNegative	= 0;	/*!< \brief an open line into it: red						*/

    uint numSamples = 0;    	/*!< \brief the samples that count, at most maxNumPointsPerMagline				*/
    std::vector<Vec3D> magdata;	/*!< \brief the field at each sample, in the grid's basis there					*/
    std::vector<Vec3D> posdata;	/*!< \brief each sample's position, computational coordinates, lowest r first		*/

    bool closed = false;        /*!< \brief both ends on the photosphere										*/
    bool valid = false;         /*!< \brief traced from boundary to boundary, at least one end on the photosphere	*/
    bool polarity = false;		/*!< \brief B_r at the lowest sample is positive - out of the photosphere; meaningless when not valid	*/

    Magline() = default;									/*!< \brief a line without samples							*/

    /*!	\brief a copy, with its own samples
     * 	\param	other	the line
     */
    Magline(const Magline &other) = default;

    /*!	\brief moved
     * 	\param	other	the line, left without samples
     */
    Magline(Magline &&other) noexcept;

    virtual ~Magline() = default;							/*!< \brief virtual for Magline3D							*/

    /*!	\brief a copy, with its own samples
     * 	\param	other	the line
     * 	\return	this line
     */
    Magline &operator=(const Magline &other) = default;

    /*!	\brief moved
     * 	\param	other	the line, left without samples
     * 	\return	this line
     */
    Magline &operator=(Magline &&other) noexcept;

    void init();							/*!< \brief emptied, with room for maxNumPointsPerMagline samples		*/

    /*!	\brief one sample's field
     * 	\param	num	the sample
     * 	\return	its field; zero, reported, beyond \c numSamples
     */
    [[nodiscard]] Vec3D getMagVec(uint num) const;

    /*!	\brief one sample's position
     * 	\param	num	the sample
     * 	\return	its position; zero, reported, beyond \c numSamples
     */
    [[nodiscard]] Vec3D getPosVec(uint num) const;

    /*!	\brief the line at a height, interpolated linearly in r between the two samples around it - the first crossing
     * 	from the lowest sample up; phi across 2 pi unwrapped
     * 	\param	height	the distance from the centre, m
     * 	\param	posData	(out) the position there
     * 	\param	magData	(out) the field there
     * 	\return	whether the line reaches the height: false more than 1 % above its highest sample, for a line without
     * 			samples (ML7), and - reported - more than 1 % below its lowest sample; just below or above (ML10), the
     * 			nearest end's values
     */
    bool getValuesAtHeight(hcFloat height, Vec3D &posData, Vec3D &magData) const;

    /*!	\brief every crossing of a height, interpolated as getValuesAtHeight() does - a closed line crosses twice
     * 	\param	height	the distance from the centre, m
     * 	\param	posData	(out) the positions, room for MAGLINE_NUM_POSITIONS
     * 	\param	magData	(out) the fields, room for MAGLINE_NUM_POSITIONS
     * 	\return	the crossings found, at most MAGLINE_NUM_POSITIONS; 0 for a line without samples, and - reported - for a
     * 			height more than 1 % below the lowest sample
     */
    int getAllValuesAtHeight(hcFloat height, Vec3D *posData, Vec3D *magData) const;

    /*!	\brief the field line through a point: traced down and up, joined, lowest first
     * 	\param	grid		the field
     * 	\param	posParam	the point, computational coordinates; within 1e-5 of a boundary it is taken onto it
     * 	\param	debug		prints the start and each half's error flags
     * 	\param	epsMin		the integrator doubles its step while its two orders differ by less, m
     * 	\param	epsMax		it halves its step while they differ by more, m
     * 	\return	0 for a valid line, else the sum of: 1 the lower half empty, 2 it hit the sample limit, 4 the upper half
     * 			empty, 8 it hit the limit, 16 neither half could start (ML3), 32 both together over the limit - the line
     * 			left empty (ML2), 64 both ends on the source surface, 128 the start not valid or outside the grid
     * 			(reported); \c valid tells whether the line can be used
     */
    unsigned char createMaglineThroughPos(	const SphericalGrid &grid, const Vec3D &posParam,
    										bool debug, hcFloat epsMin=1E1, hcFloat epsMax=1E2);

    /*!	\brief whether two open lines are closer at their lower ends than at their upper ones, by their directions
     * 	\param	other	the other line; its ends at the same heights as this one's, within 1e-5
     * 	\return	the comparison; false, reported, when either line is invalid or closed, or the ends' heights differ
     */
    [[nodiscard]] bool lowerDistLTupperDist(const Magline &other) const;

    /*!	\brief whether two lines are in one flux tube: lowerDistLTupperDist() - a sufficient criterion, not a necessary one
     * 	\param	other	the other line
     * 	\return	the criterion's answer
     */
    [[nodiscard]] bool isInSameFluxtubeAs(const Magline &other) const;

    /*!	\brief the line in binary, as the mappings' files hold it: the precision (uint, sizeof(hcFloat)), \c numSamples
     * 	(uint), \c valid, \c closed, \c polarity (one byte each), then per sample and component the position and then the
     * 	field, each in that precision
     * 	\param	stream	the binary stream
     * 	\return	true
     */
    bool exportBinary(std::ofstream &stream) const;

    /*!	\brief a line as exportBinary() wrote it, in either precision (ML5)
     * 	\param	stream	the binary stream
     * 	\return	false, the line empty and invalid, for a precision other than 4 or 8 bytes - and, reported, for more
     * 			than maxNumPointsPerMagline samples or a stream cut off (ML6)
     */
    bool importBinary(std::ifstream &stream);

    static void initStaticMembers();		/*!< \brief the colours set; before any line is drawn					*/

    void dump() const;						/*!< \brief the counts, the flags and every sample to stdout			*/

private:

    void clear();							/*!< \brief no samples, no room, every flag false					*/
};

// parked (kept at the gate): integrators declared and never defined - their calls are commented out in magline.cpp
//! \cond PARKED
bool createMaglineOnTheFly_RK4(Vec3D &pos, const SphericalGrid &grid,
		unsigned char &error, bool createMagline,
		Vec3D *poslines, Vec3D *maglines, uint *numSamples, bool direction,
		bool debug);

bool createMaglineOnTheFly_RK5(Vec3D &pos, const SphericalGrid &grid,
		unsigned char &error, bool createMagline,
		Vec3D *poslines, Vec3D *maglines, uint *numSamples, bool direction,
		bool debug);

bool createMaglineOnTheFly_RKF12(Vec3D &pos, const SphericalGrid &grid,
		unsigned char &error, bool createMagline,
		Vec3D *poslines, Vec3D *maglines, uint *numSamples, bool direction,
		bool debug);

bool createMaglineOnTheFly_RKF23(Vec3D &pos, const SphericalGrid &grid,
		unsigned char &error, bool createMagline,
		Vec3D *poslines, Vec3D *maglines, uint *numSamples, bool direction,
		bool debug);
//! \endcond

#endif
