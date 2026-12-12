#ifndef HCCOORDTRANSFORM_H
#define HCCOORDTRANSFORM_H

/*!	\file
 * 	\brief transformations between the celestial and heliospheric coordinate systems
 *
 * 	Two kinds. The `hcTFcel` functions and the `_s` ones take and give a direction as (longitude, latitude)
 * 	in radians, the longitude in [0, 2 pi), the latitude in [-pi/2, pi/2]. The others take and give cartesian
 * 	positions, in whatever length unit the caller uses (metres in this project); those that translate
 * 	(GEI, GSE) take the Earth's position from SPICE in metres.
 *
 * 	The systems — all right-handed, the y axis completing x and z:
 *
 * 	| system  | origin | x axis                                                        | z axis                   |
 * 	| ------- | ------ | ------------------------------------------------------------- | ------------------------ |
 * 	| GEI     | Earth  | vernal equinox (J2000)                                        | the Earth's rotation axis |
 * 	| GSE     | Earth  | towards the Sun                                               | ecliptic north (of date) |
 * 	| HAE     | Sun    | vernal equinox; HAE is J2000, HAED of date                    | ecliptic north           |
 * 	| HCI     | Sun    | ascending node of the solar equator on the J2000 ecliptic     | the solar rotation axis  |
 * 	| HCD     | Sun    | ascending node of the solar equator on the ecliptic of date   | the solar rotation axis  |
 * 	| HGC     | Sun    | the solar prime meridian: turns with the Sun (Carrington)     | the solar rotation axis  |
 * 	| HEEQ    | Sun    | where the solar equator meets the central meridian seen from Earth | the solar rotation axis |
 * 	| HGRTN   | —      | R, from the Sun to a spacecraft; T = (solar axis) x R; N completes | —                  |
 *
 * 	"Of date" means the mean ecliptic or equator of the date: precession, no nutation. Dates enter as UTC
 * 	Julian dates (hcDate::getJulianDate()).
 *
 * 	The functions that go through SPICE — Spicer's, with its kernels loaded (Spicer::initialize()) — exist in
 * 	GUI builds only. So do the Vec3D members convVecHAE2GSE() and convVecGSE2HAE(), which are defined
 * 	here, with Vec3D::convVecHAE2SW(), because they need SPICE and hcTime.
 *
 * 	Sources: J. A. Smith, Some Fortran Subprograms Used in Astronomy (1969); J. Laskar, A&A 157 (1986);
 * 	M. Fränz and D. Harper, Heliospheric coordinate systems, Planet. Space Sci. 50 (2002), revised 2017;
 * 	M. A. Hapgood, Space physics coordinate transformations, Planet. Space Sci. 40 (1992); the Hipparcos
 * 	Catalogue, ESA SP-1200 (1997).
 */

#include "engine/math/hcVec.h"
#include "engine/hcTime.h"

/*!	\brief the mean obliquity of the ecliptic of a date
 * 	\param	date	the date, taken as a UTC Julian date
 * 	\return	the angle between the ecliptic and the equator of date, in radians, from Laskar's series in
 * 			units of 10000 Julian years from J2000
 */
hcFloat eclipticObliquityOfDate(const hcDate &date);

// ---------------------------------------------------------------------------------------------------------------------------------------
//	2D celestial coordinate (spherical) transformations
// ---------------------------------------------------------------------------------------------------------------------------------------

/*!	\brief a direction in a new celestial system, given that system's pole and origin of longitude
 * 	\param	pole	the new system's north pole, in the old system
 * 	\param	origin	the new system's origin of longitude, in the old system; must lie on the new equator
 * 	\param	coords	the direction, in the old system
 * 	\return	the direction in the new system
 *
 * 	Smith (1969). The longitude comes from a half-angle formula that is exact (to 1E-8 rad) when \p origin
 * 	lies on the new equator and loses the longitudes near the origin when it does not. Singular when the
 * 	new pole is the old one.
 */
Vec2D hcTFcelCoords(const Vec2D &pole, const Vec2D &origin, const Vec2D &coords);

/*!	\brief an angle in hours, minutes and seconds, 360° being 24 hours
 * 	\param	angle	the angle, in degrees
 * 	\param	h		set to the whole hours
 * 	\param	m		set to the whole minutes
 * 	\param	s		set to the seconds, with their fraction
 * 	Negative angles give negative parts: the hours and minutes are truncated towards zero.
 */
void convDeg2HMS(hcFloat angle, hcFloat &h, hcFloat &m, hcFloat &s);

/*!	\brief J2000 equatorial to J2000 ecliptic
 * 	\param	equCoords	(right ascension, declination)
 * 	\return	(ecliptic longitude, ecliptic latitude)
 */
Vec2D equ2Eclip_s(const Vec2D &equCoords);

/*!	\brief J2000 ecliptic to J2000 equatorial
 * 	\param	eclipCoords	(ecliptic longitude, ecliptic latitude)
 * 	\return	(right ascension, declination)
 */
Vec2D eclip2Equ_s(const Vec2D &eclipCoords);

/*!	\brief HAE to Carrington coordinates — declared, **not implemented**: a call fails to link
 * 	\param	eclipCoords	(ecliptic longitude, ecliptic latitude)
 * 	\return	nothing; see refactor/BUGS.md
 */
Vec2D HAE2Car_s(const Vec2D &eclipCoords);

/*!	\brief J2000 ecliptic to galactic
 * 	\param	coordsECL	(ecliptic longitude, ecliptic latitude)
 * 	\return	(galactic longitude, galactic latitude): the J2000 equatorial-to-galactic rotation of the
 * 			Hipparcos Catalogue, after the rotation from the ecliptic by the J2000 obliquity
 */
Vec2D hcTFcelECL2GAL(const Vec2D &coordsECL);

/*!	\brief galactic to J2000 ecliptic, the inverse of hcTFcelECL2GAL()
 * 	\param	coordsGAL	(galactic longitude, galactic latitude)
 * 	\return	(ecliptic longitude, ecliptic latitude)
 */
Vec2D hcTFcelGAL2ECL(const Vec2D &coordsGAL);

/*!	\brief J2000 ecliptic to J2000 equatorial, through hcTFcelCoords(); agrees with eclip2Equ_s() to 1E-12
 * 	\param	coordsECL	(ecliptic longitude, ecliptic latitude)
 * 	\return	(right ascension, declination)
 */
Vec2D hcTFcelECL2EQU(const Vec2D &coordsECL);

/*!	\brief J2000 equatorial to J2000 ecliptic, the inverse of hcTFcelECL2EQU()
 * 	\param	coordsEQU	(right ascension, declination)
 * 	\return	(ecliptic longitude, ecliptic latitude)
 */
Vec2D hcTFcelEQU2ECL(const Vec2D &coordsEQU);

/*!	\brief J2000 ecliptic to heliographic of date
 * 	\param	coordsECL	(ecliptic longitude, ecliptic latitude)
 * 	\param	date		the date: the Sun's rotation
 * 	\return	(heliographic longitude, heliographic latitude): the IAU solar pole (RA 286.13°, Dec 63.87°) and
 * 			prime meridian (84.1° + 14.1844° a day since J2000)
 */
Vec2D hcTFcelECL2HGC(const Vec2D &coordsECL, const hcDate &date);

/*!	\brief heliographic of date to J2000 ecliptic, the inverse of hcTFcelECL2HGC()
 * 	\param	coordsHGC	(heliographic longitude, heliographic latitude)
 * 	\param	date		the date
 * 	\return	(ecliptic longitude, ecliptic latitude)
 */
Vec2D hcTFcelHGC2ECL(const Vec2D &coordsHGC, const hcDate &date);

/*!	\brief J2000 ecliptic to heliographic inertial (HGI): no rotation, longitude from the solar equator's
 * 		   ascending node at ecliptic longitude 75.76°
 * 	\param	coordsECL	(ecliptic longitude, ecliptic latitude)
 * 	\return	(HGI longitude, latitude)
 */
Vec2D hcTFcelECL2HGI(const Vec2D &coordsECL);

// ---------------------------------------------------------------------------------------------------------------------------------------
//	3D cartesian transformations
// ---------------------------------------------------------------------------------------------------------------------------------------

/*!	\brief HAE (J2000) to HAED (of date): the precession of the ecliptic, after Fränz & Harper
 * 	\param	posHAE	the position, J2000
 * 	\param	date	the date
 * 	\return	the position in the ecliptic and equinox of date
 */
Vec3D HAE2HAED(const Vec3D &posHAE, const hcDate &date);

/*!	\brief HAED (of date) to HAE (J2000), the inverse of HAE2HAED()
 * 	\param	posHAED	the position, of date
 * 	\param	date	the date
 * 	\return	the position, J2000
 */
Vec3D HAED2HAE(const Vec3D &posHAED, const hcDate &date);

/*!	\brief HAE (J2000) to HGC (of date), after Fränz & Harper (revised 2017)
 * 	\param	posHAE	the position
 * 	\param	date	the date: the Sun's rotation
 * 	\return	the heliographic position: node 75.76° + 1.397° per century, inclination 7.25°, prime meridian
 * 			turning once per 25.38 days from Julian Day 2398220 (Carrington). This model and the IAU one
 * 			of GEI2HGC_c() differ by about 2E-3 rad
 */
Vec3D HAE2HGC_c(const Vec3D &posHAE, const hcDate &date);

/*!	\brief HGC (of date) to HAE (J2000), the inverse of HAE2HGC_c()
 * 	\param	posHGC	the heliographic position
 * 	\param	date	the date
 * 	\return	the position in HAE
 */
Vec3D HGC2HAE_c(const Vec3D &posHGC, const hcDate &date);

/*!	\brief HCD to HAED, both of date: the solar equator's node and inclination, after Fränz & Harper
 * 	\param	posHCD	the position
 * 	\param	date	the date
 * 	\return	the position in HAED
 */
Vec3D HCD2HAED(const Vec3D &posHCD, const hcDate &date);

/*!	\brief HAED to HCD, both of date, the inverse of HCD2HAED()
 * 	\param	posHAED	the position
 * 	\param	date	the date
 * 	\return	the position in HCD
 */
Vec3D HAED2HCD(const Vec3D &posHAED, const hcDate &date);

/*!	\brief a direction in a spacecraft's RTN system to HAE (J2000)
 * 	\param	posHGRTN	the vector in RTN: radial, tangential, normal
 * 	\param	posSC_HAE	the spacecraft's position in HAE, which defines R
 * 	\param	date		the date
 * 	\return	the vector in HAE; RTN has no origin, so this rotates and does not translate
 */
Vec3D HGRTN2HAE(const Vec3D &posHGRTN, const Vec3D &posSC_HAE, const hcDate &date);

/*!	\brief HAE (J2000) to a spacecraft's RTN system, the inverse of HGRTN2HAE()
 * 	\param	posHAE		the vector in HAE
 * 	\param	posSC_HAE	the spacecraft's position in HAE
 * 	\param	date		the date
 * 	\return	the vector in RTN
 */
Vec3D HAE2HGRTN(const Vec3D &posHAE, const Vec3D &posSC_HAE, const hcDate &date);

/*!	\brief HAE of date to HEEQ, after Hapgood
 * 	\param	posHAE	the position in Hapgood's HAE: the mean ecliptic and equinox **of date**
 * 	\param	date	the date, read as a UTC clock, seconds included
 * 	\return	the position in HEEQ
 */
Vec3D HAE2HEEQ2(const Vec3D &posHAE, const hcDate &date);

/*!	\brief HEEQ to HAE of date, after Hapgood; the inverse of HAE2HEEQ2()
 * 	\param	posHEEQ	the position in HEEQ
 * 	\param	date	the date, read as a UTC clock, seconds included
 * 	\return	the position in Hapgood's HAE, of date — not J2000, which HEEQ2HAE() gives
 */
Vec3D HEEQ2HAE2(const Vec3D &posHEEQ, const hcDate &date);

#ifdef GUI
// ---------------------------------------------------------------------------------------------------------------------------------------
//	3D cartesian transformations through SPICE (Spicer, its kernels loaded): GUI builds only
// ---------------------------------------------------------------------------------------------------------------------------------------

/*!	\brief HAE (J2000) to GEI (J2000): moved to the Earth (SPICE) and turned by the J2000 obliquity
 * 	\param	posHAE	the position, m
 * 	\param	date	the date: the Earth's position
 * 	\return	the geocentric equatorial position, m
 */
Vec3D HAE2GEI_c(const Vec3D &posHAE, const hcDate &date);

/*!	\brief GEI (J2000) to HAE (J2000), the inverse of HAE2GEI_c()
 * 	\param	posGEI	the geocentric equatorial position, m
 * 	\param	date	the date
 * 	\return	the position in HAE, m
 */
Vec3D GEI2HAE_c(const Vec3D &posGEI, const hcDate &date);

/*!	\brief GSE (of date) to HAE (J2000), through SPICE's frames
 * 	\param	posGSE	the geocentric solar ecliptic position, m
 * 	\param	date	the date
 * 	\return	the position in HAE, m
 */
Vec3D GSE2HAE(const Vec3D &posGSE, const hcDate &date);

/*!	\brief HAE (J2000) to GSE (of date), the inverse of GSE2HAE()
 * 	\param	posHAE	the position, m
 * 	\param	date	the date
 * 	\return	the geocentric solar ecliptic position, m
 */
Vec3D HAE2GSE(const Vec3D &posHAE, const hcDate &date);

/*!	\brief GEI (J2000) to HGC (of date): moved to the Sun (SPICE's Earth) and turned by the IAU solar pole
 * 		   and prime meridian
 * 	\param	posGEI	the geocentric equatorial position, m
 * 	\param	date	the date
 * 	\return	the heliographic position, m
 */
Vec3D GEI2HGC_c(const Vec3D &posGEI, const hcDate &date);

/*!	\brief HGC (of date) to GEI (J2000), the inverse of GEI2HGC_c()
 * 	\param	posHGC	the heliographic position, m
 * 	\param	date	the date
 * 	\return	the geocentric equatorial position, m
 */
Vec3D HGC2GEI_c(const Vec3D &posHGC, const hcDate &date);

/*!	\brief HAE (J2000) to HGC (of date) through GEI: the IAU model, where HAE2HGC_c() is Fränz & Harper's
 * 	\param	posHAE	the position, m
 * 	\param	date	the date
 * 	\return	the heliographic position, m
 */
Vec3D HAE2HGC_c2(const Vec3D &posHAE, const hcDate &date);

/*!	\brief HGC (of date) to HAE (J2000) through GEI, the inverse of HAE2HGC_c2()
 * 	\param	posHGC	the heliographic position, m
 * 	\param	date	the date
 * 	\return	the position in HAE, m
 */
Vec3D HGC2HAE_c2(const Vec3D &posHGC, const hcDate &date);

/*!	\brief HCI to HAE, both J2000, through SPICE's HCI frame
 * 	\param	posHCI	the position
 * 	\return	the position in HAE
 */
Vec3D HCI2HAE(const Vec3D &posHCI);

/*!	\brief HAE to HCI, both J2000, the inverse of HCI2HAE()
 * 	\param	posHAE	the position
 * 	\return	the position in HCI
 */
Vec3D HAE2HCI(const Vec3D &posHAE);

/*!	\brief HAE (J2000) to HEEQ, through SPICE's HEEQ frame
 * 	\param	posHAE	the position
 * 	\param	date	the date
 * 	\return	the position in HEEQ
 */
Vec3D HAE2HEEQ(const Vec3D &posHAE, const hcDate &date);

/*!	\brief HEEQ to HAE (J2000), the inverse of HAE2HEEQ(); HEEQ2HAE2() is Hapgood's, of date
 * 	\param	posHEEQ	the position in HEEQ
 * 	\param	date	the date
 * 	\return	the position in HAE
 */
Vec3D HEEQ2HAE(const Vec3D &posHEEQ, const hcDate &date);
#endif

#endif
