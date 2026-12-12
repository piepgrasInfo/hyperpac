#ifndef HCENGINE_H
#define HCENGINE_H

/*!	\file
 * 	\brief the engine: GLFW, the program's window and GL context, GLEW, and the data path
 *
 * 	main() makes the one engine first and checks ignited() before it draws. Its window's state, \c state, is the
 * 	current hcWindowState (windowState()) once it started. The unit's plan and
 * 	report are under refactor/units/engine/hcEngine/.
 */

#include <GL/glew.h>
#include <GLFW/glfw3.h>

#include "engine/hcWindowState.h"

#include <string>

/*!	\brief the program's engine: started by its constructor, a window with a current GL 3.3 core context
 *
 * 	**Starting** (ignite()): GLFW, the data path checked, the window (4 samples), its size as the window manager made
 * 	it, the context made current, GLEW loaded, the mouse captured (sticky keys, the cursor disabled), points 3 and
 * 	lines 10 wide, the clear colour dark grey (white with PRESENTATION). Each step that fails is reported and the
 * 	start ends there: ignited() says whether it went through. A window not made terminates GLFW.
 *
 * 	**Resizing:** the window is resizable - its edges and corners, maximize() and fullScreen(). A new framebuffer
 * 	size (GLFW's callback, in glfwPollEvents()) goes to resized(): the state's sizes, its \c viewAspectRatio and the
 * 	viewport follow it. Its \c aspectRatio stays the shape the window was made with, the shape every projection is
 * 	built for; hcScene3D widens or narrows its view by viewAspectRatio / aspectRatio, so a resize keeps the vertical
 * 	view and stretches nothing. The pixel scales stay as made.
 *
 * 	**Public data:** the path, the window and its state are what main() reads. One engine, neither
 * 	copied nor moved; the window lives until the program ends. GL calls: the thread that started it only.
 */
class hcEngine{
public:

	std::string path;                       /*!< \brief the data path, as given: main() opens data and shaders under it */
    GLFWwindow *window = nullptr;           /*!< \brief the window and its context; nullptr when none was made      */
    hcWindowState state;                    /*!< \brief the window's sizes, shapes and pixel scales; current once started	*/

    hcEngine() = delete;                    /*!< \brief an engine starts with its window's size and the data path   */

    /*!	\brief starts the engine, as ignite()
     * 	\param	width		the window's width, pixels
     * 	\param	height		its height, pixels
     * 	\param	dataPath	the data path: it must exist
     */
    hcEngine(uint width, uint height, const std::string &dataPath);

    hcEngine(const hcEngine &other) = delete;   /*!< \brief one engine: not copied                                  */
    hcEngine(hcEngine &&other) = delete;        /*!< \brief one engine: not moved, its state is current by address  */

    hcEngine &operator=(const hcEngine &other) = delete;    /*!< \brief one engine: not assigned                    */
    hcEngine &operator=(hcEngine &&other) = delete;         /*!< \brief one engine: not assigned by a move either   */

    ~hcEngine();                            /*!< \brief no longer told of resizes, its state no longer current; the window is left to GLFW's end */

    /*!	\brief starts GLFW, the window, its context and GLEW, as the class describes
     * 	\param	width		the window's width, pixels
     * 	\param	height		its height, pixels
     * 	\param	dataPath	the data path: it must exist
     * 	\return	whether every step went through; the first that failed is reported
     */
    [[nodiscard]] bool ignite(int width, int height, const std::string &dataPath);

    /*!	\brief whether the constructor's start went through
     * 	\return	false: no window to draw into, the reason reported
     */
    [[nodiscard]] bool ignited() const { return started; }

    void dump() const;                      /*!< \brief prints the window's size and the GL version to stdout       */

    /*!	\brief the engine that made a window: the last one started, if the window is its
     * 	\param	window	the window
     * 	\return	the engine, or nullptr for another window, none, or no engine
     */
    [[nodiscard]] static hcEngine *of(const GLFWwindow *window);

    /*!	\brief follows a new framebuffer size: the window's and the framebuffer's sizes, \c viewAspectRatio and the
     * 	viewport; a minimized window (0 x 0) changes nothing
     * 	\param	width	the framebuffer's width, pixels
     * 	\param	height	its height, pixels
     */
    void resized(int width, int height);

    void maximize();                        /*!< \brief maximizes the window, or restores it when it is maximized   */

    /*!	\brief the window over the whole monitor it is on, or back to its place and size before
     * 	\return	whether it is full screen now
     */
    bool fullScreen();

private:

    // the framebuffer's size read now and followed if it changed: a platform may resize without the callback
    void followFramebuffer();

    int restoreX = 0;                       // the window's place and size before fullScreen()
    int restoreY = 0;
    int restoreWidth = 0;
    int restoreHeight = 0;
    bool started = false;                   // the constructor's ignite(), after every other member
};

#endif // HCENGINE_H
