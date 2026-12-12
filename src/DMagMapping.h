#ifndef HCDMAGMAPPING_H
#define HCDMAGMAPPING_H

#include "src/magMapping.h"
#include "engine/hcDObject3D.h"
#include "src/laplaceSolver.h"
#include "src/pfssSolutionInfo.h"

/*!	\file
 * 	\brief a magnetic mapping drawn: a Magline3D fragment per field line
 *
 * 	The PFSS solutions' inverse and forward maps on screen (DPFSSsolution, scene 2 with a solution), and the field
 * 	lines mapped to an EUV map's height (euv). The plan and the report are under refactor/units/src/DMagMapping/.
 */

/*!	\brief a magnetic mapping drawn: a 3D object whose fragments are its lines as Magline3D, coloured by their kinds
 *
 * 	**Drawing.** create3Dobject() makes the fragments - a Magline3D per line, row by row, so fragment j * numPhi + k
 * 	is pixel (j, k)'s line (interpMagField reads them as Magline3D) - with Magline3D's four colours; createAtHeight()
 * 	calls it, importBinary() does not. Drawing empties the object first, as hcDObject3D::init() does: the mapping is
 * 	visible afterwards, every line too, and in no scene (its holder appends it to the Sun after).
 *
 * 	**Visibility.** A mapping made by the default constructor is hidden until it is drawn; one made with a lattice is
 * 	visible. setVisibility() sets the object's and every line's.
 *
 * 	**Not copied, not moved**: a copy's fragments would be hcDObject3D's copies, plain fragments rather than
 * 	Magline3D (DMM3), and hcDObjectND has no moves. Its fragments are GL objects: a GL context must be current
 * 	wherever it is drawn or destroyed.
 */
class DMagMapping : public hcDObject3D, public MagMapping{
public:

    DMagMapping();									/*!< \brief no lattice, no lines, hidden						*/
    DMagMapping(const DMagMapping &other) = delete;	/*!< \brief not copied (class documentation)					*/

    /*!	\brief a lattice of untraced lines, undrawn and visible, as init() makes it
     * 	\param	infoIn			the solution
     * 	\param	sinLatFormatIn	rows spaced in sine latitude (true) or in latitude
     * 	\param	compCoordsIn	the height in computational coordinates
     * 	\param	maxSinLatIn		the sine of the northernmost row's latitude
     * 	\param	numThetaIn		rows, at least 2
     * 	\param	numPhiIn		columns
     * 	\param	heightIn		r of every pixel (m)
     */
    DMagMapping(const PFSSsolutionInfo &infoIn, bool sinLatFormatIn, bool compCoordsIn, hcFloat maxSinLatIn, uint numThetaIn,
    			uint numPhiIn, hcFloat heightIn);

    DMagMapping &operator=(const DMagMapping &other) = delete;	/*!< \brief not copied (class documentation)		*/
    DMagMapping(DMagMapping &&other) = delete;					/*!< \brief not moved (class documentation)		*/
    DMagMapping &operator=(DMagMapping &&other) = delete;		/*!< \brief not moved (class documentation)		*/
    ~DMagMapping() override = default;							/*!< \brief its lines with it					*/

    /*!	\brief becomes a lattice of untraced lines (MagMapping::init()) and an empty, visible object
     * 	\param	infoIn			the solution
     * 	\param	sinLatFormatIn	rows spaced in sine latitude (true) or in latitude
     * 	\param	compCoordsIn	the height in computational coordinates
     * 	\param	maxSinLatIn		the sine of the northernmost row's latitude
     * 	\param	numThetaIn		rows, at least 2
     * 	\param	numPhiIn		columns
     * 	\param	heightIn		r of every pixel (m)
     */
    void init(const PFSSsolutionInfo &infoIn, bool sinLatFormatIn, bool compCoordsIn, hcFloat maxSinLatIn, uint numThetaIn,
    		  uint numPhiIn, hcFloat heightIn);

    /*!	\brief draws the lines: the object emptied, a Magline3D fragment per line, Magline3D's colours; visible
     * 	afterwards, every line too. Nothing without lines.
     */
    void create3Dobject();

    /*!	\brief traces the lattice as MagMapping::createAtHeight() does, then draws it
     * 	\param	infoIn			the solution's description
     * 	\param	solver			its solver, computed
     * 	\param	heightIn		r of every pixel (m)
     * 	\param	numThetaIn		rows; 0 takes the grid's lattice
     * 	\param	numPhiIn		columns
     * 	\param	maxSinLatIn		the sine of the northernmost row's latitude
     * 	\param	sinLatGridIn	rows spaced in sine latitude (true) or in latitude
     * 	\param	compCoordsIn	the height in the grid's computational coordinates
     * 	\return	MagMapping::createAtHeight()'s; drawn only when true
     */
    bool createAtHeight(const PFSSsolutionInfo &infoIn, LaplaceSolver &solver, hcFloat heightIn,
    		uint numThetaIn, uint numPhiIn, hcFloat maxSinLatIn,
    		bool sinLatGridIn, bool compCoordsIn) override;	// DMM1: floats - it hid MagMapping's

    /*!	\brief shows or hides the mapping and every line it draws; nothing when it is so already
     * 	\param	visibility	shown
     */
    void setVisibility(bool visibility);

private:

    static constexpr uint initialSlots = 4096;	/*!< \brief fragment slots to start with; the set grows		*/
    // parked (refactored at the gate): a visibility of its own; hcDObjectND's visible is the one the scene asks
    //bool visible;
};

#endif
