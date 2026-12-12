#ifndef SPICE_H
#define SPICE_H

/*!	\file
 * 	\brief the engine's access to NASA NAIF's SPICE toolkit (cspice): ephemerides and reference frames
 *
 * 	Positions of the Sun, planets and spacecraft at a date, and transforms between SPICE's frames, from the kernels
 * 	initialize() loads. engine/math/hcCoordTransform transforms through it, engine/hcTrajectory places bodies with
 * 	it. The unit's plan and report are under refactor/units/engine/spice/; it lived in src/ until its pass D.
 */

#include "engine/math/hcVec.h"
#include "engine/hcTime.h"

#include <string>

#include "SpiceUsr.h"

/*!	\brief SPICE's positions and frame transforms, in metres
 *
 * 	Static only: SPICE keeps its state - the loaded kernels, the pending error - itself, globally, so there is
 * 	nothing to make an object of. Frames are named as SPICE names them: ECLIPJ2000 (the J2000 ecliptic), ECLIPDATE
 * 	(the ecliptic of date), IAU_SUN (heliographic), and GSE, HCI, HEEQ from the heliospheric frame kernel. Dates go
 * 	to SPICE as hcDate::toSpiceString() writes them; SPICE's kilometres come back as metres.
 *
 * 	**Errors:** initialize() sets SPICE to return after an error instead of aborting. A failed call is reported -
 * 	SPICE prints its own message, checkError() reports it again and takes the error - and its result is the zero
 * 	vector; getPos() and transformFrame() add a line naming what they were asked.
 *
 * 	**Names:** frames longer than 14 characters and bodies longer than 47 are cut on their way to SPICE (SP1,
 * 	deferred; refactor/BUGS.md); today's all fit. Not thread-safe: SPICE is not.
 */
class Spicer{
public:

	Spicer() = delete;		/*!< \brief not instantiable: everything is static								*/

	/*!	\brief a body's position seen from the Sun, in the J2000 ecliptic (heliocentric Aries ecliptic)
	 * 	\param	date	the instant
	 * 	\param	name	the body, as SPICE names it ("EARTH", a spacecraft's name)
	 * 	\return	the position, m; zero, reported, if SPICE fails
	 */
	[[nodiscard]] static Vec3D getPosHAE_J2000(const hcDate &date, const std::string &name);

	/*!	\brief a body's position seen from the Sun, in the ecliptic of date
	 * 	\param	date	the instant
	 * 	\param	name	the body
	 * 	\return	the position, m; zero, reported, if SPICE fails
	 */
	[[nodiscard]] static Vec3D getPosHAE_ofDate(const hcDate &date, const std::string &name);

	/*!	\brief a body's position seen from another, in a frame, uncorrected for light time
	 * 	\param	date		the instant
	 * 	\param	observer	the body seen from
	 * 	\param	target		the body seen
	 * 	\param	frame		the frame
	 * 	\return	the position, m; zero, reported, if SPICE fails
	 */
	[[nodiscard]] static Vec3D getPos(const hcDate &date, const std::string &observer, const std::string &target, const std::string &frame);

	/*!	\brief a body's position seen from the Sun, in heliographic coordinates (IAU_SUN, cartesian)
	 * 	\param	date	the instant
	 * 	\param	name	the body
	 * 	\return	the position, m; zero, reported, if SPICE fails
	 */
	[[nodiscard]] static Vec3D getHGCpos(const hcDate &date, const std::string &name);

	/*!	\brief a position from the J2000 ecliptic to heliographic coordinates (IAU_SUN), rotated about the Sun
	 * 	\param	date	the instant, which fixes the heliographic frame
	 * 	\param	posHAE	the position, cartesian, J2000 ecliptic
	 * 	\return	the position, heliographic; zero, reported, if SPICE fails
	 */
	[[nodiscard]] static Vec3D HAE2HGC(const hcDate &date, const Vec3D &posHAE);

	/*!	\brief a position from one frame to another, rotated about their common origin
	 * 	\param	posIn	the position, cartesian
	 * 	\param	date	the instant
	 * 	\param	from	the frame it is given in
	 * 	\param	to		the frame wanted
	 * 	\return	the position in \p to; zero, reported, if SPICE fails
	 */
	[[nodiscard]] static Vec3D transformFrame(const Vec3D &posIn, const hcDate &date, const std::string &from, const std::string &to);

	/*!	\brief a state - position, then velocity - from one frame to another, the frames' rotation included
	 * 	\param	state	the state, cartesian
	 * 	\param	date	the instant
	 * 	\param	from	the frame it is given in
	 * 	\param	to		the frame wanted
	 * 	\return	the state in \p to; zero, reported, if SPICE fails
	 */
	[[nodiscard]] static Vec<6, hcFloat> transformFrame(const Vec<6, hcFloat> &state, const hcDate &date, const std::string &from, const std::string &to);

	/*!	\brief SPICE's own tutorial: the angular separation of the Earth and the Moon seen from Venus, over the next
	 * 		   1000 s, printed, until the console's answer to "Continue?" is N. Kept, as decided; called by nothing
	 * 	\return	true
	 */
	static bool testfunc();

	/*!	\brief takes SPICE's pending error, if there is one, and reports SPICE's message
	 * 	\return	whether there was one
	 */
	[[nodiscard]] static bool checkError();

	/*!	\brief sets SPICE to return after an error, and loads the kernels: leap seconds, the planets (DE430), their
	 * 		   orientations and shapes, the heliospheric frames - from ../data/kernels, relative to the working
	 * 		   directory (bin/). A kernel not loaded is reported
	 */
	static void initialize();

	/*!	\brief loads a kernel
	 * 	\param	filename	the kernel's file
	 * 	\return	whether it was loaded; SPICE's error is reported if not
	 */
	static bool loadKernel(const std::string &filename);
};

#endif
