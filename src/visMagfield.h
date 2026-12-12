#ifndef VISMAGFIELD_H
#define VISMAGFIELD_H

#include "engine/overlay.h"
#include "engine/hcSet.h"
#include "engine/hcTime.h"
#include "engine/input.h"

#include "src/carRotInfo.h"
#include "src/helioMagfield.h"
#include "src/fluxtube.h"
#include "engine/hcLightSource.h"
#include "engine/hcScene3D.h"
#include <GL/glew.h>
#include <GLFW/glfw3.h>
#include "src/delaunayTriangulationSpherical.h"

#include <memory>
#include <string>
#include <vector>

/*!	\file
 * 	\brief an old scene of the Sun's field that bundles a solution's field lines into flux tubes - parked
 *
 * 	Its holder, laplaceSolverApp (engine/application.h), is commented out; it is Fluxtube's only maker. Refactored at
 * 	the gate. The plan and the report are under refactor/units/src/visMagfield/.
 */

/*!	\brief the Sun's field (HelioMagfield) in a 3D scene of its own - camera, dim light, overlay, keys - that bundles
 * 	the active solution's field lines into flux tubes and debugs one
 *
 * 	**Bundling** (createFluxtubes()): the inverse map's lines get tube IDs - a first guess pairs neighbours whose feet
 * 	lie closer than their tops (Magline::isInSameFluxtubeAs()), a merge joins the IDs of one bundle found from two
 * 	sides - then one Fluxtube a tube and a last one for the lines of none (invalid or alone, drawn white), each drawn
 * 	as a wire with its lines and appended to the scene, hidden. Insert and Delete show them one by one.
 *
 * 	**Debugging** (debugFluxtube()): the tube \c idConsideredFluxtube triangulated at every shell becomes \c testTube;
 * 	keys 0-5 redraw it coloured, as a wire or a surface, with or without its lines.
 *
 * 	**Ownership.** The tubes are the scene's members (\c fluxtubes), listed in the scene by address and taken out
 * 	before they are freed (VM7); the field is a member, listed too. Not copied, not moved. A GL context must be
 * 	current.
 */
class VisMagfield : public hcScene3D{
public:

    hcDirectionalLS testlight;			/*!< \brief the scene's light: dim, from (-13.5, -20.9, 15)				*/
    std::string path;					/*!< \brief the solutions' folder; also where initMaglines() saves the inverse map (refactor/BUGS.md)	*/
    hcDate date;						/*!< \brief the date the field is drawn at								*/
    crInfoList crInfo;					/*!< \brief the Carrington rotations								*/

    // VM1: initNULL() set four pointers; the rest was read as the memory held it
    uint surfaceShape		= 0;		/*!< \brief the grid's surface shape (parked: N, M)						*/
    uint surfaceShapeID		= 0;		/*!< \brief its object's slot (parked)									*/
    bool showSurfaceShape	= false;	/*!< \brief whether it is shown (parked: J)							*/
    float surfShapeA = 0.0f;			/*!< \brief the shape's first parameter (parked)						*/
    float surfShapeB = 0.0f;			/*!< \brief its second (parked)											*/
    float surfShapeC = 0.0f;			/*!< \brief its third (parked)											*/

    // Fluxtube stuff
    std::vector<int> fluxTubeID;		/*!< \brief each inverse-map line's tube, row by row; -1 for none		*/
    uint numFluxtubes		= 0;		/*!< \brief the tubes; \c fluxtubes holds one more, the lines of none	*/
    std::vector<std::unique_ptr<Fluxtube>> fluxtubes;	/*!< \brief the tubes, the last the lines of none; listed in the scene	*/
    int fluxTubePointer		= -1;		/*!< \brief the tube shown alone; -1 all shown, -2 none				*/

    HelioMagfield helioMagfield;		/*!< \brief the Sun's field and its solutions, listed in the scene		*/

    // debug for fluxtube+triangulation
    Fluxtube *testTube			= nullptr;		/*!< \brief the debugged tube, one of \c fluxtubes; null before		*/
    textureID texID				= TEX_NONE;		/*!< \brief its colouring (keys 0, 9, 8, 7)								*/
    primID primitiveID			= PRIM_WIRE;	/*!< \brief wire, surface or both (keys 1, 2, 3)						*/
    magID maglineID				= MAGLINE_DRAW;	/*!< \brief its lines drawn or not (keys 4, 5)							*/
    int fluxtubeVisbilePointer	= -1;			/*!< \brief its shell shown alone, -1 all (parked: Home, End)			*/
    uint idConsideredFluxtube	= 1;			/*!< \brief the tube debugged, 1 to numFluxtubes						*/
    bool fluxtubeActual			= true;			/*!< \brief false: draw() debugs the tube first						*/
    uint numTriangPoints		= 0;			/*!< \brief the points of a refinement (keypad / and *)					*/

    // Overlay and animation stuff ----------------------------------------------------
    Overlay overlay;						/*!< \brief the grid's numbers and the tube count's screen; T shows or hides it	*/
    uint textNumRID			= 0;		/*!< \brief the overlay's object of the grid's radial points				*/
    uint textNumThetaID		= 0;		/*!< \brief ... of its colatitudes										*/
    uint textNumPhiID		= 0;		/*!< \brief ... of its longitudes										*/
    uint textNumGridPointsID	= 0;	/*!< \brief ... of its points											*/
    uint textAddThetaID		= 0;		/*!< \brief ... of its added colatitudes (unused)						*/
    uint textAddPhiID		= 0;		/*!< \brief ... of its added longitudes (unused)						*/
    uint textGeoFacID		= 0;		/*!< \brief ... of its geometric factor									*/
    double accumulatedTimediff	= 0.0;	/*!< \brief time since the last animation step (unused)					*/
    uint numFrames		= 0;			/*!< \brief the animation's frames (unused)								*/
    uint maxNumFrames	= 0;			/*!< \brief its last (unused)											*/
    bool showRadialGrid		= false;	/*!< \brief the grid's radial slice shown (unused)						*/
    float fps_step		= 0.0f;			/*!< \brief the animation's steps a second (unused)						*/
    float fps_radial	= 0.0f;			/*!< \brief its radial steps a second (unused)							*/

    // Fluxtube-overlay stuff
    int textFluxtubeID		= -1;		/*!< \brief the tube count's animation screen, -1 before initMaglines()	*/
    uint tFluxtubeAnimPtr	= 1;		/*!< \brief its frame: the tube shown (Insert, Delete)					*/
    // Overlay end --------------------------------------------------------------------


    VisMagfield() = delete;			/*!< \brief made from a folder only (HelioMagfield has no default, HM1)	*/
    /*!	\brief the scene of a folder's solutions: the field, the camera at (0, -3, 0) looking at the Sun, the light,
     * 	the overlay, the keys
     * 	\param	pathIn	the solutions' folder
     */
    explicit VisMagfield(const std::string &pathIn);
    // parked (refactored at the gate): the scene with a photosphere's field map loaded - declared, never defined
    //VisMagfield(const std::string &pathIn, const std::string &photFieldFilename);
    VisMagfield(const VisMagfield &other) = delete;				/*!< \brief not copied							*/
    VisMagfield(VisMagfield &&other) = delete;					/*!< \brief not moved							*/
    ~VisMagfield() override;									/*!< \brief the tubes out of the scene and freed	*/

    VisMagfield &operator=(const VisMagfield &other) = delete;	/*!< \brief not copied (it ended the program)	*/
    VisMagfield &operator=(VisMagfield &&other) = delete;		/*!< \brief not moved							*/

    void deleteFluxtubes();		/*!< \brief takes the tubes out of the scene and frees them (VM7)				*/

    // parked (refactored at the gate): declared, never defined - a tube's triangulation of its lines, a photosphere's
    // field map loaded into a grid, the grid made with its shape, the grid drawn, the superconfig's solutions loaded,
    // a solution's mappings made, a folder of photosphere maps computed
    //void triangulateFluxtube(uint fluxtubeNumber, float drawScale, uint numConsideredLines);
    //bool loadPhotMap(const std::string &photFieldFilename, uint numR, uint numTheta, uint numPhi);
    //void initGrid(uint sinLatGrid, float maxSinLat, float minSinLat, uint numR, uint numTheta, uint numPhi,
    //              uint additionalTheta, uint additionalPhi, float lowerR, float upperR, uint rDistribution,
    //              float geometricFactor, uint surfaceShapeIn, float surfShapeAIn, float surfShapeBIn, float surfShapeCIn);
    //void drawGrid();
    //bool loadSuperConfig();
    //bool mapSolution(const std::string &solutionPath, int128 &time);
    //void folderBatchProcess(const std::string &foldername);

    void updateGridInfo();	/*!< \brief the overlay's numbers of the active solution's grid				*/

    void createFluxtubes();	/*!< \brief bundles the active solution's lines (class documentation); reported without one	*/

    /*!	\brief the first guess: each line of no tube joins a neighbouring tube it shares, or starts one with a
     * 	neighbour of none it shares, joined by its other neighbours of none that share it with the line
     * 	\return	the tubes started; 0 without an active, computed solution (reported)
     */
    uint initialFluxtubeGuess();

    /*!	\brief merges the tubes of one bundle found from two sides into the lower ID, the IDs then made consecutive
     * 	\param	fluxTubeCount	the first guess's tubes
     */
    void mergeFluxtubes(uint fluxTubeCount);

    /*!	\brief the field updated at the date, the tube debugged when asked, the tube count's frame, the scene and the
     * 	overlay drawn
     * 	\param	timediff	the frame's time (unused)
     * 	\param	programID	the shader program
     */
    void draw(float timediff, GLuint programID);

    /*!	\brief disabled: it throws std::runtime_error - draw(float, GLuint) draws
     * 	\param	programID	unused
     */
    void draw(GLuint programID) override;

    /*!	\brief the camera: Shift ten times faster, Caps Lock ten times slower; the keys arrive through handle()
     * 	\param	window			the window
     * 	\param	dt				the frame's time
     * 	\param	scrollX			the wheel's horizontal scroll
     * 	\param	scrollY			its vertical scroll
     * 	\param	updateCamera	whether the mouse moves the camera
     */
    void control(GLFWwindow *window, int128 dt, double scrollX, double scrollY, bool updateCamera);

    /*!	\brief a key event for the scene
     * 	\param	event	the event
     * 	\return	whether one of its keys took it
     */
    bool handle(const InputEvent &event);

    /*!	\brief the scene's keys, for a list of them \return the table handle() dispatches to	*/
    [[nodiscard]] const KeyBindings &keyBindings() const { return keys; }

    /*!	\brief the tube \c idConsideredFluxtube triangulated at every shell (the grid's top at most) as \c testTube;
     * 	reported when there are no tubes or it is not one
     */
    void debugFluxtube();

    /*!	\brief the active solution's inverse map made (its export to \c path, a folder, refused: refactor/BUGS.md) and
     * 	the tube count's animation screen
     * 	\return	false without an active, computed solution (reported)
     */
    bool initMaglines();

private:

    KeyBindings keys;			/*!< \brief the scene's keys (bindKeys())										*/

    void bindKeys();			/*!< \brief I, Y, H, T, Insert, Delete, keypad / and *, 0, 9, 8, 7 and 1 to 5		*/

    void redrawTestTube();		/*!< \brief the debugged tube drawn anew with the chosen colouring and shape	*/
};

#endif // VISMAGFIELD_H
