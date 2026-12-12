#ifndef DRAWFUNC_H
#define DRAWFUNC_H

/*!	\file
 * 	\brief the program's main loop, its keys, and the application menu
 *
 * 	drawFunc() runs the applications (engine/application.h) frame by frame until Escape. Any number of them can be
 * 	shown at once, stacked: the one shown last is drawn over the others and offered each event first
 * 	(engine/applicationManager.h). Each frame's key, mouse-button and scroll events (engine/input.h) go to the
 * 	first layer that takes them: the application menu while it is open — it takes all of them — and otherwise the
 * 	loop's keys, then the shown applications, the topmost first. The keys:
 *
 * 	| key                    | outside the menu                                     | in the menu                                        |
 * 	| ---------------------- | ---------------------------------------------------- | -------------------------------------------------- |
 * 	| Escape                 | ends the loop (on the press)                         | closes the menu, or at an application's level goes back up (on the release) |
 * 	| F1                     | opens the menu (on the release)                      | closes it, the mouse captured (on the release)      |
 * 	| Tab                    | captures or frees the mouse (on the release); free at the start | —                                       |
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

class hcTable;

/*!	\brief declared, **not implemented**: a call fails to link
 * 	\param	scene	unused
 */
void doFunnyStuffWithScene(hcScene2D *scene);

/*!	\brief what the keys outside the menu change in the loop	*/
struct LoopState
{
    bool running    = true;     /*!< \brief false once Escape is pressed: the loop ends	*/
    bool menuOpen   = false;    /*!< \brief the application menu is open					*/
};

/*!	\brief the keys outside the menu: Escape, F1, Tab, F11, and Alt with a digit or Page Up/Down (the table above)
 * 	\param	apps	the applications the Alt keys switch
 * 	\param	state	what Escape and F1 change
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
 * 	buffer cleared between them so that each is drawn over those below; then the menu is drawn and the buffers
 * 	swapped. The star system is shown first unless another is asked for. The mouse is free at the start, so that an
 * 	application's start view stays as it is until Tab hands the camera to the mouse. The frame rate is printed once a
 * 	second (PRINTMSG level 2).
 *
 * 	\todo glfwTerminate() is not called at the end: calling it here ended the program (the original's note).
 */
void drawFunc(GLFWwindow *window, int firstScene = -1);

#endif // DRAWFUNC_H
