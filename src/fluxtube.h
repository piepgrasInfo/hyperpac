#ifndef FLUXTUBE_H
#define FLUXTUBE_H

#include "engine/hcDObject3D.h"
#include "engine/hcSet.h"
#include "src/delaunayTriangulationSpherical.h"
#include "src/grids.h"
#include "src/magline.h"
#include "engine/math/hcVec.h"
#include "src/delaunayTriangulationUtils.h"
#include "src/delaunayVertex.h"

#include <memory>
#include <vector>

/*!	\file
 * 	\brief a tube of magnetic field lines: triangulated where it crosses each shell of a grid, its area and flux there,
 * 	drawn as wires or surfaces and lines
 *
 * 	Parked: made only by VisMagfield's field-line tube view, which nothing makes; refactored at the gate. The plan and
 * 	the report are under refactor/units/src/fluxtube/.
 */

/*!	\brief a tube of magnetic field lines through a grid's shells: at each shell the lines' crossings triangulated on
 * 	the sphere (MaglineTriangulation), the triangles inside the tube found, their area and flux summed
 *
 * 	**Lines.** The tube owns its lines (\c maglineContainer). A shell's points are the crossings of the lines that
 * 	cross it (Magline::getValuesAtHeight()), each pointing back at its line; a shell crossed by fewer than 3 lines is
 * 	not triangulated. The points are each shell's \c delPointStorage's; the triangulations refer to them.
 *
 * 	**Inside.** A line is part of the tube when, of the two tube lines whose upper ends lie nearest its upper end, its
 * 	lower end lies nearer one's lower end than its upper end to that line's upper end (isMaglinePartOfFluxtube()); a
 * 	point is inside when the line through it is; a triangle when the midpoints of its sides are. Distances are on the
 * 	unit sphere (rad).
 *
 * 	**Units.** \c area per shell in m^2 on the shell, \c flux the field's unit times m^2, both after
 * 	determineCharaceristics(); 0 for a shell not triangulated.
 *
 * 	**Drawing.** create3DObjects() empties the object and draws each triangulated, visible shell's wire or surface
 * 	(scaled by 1 / 1.5 r_sol) and copies of the lines: the tube's own lines stay its own (FT1).
 *
 * 	**Public data.** The grid - not owned, it must outlive the tube - the lines and the per-shell data are public, as
 * 	the view reads them; the shell count is fixed at construction, the line counts are the container's.
 *
 * 	**Not copied** (its counts are references into its own container), not moved (hcDObjectND has no moves). Its
 * 	fragments are GL objects: a GL context must be current where it is made, drawn or destroyed. Only
 * 	determinePartsOfFluxtube_inParallel() runs on several threads, each shell's triangles written by one.
 */
class Fluxtube : public hcDObject3D{
public:

    SphericalGrid &grid;							/*!< \brief the grid the lines are traced through; not owned			*/
    hcSetStorage<Magline3D> maglineContainer{512};	/*!< \brief the tube's lines, its own									*/
    const uint numHeightLevels;						/*!< \brief the shells: the grid's radial points at construction		*/
    uint &numMaxMaglines;							/*!< \brief the container's slots										*/
    uint &numMaglines;								/*!< \brief the lines in the tube										*/

    std::unique_ptr<hcSetStorage<DelPoint>[]> delPointStorage;			/*!< \brief each shell's points, owned		*/
    std::vector<std::unique_ptr<MaglineTriangulation>> triangulations;	/*!< \brief each shell's triangulation, null when there is none	*/
    std::vector<bool> triangulationsValid;		/*!< \brief whether each shell's triangulation was made and is whole	*/
    std::vector<bool> triangulationsVisible;	/*!< \brief whether each shell is drawn									*/
    std::vector<float> area;					/*!< \brief the tube's area at each shell (m^2)							*/
    std::vector<float> flux;					/*!< \brief the field's flux through it at each shell					*/

    /*!	\brief a tube without lines over a grid's shells, drawn empty
     * 	\param	gridIn	the grid; it must outlive the tube
     */
    explicit Fluxtube(SphericalGrid &gridIn);

    /*!	\brief a tube of lines given as arrays, copied, triangulated at the shells asked
     * 	\param	poslines		each line's positions (r, theta, phi)
     * 	\param	maglines		each line's field there
     * 	\param	numSamples		each line's samples
     * 	\param	numMaglinesIn	the lines
     * 	\param	gridIn			the grid; it must outlive the tube
     * 	\param	lowerShell		the first shell triangulated
     * 	\param	upperShell		one past the last (the grid's top at most; reported if more)
     */
    Fluxtube(Vec3D **poslines, Vec3D **maglines, uint *numSamples, uint numMaglinesIn, \
             SphericalGrid &gridIn, uint lowerShell, uint upperShell);

    Fluxtube(const Fluxtube &other) = delete;				/*!< \brief not copied (class documentation)	*/
    Fluxtube &operator=(const Fluxtube &other) = delete;	/*!< \brief not copied (class documentation)	*/
    Fluxtube(Fluxtube &&other) = delete;					/*!< \brief not moved (class documentation)		*/
    Fluxtube &operator=(Fluxtube &&other) = delete;			/*!< \brief not moved (class documentation)		*/
    ~Fluxtube() override = default;							/*!< \brief its lines, points and triangulations with it	*/

    /*!	\brief the shells made anew and triangulated from the tube's lines, then drawn
     * 	\param	lowerShell	the first shell triangulated
     * 	\param	upperShell	one past the last (the grid's top at most; reported if more)
     */
    void initFromContainer(uint lowerShell, uint upperShell);

    /*!	\brief whether a line belongs to the tube (class documentation)
     * 	\param	magline	the line, of the tube's lines' heights - a tube line at another height stops the search
     * 			(reported)
     * 	\return	false for a line of the tube and a tube without lines (both reported), and for a tube of one line
     * 			whose line's test fails
     */
    [[nodiscard]] bool isMaglinePartOfFluxtube(const Magline &magline) const;

    /*!	\brief subdivides a shell's triangulation, traces a line through each new point and keeps those of the tube,
     * 	their crossings added to every other triangulated shell
     * 	\param	level			the shell
     * 	\param	maxTriangleArea	the largest triangle left (on the unit sphere)
     * 	\param	numTriangPoints	the most points added
     * 	\return	false when the shell is not triangulated (reported)
     */
    bool refineTriangulationLevel(uint level, float maxTriangleArea, uint numTriangPoints);

    /*!	\brief takes a line over and adds its crossings to every triangulated shell
     * 	\param	magline	a line from \c new
     * 	\return	false when an insertion broke the top shell's triangulation (reported)
     */
    bool appendMagline(Magline3D &magline);

    /*!	\brief grows the tube at its top shell, up to four steps: lines through the midpoints of the shell's open
     * 	sides and through points a step outward from its boundary points, kept when part of the tube; then the area
     * 	and flux again
     * 	\return	false when the top or bottom shell is not triangulated, or an insertion broke the top shell (both
     * 			reported) - points outside the hull do (refactor/BUGS.md)
     */
    bool expandFluxtube();

    /*!	\brief whether an edge lies inside the tube - a stub: it traces a line through the edge's middle and decides
     * 	nothing
     * 	\param	p0	one end
     * 	\param	p1	the other
     * 	\return	false
     */
    [[nodiscard]] bool edgeInsideFT(const DelPoint &p0, const DelPoint &p1) const;

    /*!	\brief asks edgeInsideFT() of a boundary triangle's open sides
     * 	\param	vertex		the triangle
     * 	\param	edge0inFT	(out) the side opposite point0 open and inside
     * 	\param	edge1inFT	(out) the side opposite point1
     * 	\param	edge2inFT	(out) the side opposite point2
     * 	\return	true for a triangle not on the boundary (reported); else false
     */
    bool checkBoundaryVertex(const DelVert &vertex, bool &edge0inFT, bool &edge1inFT, bool &edge2inFT) const;

    /*!	\brief whether a point lies inside the tube: the line through it is part of it
     * 	\param	point	(r, theta, phi)
     * 	\return	whether the line could be traced and belongs
     */
    [[nodiscard]] bool isPointInsideFluxtube(const Vec3D &point) const;

    /*!	\brief the tube's triangles at each shell found (on NUMTHREADS threads where defined), then \c area and \c flux
     * 	summed over them; each shell's and the flux's largest relative fluctuation (the top shell aside) reported
     */
    void determineCharaceristics();

    /*!	\brief marks a shell's triangles inside the tube: those whose three points have lines and the midpoints of
     * 	whose sides are inside
     * 	\param	level	a triangulated shell
     */
    void checkLevel(uint level);

    void determinePartsOfFluxtube();	/*!< \brief checkLevel() on every triangulated shell, one after another		*/

    /*!	\brief checkLevel() on every triangulated shell: numThreads - 1 threads and the caller take the shells in turn
     * 	\param	numThreads	the threads, the caller's included; one that cannot be started is reported
     */
    void determinePartsOfFluxtube_inParallel(uint numThreads);

    /*!	\brief draws the tube (class documentation)
     * 	\param	tex		the surface's colouring
     * 	\param	prim	the wire, the surface or both
     * 	\param	mag		whether the lines are drawn
     */
    void create3DObjects(textureID tex, primID prim, magID mag);

private:

    void resetShells();	/*!< \brief the per-shell data made anew: no points, no triangulations, areas and fluxes 0	*/
};

#endif // FLUXTUBE_H
