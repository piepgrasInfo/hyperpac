#ifndef HCSTARSYSTEM_H_
#define HCSTARSYSTEM_H_

/*!	\file
 * 	\brief the star system as a 3D scene: its bodies, its clock, its camera and keys; and the solar system's ten
 *
 * 	InterplanetaryMagField (src/) derives from hcSolarSystem: scene 2, the program's star system. It replaces the Sun
 * 	by HelioMagfield and adds the spacecraft. The unit's plan and report are under refactor/units/engine/hcStarSystem/.
 */

#include "engine/hcScene3D.h"
#include "engine/hcSSObjects.h"
#include "engine/hcCamera.h"
#include "engine/hcDObjectND.h"
#include "engine/hcLightSource.h"
#include "engine/hcSet.h"
#include "engine/hcTime.h"
#include "engine/input.h"
#include <GL/glew.h>
#include <GLFW/glfw3.h>
#include "engine/hcConstants.h"

/*!	\brief a star system: a 3D scene whose objects are bodies (hcSSobject) on a common clock
 *
 * 	**The bodies.** \c ssObjects owns them and the scene draws them: appendObject() puts a body in both, and
 * 	removeElement() takes it from both. A body is never removed from the scene alone.
 *
 * 	**The clock.** \c date starts at J2000, the animation paused. control() advances it by the frame's time times the
 * 	animation's speed, 30 000 seconds a second at first; P plays or pauses it, Insert and Delete change the speed.
 * 	Every frame draw() calls update(), which places every body for the date (hcSSobject::update(), with the camera).
 *
 * 	**The view.** A camera at 300 on z looks at the Sun, the drawing in units of 1.5 solar radii (\c drawScale), and a
 * 	dim placeholder light sits at the Sun. One system, owning its bodies: neither copied nor assigned.
 */
class hcStarSystem : public hcScene3D{
private:

    bool animationPlaying = false;	/*!< \brief whether control() advances the clock								*/
    double animationSpeed = 3E4;	/*!< \brief how fast: seconds of the system's time per second of the program's	*/

protected:

    double drawScale = 1 / (1.5 * r_sol);	/*!< \brief the drawing's scale, as the global drawScale, in double		*/

public:

    static constexpr double minimumBodySize = 0.03;	/*!< \brief update()'s scaler for every body: hcSSobject::update()	*/

    hcDate date = hcDate(2000, 0, 0, 12, 0, 0);	/*!< \brief the system's time: where its bodies are					*/
    hcDirectionalLS testlight;					/*!< \brief the light at the Sun, a placeholder						*/
    std::string path;							/*!< \brief the system's directory: its textures are under it		*/
    hcSetStorage<hcSSobject> ssObjects;			/*!< \brief the bodies, owned										*/

    hcStarSystem() = delete;					/*!< \brief a system needs its path											*/
    hcStarSystem(const hcStarSystem &other) = delete;	/*!< \brief one system, owning its bodies							*/
    hcStarSystem(hcStarSystem &&other) = delete;		/*!< \brief one system, owning its bodies							*/

    /*!	\brief an empty system at J2000: its directory made if it is not there, reported if it cannot be
     * 	\param	systemPath	the directory
     */
    explicit hcStarSystem(const std::string &systemPath);

    hcStarSystem &operator=(const hcStarSystem &other) = delete;	/*!< \brief one system, owning its bodies			*/
    hcStarSystem &operator=(hcStarSystem &&other) = delete;			/*!< \brief one system, owning its bodies			*/

	/*!	\brief adds a body to the system and its scene
	 * 	\param	object	a body made with new: the system owns it from then on, if it is taken
	 * 	\return	its slot in the scene; -1, reported, if the scene takes no more, and the body is the caller's again
	 */
	int appendObject(hcSSobject &object);

	/*!	\brief disabled: a body is removed from the system and the scene together
	 * 	\return	nothing: it throws std::runtime_error
	 */
	int removeElement(hcDObjectND<3, 9> & /*element*/) override;

	/*!	\brief takes a body from the scene and the system, destroying it
	 * 	\param	element	the body
	 * 	\return	its slot in the system; -1, reported, if the scene or the system does not hold it
	 */
	int removeElement(hcSSobject &element);

    virtual void update();	/*!< \brief places every body for the date, scaled for the camera						*/

    /*!	\brief disabled: a system is drawn with draw(float, GLuint)
     * 	\param	programID	unused
     */
    void draw(GLuint programID) override;

    /*!	\brief update(), then the scene drawn
     * 	\param	timediff	unused
     * 	\param	programID	the shader program
     */
    virtual void draw(float timediff, GLuint programID);

    /*!	\brief a frame's control: the camera moved by the keys and the scroll wheel, and the clock advanced while
     * 		   the animation plays
     * 	\param	window			the window, for the keys held (Shift ten times faster, Caps Lock a tenth)
     * 	\param	dt				the frame's time, nanoseconds
     * 	\param	scrollX			the horizontal scroll
     * 	\param	scrollY			the vertical scroll: the zoom
     * 	\param	updateCamera	whether the camera moves
     */
    virtual void control(GLFWwindow *window, int128 dt, double scrollX, double scrollY, bool updateCamera);

    /*!	\brief a key event for the star system: P, Insert and Delete, and the keys a derived system binds
     * 	\param	event	the event
     * 	\return	whether one of the keys took it
     */
    bool handle(const InputEvent &event);

    /*!	\brief the system's keys, for a list of them
     * 	\return	the table handle() dispatches to
     */
    [[nodiscard]] const KeyBindings &keyBindings() const { return keys; }

    void dump() const override;	/*!< \brief prints the path, the number of bodies and each object, to stdout		*/

protected:

    KeyBindings keys;	/*!< \brief the system's keys: P plays or pauses, Insert and Delete speed up and slow down	*/
};

/*!	\brief the solar system: the Sun and the nine planets, textured from the system's directory
 *
 * 	The orbits are JPL's approximate Keplerian elements (1800-2050), the masses and radii NASA's fact sheets', and
 * 	the rotations the IAU's elements as SPICE has them (pck00010), each planet's frame SPICE's IAU frame but for the
 * 	poles' slow precession and small nutations. The Sun turns by hcConstants' values. The textures are in
 * 	\c path/textures/, a .jpg each, named for the body in lower case. The pointers point at the bodies the system
 * 	owns, all null if one was not taken.
 */
class hcSolarSystem : public hcStarSystem{
public:

    hcPlanet *sun = nullptr;		/*!< \brief the Sun, the system's									*/
    hcPlanet *mercury = nullptr;	/*!< \brief Mercury, the system's									*/
    hcPlanet *venus = nullptr;		/*!< \brief Venus, the system's										*/
    hcPlanet *earth = nullptr;		/*!< \brief the Earth, the system's									*/
    hcPlanet *mars = nullptr;		/*!< \brief Mars, the system's										*/
    hcPlanet *jupiter = nullptr;	/*!< \brief Jupiter, the system's									*/
    hcPlanet *saturn = nullptr;		/*!< \brief Saturn, the system's										*/
    hcPlanet *uranus = nullptr;		/*!< \brief Uranus, the system's										*/
    hcPlanet *neptune = nullptr;	/*!< \brief Neptune, the system's									*/
    hcPlanet *pluto = nullptr;		/*!< \brief Pluto, the system's										*/

    hcSolarSystem() = delete;                   /*!< \brief a system needs its path		*/
    hcSolarSystem(const hcSolarSystem &other) = delete;	/*!< \brief one system			*/
    hcSolarSystem(hcSolarSystem &&other) = delete;		/*!< \brief one system			*/

    /*!	\brief the solar system at J2000, as the class describes
     * 	\param	systemPath	its directory, with the textures under it
     */
    explicit hcSolarSystem(const std::string &systemPath);

    hcSolarSystem &operator=(const hcSolarSystem &other) = delete;	/*!< \brief one system		*/
    hcSolarSystem &operator=(hcSolarSystem &&other) = delete;		/*!< \brief one system		*/

    void dump() const override;	/*!< \brief prints that it is the solar system, then as hcStarSystem::dump()		*/
};

#endif /* HCSTARSYSTEM_H_ */
