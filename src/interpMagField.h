#ifndef INTERPMAGFIELD_H
#define INTERPMAGFIELD_H

#include "engine/hcStarSystem.h"
#include "engine/hcMenu.h"
#include "engine/hcSet.h"

#include "src/flares.h"
#include "src/DPFSSsolution.h"
#include "src/DMagline.h"
#include "src/euv.h"
#include "engine/hcImage.h"
#include "engine/hcProgress.h"
#include "engine/hcSpacecraft.h"
#include "engine/hcTime.h"
#include "engine/math/hcVec.h"
#include "src/enum.h"

#include <array>
#include <atomic>
#include <chrono>
#include <functional>
#include <string>
#include <thread>

/*!	\file
 * 	\brief scene 2: the solar system with the Sun's magnetic field, and the field lines tracked from points in it
 *
 * 	starSystemApp (engine/application.h) holds the one InterplanetaryMagField. The plan and the report are under
 * 	refactor/units/src/interpMagField/.
 */

class TrackedMagline;

/*!	\brief the solar system as scene 2 shows it: the Sun as HelioMagfield with its PFSS solutions, Ulysses and its
 * 	instruments, the flares, and an overlay of the active solution's polarity maps with backmapped points and labels
 *
 * 	**Made** from the star system in \c workPath (planets, textures) and the solutions in \c dataPath, at 2008-01-01
 * 	21:45: the system's Sun replaced by a HelioMagfield; the flares of the GOES report of 2014 with one X flare on the
 * 	Sun; Ulysses from its trajectory, with SWICS, SWOOPS and VHM/FGM - none without the trajectory's file, said once;
 * 	the overlay. The other spacecraft are parked (null). Everything made is handed to an owner that takes it over -
 * 	the system its bodies, a craft its instruments, the Sun the flares, the overlay its images and labels, an image
 * 	its marks; the pointers here only name them. No solution is loaded: the application does that when it starts
 * 	(loadStoredSolutions(), startView()).
 *
 * 	**The start view** (startView(), Home): with a solution shown, the Sun close up with its field lines traced from
 * 	the source surface and from the photosphere; without one, the inner solar system from above.
 *
 * 	**Computing** (startComputing(), X): the PFSS solutions of the magnetograms in ../data/PFSS/input/ are computed on
 * 	a thread of the scene's own while the program goes on - HelioMagfield::batchRotationComputing(), which draws
 * 	nothing. It reports to \c computeProgress; update() shows that below the picture as a progress bar, and when the
 * 	thread has ended joins it, loads the solutions and goes to the start view. While it computes, X, I, G and Y only
 * 	say so. stopComputing() - the destructor calls it - asks the computation to stop and waits for it: within a solver
 * 	sweep or a field line, also when it is asked before the thread has got going. Without a solution and without a computation the notice says how to get one, and how long
 * 	this build - with or without CUDA - takes.
 *
 * 	**Each frame** (update()) the active solution's grid slice and visibilities follow the keys' flags, Ulysses' Parker
 * 	spiral is drawn at its SWICS wind speed (450 km/s without), and the overlay follows the date and the solution.
 *
 * 	**The overlay**: the polarity maps of the active solution at the source surface and at the photosphere (grey
 * 	without one), the sub-Earth longitude and the points the Earth and Ulysses map back to on the source surface
 * 	along a Parker spiral of 450 km/s, and labels of the date, the rotation and the solution.
 *
 * 	**Keys** (bindKeys()) next to the star system's. **Not copied.** Made where the program makes it - a static -
 * 	or anywhere (IM1); a GL context must be current.
 */
class InterplanetaryMagField : public hcSolarSystem{
public:

	// parked (refactored at the gate): the EIT images of the rotations, shown by F5 and F6
	//EITcontainer *EITobs = nullptr;

    hcMenu2D overlay;								/*!< \brief the maps and labels over the scene; the loop's F2 shows or hides it (showOverlay())	*/
    hcMenuScribbleImage *sourceSurfaceIMG	= nullptr;	/*!< \brief the source surface's polarity map, top right; the overlay's	*/
    hcMenuScribbleImage *photosphereIMG		= nullptr;	/*!< \brief the photosphere's, below it; the overlay's					*/
    std::string sourceSurfaceIMG_fn;				/*!< \brief the source surface's map shown: its file, or the name it would have	*/
    std::string photosphereIMG_fn;					/*!< \brief the photosphere's										*/

    // parked (refactored at the gate): the flares' marks on the photosphere's map
    //hcSet<FlareScribble> photScribbles;

    hcMenuLabel *labelTime			= nullptr;	/*!< \brief the date, YYYY-MM-DD; the overlay's						*/
    hcMenuLabel *labelCR			= nullptr;	/*!< \brief the Carrington rotation									*/
    hcMenuLabel *labelInstrument	= nullptr;	/*!< \brief the active solution's magnetograph, or N/A					*/
    hcMenuLabel *labelModel			= nullptr;	/*!< \brief its model, or N/A											*/
	hcMenuLabel	*labelMethod		= nullptr;	/*!< \brief its method, or N/A											*/
	hcMenuLabel *labelGroup			= nullptr;	/*!< \brief who computed it, or N/A									*/
    hcMenuLabel *labelGrid			= nullptr;	/*!< \brief its grid's size, or N/A									*/
    hcMenuLabel *labelIDstring		= nullptr;	/*!< \brief made and placed, its text parked (updateOverlay())			*/

    /*!	\brief what the scene says below its picture while it has no solution to show or computes one	*/
    struct Notice{
    	std::array<std::string, 4> lines;	/*!< \brief the headline and what follows it; while computing: the headline, the
    											 step, the step's detail, the times - the bar after the second			*/
    	double bar = -1.0;					/*!< \brief the progress bar's filled share, 0 to 1; negative: no bar		*/

    	/*!	\brief whether two notices say the same
    	 * 	\param	other	the other notice
    	 * 	\return	true for equal lines and bars
    	 */
    	[[nodiscard]] bool operator==(const Notice &other) const = default;
    };

    std::array<hcMenuLabel *, 4> noticeLabels{};	/*!< \brief the notice's lines, below the picture; the overlay's		*/
    hcMenuImage *progressBar			= nullptr;	/*!< \brief the notice's bar, after the second line; the overlay's		*/
    hcProgress computeProgress;						/*!< \brief what the computation reports and is asked through		*/

    hcScribble *subSolarPoint			= nullptr;	/*!< \brief the sub-Earth longitude on the source surface's map; the map's	*/
	hcScribble *earthParkerBackmapped	= nullptr;	/*!< \brief the Earth mapped back along a Parker spiral to the source surface	*/
	hcScribble *ulyssesParkerBackmapped	= nullptr;	/*!< \brief Ulysses, likewise										*/
	hcScribble *stereoAbackmapped		= nullptr;	/*!< \brief STEREO-A, likewise (parked craft: never moved)			*/
	hcScribble *stereoBbackmapped		= nullptr;	/*!< \brief STEREO-B, likewise										*/

	hcSetStorage<TrackedMagline> trackedMaglines{128};	/*!< \brief the tracked field lines, owned						*/
    FlareContainer *flares			= nullptr;	/*!< \brief the flares, the Sun's; F3 shows those in progress			*/

    hcDSpacecraft *ulysses			= nullptr;	/*!< \brief Ulysses, the system's										*/
    hcDSpacecraft *ulysses2			= nullptr;	/*!< \brief Ulysses in HAE (parked, null)								*/
    hcDSpacecraft *ulysses3			= nullptr;	/*!< \brief Ulysses in HAED (parked, null)								*/
    hcDSpacecraft *ulysses4			= nullptr;	/*!< \brief Ulysses in HEEQ (parked, null)								*/
    hcDSpacecraft *stereoA			= nullptr;	/*!< \brief STEREO-A (parked, null)									*/
    hcDSpacecraft *stereoB			= nullptr;	/*!< \brief STEREO-B (parked, null)									*/
    hcDSpacecraft *soho				= nullptr;	/*!< \brief SOHO (parked, null)										*/
    hcDSpacecraft *ace				= nullptr;	/*!< \brief ACE (parked, null)											*/
    hcDSpacecraft *psp				= nullptr;	/*!< \brief Parker Solar Probe (parked, null)							*/
    hcDSpacecraft *voy1				= nullptr;	/*!< \brief Voyager 1 (parked, null)									*/
    hcDSpacecraft *voy2				= nullptr;	/*!< \brief Voyager 2 (parked, null)									*/

    bool darkTheme			= false;	/*!< \brief a grey background (U) instead of white						*/
    bool pinCamToEarth		= false;	/*!< \brief the camera at the Earth, looking at the Sun (T)			*/
    bool gridVisible		= false;	/*!< \brief the active solution's grid drawn (F9)						*/
    bool gridRadial			= false;	/*!< \brief a radial slice of it (true) or a spherical shell (F8)		*/
    uint gridSlice			= 0;		/*!< \brief which slice or shell										*/
    bool showInvMapping		= true;		/*!< \brief the lines traced from the source surface drawn (F10)		*/
    bool showForwMapping	= false;	/*!< \brief the lines traced from the photosphere drawn (F11)			*/
    bool showTrackedMaglines= true;		/*!< \brief the tracked lines drawn (F12)								*/

    bool flaresVisible		= false;	/*!< \brief the flares shown (F3)										*/
    bool euvVisible			= false;	/*!< \brief the EIT images shown (F5; parked)							*/
    uint euvID				= 0;		/*!< \brief which wavelength, 0 to 3 (F6; parked)						*/

    InterplanetaryMagField()												= delete;	/*!< \brief made from its data only	*/
    InterplanetaryMagField(const InterplanetaryMagField &other)				= delete;	/*!< \brief not copied				*/

    /*!	\brief the scene (class documentation)
     * 	\param	dataPath	the solutions' folder (HelioMagfield)
     * 	\param	workPath	the star system's folder
     * 	\param	window		the window the overlay draws in
     */
    InterplanetaryMagField(const char *dataPath, const char *workPath, GLFWwindow *window);

    ~InterplanetaryMagField() override;	/*!< \brief stops a computation and waits for it; what it made goes with its owners	*/

    InterplanetaryMagField &operator=(const InterplanetaryMagField &other)	= delete;	/*!< \brief not copied	*/
    InterplanetaryMagField(InterplanetaryMagField &&other)					= delete;	/*!< \brief not moved	*/
    InterplanetaryMagField &operator=(InterplanetaryMagField &&other)		= delete;	/*!< \brief not moved	*/

    void update() override;		/*!< \brief brings the frame up to date (class documentation)							*/

    /*!	\brief draws the system, then the overlay when it is visible
     * 	\param	timediff	the frame's time (s)
     * 	\param	programID	the shader program
     */
    void draw(float timediff, GLuint programID) override;

    /*!	\brief the camera and the animation clock (hcStarSystem::control()), and the overlay's mouse; the keys are bound
     * 	(bindKeys()) and arrive through handle()
     * 	\param	window			the window
     * 	\param	dt				the frame's time
     * 	\param	scrollX			the wheel's horizontal scroll
     * 	\param	scrollY			its vertical scroll
     * 	\param	updateCamera	whether the mouse turns the camera
     */
    void control(GLFWwindow *window, int128 dt, double scrollX, double scrollY, bool updateCamera) override;

    /*!	\brief tracks 21 field lines in a solution - through a point and two circles of ten around it, offset 0.1 and
     * 	0.2 rad in colatitude and longitude (wrapped at the poles and at 2 pi) - drawn in its inverse map (visible when
     * 	it is the active solution), the solution's objects then appended to its sun
     * 	\param	pos			the centre (r, theta, phi)
     * 	\param	solution	the solution
     */
    void createMaglineBundle(const Vec3D &pos, DPFSSsolution &solution);

    /*!	\brief removes every tracked line from its solution and the field; the solutions' maps stay in their suns (IM3)	*/
    void clearTrackedMaglines();

    /*!	\brief STEREO-A's position mapped back along a Parker spiral of 450 km/s to the source surface, the tracked
     * 	lines cleared and a bundle tracked there in every solution of the date's rotation, marked on the active
     * 	solution's maps; nothing without STEREO-A (parked) or the rotation's solutions
     */
    void getMagneticConnection_stereoA();

    void getMagneticConnection_stereoB();	/*!< \brief as getMagneticConnection_stereoA(), for STEREO-B			*/

    /*!	\brief saves the front buffer's lower-left 700 x 700 pixels as a bitmap
     * 	\param	filename	the file
     */
    void screenshot(const std::string &filename);

    /*!	\brief G: loads the superconfig's solutions and saves each one's view - from 80 drawing units along x, its
     * 	maps both ways shown, the overlay hidden - as \<its file name\>.bmp
     * 	\param	window	the window, swapped after each view
     */
    void screenshotCompilation(GLFWwindow *window);

    /*!	\brief makes the overlay's maps (grey), marks and labels, placed on its right, and the notice's lines and bar,
     * 	empty, below the picture
     * 	\return	true
     */
    bool initOverlay();

    /*!	\brief the solutions the superconfig lists loaded, if there is a superconfig: what the application does at
     * 	its start; the date then just after the active solution's start
     */
    void loadStoredSolutions();

    /*!	\brief the camera at the scene's start view (class documentation); the camera freed from the Earth (T), and
     * 	for the close-up both kinds of field lines shown
     */
    void startView();

    /*!	\brief X: starts computing the solutions of the magnetograms in ../data/PFSS/input/
     * 	(HelioMagfield::batchRotationComputing()) on the scene's thread
     * 	\return	false, said, when a computation is running already or the folder holds no magnetogram
     */
    bool startComputing();

    /*!	\brief starts a computation on the scene's thread; update() takes its end up
     * 	\param	job	what the thread runs, given \c computeProgress to report to: it starts and finishes the progress
     * 				itself, draws nothing, and returns whether solutions are to be loaded now
     * 	\return	false, said, when a computation is running already
     */
    bool startComputing(std::function<bool(hcProgress &)> job);

    /*!	\brief asks a running computation to stop and waits for it; nothing is loaded. Nothing when none runs.	*/
    void stopComputing();

    /*!	\brief whether the scene's thread is computing
     * 	\return	true from startComputing() until update() has taken the end up, or stopComputing()
     */
    [[nodiscard]] bool isComputing() const { return computing; }

    /*!	\brief the notice for a state of the scene
     * 	\param	solutionLoaded	whether the Sun holds a solution: no notice then, unless one is computed
     * 	\param	isComputing		whether a computation runs: its step, bar, detail and times
     * 	\param	lastRunFailed	whether the last computation ended without solutions to load
     * 	\param	magnetograms	the files in ../data/PFSS/input/: with none the notice says how to fetch one
     * 	\param	progress		the computation's progress, read while it runs
     * 	\return	the lines and the bar
     */
    [[nodiscard]] static Notice composeNotice(bool solutionLoaded, bool isComputing, bool lastRunFailed, uint magnetograms,
    										  const hcProgress::Snapshot &progress);

    void updateOverlay();	/*!< \brief the maps, marks and labels for the date and the active solution			*/

    void dump() const override;	/*!< \brief prints a heading, then as hcSolarSystem::dump()						*/

private:

    /*!	\brief makes the scene (class documentation)
     * 	\param	dataPath	the solutions' folder
     * 	\return	true
     */
    bool init(const char *dataPath);

    void bindKeys();
    	/*!< \brief binds F3, F5, F6, F8 – F12, Home, I, G, X, Y, T, C, U, V and Page Up/Down to their actions,
    	 *		   next to the star system's own															*/

    /*!	\brief the notice brought up to date: composeNotice() for the scene's state, its lines and bar set
     * 	\return	whether a line changed, so that the overlay's canvas is drawn anew
     */
    bool updateNotice();

    void finishComputing();
    	/*!< \brief the ended computation's thread joined; its solutions loaded and the start view taken, or the
    	 *		   failure kept for the notice															*/

    /*!	\brief whether a key's action has to wait for the computation, said when it has
     * 	\param	what	the action, for the message
     * 	\return	isComputing()
     */
    bool busyComputing(const std::string &what) const;

    std::thread computeThread;					/*!< \brief the computation; joined by finishComputing() or stopComputing()	*/
    std::atomic<bool> computeEnded{false};		/*!< \brief set by the thread as its last act							*/
    std::atomic<bool> computeSucceeded{false};	/*!< \brief the job's return value										*/
    bool computing			= false;			/*!< \brief a computation was started and its end not yet taken up		*/
    bool lastComputeFailed	= false;			/*!< \brief the last computation ended without solutions to load		*/
    float overviewFov		= 0.0f;				/*!< \brief the camera's field of view as made: the overview's			*/
    uint magnetogramsFound	= 0;				/*!< \brief the files in ../data/PFSS/input/, counted every two seconds	*/
    std::chrono::steady_clock::time_point magnetogramsCountedAt{};	/*!< \brief when they were counted last			*/
    Notice shownNotice;							/*!< \brief the notice the labels and the bar show						*/

    void cycleGridSlice();
    	/*!< \brief F8: the grid's next slice — the lowest spherical shell, the highest, a radial slice, and round
    	 *		   again; nothing without an active solution													*/

    void loadSolutions();
    	/*!< \brief I: loads the solutions the superconfig lists, and sets the date just after the active one's start	*/

    /*!	\brief parked: the analyses that once followed the rotations' computation on the key X - Xu and Borovsky's
     * 	classification against the PFSS maps, the coronagraph analysis - behind a return at its top; nothing calls
     * 	it. X is startComputing() now, and the program goes on.
     */
    void parkedRotationAnalyses();

    /*!	\brief Y: renders the cover image to test.bmp, then asks the window to close; without an active solution it
     * 	reports and does nothing (IM5)
     * 	\param	window	the window
     */
    void coverImageAndExit(GLFWwindow *window);
};

/*!	\brief a field line tracked from a point through a solution: drawn in the solution's inverse map and marked where
 * 	it meets the photosphere and the source surface on the overlay's maps
 *
 * 	**Ownership.** The line is its own until it is appended to the inverse map, then the map's; the marks are its own
 * 	until they are appended to the maps, then the maps' - removeScribbles() takes them back and frees them. Destroyed,
 * 	it frees what is its own (IM4). Not copied.
 */
class TrackedMagline{
public:

	InterplanetaryMagField *magfield	= nullptr;	/*!< \brief the field whose overlay it is marked on, not owned					*/
	DPFSSsolution *solution				= nullptr;	/*!< \brief the solution it is traced through, not owned						*/
	Magline3D *magline					= nullptr;	/*!< \brief the line: its own, or the inverse map's once appended				*/
	int invPos							= -1;		/*!< \brief its slot in the inverse map, -1 if not appended					*/
	hcScribbleDot *photScribble			= nullptr;	/*!< \brief its mark on the photosphere's map: its own, or the map's once appended	*/
	hcScribbleDot *ssScribble			= nullptr;	/*!< \brief its mark on the source surface's map, likewise					*/
	bool maglineAppended				= false;	/*!< \brief the line is in the inverse map (the map owns it)				*/
	bool scribblesAppended				= false;	/*!< \brief the marks are on the maps (the maps own them)					*/

	TrackedMagline()										= delete;	/*!< \brief made from a point only		*/
	TrackedMagline(const TrackedMagline &other)				= delete;	/*!< \brief not copied					*/

	/*!	\brief traces the line through the point and appends it to the solution's inverse map, hidden; makes its marks
	 * 	\param	magfieldIn	the field, not owned
	 * 	\param	solutionIn	the solution, not owned
	 * 	\param	pos			the point (r, theta, phi)
	 */
	TrackedMagline(InterplanetaryMagField *magfieldIn, DPFSSsolution *solutionIn, const Vec3D &pos);

	TrackedMagline &operator=(const TrackedMagline &other) = delete;	/*!< \brief not copied					*/
	TrackedMagline(TrackedMagline &&other) = delete;					/*!< \brief not moved					*/
	TrackedMagline &operator=(TrackedMagline &&other) = delete;			/*!< \brief not moved					*/

	~TrackedMagline();	/*!< \brief frees what is its own: the marks, the line when it is not the inverse map's (IM4)	*/

	/*!	\brief appends the line, hidden, to the solution's inverse map
	 * 	\return	whether the map took it
	 */
	bool appendToSolution();

	/*!	\brief takes the line out of the inverse map and frees it, frees its marks
	 * 	\return	false when the map no longer holds it - freed with the map (reported) - or it has nothing to remove
	 */
	bool removeFromSolution();

	void appendScribbles();		/*!< \brief puts its marks on the overlay's maps, which own them then (reported if not)	*/
	void extractScribbles();	/*!< \brief takes its marks off the maps without freeing them						*/
	void removeScribbles();		/*!< \brief takes its marks off and frees them										*/

	void dump() const;			/*!< \brief prints its pointers and flags to stdout									*/
};

#endif // INTERPMAGFIELD_H
