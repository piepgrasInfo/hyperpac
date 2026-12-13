#ifndef APPLICATION_H
#define APPLICATION_H

/*!	\file
 * 	\brief the applications the program shows: a base, and the scenes - the 2D test, the 3D test with its turning
 * 		   cubes, the solar system, the Delaunay triangulation
 *
 * 	drawfunc.cpp's ApplicationManager holds them, each a singleton made by its exemplar(): scene 0 the 2D test,
 * 	scene 1 the 3D test, scene 2 the solar system, then Delaunay. laplaceSolverApp and bulletWorld are parked,
 * 	commented out, on APIs that have since moved. The unit's plan and report are under
 * 	refactor/units/engine/application/.
 */

#include "engine/math/hcMatrix.h"
#include "engine/hcScene2D.h"
#include "engine/hcScene3D.h"
#include "engine/hcDObject2D.h"
#include "engine/hcSet.h"
#include "engine/hcTime.h"
#include "engine/input.h"
#include "engine/hcMazeChase.h"
#include "engine/overlay.h"
#include <GL/glew.h>
#include <GLFW/glfw3.h>
#include "engine/hcWindowState.h"
#include "engine/hcConstants.h"

#include "src/interpMagField.h"

#include "src/delaunayTriangulationSpherical.h"
#include "src/delaunayTriangulationUtils.h"
#include "engine/hcCamera.h"
#include "engine/hcDFragment2D.h"
#include "engine/hcDFragment3D.h"
#include "engine/hcDFragment5D.h"
#include "engine/hcLightSource.h"
#include "engine/hcProjection.h"
#include "engine/math/hcLine.h"
#include "engine/math/hcVec.h"
#include "engine/math/hcVecConstants.h"

#include <memory>
#include <string>
#include <utility>
#include <vector>

/*!	\brief an application: something the program shows, with its own scene, keys and frame
 *
 * 	The manager calls, each frame the application is shown, control() with the frame's time and the scroll,
 * 	handle() with the events, drawFunc() to draw. An application starts itself in its first drawFunc() (init(),
 * 	\c initialized). Each is a singleton, made by its exemplar() with the program it draws with and the window:
 * 	neither copied nor moved, as its keys' actions act on it. GL calls: the thread of the GL context only.
 */
class Application{
public:

    std::string title;                      /*!< \brief its name, as the F1 menu lists it                           */
    bool initialized = false;               /*!< \brief whether init() has run: drawFunc() runs it first            */
    GLuint programID = 0;                   /*!< \brief the shader program it draws with                            */
    GLFWwindow *window = nullptr;           /*!< \brief the window, for the keys and the mouse it polls             */

    Application() = delete;		/*!< \brief an application needs its title, program and window				*/

    /*!	\brief an application, not started yet
     * 	\param	appTitle	its name
     * 	\param	program		the shader program it draws with
     * 	\param	appWindow	the window
     */
    Application(const std::string &appTitle, GLuint program, GLFWwindow *appWindow);
    Application(const Application &other)            = delete;	/*!< \brief the keys' actions act on this one	*/
    Application &operator=(const Application &other) = delete;	/*!< \brief the keys' actions act on this one	*/
    virtual ~Application() = default;       /*!< \brief its scene goes with it                                      */

    virtual void init(){}                   /*!< \brief starts the application: its scene, its camera               */

    /*!	\brief draws a frame, starting the application first if it has not
     * 	\param	timediff	the frame's time, seconds
     */
    virtual void drawFunc([[maybe_unused]] float timediff){}

    /*!	\brief a frame's control: the camera's held keys and the mouse, polled
     * 	\param	timediff		the frame's time, seconds
     * 	\param	dt				the frame's time, hcDate's units
     * 	\param	scrollX			the horizontal scroll
     * 	\param	scrollY			the vertical scroll
     * 	\param	updateCamera	whether the camera moves: not with the menu open
     */
    virtual void control(float timediff, int128 dt, double scrollX, double scrollY, bool updateCamera) = 0;

    /*!	\brief a key, mouse-button or scroll event, while the application is shown and the menu closed
     * 	\param	event	the event
     * 	\return	whether it was the application's: then it goes to no application below
     *
     * 	Runs the binding in keys for it, if there is one. What is held — the camera's keys, the cursor — is
     * 	polled in control() instead.
     */
    virtual bool handle(const InputEvent &event) { return keys.dispatch(event); }

    /*!	\brief the application's own keys, for a list of them
     * 	\return	the table the default handle() dispatches to; an application that forwards (starSystemApp) has
     * 			its keys elsewhere
     */
    [[nodiscard]] const KeyBindings &keyBindings() const { return keys; }

    /*!	\brief shows or hides the application's part of the 2D overlay: the main loop's F2, which shows or hides the
     * 		   frame rate as well, tells every application, shown or not
     * 	\param	shown	whether the overlay is shown
     *
     * 	Nothing by default: only the star system has an overlay of its own.
     */
    virtual void showOverlay([[maybe_unused]] bool shown) {}

protected:

    KeyBindings keys;			/*!< \brief the application's keys, bound in its constructor	*/

    /*!	\brief a fragment made for an object to take over at once: hcDObjectND's constructor and init() own it
     * 	\param	args	the fragment's constructor's arguments
     * 	\return	the fragment
     */
    template<class Fragment, class... Args>
    static Fragment &fragmentForAnObject(Args &&...args)
    {
        return *std::make_unique<Fragment>(std::forward<Args>(args)...).release();
    }
};

//*
/*!	\brief scene 0, the 2D test: a maze chase in the hyperbolic plane, drawn in the Poincaré disc (hcMazeChase);
 * 		   the first test figures - a point turning on the disc, with segments and circles, in a frame - behind T
 *
 * 	The scene is made anew each frame: the game's layers as fragments of their objects (hcDMesh2D), and with T the
 * 	figures, the moving point's and the hyperbolic segments' fragments made again, as their objects take them over.
 * 	The game is updated in control() and keeps its keys here: the arrows and WASD steer, Enter starts, P pauses,
 * 	V changes the view, G shows the tiling, + and - and the wheel zoom, Home returns to the closest view. Its score line and messages are a 2D overlay of its own, which F2 shows
 * 	or hides with the frame rate.
 */
class test2Dapp : public Application{
public:

    Vec2D origin;                           /*!< \brief the disc's centre                                           */
    hcDObject2D hyperbolicplane;            /*!< \brief the unit circle: the hyperbolic plane's horizon             */
    Vec2D v6;                               /*!< \brief an end of the segment degline                               */
    Vec2D v5;                               /*!< \brief its other end                                               */
    Vec2D v7;                               /*!< \brief testkreis's centre                                          */
    hcDObject2D testkreis;                  /*!< \brief a circle of 0.5 about v7                                    */
    Vec2D v8;                               /*!< \brief testkreis2's centre                                         */
    hcDObject2D testkreis2;                 /*!< \brief a circle of 2.48 about v8                                   */
    hcDObject2D dickertest;                 /*!< \brief the hyperbolic segment from v1 to v2, made each frame        */
    hcDObject2D degline;                    /*!< \brief the hyperbolic segment from v5 to v6, made each frame        */
    Vec2D v1;                               /*!< \brief a fixed point                                               */
    Vec2D v2;                               /*!< \brief the point turning about the origin, a radian a second       */
    hcLine2D testline1;                     /*!< \brief the line from the origin to v1                              */
    hcDObject2D l_seg1;                     /*!< \brief its segment                                                 */
    hcLine2D testline2;                     /*!< \brief the line from the origin to v2, as v2 was                   */
    hcDObject2D l_seg2;                     /*!< \brief its segment                                                 */
    hcDObject2D hypP1;                      /*!< \brief v1, drawn                                                   */
    hcDObject2D hypP2;                      /*!< \brief v2, drawn: made each frame                                  */
    hcScene2D test;                         /*!< \brief the scene, emptied and filled each frame                    */
    //hcScene2D *scene;
    hcDObject2D rectangle;                  /*!< \brief a rectangle, not drawn: its append is commented out         */
    hcDObject2D frame;                      /*!< \brief a frame about the disc                                      */
    bool showFigures = false;               /*!< \brief whether the test figures are drawn, over the game (T)       */
    hcMazeChase chase;                      /*!< \brief the game                                                    */
    std::vector<std::unique_ptr<hcDObject2D>> chaseLayers;  /*!< \brief an object for each of its layers, made anew
                                                             *          each frame; more as more are needed		*/
    Overlay hud;                            /*!< \brief its score line and message, made anew when they change      */

    /*!	\brief the one 2D test, made on the first call
     * 	\param	program		the shader program it draws with: the first call's
     * 	\param	appWindow	the window: the first call's
     * 	\return	the application
     */
    static test2Dapp& exemplar(GLuint program, GLFWwindow *appWindow){
        static test2Dapp instance(program, appWindow);
        return instance;
    }

    void init() override;                   /*!< \brief nothing to start                                            */

    /*!	\brief turns v2 and draws the scene, made anew
     * 	\param	timediff	the frame's time, seconds
     */
    void drawFunc(float timediff) override;

    /*!	\brief the game's time goes on, and the wheel zooms: not while the menu is open, when the loop does not call this
     * 	\param	timediff		the frame's time, seconds
     * 	\param	dt				unused
     * 	\param	scrollX			unused
     * 	\param	scrollY			the wheel's notches: away from the user zooms in, a step a notch
     * 	\param	updateCamera	unused
     */
    void control(float timediff, int128 dt, double scrollX, double scrollY, bool updateCamera) override;

    /*!	\brief shows or hides the game's overlay, as F2 does the frame rate
     * 	\param	shown	whether it is shown
     */
    void showOverlay(bool shown) override { hud.visible = shown; }

private:
    std::string hudStatus;                  // what the overlay shows now, with the framebuffer's size it was made for
    std::string hudMessage;
    int hudWidth    = 0;
    int hudHeight   = 0;

    void bindKeys();                        // the game's keys
    void drawFigures(float timediff);       // the test figures, appended to the scene
    void updateHud();                       // the overlay made anew if what it shows has changed

    test2Dapp(GLuint program, GLFWwindow *appWindow):
        Application("2D Test", program, appWindow),
        origin(0.0, 0.0),
        hyperbolicplane(fragmentForAnObject<hcDCircle2D>(origin, 1.0)),
        v6(0.5, 0.5),
        v5(0.55, 0.55),
        v7(1.0, 1.0),
        testkreis(fragmentForAnObject<hcDCircle2D>(v7, 0.5)),
        v8(2.125, -1.625),
        testkreis2(fragmentForAnObject<hcDCircle2D>(v8, 2.48)),
        v1(-0.5, 0.0),
        v2(-0.85, -0.5),
        testline1(origin, v1),
        l_seg1(fragmentForAnObject<hcDLineSeg2D>(testline1, 0.0, 1.0)),
        testline2(origin, v2),
        l_seg2(fragmentForAnObject<hcDLineSeg2D>(testline2, 0.0, 1.0)),
        hypP1(fragmentForAnObject<hcDPoint2D>(v1)),
        hypP2(fragmentForAnObject<hcDPoint2D>(v2)),
        test(),
        rectangle(fragmentForAnObject<hcDRectangle2D>(1.5, 0.5)),
        frame(fragmentForAnObject<hcDFrame2D>())
    {
        bindKeys();
    }
    test2Dapp(const test2Dapp&) = delete;
};//*/

//*
/*!	\brief scene 1, the 3D test: the drawable 3D shapes, a tesseract and a penteract turning, and a wall of cubes
 * 		   turning in each basic plane of 3D, 4D and 5D space
 *
 * 	**The objects** are the app's (\c objects), each owning its fragment; the scene holds them by address, and the
 * 	fragment pointers below observe them. Made by init(), on the first frame. **The turning:** the tesseract and the
 * 	penteract turn in two planes at once, a radian a second, accumulated; the penteract's fixed axis changes every
 * 	10 seconds. The wall's cubes are each turned from rest by the angle so far, a radian a second.
 */
class test3Dapp : public Application{
public:

    hcScene3D scene;                        /*!< \brief the scene and its camera                                    */

    std::vector<std::unique_ptr<hcDObject3D>> objects;  /*!< \brief the objects in the scene, the app's: the scene holds
                                                         *          them by address, each owns its fragment     */

    hcDSphere3D *sphere = nullptr;          /*!< \brief a sphere of 0.5, in its object                              */
    hcDCubeSimple3D *cubeSimple = nullptr;  /*!< \brief a simple cube, in its object                               */
    std::unique_ptr<hcDCube3D> cube;        /*!< \brief a cube, made and not placed                                 */
    hcDCylinder3D *cylinder = nullptr;      /*!< \brief a cylinder, in its object                                   */
    hcDVector3D *vector = nullptr;          /*!< \brief an arrow, in its object                                     */
    hcDOrthotope3D *orthotope = nullptr;    /*!< \brief a flat box, 2 x 2 x 0.001, in its object                    */
    hcDPlane3D *plane = nullptr;            /*!< \brief a plane, in its object                                      */
    hcDProjected4DObject *projTesseract = nullptr;  /*!< \brief the tesseract projected into 3D, in tessi      */
    Matrix5x5 tesseractTF;                  /*!< \brief the tesseract's turning, accumulated in double: its fragment's
                                             *          float transformation is set from it each frame		*/
    hcDLineSeg3D *lineSeg = nullptr;        /*!< \brief a segment, in its object                                    */
    hcDLineStrip3D *lineStrip = nullptr;    /*!< \brief a Lissajous strip of 100 points, in its object             */
    hcDPointCloud3D *pointCloud = nullptr;  /*!< \brief the same points as a cloud, in its object                  */
    hcDObject3D *falcon = nullptr;          /*!< \brief a model to load: never made, its loading commented out      */
    hcDObject3D *tessi = nullptr;           /*!< \brief the tesseract's object in the scene                         */
    std::unique_ptr<hcDProjected5DObject> projPenteract5;
                                            /*!< \brief the penteract, projected from 5D into 4D each frame		*/
    hcDProjected4DObject *projPenteract = nullptr;  /*!< \brief its 4D projection, projected into 3D as the tesseract's	*/
    hcDObject3D *penteracti = nullptr;      /*!< \brief that in the scene, next to the tesseract				*/
    MatrixNxN<6, hcFloat> penteractTF;      /*!< \brief the penteract's turning, accumulated in double				*/
    float penteractClock = 0.0f;            /*!< \brief seconds shown: every 10 its fixed axis changes			*/

    /*!	\brief a 3D cube in the scene, turning in the basic plane of axes a and b */
    struct TurningCube3D
    {
        hcDObject3D *object;                /*!< \brief the cube in the scene; turned through its model transformation	*/
        uint a;                             /*!< \brief the plane's first axis											*/
        uint b;                             /*!< \brief its second															*/
    };
    /*!	\brief a tesseract, projected into 3D, turning in the basic plane of 4D space of axes a and b */
    struct TurningCube4D
    {
        hcDProjected4DObject *projection;   /*!< \brief its projection, in the scene										*/
        uint a;                             /*!< \brief the plane's first axis											*/
        uint b;                             /*!< \brief its second															*/
    };
    /*!	\brief a penteract, projected into 4D and on into 3D, turning in the basic plane of 5D space of axes a and b */
    struct TurningCube5D
    {
        std::unique_ptr<hcDProjected5DObject> shadow;   /*!< \brief its projection into 4D						*/
        hcDProjected4DObject *projection;   /*!< \brief that projected into 3D, in the scene							*/
        uint a;                             /*!< \brief the plane's first axis											*/
        uint b;                             /*!< \brief its second															*/
    };
    std::vector<TurningCube3D> planeCubes3D;    /*!< \brief one cube per basic plane of 3D: 3, in a column			*/
    std::vector<TurningCube4D> planeCubes4D;    /*!< \brief one tesseract per basic plane of 4D: 6, in 2 columns		*/
    std::vector<TurningCube5D> planeCubes5D;    /*!< \brief one penteract per basic plane of 5D: 10, in 3 columns		*/
    float planeClock = 0.0f;                /*!< \brief seconds shown: the cubes' angle, at one radian a second		*/

    /*!	\brief the one 3D test, made on the first call
     * 	\param	program		the shader program it draws with: the first call's
     * 	\param	appWindow	the window: the first call's
     * 	\return	the application
     */
    static test3Dapp& exemplar(GLuint program, GLFWwindow *appWindow){
        static test3Dapp instance(program, appWindow);
        return instance;
    }

    void init() override;                   /*!< \brief makes and places the objects, the camera at the start view  */

    /*!	\brief the start view (Home): the camera in front of the wall of turning cubes, so near that the wall fills
     * 		   the window's width; the other test objects are to its right, a turn of the camera away
     */
    void startView();

    /*!	\brief turns the tesseract, the penteract and the wall's cubes, and draws the scene
     * 	\param	timediff	the frame's time, seconds
     */
    void drawFunc(float timediff) override;

    /*!	\brief moves the camera with the held keys and the mouse: Shift ten times faster, Caps Lock a tenth
     * 	\param	timediff		unused
     * 	\param	dt				the frame's time, hcDate's units
     * 	\param	scrollX			the horizontal scroll
     * 	\param	scrollY			the vertical scroll
     * 	\param	updateCamera	whether the camera moves
     */
    void control(float timediff, int128 dt, double scrollX, double scrollY, bool updateCamera) override;

private:
    test3Dapp(GLuint program, GLFWwindow *appWindow):
        Application("3D Test", program, appWindow),
        scene()
    {
        keys.onPress(GLFW_KEY_HOME, "the start view", [this]{ startView(); });
    }
    test3Dapp(const test3Dapp&) = delete;
};//*/

/*
class laplaceSolverApp : public Application{
public:

    Matrix4x4 tfMat;
    hcPerspectiveProjection3D perspective;
    hcCamera3D camera;

    VisMagfield laplaceSolver;

    static laplaceSolverApp& exemplar(GLuint programID, GLFWwindow *window){
        static laplaceSolverApp instance(programID, window);
        return instance;
    }

    virtual void init();
    virtual void drawFunc(float timediff);
    virtual void control(float timediff, int128 dt, double scrollX, double scrollY, bool updateCamera);

private:
    laplaceSolverApp(GLuint programID, GLFWwindow *window):
        Application("Laplace Solver 1", programID, window),
        perspective(0.01, 110.0, -0.01*windowState().aspectRatio, 0.01*windowState().aspectRatio, -0.01, 0.01),
        camera(perspective),
        laplaceSolver("../hyperpac/data/PFSS/laplaceSolver1/")
    {}
    laplaceSolverApp(const laplaceSolverApp&);
};//*/


//*
/*!	\brief scene 2, the solar system: InterplanetaryMagField, with its own camera, keys and overlay
 *
 * 	The application forwards: its frames, its control and its events go to the star system, which is made from
 * 	../data/PFSS/ and ../data/starSystem0. Started (init(), on its first frame), it loads the solutions computed
 * 	before and shows the Sun close up with its field lines; without one the scene says how to compute it (X).
 */
class starSystemApp : public Application{
public:

    Matrix4x4 tfMat;                        /*!< \brief unused                                                      */
    hcPerspectiveProjection3D perspective;  /*!< \brief camera's projection                                         */
    hcCamera3D camera;                      /*!< \brief unused: the star system has a camera of its own             */

    InterplanetaryMagField starSystem;      /*!< \brief the solar system, the interplanetary field and its overlay  */

    /*!	\brief the one solar system, made on the first call
     * 	\param	program		the shader program it draws with: the first call's
     * 	\param	appWindow	the window: the first call's
     * 	\return	the application
     */
    static starSystemApp& exemplar(GLuint program, GLFWwindow *appWindow)
    {
        static starSystemApp instance(program, appWindow);
        return instance;
    }

    void init() override;                   /*!< \brief loads the PFSS solutions computed before, if any, and takes the
                                             *          scene's start view (InterplanetaryMagField::startView())		*/

    /*!	\brief draws the star system
     * 	\param	timediff	the frame's time, seconds
     */
    void drawFunc(float timediff) override;

    /*!	\brief the Sun's control, then the star system's
     * 	\param	timediff		unused
     * 	\param	dt				the frame's time, hcDate's units
     * 	\param	scrollX			the horizontal scroll
     * 	\param	scrollY			the vertical scroll
     * 	\param	updateCamera	whether the camera moves
     */
    void control(float timediff, int128 dt, double scrollX, double scrollY, bool updateCamera) override;

    /*!	\brief the star system's keys
     * 	\param	event	the event
     * 	\return	whether the star system took it
     */
    bool handle(const InputEvent &event) override { return starSystem.handle(event); }

    /*!	\brief shows or hides the star system's overlay: its maps and labels
     * 	\param	shown	whether it is shown
     */
    void showOverlay(bool shown) override { starSystem.overlay.visible = shown; }

private:
    starSystemApp(GLuint program, GLFWwindow *appWindow):
        Application("Solar System", program, appWindow),
        perspective(0.01f, 1100.0f, static_cast<float>(-0.01*windowState().aspectRatio), static_cast<float>(0.01*windowState().aspectRatio), -0.01f,
                    0.01f),
        camera(perspective),
        starSystem("../data/PFSS/", "../data/starSystem0", appWindow)
    {}
    starSystemApp(const starSystemApp&) = delete;
};//*/

/*
class bulletWorld : public Application{
public:
    Matrix4x4 tfMat;
    PerspectiveProjection3D perspective;
    Camera3D camera;
    Scene3D scene;
    hcDSphere3D testsphere;
    DirectionalLS testlight;
    hcDCube3D testcube;
    hcDOrthotope3D plane;
    hcDObject3D falcon;

    Scene3D *scene3D;

    static bulletWorld& exemplar(GLuint programID, GLFWwindow *window){
        static bulletWorld instance(programID, window);
        return instance;
    }

    virtual void init();
    virtual void drawFunc(float timediff);
    virtual void control(float timediff);

private:
    bulletWorld(GLuint programID, GLFWwindow *window):
        Application("3D/Physics Sandbox", programID, window),
        perspective(0.1, 11000.0, -0.1*windowState().aspectRatio, 0.1*windowState().aspectRatio, -0.1, 0.1),
        camera(perspective),
        scene(10, camera, true),
        testsphere(origin3D, 1.0),
        testcube(3.0),
        plane(50, 50, 1)
    {}
    bulletWorld(const bulletWorld&);
};*/

//*
/*!	\brief a spherical Delaunay triangulation of points on the solar surface, subdivided with Page Up and Down
 *
 * 	It cannot start today: SphericalDelaunyTriangulation::createTriangulation_proj() falls off its end without
 * 	returning, and the program traps there on the first frame (refactor/BUGS.md, the Delaunay unit's).
 */
class Delaunay : public Application{
public:
    Matrix4x4 testmat;                      /*!< \brief a transformation, set and not used                          */
    hcPerspectiveProjection3D perspective;  /*!< \brief the camera's projection                                     */
    hcCamera3D camera;                      /*!< \brief the camera, copied into the scene                           */
    hcScene3D test3D;                       /*!< \brief the scene                                                   */
    hcDirectionalLS testlight;              /*!< \brief a light, set and not put in the scene                       */
    hcDPointCloud3D gridVis;                /*!< \brief the seeds as a cloud                                         */
    std::unique_ptr<hcDObject3D> gridObject;    /*!< \brief the seeds in the scene, a cloud of their own			*/
    hcScene3D *scene3D = nullptr;           /*!< \brief test3D, once started                                        */
    hcDSphere3D testsphere;                 /*!< \brief the Sun at the drawing's scale: not in the scene             */
    hcDObject3D triangulationSurf;          /*!< \brief the triangulation's surface, exported into                 */
    hcDObject3D triangulationWire;          /*!< \brief its edges, likewise                                         */
    hcDObject3D voronoiVertices;            /*!< \brief its Voronoi vertices, likewise                              */
    hcSetStorage<DelPoint> dataStorage;     /*!< \brief the seed points, owned                                      */
    hcSetStorage<DelPoint> newTriangulationPointStorage;    /*!< \brief unused                              */
    SphericalDelaunyTriangulation triang;   /*!< \brief the triangulation                                           */
    uint numPoints = 1300;                  /*!< \brief the points subdivided to: Page Up and Down step it          */

    /*!	\brief the one Delaunay application, made on the first call: its keys bound
     * 	\param	program		the shader program it draws with: the first call's
     * 	\param	appWindow	the window: the first call's
     * 	\return	the application
     */
    static Delaunay& exemplar(GLuint program, GLFWwindow *appWindow){
        static Delaunay instance(program, appWindow);
        return instance;
    }

    void init() override;                   /*!< \brief the six seeds triangulated, the camera at 5 looking in      */

    /*!	\brief draws the scene, starting first
     * 	\param	timediff	unused
     */
    void drawFunc(float timediff) override;

    /*!	\brief nothing: the camera stands
     * 	\param	timediff		unused
     * 	\param	dt				unused
     * 	\param	scrollX			unused
     * 	\param	scrollY			unused
     * 	\param	updateCamera	unused
     */
    void control(float timediff, int128 dt, double scrollX, double scrollY, bool updateCamera) override;

private:
    Delaunay(GLuint program, GLFWwindow *appWindow):
        Application("Delaunay", program, appWindow),
        perspective(0.1f, 110.0f, static_cast<float>(-0.1*windowState().aspectRatio), static_cast<float>(0.1*windowState().aspectRatio), -0.1f, 0.1f),
        camera(perspective),
        //test3D(10, camera),
        testsphere(origin3D, 1.0),
        triang(1000, 0)
    {
        keys.onPress(GLFW_KEY_PAGE_UP,   "one point more, from six seed points", [this]{ morePoints(); });
        keys.onPress(GLFW_KEY_PAGE_DOWN, "one point fewer, from three seed points", [this]{ fewerPoints(); });
    }
    Delaunay(const Delaunay&) = delete;
    void morePoints();		/*!< Page Up: triangulates six seed points, subdivided to one point more	*/
    void fewerPoints();		/*!< Page Down: triangulates three seed points, subdivided to one point fewer (not below 4)	*/
};//*/

#endif // APPLICATION_H
