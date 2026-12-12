#ifndef DMAGLINE_H
#define DMAGLINE_H

#include "src/magline.h"

#include "engine/hcDFragment3D.h"
#include "engine/math/hcVec.h"
#include "engine/textureContainer.h"

/*!	\file
 * 	\brief a magnetic field line drawn: a line strip through its samples, coloured by its kind
 *
 * 	The mappings' lines on screen (DMagMapping, scene 2 with a solution), the interpolated field's, the flux tubes'
 * 	(parked). The plan and the report are under refactor/units/src/DMagline/.
 */

/*!	\brief a Magline drawn - a line strip through its samples, scaled by drawScale, coloured from a shared container
 *
 * 	**Colour.** The strip's texture slot in \c textureContainer: 0 for a line whose B_r at the lowest sample is
 * 	negative, 1 for one not negative, 2 for a closed line, 3 for an invalid one - Magline's colours, set by
 * 	initStaticMembers().
 *
 * 	**Copies** carry the samples and rebuild the strip from them (the copy constructors), or copy both (the
 * 	assignment). Not moved: the copies are written. A GL object: made where there is a context.
 */
class Magline3D : public hcDLineStrip3D, public Magline{
public:

    inline static TextureContainer textureContainer{};	/*!< \brief the four colours, by slot; its default slots until initStaticMembers()	*/

    Magline3D() = default;              /*!< \brief no samples, nothing drawn							*/

    /*!	\brief a copy, its strip rebuilt from the copied samples
     * 	\param	other	the line
     */
    Magline3D(const Magline3D &other);

    /*!	\brief a Magline drawn
     * 	\param	other	the line
     */
    explicit Magline3D(const Magline &other);

    /*!	\brief a line made from arrays and drawn; not valid (nothing sets the flag)
     * 	\param	numSamplesIn	the samples; more than maxNumPointsPerMagline refused, reported, the line empty (DM5)
     * 	\param	magdataIn		the fields
     * 	\param	posdataIn		the positions, computational coordinates
     */
    Magline3D(uint numSamplesIn, const Vec3D *magdataIn, const Vec3D *posdataIn);

    /*!	\brief a copy of both: the samples and the strip
     * 	\param	other	the line
     * 	\return	this line
     */
    Magline3D &operator=(const Magline3D &other);

    /*!	\brief emptied, filled from arrays, drawn
     * 	\param	numSamplesIn	the samples; more than maxNumPointsPerMagline refused, reported, the line empty (DM5)
     * 	\param	magdataIn		the fields
     * 	\param	posdataIn		the positions, computational coordinates
     */
    void init(uint numSamplesIn, const Vec3D *magdataIn, const Vec3D *posdataIn);

    void init3Dfragment();					/*!< \brief the strip made anew from the samples, its colour by the line's kind	*/

    /*!	\brief a line traced through a point as Magline's, with its default tolerances (DM1), and drawn when its code
     * 	is 0 or 1
     * 	\param	grid		the field
     * 	\param	posParam	the point, computational coordinates
     * 	\return	Magline::createMaglineThroughPos's code
     */
    unsigned char createMaglineThroughPos(const SphericalGrid &grid, const Vec3D &posParam);

    static void initStaticMembers();		/*!< \brief the container's four colours, from Magline's (call Magline::initStaticMembers() first)	*/
};

#endif
