#ifndef HCORBIT_H
#define HCORBIT_H

/*!	\file
 * 	\brief where the star system's bodies are and how they are turned: Keplerian orbits and rotation axes
 *
 * 	hcStarSystem builds the planets' orbits from JPL's elements and their axes from the IAU's poles; hcSSObjects'
 * 	hcPlanet places a body by hcOrbit::evaluateAt(), draws its orbit, and turns it by hcObliquity::getOrientation()
 * 	every frame. The findings once deferred, each explained on one page beside the unit's plan
 * 	(refactor/units/engine/hcOrbit/), are fixed as their pages propose: the century's length (OR1, OR2), bodies
 * 	without motion (OR3), the orientation's obliquity and the sign it hid (OR5), eccentricities of 1 or more (OR6).
 */

#include "engine/math/hcVec.h"
#include "engine/math/hcMatrix.h"
#include "engine/hcTime.h"

#ifdef GUI
#include "engine/hcDFragment3D.h"
#include "engine/hcTools.h"

#include <memory>
#endif

/*!	\brief a body's orbit by JPL's approximate Keplerian elements, in the J2000 ecliptic frame (HAE J2000)
 *
 * 	"Keplerian Elements for Approximate Positions of the Major Planets" (Standish & Williams, JPL): six elements at
 * 	the epoch and each one's rate per century; at a time the elements are moved on by their rates, Kepler's equation
 * 	is solved for the place in the orbital plane, and that is turned into the ecliptic. Lengths are the unit of
 * 	\c sma0 (metres in the star system), angles radians. The model is the ellipse, 0 <= e < 1: the constructor reports
 * 	any other eccentricity, and evaluateAt() places a body at the focus, reported, while its e is outside. The
 * 	rates are per Julian century, 36525 days of TT, counted to the second, as JPL's. A default orbit is all zeros: a
 * 	body at the origin, without motion. A plain value.
 */
class hcOrbit{
public:

	int128 epoch = 0;	    /*!< \brief the elements' time: TT since J2000, in hcDate's units (nanoseconds)	*/

    double sma0 = 0.0;	    /*!< \brief semi-major axis a									*/
    double ecc0 = 0.0;	    /*!< \brief eccentricity e										*/
    double inc0 = 0.0;	    /*!< \brief inclination I to the ecliptic, radians				*/
	double mlong0 = 0.0;    /*!< \brief mean longitude L, radians							*/
	double w0 = 0.0;	    /*!< \brief longitude of perihelion, radians						*/
    double asc0 = 0.0;	    /*!< \brief longitude of the ascending node, radians			*/

	double d_sma = 0.0;	    /*!< \brief a's change per century								*/
	double d_ecc = 0.0;	    /*!< \brief e's change per century								*/
	double d_inc = 0.0;	    /*!< \brief I's change per century, radians					*/
	double d_mlong = 0.0;   /*!< \brief L's change per century, radians: the mean motion	*/
	double d_w = 0.0;	    /*!< \brief the perihelion's change per century, radians		*/
	double d_asc = 0.0;	    /*!< \brief the node's change per century, radians				*/

	hcOrbit() = default;    /*!< \brief all zeros: at the origin, without motion			*/

	/*!	\brief an orbit by its elements at an epoch and their rates per century
	 * 	\param	semiMajorAxis			a
	 * 	\param	eccentricity			e, in [0, 1); any other is reported
	 * 	\param	inclination				I, radians
	 * 	\param	meanLongitude			L, radians
	 * 	\param	perihelionLongitude		the longitude of perihelion, radians
	 * 	\param	ascendingNode			the longitude of the ascending node, radians
	 * 	\param	semiMajorAxisRate		a's change per century
	 * 	\param	eccentricityRate		e's change per century
	 * 	\param	inclinationRate			I's change per century
	 * 	\param	meanLongitudeRate		L's change per century
	 * 	\param	perihelionLongitudeRate	the perihelion's change per century
	 * 	\param	ascendingNodeRate		the node's change per century
	 * 	\param	epochTT					when the elements hold: TT since J2000, nanoseconds
	 */
	hcOrbit(double semiMajorAxis, double eccentricity, double inclination, double meanLongitude,
			double perihelionLongitude, double ascendingNode, double semiMajorAxisRate, double eccentricityRate,
			double inclinationRate, double meanLongitudeRate, double perihelionLongitudeRate, double ascendingNodeRate,
			int128 epochTT);

	/*!	\brief the semi-major axis at a time, the time counted as evaluateAt() counts it
	 * 	\param	time	TT since J2000, nanoseconds
	 * 	\return	a
	 */
    [[nodiscard]] double getSemiMajorAxis(int128 time) const;

	/*!	\brief as the other getSemiMajorAxis()
	 * 	\param	time	the date
	 * 	\return	a
	 */
    [[nodiscard]] double getSemiMajorAxis(const hcDate &time) const;

	/*!	\brief the time once round: 2π over the mean motion
	 * 	\return	nanoseconds; 0 for an orbit without motion, which has no period
	 */
    [[nodiscard]] int128 getOrbitalPeriod() const;

	/*!	\brief where the body is: the elements moved on to the time, Kepler's equation solved to 1e-8
	 * 	\param	time	TT since J2000, nanoseconds
	 * 	\return	the place in the J2000 ecliptic frame, in the unit of \c sma0; the focus, the origin, reported, while the
	 * 			eccentricity is no ellipse's
	 */
	[[nodiscard]] Vec3D evaluateAt(int128 time) const;

	/*!	\brief as the other evaluateAt()
	 * 	\param	time	the date
	 * 	\return	the place in the J2000 ecliptic frame
	 */
	[[nodiscard]] Vec3D evaluateAt(const hcDate &time) const;

#ifdef GUI
    /*!	\brief the orbit as a closed line strip: its places over one period from a time
     * 	\param	time		where the strip starts
     * 	\param	scale		the positions' factor, a scene's drawing scale; 1 for the unit of \c sma0
     * 	\param	numPoints	the places along it, the first repeated at the end to close it
     * 	\param	colour		its colour, as char2RGBA8() packs one
     * 	\return	the strip, owned by the caller; null for an orbit without motion, which has no period
     */
    [[nodiscard]] std::unique_ptr<hcDLineStrip3D> createDrawableOrbit(const hcDate &time, double scale = 1.0,
                                                                     uint numPoints = 100,
                                                                     uint colour = char2RGBA8(150, 200, 150, 255)) const;
#endif

	void dump() const;      /*!< \brief prints the epoch, the elements and their rates to stdout	*/
};

/*!	\brief a body's rotation: the pole of its axis and how fast it turns
 *
 * 	The IAU's rotation elements (Archinal et al. 2018): the north pole in the Earth's equatorial frame of J2000 (right
 * 	ascension, declination), the rotation angle W at J2000, counted along the body's equator from its node on the
 * 	Earth's equator, and the period. getOrientation() is the IAU's body frame turned into the ecliptic by the obliquity
 * 	of the ecliptic, hcConstants' \c eclipObliquity: SPICE's IAU frames, for the same elements. \c angle, the axial
 * 	tilt, is informative: the pole decides the orientation. A default axis points to the vernal equinox (right
 * 	ascension and declination 0), turning once an hour. A plain value.
 */
class hcObliquity{
public:

    double angle = 0.0;     /*!< \brief the axial tilt, radians; informative				*/
    double rasc = 0.0;      /*!< \brief the north pole's right ascension, radians			*/
    double decl = 0.0;      /*!< \brief the north pole's declination, radians				*/
    double phi0 = 0.0;      /*!< \brief the rotation angle at J2000, radians				*/
    int128 rotperiod = 3600 * hcDate::facSec;   /*!< \brief the rotation's period, nanoseconds	*/

    hcObliquity() = default;    /*!< \brief a pole at the vernal equinox, once an hour		*/

    /*!	\brief an axis by its pole and its period
     * 	\param	tilt			the axial tilt, radians; informative
     * 	\param	rightAscension	the north pole's right ascension, radians
     * 	\param	declination		the north pole's declination, radians
     * 	\param	rotationAtJ2000	the rotation angle at J2000, radians
     * 	\param	rotationHours	the period, hours; kept to the nanosecond
     */
    hcObliquity(double tilt, double rightAscension, double declination, double rotationAtJ2000, double rotationHours);

    /*!	\brief the rotation axis
     * 	\return	the pole's direction in the J2000 ecliptic frame, a unit vector
     */
    [[nodiscard]] Vec3D getCartRotAxis() const;

    /*!	\brief the rotation angle at a date
     * 	\param	date	the date
     * 	\return	radians, in [0, 2π)
     */
    [[nodiscard]] double getRotState(const hcDate &date) const;

    /*!	\brief the body's orientation at a date: the IAU's body frame, its z axis on the pole and its x axis on the
     * 		   prime meridian, in the ecliptic
     * 	\param	date	the date
     * 	\return	the rotation from the body's frame into the J2000 ecliptic one
     */
    [[nodiscard]] Matrix4x4 getOrientation(const hcDate &date) const;

    void dump() const;      /*!< \brief prints the tilt, the pole and the period to stdout		*/
};

#endif
