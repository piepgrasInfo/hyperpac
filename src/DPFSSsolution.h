#ifndef DPFSSSOLUTION_H
#define DPFSSSOLUTION_H

#include "engine/hcSSObjects.h"

#include "src/pfssSolution.h"
#include "src/DMagMapping.h"
#include "engine/hcDFragment3D.h"
#include "src/laplaceSolver.h"
#include "src/sourceSurfShape.h"

#include <memory>

/*!	\file
 * 	\brief a PFSS solution drawn around the sun: a slice of its grid and two maps of its field lines hung on the sun,
 * 	its photosphere's magnetogram the sun's texture
 *
 * 	Live: scene 2 loads the superconfig's solutions at its start and on its key I - HelioMagfield makes a
 * 	DPFSSsolution per configuration and loads it (loadPrecomputed()); the interplanetary field re-slices the grid and
 * 	shows or hides the parts. The plan and the report are under refactor/units/src/DPFSSsolution/.
 */

/*!	\brief a slice of a solver's grid as a point cloud: one shell's points, or one longitude's over all shells
 *
 * 	**The slice.** Spherical: shell \c slice, its numTheta x numPhi points, latitude by latitude. Radial: longitude
 * 	\c slice, its numR x numTheta points, shell by shell. A slice beyond the grid is reported and slice 0 drawn (the
 * 	one asked for is still what getSlice() says). The points in Cartesian coordinates, in drawing units (\c drawScale,
 * 	1 / (1.5 r_sol) per m). One fragment, made anew by init() and by set() when the slice changes.
 *
 * 	**Visibility.** Its own (hcDObjectND's \c visible), given to its fragment; made invisible; a new slice keeps it.
 *
 * 	**Ownership.** The solver is referred to, not owned: it must outlive the grid, and have a grid when sliced. The
 * 	fragment is the object's. Not copied. Not thread-safe; it holds GL objects - a GL context must be current.
 */
class DGrid : public hcDObject3D{
public:

    LaplaceSolver &solver;					/*!< \brief the solver whose grid is drawn; not owned						*/

    DGrid()									= delete;
    	/*!< \brief no grid without a solver											*/

    DGrid(const DGrid &other)				= delete;
    	/*!< \brief not copied															*/

    /*!	\brief no slice yet, invisible
     * 	\param	solverIn	the solver whose grid it slices
     */
    explicit DGrid(LaplaceSolver &solverIn);

    DGrid &operator=(const DGrid &other)	= delete;
    	/*!< \brief not copied															*/

    /*!	\brief the slice made, the fragment anew; the scene slot and the visibility kept
     * 	\param	radialIn	a longitude's points over all shells, or else a shell's
     * 	\param	sliceIn		the longitude or the shell; beyond the grid reported, 0 drawn
     */
    void init(bool radialIn, uint sliceIn);

    /*!	\brief init(), when the slice differs from the one drawn
     * 	\param	radialIn	a longitude's points over all shells, or else a shell's
     * 	\param	sliceIn		the longitude or the shell
     */
    void set(bool radialIn, uint sliceIn = 0);

    /*!	\brief the slice's kind
     * 	\return	whether it is a longitude's points (radial) rather than a shell's
     */
    [[nodiscard]] bool getRadial() const;

    /*!	\brief the slice
     * 	\return	the longitude or the shell asked for, even one beyond the grid
     */
    [[nodiscard]] uint getSlice() const;

    /*!	\brief shows or hides the grid and its fragment
     * 	\param	visibility	whether it is drawn
     */
    void setVisibility(bool visibility);

private:

    // parked (kept at the gate): its own flag - hcDObjectND's visible is the one used
    //bool visible;					/*!< \brief grid to be drawn?						*/
    bool radial = false;			/*!< \brief a longitude's points rather than a shell's	*/
	uint slice = 0;					/*!< \brief the longitude or the shell				*/

    void create3Dobject();			/*!< \brief the fragment made anew from the slice; the scene slot and visibility kept	*/

    /*!	\brief a longitude's points, shell by shell
     * 	\param	sliceAsked	the longitude; beyond the grid reported, 0 drawn
     * 	\return	the point cloud
     */
    [[nodiscard]] std::unique_ptr<hcDPointCloud3D> createRadialFragment(uint sliceAsked) const;

    /*!	\brief a shell's points, latitude by latitude
     * 	\param	sliceAsked	the shell; beyond the grid reported, 0 drawn
     * 	\return	the point cloud
     */
    [[nodiscard]] std::unique_ptr<hcDPointCloud3D> createSphericalFragment(uint sliceAsked) const;

};

/*!	\brief a PFSS solution drawn around the sun: its grid's slice and two maps of field lines as parts of the sun,
 * 	its photosphere's magnetogram as the sun's texture
 *
 * 	**What is drawn.** The grid's slice (DGrid, shell 0 after a load); the inverse map, 15 x 30 field lines from the
 * 	source surface down; the forward map, 15 x 30 from the photosphere up - both equally spaced in the sine of the
 * 	latitude up to 14.5/15.5, loaded from their files or made and saved; the magnetogram on the sun's surface (its
 * 	model, hcSSobject::modelSlot) as grey.
 *
 * 	**Ownership.** The grid and the maps are the solution's while out of the scene and the sun's while in it: the
 * 	sun's appendCompoundFrag() takes a part over, its removeCompoundFrag() destroys it - the pointer is then null -
 * 	and its extractCompoundFrag() hands it back. Hence raw pointers. The texture is the sun's texture container's,
 * 	\c sunTexPtr its slot. The destructor takes the texture and the parts off the sun and destroys them, so the sun
 * 	must outlive the solution. Not copied (DP4), not moved: the sun holds the parts by address.
 *
 * 	**Public data.** HelioMagfield turns the parts with the sun; the interplanetary field re-slices the grid, shows
 * 	the parts, appends tracked field lines to the inverse map. Not thread-safe; loading and drawing need a current
 * 	GL context.
 *
 * 	**For other units** (refactor/BUGS.md): the maps are made through DMagMapping's float createAtHeight - 48 m below
 * 	the source surface, 32 m above the photosphere.
 */
class DPFSSsolution : public PFSSsolution{
public:

    hcPlanet &sun;                  	/*!< \brief the sun it is drawn on; not owned, outlives the solution				*/

    DGrid *dGrid = nullptr;            	/*!< \brief the grid's slice: the solution's out of the scene, the sun's in it; null once the sun destroyed it	*/

    /*!	\brief parked: the source surface's shape to be drawn - never set up (sourceSurfShape's unit)	*/
    PFSS_surfaceShape dSurfaceShape;

    int sunTexPtr = -1;              	/*!< \brief the photosphere's slot in the sun's texture container; -1 none		*/

    DMagMapping *invMap = nullptr;     	/*!< \brief the field lines from the source surface down, owned as \c dGrid		*/
    DMagMapping *forwMap = nullptr;    	/*!< \brief the field lines from the photosphere up, owned as \c dGrid			*/

    DPFSSsolution()								= delete;
    	/*!< \brief no solution without a sun														*/

    DPFSSsolution(const DPFSSsolution &other) = delete;
    	/*!< \brief not copied (DP4): a copy was an empty solution of the same sun					*/

    /*!	\brief no solution, an empty grid slice and two empty maps, nothing on the sun yet
     * 	\param	sun_new_in	the sun it is drawn on
     */
    explicit DPFSSsolution(hcPlanet &sun_new_in);

    ~DPFSSsolution() override;
    	/*!< \brief the texture and the parts taken off the sun and destroyed						*/

    DPFSSsolution &operator=(const DPFSSsolution &other) = delete;
    	/*!< \brief not copied																		*/

    /*!	\brief the solver's state
     * 	\return	whether it holds a solution, computed or loaded
     */
    [[nodiscard]] bool solutionComputed() const;

    /*!	\brief parked: declared, never defined - it hides PFSSsolution::loadPhotBoundary
     * 	\param	filename		the magnetogram
     * 	\param	rSourceSurface	the source surface's radius
     * 	\param	numR			the shells
     * 	\param	numTheta		the latitudes
     * 	\param	numPhi			the longitudes
     * 	\return	-
     */
    bool loadPhotBoundary(const char *filename, hcFloat rSourceSurface, uint numR, uint numTheta, uint numPhi);

    /*!	\brief the solution loaded (PFSSsolution::load()), then its two maps from their files - made and saved beside
     * 	the solution when missing - then drawn: initDrawables(); again for a second load (DP6)
     * 	\param	cfgFN	the solution's configuration file
     * 	\param	path	only reported
     * 	\return	false for a missing configuration or one that does not load; the sun left as it was
     */
    [[nodiscard]] bool loadPrecomputed(const std::string &cfgFN, const std::string &path);

    /*!	\brief the two maps loadPrecomputed() draws, made and saved beside a stored solution where they are missing -
     * 	without drawing anything, so that a thread without a GL context can make them ahead and a later
     * 	loadPrecomputed() only reads them
     * 	\param	cfgFN		the solution's configuration file
     * 	\param	progress	told about each map as a step - skipped when its file is there - and asked whether to
     * 						stop; none: not reported, not stopped
     * 	\return	false for a configuration that does not load or a tracing that was stopped: that map is not saved
     */
    [[nodiscard]] static bool precomputeDisplayMaps(const std::string &cfgFN, hcProgress *progress = nullptr);

    /*!	\brief the inverse map made anew at the top shell and saved; the old one destroyed, the new one not on the sun
     * 	until appendObjectsToScene()
     * 	\param	filename	the map's file
     * 	\return	false, reported, without a solution; true otherwise - neither the field lines nor the file are checked
     */
    bool createInvMapping(const char *filename);

    /*!	\brief the forward map made anew at the lowest shell and saved, as createInvMapping()
     * 	\param	filename	the map's file
     * 	\return	false, reported, without a solution; true otherwise
     */
    bool createForwMapping(const char *filename);

    void getVisibility() const;
    	/*!< \brief parked: prints the grid's and the maps' visibility to stdout - called nowhere	*/

    /*!	\brief shows or hides the grid and the maps; shown, the sun's surface wears the photosphere as grey - without one
     * 	its texture 0, reported; hidden, its texture 0
     * 	\param	visibility	whether they are drawn
     */
    void setVisibility(bool visibility);

    void appendObjectsToScene();
    	/*!< \brief the grid and the maps hung on the sun, which takes them over; taken back first if it held them	*/

    void initDrawables();
    	/*!< \brief the parts made from the solution - the photosphere's texture, shell 0, the maps' lines - and hung on the sun	*/

    void dump() const;
    	/*!< \brief prints the texture slot (-1 none) to stdout; the solution's own dump is PFSSsolution::dump()	*/

    void removeObjectsFromScene();
    	/*!< \brief the parts the sun holds taken off and destroyed, their pointers null			*/

    void extractObjectsFromScene();
    	/*!< \brief the parts the sun holds handed back: the solution's again						*/

    void appendPhotosphereTexture();
    	/*!< \brief the photosphere's magnetogram the sun's texture, padded beyond its latitude limit; the old one removed first; none, reported, for an empty magnetogram	*/

    void removeTextureFromSun();
    	/*!< \brief the photosphere's texture removed from the sun; no slot						*/

private:

    void clear();						/*!< \brief the texture and the parts off the sun, destroyed; the pointers null	*/
};

#endif
