#ifndef HCSPACECRAFT_H
#define HCSPACECRAFT_H

/*!	\file
 * 	\brief a spacecraft: its trajectory and the instruments mounted on it, and the craft drawn in the star system
 *
 * 	interpMagField makes Ulysses as an hcDSpacecraft (scene 2), mounts its instruments and hands it to the star system,
 * 	which updates it every frame; STEREO-A/B, SOHO and ACE likewise, where their files are. The instruments
 * 	(src/instrument*.cpp) keep a pointer to their spacecraft and ask it where they are. The unit's plan and report
 * 	are under refactor/units/engine/hcSpacecraft/.
 */

#include <string>

#include "engine/hcCamera.h"
#include "engine/hcTrajectory.h"
#include "engine/hcSet.h"

#include "src/enum.h"
#include "src/instrument.h"
#include "engine/hcTime.h"
#include "engine/math/hcVec.h"

/*!	\brief a spacecraft: where it is, from its trajectory, and the instruments mounted on it
 *
 * 	Its position is its trajectory's (hcTrajectory: HAE J2000, metres), interpolated between the points of the file.
 * 	Its attitude is not modelled: the orientation is the identity. It owns its instruments, each of which points back
 * 	at it; so it is one thing, neither copied nor assigned. Not synchronised.
 */
class hcSpacecraft{
public:

	spacecraftID id = SC_NONE;					/*!< \brief which spacecraft it is								*/
	hcTrajectory trajectory;					/*!< \brief where it is: positions in HAE J2000, metres			*/
	hcSetStorage<Instrument> instruments;		/*!< \brief the instruments mounted on it, owned					*/

	hcSpacecraft() = default;					/*!< \brief no spacecraft, no positions						*/

	/*!	\brief a spacecraft and its trajectory
	 * 	\param	filename	its trajectory file; one missing or empty gives no positions, reported
	 * 	\param	fileID		the file's format, as hcTrajectory reads it
	 * 	\param	name		which spacecraft it is
	 */
	explicit hcSpacecraft(const std::string &filename, trajectoryFileID fileID=TRAJ_UK, spacecraftID name=SC_NONE);

	hcSpacecraft(const hcSpacecraft &other) = delete;					/*!< \brief one craft, its instruments pointing at it	*/
	hcSpacecraft(hcSpacecraft &&other) = delete;						/*!< \brief one craft, its instruments pointing at it	*/
	virtual ~hcSpacecraft() = default;									/*!< \brief the instruments go with it					*/
	hcSpacecraft &operator=(const hcSpacecraft &other) = delete;		/*!< \brief one craft, its instruments pointing at it	*/
	hcSpacecraft &operator=(hcSpacecraft &&other) = delete;				/*!< \brief one craft, its instruments pointing at it	*/

	/*!	\brief mounts an instrument
	 * 	\param	instrument	made with new and pointing at this craft: the craft owns it from then on
	 */
	void addInstrument(Instrument &instrument);

	/*!	\brief where the spacecraft is
	 * 	\param	time	the date
	 * 	\return	metres, HAE J2000, between its trajectory's points; the origin, reported, without positions, and
	 * 			infinite outside them (hcTrajectory::evaluateAt())
	 */
	[[nodiscard]] virtual Vec3D getPos(const hcDate &time) const;

	/*!	\brief how the spacecraft is turned: not modelled
	 * 	\param	date	the date
	 * 	\return	the identity
	 */
	[[nodiscard]] virtual Matrix4x4 getOrientation(const hcDate &date) const;

	/*!	\brief a mounted instrument, by what it is
	 * 	\param	wanted	which instrument
	 * 	\return	the first mounted one of that kind, still the craft's; nullptr without one
	 */
	[[nodiscard]] Instrument *getInstrument(instrumentID wanted);
};

#ifdef GUI
#include "engine/hcSSObjects.h"

/*!	\brief a spacecraft drawn as a body of the star system, with its trajectory's line
 *
 * 	As an hcSSobject its model is a sphere of its radius and its orbit slot holds a copy of its trajectory's line, from
 * 	a year before the date to a year after (hcDTrajectory). update() moves that window, and when it moved draws the
 * 	line again, then places the craft: its least size is sizeShare of the scaler hcStarSystem gives. Without trajectory
 * 	points there is no line. Neither copied nor assigned, as hcSpacecraft.
 */
class hcDSpacecraft final : public hcSSobject, public hcSpacecraft{
public:

	hcDTrajectory trajectoryLine;	/*!< \brief the line of hcSpacecraft::trajectory, which it wraps, and its window	*/

    hcDSpacecraft() = delete;                       /*!< \brief a craft needs its trajectory		*/
    hcDSpacecraft(const hcDSpacecraft &other) = delete;	/*!< \brief one craft						*/
    hcDSpacecraft(hcDSpacecraft &&other) = delete;		/*!< \brief one craft						*/

    /*!	\brief a spacecraft, its trajectory and its parts: the sphere, the line, the axes hidden
     * 	\param	filename	its trajectory file
     * 	\param	fileID		the file's format
     * 	\param	craftMass	its mass, kg
     * 	\param	craftRadius	its radius, metres: the sphere's
     * 	\param	craft		which spacecraft it is; its name as getStringFromSpacecraftID() spells it
     */
    hcDSpacecraft(const std::string &filename, trajectoryFileID fileID, hcFloat craftMass, hcFloat craftRadius,
                  spacecraftID craft);

	hcDSpacecraft &operator=(const hcDSpacecraft &other) = delete;	/*!< \brief one craft			*/
	hcDSpacecraft &operator=(hcDSpacecraft &&other) = delete;		/*!< \brief one craft			*/
	~hcDSpacecraft() override = default;							/*!< \brief the parts and the instruments go with it	*/

	static constexpr double sizeShare = 0.4;	/*!< \brief the share of hcSSobject::update()'s scaler a craft is drawn at	*/

	/*!	\brief where the craft is: as hcSpacecraft::getPos()
	 * 	\param	time	the date
	 * 	\return	metres, HAE J2000
	 */
	[[nodiscard]] Vec3D getPos(const hcDate &time) const override;

	/*!	\brief how the craft is turned: as hcSpacecraft::getOrientation(), the identity
	 * 	\param	date	the date
	 * 	\return	the identity
	 */
	[[nodiscard]] Matrix4x4 getOrientation(const hcDate &date) const override;

    /*!	\brief moves the line's window to the date, drawing the line again when it moved, then places the craft
     * 	\param	time	the date
     * 	\param	scaler	as hcSSobject::update()'s, of which the craft takes sizeShare
     * 	\param	cam		the camera, or none
     */
    void update(const hcDate &time, double scaler=1.0, hcCamera3D *cam=nullptr) override;

    void appendModel() override;	/*!< \brief appends a sphere of the radius in modelSlot, replacing any		*/

    /*!	\brief appends a copy of the line in orbitSlot, replacing any; none without trajectory points
     * 	\param	date	unused: the line shows its own window
     */
    void plotTrajectory(const hcDate &date) override;
};
#endif

#endif
