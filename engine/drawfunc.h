#ifndef DRAWFUNC_H
#define DRAWFUNC_H

/*!	\file
 * 	\brief the program's main loop, its keys, and the application menu
 *
 * 	drawFunc() runs the applications (engine/application.h) frame by frame until Escape. Any number of them can be
 * 	shown at once, stacked: the one shown last is drawn over the others and offered each event first
 * 	(engine/applicationManager.h). Each frame's key, mouse-button and scroll events (engine/input.h) go to the
 * 	first layer that takes them: the welcome while it is shown, then the application menu while it is open — each
 * 	takes all of them — and otherwise the loop's keys, then the shown applications, the topmost first.
 *
 * 	**The welcome** is shown at every start, over the scene: the version and the basic keys (welcomeRows()). Any
 * 	key or mouse button closes it - the event does nothing else, nor does its release (welcomeControl()) -, H shows
 * 	it again.
 *
 * 	**The 2D overlay**: the frame rate, in the window's top right corner, counted over each second (FrameCounter,
 * 	frameRateText(), topRight()), and the applications' own overlays - scene 2's maps and labels. F2 shows or hides
 * 	all of it at once (LoopState::overlayVisible, Application::showOverlay()); it is shown at the start. The keys:
 *
 * 	| key                    | outside the menu                                     | in the menu                                        |
 * 	| ---------------------- | ---------------------------------------------------- | -------------------------------------------------- |
 * 	| Escape                 | ends the loop (on the press)                         | closes the menu, or at an application's level goes back up (on the release) |
 * 	| F1                     | opens the menu (on the release)                      | closes it, the mouse captured (on the release)      |
 * 	| Tab                    | captures or frees the mouse (on the release); free at the start | —                                       |
 * 	| H                      | shows the welcome again (on the press)               | —                                                  |
 * 	| F2                     | shows or hides the 2D overlay (on the press)         | —                                                  |
 * 	| F11                    | maximizes the window, or restores it                 | —                                                  |
 * 	| Shift + F11            | makes the window full screen, or puts it back        | —                                                  |
 * 	| M                      | —                                                    | captures or frees the mouse (on the press)         |
 * 	| 0 – 9                  | —                                                    | picks an application (on the press)                |
 * 	| D                      | —                                                    | shows the picked application on top, or hides it (on the press) |
 * 	| Alt + 0 – 9            | shows that application alone                         | —                                                  |
 * 	| Alt + Shift + 0 – 9    | shows that application on top, or hides it          | —                                                  |
 * 	| Alt + Page Down / Up   | shows the next / previous application alone          | —                                                  |
 *
 * 	The window is resized by its edges and corners with the cursor free (Tab, or the menu open); the scenes follow
 * 	it (hcEngine::resized()).
 *
 * 	The menu lists the applications — the digit, the title, and a checkbox, which a click switches like D. The
 * 	applications' own keys are theirs: those of the one on top win.
 *
 * 	drawFunc() needs the window's OpenGL context, current on the calling thread; loopKeys() and menuControl()
 * 	only set the window's cursor.
 */

#include "engine/hcScene2D.h"
#include "engine/application.h"
#include "engine/applicationManager.h"
#include "engine/input.h"

#include <GL/glew.h>
#include <GLFW/glfw3.h>

#include <memory>
#include <string>
#include <vector>

class hcTable;

/*!	\brief declared, **not implemented**: a call fails to link
 * 	\param	scene	unused
 */
void doFunnyStuffWithScene(hcScene2D *scene);

/*!	\brief what the keys outside the menu change in the loop	*/
struct LoopState
{
    bool running        = true;     /*!< \brief false once Escape is pressed: the loop ends					*/
    bool menuOpen       = false;    /*!< \brief the application menu is open									*/
    bool welcomeOpen    = true;     /*!< \brief the welcome is shown: at the start, and after H				*/
    int welcomeClosedBy = -1;       /*!< \brief the key that closed the welcome, until its release; -1: none	*/
    int welcomeClickedBy = -1;      /*!< \brief the mouse button that closed it, likewise						*/
    bool overlayVisible = true;     /*!< \brief the 2D overlay is shown - the frame rate, scene 2's maps; F2	*/
};

/*!	\brief counts the frames, and says at the end of each second how many it saw
 *
 * 	The seconds follow each other from the start: a frame that took longer than a second starts the next one at
 * 	itself, so that one slow frame is not followed by seconds of zero frames.
 */
class FrameCounter
{
public:
    /*!	\brief a counter whose first second starts now
     * 	\param	start	the time, seconds (glfwGetTime())
     */
    explicit FrameCounter(double start) : secondStart(start) {}

    /*!	\brief counts a frame
     * 	\param	now	when it began, seconds; not earlier than the last
     * 	\return	whether it ended a second: perSecond() is that second's count then
     */
    bool frame(double now);

    /*!	\brief the frames of the last full second
     * 	\return	the count; 0 before the first second has ended
     */
    [[nodiscard]] uint perSecond() const { return lastCount; }

private:
    double secondStart;             // when the second being counted began
    uint count = 0;                 // its frames so far
    uint lastCount = 0;             // the last full second's
};

/*!	\brief the frame rate as the overlay shows it
 * 	\param	perSecond	the frames of the last second
 * 	\return	"60 fps"
 */
[[nodiscard]] std::string frameRateText(uint perSecond);

/*!	\brief a box in the 2D overlay's coordinates: its centre and its size, relative - the window 2 across and 2
 * 		   high, the origin at its centre, y up
 */
struct OverlayBox
{
    float x = 0.0f;                 /*!< \brief the centre, across										*/
    float y = 0.0f;                 /*!< \brief the centre, up											*/
    float width = 0.0f;             /*!< \brief the width												*/
    float height = 0.0f;            /*!< \brief the height												*/
};

/*!	\brief where a text of a size goes in the window's top right corner, a margin from both edges
 * 	\param	pixelWidth	the text's width, pixels
 * 	\param	pixelHeight	its height, pixels
 * 	\param	pixelScaleX	pixels per relative width (hcWindowState::widthPixelScale)
 * 	\param	pixelScaleY	pixels per relative height
 * 	\param	margin		pixels from the top and the right edge
 * 	\return	the box
 */
[[nodiscard]] OverlayBox topRight(uint pixelWidth, uint pixelHeight, float pixelScaleX, float pixelScaleY, uint margin);

/*!	\brief a row of the welcome: a key, and what it does	*/
struct WelcomeRow
{
    std::string key;                /*!< \brief the key, as written on it: "F1", "Alt + digit"				*/
    std::string does;               /*!< \brief what it does													*/
};

/*!	\brief what the welcome says: a heading - the program and its version, and how to close the welcome -, then the
 * 		   basic keys, the loop's and scene 2's, each with what it does
 * 	\return	the rows, the heading first
 */
[[nodiscard]] std::vector<WelcomeRow> welcomeRows();

/*!	\brief one event of the welcome
 * 	\param	state	the loop's state: whether the welcome is shown, and what closed it
 * 	\param	event	the event
 * 	\return	whether the event was the welcome's, and goes no further
 *
 * 	While the welcome is shown every key and mouse-button event is its own, and a press closes it; scrolling is not.
 * 	After it has closed, the release of the key or button that closed it is its own as well, so that a key acting on
 * 	its release - F1, Tab - does not act on the one that closed the welcome.
 */
bool welcomeControl(LoopState &state, const InputEvent &event);

/*!	\brief the welcome's table: two columns, welcomeRows()
 * 	\return	the table, for an hcMenu2D to take over
 *
 * 	Needs the labels' font (initLabelFont()), not a GL context.
 */
[[nodiscard]] std::unique_ptr<hcTable> welcomeTable();

/*!	\brief the keys outside the menu: Escape, F1, Tab, H, F2, F11, and Alt with a digit or Page Up/Down (the table
 * 		   above)
 * 	\param	apps	the applications the Alt keys switch, and F2 tells of the overlay (Application::showOverlay())
 * 	\param	state	what Escape, F1, H and F2 change
 * 	\param	window	the window whose cursor Tab and F1 set, and which F11 resizes - through its engine
 * 		(hcEngine::of()); without one, F11 does nothing
 * 	\return	the table; its actions hold the three, which must outlive it
 */
[[nodiscard]] KeyBindings loopKeys(ApplicationManager &apps, LoopState &state, GLFWwindow *window);

/*!	\brief one event of the application menu's keys, while the menu is open
 * 	\param	apps	the applications; D shows or hides the picked one
 * 	\param	event	the event
 * 	\param	window	the window whose cursor M and F1 set
 * 	\return	false when the event closed the menu (Escape at the top level, F1), true while it stays open
 *
 * 	Keeps its state between calls: the menu's level, and the application picked. A digit without an application
 * 	is ignored.
 */
bool menuControl(ApplicationManager &apps, const InputEvent &event, GLFWwindow *window);

/*!	\brief the application menu's table: a heading, then one row per application — its digit, its title, and a
 * 		   checkbox on whether it is shown; a click on the checkbox shows it on top or hides it
 * 	\param	apps	the applications; they must outlive the table
 * 	\return	the table, for an hcMenu2D to take over
 *
 * 	Needs the labels' font (initLabelFont()) and the checkbox images (initCheckboxImages()), not a GL context.
 */
[[nodiscard]] std::unique_ptr<hcTable> applicationTable(ApplicationManager &apps);

/*!	\brief the main loop: loads the shaders, starts the applications and the menu, and renders until Escape
 * 	\param	window		the window, with its OpenGL context current
 * 	\param	firstScene	the application shown first, by its digit; negative, or one that does not exist: the
 * 						default, the star system
 *
 * 	Each frame: the events go to their layers (the file's description); the shown applications get control()
 * 	for what is held — unless the menu was open at the frame's start — and drawFunc(), bottom first, the depth
 * 	buffer cleared between them so that each is drawn over those below; then the frame rate in the top right corner,
 * 	while the 2D overlay is shown, then the welcome or the menu, and the buffers are swapped. The frame rate is not
 * 	printed. The star system is shown first unless another is asked for. The mouse is free at the start, so that an
 * 	application's start view stays as it is until Tab hands the camera to the mouse.
 *
 * 	\todo glfwTerminate() is not called at the end: calling it here ended the program (the original's note).
 */
void drawFunc(GLFWwindow *window, int firstScene = -1);

#endif // DRAWFUNC_H
