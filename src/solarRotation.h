#ifndef SOLARROTATION_H
#define SOLARROTATION_H

#include "engine/hcTime.h"
#include "engine/hcConstants.h"
#include "engine/math/hcVec.h"

/*!	\file
 * 	\brief the Sun's rotation, and back-mapping a solar wind parcel along the Parker spiral
 *
 * 	Split out of \c engine/hcTools.h, which is a utilities header and had no business carrying
 * 	solar physics — nor the \c engine/hcTime.h and \c engine/math/hcVec.h includes that these
 * 	signatures need, which every one of its thirty includers was paying for.
 *
 * 	\par Coordinate frames
 * 	- \b HAE — Heliocentric Aries Ecliptic: origin at the Sun, the ecliptic as its xy plane, x
 * 	  towards the First Point of Aries. Inertial, so a position in it does not rotate with the Sun.
 * 	- \b HGC — heliographic: origin at the Sun, co-rotating with it, so a feature fixed on the
 * 	  surface keeps its longitude.
 *
 * 	The \c _s and \c _c suffixes are spherical (radius, colatitude, longitude) and cartesian.
 * 	Lengths are metres, angles radians, speeds metres per second. Colatitude is 0 at the north pole.
 */

/*!	\brief the Sun's differential rotation rate at a given colatitude
 * 	\param	theta	colatitude (rad), 0 at the north pole
 * 	\return the sidereal rotation rate there (rad/s)
 *
 * 	The Snodgrass law, whose A, B and C coefficients are quoted in degrees per day:
 * 	\f$ \omega(\lambda) = A + B\sin^2\lambda + C\sin^4\lambda \f$, with \f$ \lambda \f$ the
 * 	heliographic latitude. Its equatorial value is \c solarSiderealRotSpeed in
 * 	\c engine/hcConstants.h.
 */
[[nodiscard]] hcFloat solarDiffRotSpeed(hcFloat theta);

/*!	\brief back-maps a solar wind parcel down to a sphere, in HAE spherical coordinates
 * 	\param	posHAE_s		where it was measured, HAE spherical (m, rad, rad)
 * 	\param	date			when it was measured
 * 	\param	radiusSphere	the sphere to map down to (m)
 * 	\param	solarWindSpeed	the parcel's speed (m/s)
 * 	\param	constRotSpeed	true for one constant rotation rate, false for the differential law
 * 	\return the back-mapped position, HAE spherical (m, rad, rad)
 * 	\note	Only built with \c GUI defined: the HAE/HGC conversions it delegates to live in
 * 			\c engine/math/hcCoordTransform.h, which is part of the rendering code.
 */
[[nodiscard]] Vec3D parkerBackmapHAE_s(const Vec3D &posHAE_s, const hcDate &date, hcFloat radiusSphere,
		hcFloat solarWindSpeed, bool constRotSpeed=true);

/*!	\brief back-maps a solar wind parcel down to a sphere, in HAE cartesian coordinates
 * 	\param	posHAE_c		where it was measured, HAE cartesian (m, m, m)
 * 	\param	date			when it was measured
 * 	\param	radiusSphere	the sphere to map down to (m)
 * 	\param	solarWindSpeed	the parcel's speed (m/s)
 * 	\param	constRotSpeed	true for one constant rotation rate, false for the differential law
 * 	\return the back-mapped position, HAE cartesian (m, m, m)
 * 	\note	Only built with \c GUI defined, as above.
 */
[[nodiscard]] Vec3D parkerBackmapHAE_c(const Vec3D &posHAE_c, const hcDate &date, hcFloat radiusSphere,
		hcFloat solarWindSpeed, bool constRotSpeed=true);

/*!	\brief back-maps a solar wind parcel down to a sphere, in heliographic coordinates
 *
 * 	The parcel travelled radially at \c solarWindSpeed while the Sun turned beneath it, so the
 * 	longitude it left the sphere at is its measured longitude plus \f$ \omega \Delta r / v \f$.
 * 	This is the only one of the three that does the work; the HAE pair convert and delegate.
 *
 * 	\param	posHGC_s		where it was measured, heliographic spherical (m, rad, rad)
 * 	\param	date			when it was measured; unused by this overload, kept for the frame pair
 * 	\param	radiusSphere	the sphere to map down to (m)
 * 	\param	solarWindSpeed	the parcel's speed (m/s)
 * 	\param	constRotSpeed	true for the 24.47-day constant rate, false for solarDiffRotSpeed()
 * 	\return the back-mapped position, heliographic spherical (m, rad, rad); the zero vector on an
 * 			invalid position or a speed below 1 m/s, with the reason reported
 */
[[nodiscard]] Vec3D parkerBackmapHGC_s(const Vec3D &posHGC_s, const hcDate &date, hcFloat radiusSphere,
		hcFloat solarWindSpeed, bool constRotSpeed=true);

/*!	\brief the angle the Sun turns while the solar wind runs from a sphere out to a position, along the Parker spiral at
 * 	the differential rotation of the position's latitude - parkerBackmapHGC_s()'s angle, as a number (moved from
 * 	engine/negotiator)
 * 	\param	heliographicPos	the position: r (m), theta (rad), phi (rad)
 * 	\param	radiusSphere	the sphere's radius (m), the Sun's by default
 * 	\param	solarWindSpeed	the wind's speed (m/s)
 * 	\return	the angle (rad)
 */
[[nodiscard]] double parkerBackmapping(const Vec3D &heliographicPos, double radiusSphere = r_sol,
                                       double solarWindSpeed = 450000);

#endif // SOLARROTATION_H
