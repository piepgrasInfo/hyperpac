#ifndef FLARES_H_
#define FLARES_H_

#include "engine/hcTime.h"
#include "engine/math/hcVec.h"
#include "engine/hcDObject3D.h"
#include "engine/hcDFragment3D.h"
#include "engine/hcImage.h"
#include "engine/hcMenu.h"

#include <memory>
#include <string>
#include <vector>

/*!	\file
 * 	\brief solar flares from a GOES X-ray event report, drawn at the Sun and dotted onto the photosphere's image
 *
 * 	The star system (scene 2, src/interpMagField) reads data/goes-xrs-report_2014.txt at start-up into a
 * 	FlareContainer, a part of the Sun's compound: each flare an arrow on the Sun, at its place. With F3 on, the
 * 	flares in progress at the scene's date are drawn, each with a FlareScribble, a dot on the synoptic image of the
 * 	photosphere. The unit's plan and report are under refactor/units/src/flares/.
 */

/*!	\brief one flare of a GOES X-ray event report: when, where, how strong
 *
 * 	A plain value, the event only: how it is drawn is the container's (FlareContainer). Times are UT. The place is
 * 	heliographic in the Carrington frame, the frame the Sun's object and its field lines are drawn in. The class is
 * 	the GOES letter of the peak X-ray flux (A, B, C, M, X: each ten times the one before), the magnitude its
 * 	multiplier times ten.
 *
 * 	A FlareScribble is a Flare too; neither is deleted through a Flare pointer (no virtual destructor).
 */
class Flare{
public:

	static constexpr uint colorA = 0xFF646464;		/*!< \brief class A: grey, char2RGBA8(100, 100, 100, 255)		*/
	static constexpr uint colorB = 0xFFC8C8C8;		/*!< \brief class B: light grey, char2RGBA8(200, 200, 200, 255)	*/
	static constexpr uint colorC = 0xFF00C800;		/*!< \brief class C: green, char2RGBA8(0, 200, 0, 255)			*/
	static constexpr uint colorM = 0xFFC80000;		/*!< \brief class M: blue, char2RGBA8(0, 0, 200, 255)			*/
	static constexpr uint colorX = 0xFF0000C8;		/*!< \brief class X and any other: red, char2RGBA8(200, 0, 0, 255)	*/

	hcDate timeStart;		/*!< \brief its start, UT															*/
	hcDate timeStop;		/*!< \brief its end, UT															*/
	hcDate timeMax;			/*!< \brief its peak, UT														*/
	Vec2D pos;				/*!< \brief Carrington longitude [0, 2 pi) and latitude (north positive), rad; 0 latitude
									 for a flare the report gives no place											*/
	char type	= 'A';		/*!< \brief its class: A, B, C, M or X											*/
	uint mag	= 0;		/*!< \brief the class's multiplier times ten: 12 with class C is C1.2, 1.2E-6 W/m^2	*/

	/*!	\brief a flare as the report gives it
	 * 	\param	start		its start, UT
	 * 	\param	stop		its end, UT
	 * 	\param	maximum		its peak, UT
	 * 	\param	position	Carrington longitude and latitude, rad
	 * 	\param	flareClass	A, B, C, M or X
	 * 	\param	magnitude	the class's multiplier times ten
	 */
	Flare(	const hcDate &start,
			const hcDate &stop,
			const hcDate &maximum,
			const Vec2D &position,
			char flareClass,
			uint magnitude);

	/*!	\brief its class's colour, as its arrow and its dot are drawn
	 * 	\return	packed RGBA8: colorA ... colorX, colorX for a class that is none of them
	 */
	[[nodiscard]] uint color() const;

	/*!	\brief whether it is in progress at a date
	 * 	\param	date	the date
	 * 	\return	whether \p date is after its start and before its end
	 */
	[[nodiscard]] bool isInProgress(const hcDate &date) const;

	void dump() const;		/*!< \brief prints the times, the place in degrees, class and magnitude to stdout	*/
};

/*!	\brief a flare's dot on a synoptic image: a dot in its class's colour, where it is
 *
 * 	The image runs from -1 to 1 across - Carrington longitude 0 to 2 pi - and from -1 to 1 up its colatitudes, the
 * 	two the constructor is given. Made with new for an hcMenuScribbleImage, which owns it once appended
 * 	(hcMenuScribbleImage::appendScribble). It is also the Flare it marks.
 */
class FlareScribble : public hcScribbleDot, public Flare{
public:

	/*!	\brief the flare's dot, 0.03 of the image's half width, not drawn yet
	 * 	\param	flare		the flare it marks, copied
	 * 	\param	image		the image drawn into (an hcMenuScribbleImage's \c original); not owned
	 * 	\param	minTheta	the colatitude at the image's -1, rad
	 * 	\param	maxTheta	the colatitude at the image's 1, rad
	 */
	FlareScribble(const Flare &flare, hcImageRGBA &image, hcFloat minTheta, hcFloat maxTheta);
};

/*!	\brief the flares of a report, as a part of the Sun's compound: an arrow on the Sun for each
 *
 * 	Each flare's arrow stands on the unit sphere at its place, pointing outwards, in its class's colour, its width
 * 	9/98 of its magnitude times an arrow's. Arrows are hidden until determineVisibility() shows those in progress.
 *
 * 	**Ownership.** Made with new: the compound takes it over at construction (slot 20 of its compoundFragments)
 * 	and destroys it; it owns its object and the arrows in it (hcDCompoundFragment3D). The dots it puts on the
 * 	photosphere's image are the image's: it only names them, and leaves them there when destroyed - the star
 * 	system destroys its overlay, the image with it, before its bodies. Neither copyable nor movable: the compound
 * 	holds it by address. Not thread-safe: GL objects.
 *
 * 	**The report** (GOES X-ray event list, NOAA SWPC): one flare a line, the date at columns 6 to 11 (YYMMDD, a
 * 	year above 70 of the 1900s), then, separated by blanks, start, end and peak (HHMM, UT; the end and peak the
 * 	next day when earlier than the start), the place (N15W32: degrees north or south, west or east of the central
 * 	meridian, missing for a flare without one), the class and the magnitude. Blank lines are skipped; a line that
 * 	is no record is reported and skipped. The place is turned into Carrington longitude with the central
 * 	meridian's at the flare's start (hcDate::getCarringtonLongitude()).
 */
class FlareContainer	: public hcDCompoundFragment3D{
public:

	/*!	\brief reads a report, makes the arrows, and appends itself to the compound, which takes it over
	 * 	\param	filename	the report; a missing one is reported and gives no flares
	 * 	\param	target		the Sun's compound, which owns the container from now on
	 */
	FlareContainer(	const std::string &filename,
					hcDCompoundObject3D &target);

	FlareContainer(const FlareContainer &other) 			= delete;	/*!< \brief not copyable: the compound holds it by address	*/
	FlareContainer(FlareContainer &&other)					= delete;	/*!< \brief not movable, as not copyable						*/
	FlareContainer &operator=(const FlareContainer &other)	= delete;	/*!< \brief not copyable									*/
	FlareContainer &operator=(FlareContainer &&other)		= delete;	/*!< \brief not movable									*/
	~FlareContainer() override								= default;	/*!< \brief the part's destructor: out of the compound, the arrows destroyed	*/

	/*!	\brief how many flares
	 * 	\return	the flares read and added
	 */
	[[nodiscard]] uint size() const;

	/*!	\brief a flare, in the order read and added
	 * 	\param	n	which; std::out_of_range from size() on
	 * 	\return	the flare, read only: its arrow would not follow a change
	 */
	[[nodiscard]] const Flare &operator[](uint n) const;

	/*!	\brief a flare's arrow, in the part's object - the fragment the compound draws while the part is appended
	 * 	\param	n	which flare; std::out_of_range from size() on
	 * 	\return	the arrow
	 */
	[[nodiscard]] hcDFragmentND<3, 9> &arrow(uint n);

	/*!	\brief a flare's dot on the photosphere's image, while it is shown
	 * 	\param	n	which flare; std::out_of_range from size() on
	 * 	\return	the dot, the image's; null while the flare is not shown
	 */
	[[nodiscard]] const FlareScribble *dot(uint n) const;

	/*!	\brief adds a flare, and its arrow to the object, hidden. The compound draws it once the part is appended
	 * 		   again (hcDCompoundObject3D::appendCompoundFragAtPos(), as the star system does)
	 * 	\param	timeStart	its start, UT
	 * 	\param	timeStop	its end, UT
	 * 	\param	timeMax		its peak, UT
	 * 	\param	pos			Carrington longitude and latitude, rad
	 * 	\param	type		A, B, C, M or X
	 * 	\param	mag			the class's multiplier times ten
	 */
	void addFlare(const hcDate &timeStart, const hcDate &timeStop, const hcDate &timeMax, const Vec2D &pos, char type,
				  uint mag);

	/*!	\brief shows the flares in progress at a date, their arrows and their dots on the photosphere's image, and
	 * 		   hides the others, taking their dots off; called every frame. The dots are placed anew when the image
	 * 		   or its colatitudes change, and taken off the image they were put on, which must still exist
	 * 	\param	date		the scene's date
	 * 	\param	shown		whether flares are shown at all (F3); false hides them all
	 * 	\param	photIMG		the photosphere's synoptic image, which owns the dots
	 * 	\param	minTheta	the colatitude at the image's -1, rad
	 * 	\param	maxTheta	the colatitude at the image's 1, rad
	 */
	void determineVisibility(const hcDate &date, bool shown, hcMenuScribbleImage &photIMG, hcFloat minTheta, hcFloat maxTheta);

private:

	/*!	\brief a flare and how it is drawn	*/
	struct Entry{
		Flare flare;					/*!< \brief the flare															*/
		uint arrow;						/*!< \brief its arrow's slot in the object										*/
		FlareScribble *dot = nullptr;	/*!< \brief its dot on dotImage, the image's; null while not shown				*/
	};

	std::vector<Entry> entries;						/*!< \brief the flares, in the order read and added					*/

	hcMenuScribbleImage *dotImage = nullptr;		/*!< \brief the image the dots were put on last; not owned				*/
	hcFloat dotMinTheta = 0.0;						/*!< \brief its colatitude at -1 then, rad								*/
	hcFloat dotMaxTheta = 0.0;						/*!< \brief its colatitude at 1 then, rad								*/

	/*!	\brief the flares read, their arrows made, then the part appended at slot 20
	 * 	\param	flares	the flares
	 * 	\param	target	the compound, which takes the container over
	 */
	FlareContainer(const std::vector<Flare> &flares, hcDCompoundObject3D &target);

	/*!	\brief an object of the flares' arrows, the i-th flare's in slot i
	 * 	\param	flares	the flares
	 * 	\return	the object
	 */
	[[nodiscard]] static std::unique_ptr<hcDObject3D> arrowsOf(const std::vector<Flare> &flares);

	/*!	\brief a flare's arrow, hidden
	 * 	\param	flare	the flare
	 * 	\return	the arrow
	 */
	[[nodiscard]] static std::unique_ptr<hcDVector3D> arrowOf(const Flare &flare);
};

#endif
