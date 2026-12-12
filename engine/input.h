#ifndef INPUT_H
#define INPUT_H

/*!	\file
 * 	\brief the keyboard, the mouse buttons and the scroll wheel as events, and tables of keys bound to actions
 *
 * 	GLFW reports input in two ways: as state, polled once a frame (`glfwGetKey`: is the key down now?), and as
 * 	events, through callbacks, one per change (the key went down). Polling suits what is held — the camera moves
 * 	while W is down — and not what happens once: every poller has to keep the last frame's state to find the
 * 	edge, and nothing stops two of them acting on the same press. This file is the once-only half:
 *
 * 	- InputQueue collects the events while `glfwPollEvents()` runs. The main loop takes a frame's events and offers
 * 	  each to its layers, top first — the open menu, the loop's own keys, the applications shown, topmost first —
 * 	  until one takes it (engine/drawfunc.h).
 * 	- KeyBindings is one such layer's table: a key, pressed or released, and what it does.
 *
 * 	Held keys and the cursor are still polled (hcCamera3D::control()).
 */

#include <GL/glew.h>
#include <GLFW/glfw3.h>

#include <cstdint>
#include <functional>
#include <string>
#include <vector>

/*!	\brief one change of the keyboard, a mouse button or the scroll wheel, as GLFW reported it
 *
 * 	A value type: an aggregate, so a test writes one as `InputEvent{.code = GLFW_KEY_F1, .action = GLFW_PRESS}`.
 */
struct InputEvent
{
    /*!	\brief what changed	*/
    enum class Kind : std::uint8_t
    {
        key,            /*!< \brief a key went down, came up, or repeats while held	*/
        mouseButton,    /*!< \brief a mouse button went down or came up				*/
        scroll          /*!< \brief the wheel or the touchpad scrolled					*/
    };

    Kind kind           = Kind::key;    /*!< \brief what changed															*/
    int code            = 0;            /*!< \brief the key (`GLFW_KEY_*`) or the button (`GLFW_MOUSE_BUTTON_*`); 0 for a scroll	*/
    int action          = 0;            /*!< \brief `GLFW_PRESS`, `GLFW_RELEASE` or `GLFW_REPEAT`; 0 for a scroll				*/
    int mods            = 0;            /*!< \brief the modifier keys held, as `GLFW_MOD_*` bits								*/
    double x            = 0.0;          /*!< \brief a scroll's horizontal offset; 0 otherwise									*/
    double y            = 0.0;          /*!< \brief a scroll's vertical offset, positive away from the user; 0 otherwise		*/
    GLFWwindow *window  = nullptr;      /*!< \brief where it happened, for an action that looks at more of the window			*/

    /*!	\brief whether this is the key going down
     * 	\param	key	the GLFW key
     * 	\return	true for its `GLFW_PRESS`, false for anything else — its repeats and its release included
     */
    [[nodiscard]] bool pressed(int key) const;

    /*!	\brief whether this is the key coming up
     * 	\param	key	the GLFW key
     * 	\return	true for its `GLFW_RELEASE`
     */
    [[nodiscard]] bool released(int key) const;
};

/*!	\brief a window's events since they were last taken, oldest first
 *
 * 	The constructor makes the queue the window's key, mouse-button and scroll callbacks and its user pointer,
 * 	through which the callbacks find it; the destructor puts back the callbacks that were there before and clears
 * 	the user pointer. One queue per window, alive while events are wanted — the main loop's scope. Neither
 * 	copyable nor movable: the window holds its address.
 */
class InputQueue
{
public:

    /*!	\brief starts collecting a window's events
     * 	\param	target	the window; its user pointer is taken over
     */
    explicit InputQueue(GLFWwindow *target);

    /*!	\brief stops: the window's previous callbacks back, its user pointer cleared	*/
    ~InputQueue();

    InputQueue(const InputQueue &other)             = delete;	/*!< \brief not copied: the window would still call the original		*/
    InputQueue &operator=(const InputQueue &other)  = delete;	/*!< \brief not assigned: two queues would claim one window			*/
    InputQueue(InputQueue &&other)                  = delete;	/*!< \brief not moved: the window holds the original's address			*/
    InputQueue &operator=(InputQueue &&other)       = delete;	/*!< \brief not move-assigned, for the same reason						*/

    /*!	\brief appends an event, as the callbacks do
     * 	\param	event	the event
     */
    void push(const InputEvent &event);

    /*!	\brief the events since the last call, oldest first; the queue is empty afterwards
     * 	\return	the events
     */
    [[nodiscard]] std::vector<InputEvent> take();

private:

    GLFWwindow *window                      = nullptr;  /*!< \brief the window whose callbacks these are		*/
    std::vector<InputEvent> events;                     /*!< \brief collected since the last take()			*/
    GLFWkeyfun previousKey                  = nullptr;  /*!< \brief the key callback before, put back at the end			*/
    GLFWmousebuttonfun previousMouseButton  = nullptr;  /*!< \brief the mouse-button callback before, put back at the end	*/
    GLFWscrollfun previousScroll            = nullptr;  /*!< \brief the scroll callback before, put back at the end		*/

    /*!	\brief GLFW's key callback: queues the change on the window's queue	*/
    static void onKey(GLFWwindow *window, int key, int scancode, int action, int mods);

    /*!	\brief GLFW's mouse-button callback	*/
    static void onMouseButton(GLFWwindow *window, int button, int action, int mods);

    /*!	\brief GLFW's scroll callback	*/
    static void onScroll(GLFWwindow *window, double x, double y);
};

/*!	\brief keys bound to actions: one layer's table, whose first binding matching an event runs
 *
 * 	A binding is a key, whether it acts as the key goes down or as it comes up, the modifiers it needs, a
 * 	description and the action. A held key's repeats match nothing, so a key acts once however long it is held.
 *
 * 	The actions may capture the object that binds them (`[this]`): the table is movable, so that a function can
 * 	build one, and not copyable, since a copy's actions would still work on the original's object. An object
 * 	that owns a table and binds `this` must therefore not be moved either.
 */
class KeyBindings
{
public:

    using Action        = std::function<void()>;                    /*!< \brief what a key does				*/
    using EventAction   = std::function<void(const InputEvent &)>;  /*!< \brief what a key does, seeing the event	*/

    static constexpr int anyMods = -1;  /*!< \brief as the modifiers of a binding: whatever is held	*/

    KeyBindings()                                           = default;	/*!< \brief no bindings								*/
    ~KeyBindings()                                          = default;	/*!< \brief the actions go with the table			*/
    KeyBindings(const KeyBindings &other)                   = delete;	/*!< \brief a copy's actions would act on the other's object	*/
    KeyBindings &operator=(const KeyBindings &other)        = delete;	/*!< \brief a copy's actions would act on the other's object	*/

    /*!	\brief takes the other's bindings
     * 	\param	other	left without bindings
     */
    KeyBindings(KeyBindings &&other) noexcept               = default;

    /*!	\brief takes the other's bindings, dropping its own
     * 	\param	other	left without bindings
     * 	\return	this table
     */
    KeyBindings &operator=(KeyBindings &&other) noexcept    = default;

    /*!	\brief binds an action to the key going down
     * 	\param	key		the GLFW key
     * 	\param	what	what it does, for a list of the keys
     * 	\param	action	the action
     * 	\param	mods	the `GLFW_MOD_*` bits that must be held — exactly these of Shift, Control, Alt and Super, the
     * 					lock keys ignored — or anyMods
     */
    void onPress(int key, std::string what, Action action, int mods = anyMods);

    /*!	\brief binds an action that sees the event to the key going down
     * 	\param	key		the GLFW key
     * 	\param	what	what it does
     * 	\param	action	the action; the event's window serves to poll more of it (is Shift held?)
     * 	\param	mods	as for onPress(int, std::string, Action, int)
     */
    void onPress(int key, std::string what, EventAction action, int mods = anyMods);

    /*!	\brief binds an action to the key coming up
     * 	\param	key		the GLFW key
     * 	\param	what	what it does
     * 	\param	action	the action
     * 	\param	mods	as for onPress(int, std::string, Action, int)
     */
    void onRelease(int key, std::string what, Action action, int mods = anyMods);

    /*!	\brief runs the first binding that matches the event
     * 	\param	event	the event; only key events can match
     * 	\return	whether one ran — the event is then taken, and goes to no other layer
     */
    [[nodiscard]] bool dispatch(const InputEvent &event) const;

    /*!	\brief whether an event would run a binding here
     * 	\param	key		the GLFW key
     * 	\param	action	`GLFW_PRESS` or `GLFW_RELEASE`
     * 	\param	mods	the modifiers held
     * 	\return	true if dispatch() of that event would return true
     */
    [[nodiscard]] bool binds(int key, int action = GLFW_PRESS, int mods = 0) const;

    /*!	\brief one entry of the table	*/
    struct Binding
    {
        int key;            /*!< \brief the GLFW key								*/
        int action;         /*!< \brief `GLFW_PRESS` or `GLFW_RELEASE`			*/
        int mods;           /*!< \brief the modifiers it needs, or anyMods		*/
        std::string what;   /*!< \brief what it does							*/
        EventAction run;    /*!< \brief the action								*/
    };

    /*!	\brief the bindings, in the order they were made — which is the order they are tried in
     * 	\return	the table
     */
    [[nodiscard]] const std::vector<Binding> &list() const;

private:

    std::vector<Binding> table;     /*!< \brief the bindings, first made first tried	*/

    /*!	\brief whether a binding matches an event	*/
    [[nodiscard]] static bool matches(const Binding &binding, const InputEvent &event);
};

#endif // INPUT_H
