#ifndef APPLICATIONMANAGER_H
#define APPLICATIONMANAGER_H

/*!	\file
 * 	\brief the applications of the main loop, which of them are shown, and how the shown ones are stacked
 */

#include "engine/input.h"

#include <cstddef>
#include <cstdint>
#include <deque>
#include <optional>
#include <vector>

class Application;

/*!	\brief the main loop's applications, and which of them are shown — any number at once, stacked
 *
 * 	Each application is added once and keeps its index, which is also the digit that picks it in the
 * 	application menu. Showing one puts it on top of those already shown: it is drawn last, over them — a 2D
 * 	scene over a 3D one — and offered each event first. Hiding one keeps its state; showing it again puts it on
 * 	top again. An index without an application is ignored by every call that switches, since keys can name one.
 *
 * 	The manager neither owns the applications (each is a singleton, `X::exemplar()`) nor draws them: drawOrder()
 * 	says what to draw, bottom first, and the main loop draws (engine/drawfunc.cpp). Not copyable: the
 * 	application menu's checkboxes hold the addresses of its flags (shownFlag()).
 */
class ApplicationManager
{
public:

    ApplicationManager()                                            = default;	/*!< \brief no applications			*/
    ~ApplicationManager()                                           = default;	/*!< \brief the applications stay	*/
    ApplicationManager(const ApplicationManager &other)             = delete;	/*!< \brief not copied: the menu's checkboxes would still write the original's flags	*/
    ApplicationManager &operator=(const ApplicationManager &other)  = delete;	/*!< \brief not assigned: the flags handed out would change meaning					*/
    ApplicationManager(ApplicationManager &&other)                  = delete;	/*!< \brief not moved: shownFlag() hands out addresses into it						*/
    ApplicationManager &operator=(ApplicationManager &&other)       = delete;	/*!< \brief not move-assigned, for the same reason									*/

    /*!	\brief adds an application, hidden
     * 	\param	app	the application; it must outlive the manager
     * 	\return	its index
     */
    std::size_t add(Application &app);

    /*!	\brief how many applications there are
     * 	\return	the number added
     */
    [[nodiscard]] std::size_t size() const;

    /*!	\brief an application
     * 	\param	i	its index
     * 	\return	the application
     * 	\throws	std::out_of_range	when there is no application i
     */
    [[nodiscard]] Application &at(std::size_t i) const;

    /*!	\brief whether an application is shown
     * 	\param	i	its index
     * 	\return	false also when there is no application i
     */
    [[nodiscard]] bool isShown(std::size_t i) const;

    /*!	\brief shows an application on top of those shown, or raises it to the top if it is shown already
     * 	\param	i	its index
     */
    void show(std::size_t i);

    /*!	\brief hides an application; it keeps its state
     * 	\param	i	its index
     */
    void hide(std::size_t i);

    /*!	\brief hides an application if it is shown, shows it on top if not
     * 	\param	i	its index
     */
    void toggle(std::size_t i);

    /*!	\brief shows one application alone: the others are hidden
     * 	\param	i	its index; when there is no application i, nothing changes
     */
    void showOnly(std::size_t i);

    /*!	\brief shows the application after the topmost alone, the first after the last — the first when none is
     * 		   shown
     */
    void showNext();

    /*!	\brief shows the application before the topmost alone, the last before the first — the last when none is
     * 		   shown
     */
    void showPrevious();

    /*!	\brief the shown applications in the order to draw them: the bottom one first, the topmost last
     * 	\return	the applications
     */
    [[nodiscard]] std::vector<Application *> drawOrder() const;

    /*!	\brief offers an event to the shown applications, the topmost first, until one takes it
     * 	\param	event	the event
     * 	\return	whether one took it (Application::handle())
     */
    [[nodiscard]] bool dispatch(const InputEvent &event) const;

    /*!	\brief the address of an application's "shown" flag, for a menu checkbox that writes it
     * 	\param	i	its index
     * 	\return	the flag; it keeps its address while the manager lives — add() does not move it
     * 	\throws	std::out_of_range	when there is no application i
     *
     * 	Whoever writes the flag calls shownChanged() afterwards.
     */
    [[nodiscard]] bool *shownFlag(std::size_t i);

    /*!	\brief an application's flag was written through shownFlag(): if it is now shown, it goes on top
     * 	\param	i	its index
     */
    void shownChanged(std::size_t i);

private:

    /*!	\brief an application and its place	*/
    struct Entry
    {
        Application *app;           /*!< \brief the application, not owned						*/
        bool shown          = false;/*!< \brief whether it is shown								*/
        std::uint64_t shownAt = 0;  /*!< \brief when it was shown last, on clock: the stacking	*/
    };

    std::deque<Entry> entries;      /*!< \brief by index; a deque, so add() keeps the flags' addresses	*/
    std::uint64_t clock = 0;        /*!< \brief counts the showings								*/

    /*!	\brief whether i is an application's index	*/
    [[nodiscard]] bool exists(std::size_t i) const;

    /*!	\brief the topmost shown application's index, if any is shown	*/
    [[nodiscard]] std::optional<std::size_t> topmost() const;
};

#endif // APPLICATIONMANAGER_H
