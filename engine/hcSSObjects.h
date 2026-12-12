#ifndef HCSSOBJECTS_H_
#define HCSSOBJECTS_H_

/*!	\file
 * 	\brief the star system's bodies: compound objects placed, scaled and turned every frame
 *
 * 	hcStarSystem makes the Sun to Pluto as hcPlanets and calls update() on each every frame, with its camera.
 * 	hcDSpacecraft (Ulysses in scene 2) derives from hcSSobject, HelioMagfield and DEUVdata (src/) from hcPlanet. The
 * 	unit's plan and report are under refactor/units/engine/hcSSObjects/.
 */

#include "engine/math/hcVec.h"
#include "engine/hcTime.h"
#include "engine/hcDObject3D.h"
#include "engine/hcCamera.h"
#include "engine/hcOrbit.h"
#include "engine/hcConstants.h"
#include "engine/textureContainer.h"

#include <string>

/*!	\brief a body of the star system: a compound object whose parts sit in fixed slots
 *
 * 	**The parts.** modelSlot holds the body (hcPlanet's sphere), orbitSlot its orbit or trajectory, axesSlot its
 * 	coordinate system, spiralSlot and differentialSpiralSlot its Parker spirals, flaresSlot the Sun's flares. A slot
 * 	may be empty: the base makes no model and no orbit, and a body without motion has no orbit line. The compound owns
 * 	its parts; a part appended to an occupied slot replaces the one there.
 *
 * 	**Every frame**, update() places the model, the axes and the flares at the body's position, scaled to the drawing
 * 	by drawScale and turned by its orientation, then bakes their transformations. The orbit and the spirals are drawn
 * 	where they are. A body whose position is not finite is hidden. Positions are in metres, HAE J2000 (the J2000
 * 	ecliptic, centred on the Sun).
 *
 * 	**Public data.** The name, the orbit, the mass and the radius are the body's description, set by the constructor
 * 	and the setters, read by derived classes (hcDSpacecraft's model takes the radius). Copies are deep, the parts
 * 	copied. Not synchronised.
 */
class hcSSobject : public hcDCompoundObject3D{
public:

    static constexpr uint modelSlot					= 0;	/*!< \brief the part that is the body: hcPlanet's sphere		*/
    static constexpr uint orbitSlot					= 1;	/*!< \brief its orbit or trajectory, drawn where it is			*/
    static constexpr uint axesSlot					= 2;	/*!< \brief its coordinate system, three arrows					*/
    static constexpr uint spiralSlot				= 3;	/*!< \brief its Parker spiral, at one rotation rate				*/
    static constexpr uint differentialSpiralSlot	= 4;	/*!< \brief its Parker spiral, at the differential rotation	*/
    static constexpr uint flaresSlot				= 20;	/*!< \brief flares, appended by interpMagField for the Sun		*/

    std::string name;       /*!< \brief the body's name, as the dump prints it								*/
    hcOrbit orbit;          /*!< \brief its orbit about the Sun; all zeros, at the origin, for a body without one	*/
    double mass = 0.0;      /*!< \brief its mass, kg															*/
    double radius = 0.0;    /*!< \brief its radius, metres: the model's, and the size update() keeps in view	*/

	hcSSobject();			/*!< \brief a nameless body at the origin, its coordinate system its only part		*/

	/*!	\brief a body by its description, without parts: derived classes append them
	 * 	\param	bodyOrbit	its orbit
	 * 	\param	bodyMass	its mass, kg
	 * 	\param	bodyRadius	its radius, metres
	 * 	\param	bodyName	its name
	 */
	hcSSobject(const hcOrbit &bodyOrbit, double bodyMass, double bodyRadius, const std::string &bodyName);

    /*!	\brief where the body is
     * 	\param	date	the date
     * 	\return	metres, HAE J2000; the base's is the origin. Not finite where the position is not known
     */
    [[nodiscard]] virtual Vec3D getPos(const hcDate &date) const;

    /*!	\brief how the body is turned
     * 	\param	date	the date
     * 	\return	the rotation from the body's frame into the J2000 ecliptic; the base's is the identity, reported
     */
    [[nodiscard]] virtual Matrix4x4 getOrientation(const hcDate &date) const;

    /*!	\brief places, scales and turns the parts for a date, as the class describes
     * 	\param	date	the date
     * 	\param	scaler	with a camera, the least drawn radius as a share of half the view's height at the body's
     * 					distance: distant bodies are enlarged to it, never shrunk below their true size
     * 	\param	cam		the camera, or none: then the body is drawn at its true size
     */
    virtual void update(const hcDate &date, double scaler=1.0, hcCamera3D *cam=nullptr);

    using hcDCompoundObject3D::update;	/*!< \brief the drawing's own update(), beside the body's for a date		*/

    virtual void appendModel(){}	/*!< \brief appends the body's model in modelSlot; the base has none			*/

    /*!	\brief appends the coordinate system in axesSlot, replacing any: arrows 1.3 long along x (red), y (green) and z
     * 		   (blue), turned and scaled with the model
     */
    virtual void appendCoordinateSystem();

    /*!	\brief appends the orbit or trajectory in orbitSlot; the base has none
     * 	\param	date	where it starts
     */
    virtual void plotTrajectory([[maybe_unused]] const hcDate &date){}

    /*!	\brief appends the Parker spiral from the body down to a sphere: the solar wind that reaches the body, mapped
     * 		   back in 100 points
     * 	\param	date					the date
     * 	\param	lowerSphere				the sphere it is mapped down to, metres from the Sun
     * 	\param	solarWindSpeed			the wind's speed, m/s
     * 	\param	differentialRotation	false: the Sun turning at one rate, red, in spiralSlot; true: at the
     * 									differential rate of the latitude, blue, in differentialSpiralSlot
     *
     * 	Nothing is appended for a body whose position is not known. See parkerBackmapHAE_c().
     */
    virtual void plotParkerSpiral(const hcDate &date, hcFloat lowerSphere=2.5*r_sol, hcFloat solarWindSpeed=450000,
                                  bool differentialRotation=false);

	/*!	\brief renames the body
	 * 	\param	newName	the name
	 */
	void setName(const std::string &newName);

	/*!	\brief gives the body another orbit; the orbit line is not redrawn
	 * 	\param	newOrbit	the orbit
	 */
	void setOrbit(const hcOrbit &newOrbit);

	/*!	\brief sets the mass
	 * 	\param	newMass	kg
	 */
	void setMass(double newMass);

	/*!	\brief sets the radius; the model is not made again
	 * 	\param	newRadius	metres
	 */
	void setRadius(double newRadius);

	/*!	\brief the orbit, to change
	 * 	\return	the body's own
	 */
	[[nodiscard]] hcOrbit &getOrbit();

	/*!	\brief the orbit
	 * 	\return	the body's own
	 */
	[[nodiscard]] const hcOrbit &getOrbit() const;

	/*!	\brief the mass
	 * 	\return	kg
	 */
	[[nodiscard]] double getMass() const;

	/*!	\brief the radius
	 * 	\return	metres
	 */
	[[nodiscard]] double getRadius() const;

    /*!	\brief shows or hides the coordinate system; nothing without one
     * 	\param	shown	whether it is drawn
     */
    void setVisible_coordinateSystem(bool shown);

    /*!	\brief shows or hides every part
     * 	\param	shown	whether they are drawn
     */
    void setVisibility(bool shown);

	void dump() const override;	/*!< \brief prints the name, mass and radius, then the compound, to stdout		*/
};

/*!	\brief a body on an hcOrbit, turning about an hcObliquity: a sphere, its orbit line and hidden axes
 *
 * 	hcStarSystem's ten bodies, the Sun to Pluto, and the base of HelioMagfield's Sun and DEUVdata's EUV sphere. The
 * 	constructor makes the parts: the sphere, the orbit line over one period from 2000-01-01 00:00 TT (none for a body
 * 	without motion), and the axes, hidden. It calls hcPlanet's own appendModel() and plotTrajectory(), never a derived
 * 	class's. Textures are kept in the planet's texture container and shown on the sphere.
 */
class hcPlanet : public hcSSobject{
public:

    hcObliquity rotAxis;	/*!< \brief the axis it turns about, and how fast							*/

    hcPlanet() = default;	/*!< \brief a body at the origin, as hcSSobject's, turning about the default axis	*/

    /*!	\brief a body with its parts, as the class describes
     * 	\param	bodyOrbit	its orbit
     * 	\param	bodyMass	its mass, kg
     * 	\param	bodyRadius	its radius, metres: the sphere's
     * 	\param	axis		its rotation
     * 	\param	bodyName	its name
     */
    hcPlanet(const hcOrbit &bodyOrbit, double bodyMass, double bodyRadius, const hcObliquity &axis,
             const std::string &bodyName);

	/*!	\brief shows a texture of the planet's container on the sphere
	 * 	\param	id	the texture's slot
	 * 	\return	false, reported, without a sphere, or for a slot outside the container or empty
	 */
	bool setActiveTexture(int id);

	/*!	\brief loads an image and shows it on the sphere
	 * 	\param	filename	the image, any format the texture container reads
	 * 	\return	its slot; -1, reported, without a sphere or if it cannot be loaded
	 */
	int addTexture(const std::string &filename);

	/*!	\brief takes a texture over and shows it on the sphere in its own colours
	 * 	\param	texture	made with new: the container owns and deletes it from then on
	 * 	\return	its slot; -1, reported, without a sphere or if the container refuses it
	 */
    int addTexture(hcTextureStruct &texture);

	/*!	\brief loads a FITS image as a science texture and shows it on the sphere
	 * 	\param	filename	the FITS file
	 * 	\return	its slot; -1, reported, without a sphere or if it cannot be loaded
	 */
    int addFITSTexture(const std::string &filename);

    /*!	\brief where the planet is: on its orbit
     * 	\param	date	the date
     * 	\return	metres, HAE J2000
     */
    [[nodiscard]] Vec3D getPos(const hcDate &date) const override;

    /*!	\brief how the planet is turned: about its axis
     * 	\param	date	the date
     * 	\return	the rotation from its frame into the J2000 ecliptic
     */
    [[nodiscard]] Matrix4x4 getOrientation(const hcDate &date) const override;

    void appendModel() override;	/*!< \brief appends a sphere of the radius in modelSlot, replacing any		*/

    /*!	\brief appends the orbit line in orbitSlot, replacing any: one period from a date, in the drawing's scale;
     * 		   none, and any removed, for a body without motion
     * 	\param	date	where the line starts
     */
    void plotTrajectory(const hcDate &date) override;
};
#endif /* HCSSOBJECTS_H_ */
