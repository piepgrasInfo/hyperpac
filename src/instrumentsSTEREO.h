#ifndef INSTRUMENTSSTEREO_H
#define INSTRUMENTSSTEREO_H


#include "src/instrument.h"
#include "engine/hcTime.h"
#include "engine/math/hcVec.h"

/*!	\file
 * 	\brief STEREO's instruments and their records: PLASTIC (solar wind plasma) and MAG (the magnetic field), one-minute
 * 	data read from the mission's text files
 *
 * 	Parked: scene 2 would mount them on STEREO A and B, but their crafts are commented out there; XuBorovskyCompare's
 * 	batch analysis would read them. PLASTIC's records turn the craft's position into HAE with SPICE (HEEQ2HAE: the
 * 	kernels must be loaded). Five known bugs are deferred, each group explained on two pages in the unit's directory:
 * 	ST2 and ST5 (averages-with-gaps.pdf), ST11 and ST6 (short-lines-and-bad-times.pdf), ST13 (cut-records.pdf).
 * 	Commented-out parked code - UCLA's PLASTIC record and instrument, an older MAG reader, unpackPlasticFiles - is kept
 * 	as decided. The plan and report are under refactor/units/src/instrumentsSTEREO/.
 */

/*!	\brief a PLASTIC record: STEREO's solar wind protons
 *
 * 	**Line** (tab-separated, fields from 0): the time (6, "YYYY-MM-DD/hh:mm:ss", UT), proton density (8, 1/cm^3),
 * 	temperature (10, K), the velocity in RTN (14-16, km/s), the craft's distance (35, km) and HEEQ longitude and latitude
 * 	(38, 39, deg). -1E31 is a missing value: 0, or a zero vector. The position is turned from HEEQ into HAE (SPICE), the
 * 	velocity from RTN into HAE at it; the speed is the velocity's length. Averaging sums plainly - a missing value
 * 	counts as 0 (ST2, deferred). The line check passes short lines (ST11, deferred).
 * 	**Binary:** ObservationXuBorovsky's record, ObservationVelocity's record, then the position as Vec::exportBinary()
 * 	writes it; the position is read unchecked (ST13, deferred).
 */
class ObsSTEREO_PLASTIC_1min : public ObservationXuBorovsky, public ObservationVelocity{
public:

	Vec3D pos_HAE;		/*!< \brief the craft's position, HAE cartesian									(m)		*/

	/*!	\brief a record from a line of a PLASTIC file (SPICE's kernels loaded); an empty line makes a record of nothing
	 * 	\param	line	the line
	 */
	explicit ObsSTEREO_PLASTIC_1min(const std::string &line="");

	/*!	\brief adds another PLASTIC record's values, plainly (ST2) \param other a PLASTIC record \return this
	 * 	\throws	std::bad_cast if \p other is of another kind
	 */
	ObsSTEREO_PLASTIC_1min &operator+=(const Observation &other) override;

	/*!	\brief divides the summed values \param num the number of records added \return this	*/
	ObsSTEREO_PLASTIC_1min &operator/=(uint num) override;

	/*!	\brief a copy \return the copy, which the caller owns	*/
	[[nodiscard]] ObsSTEREO_PLASTIC_1min *clone() const override;

	/*!	\brief the solar wind's speed: the speed member, the velocity's length when read \return the speed (m/s)	*/
	[[nodiscard]] hcFloat getSpeed() const override;

	/*!	\brief writes the record (the class's binary layout) \param stream the stream, binary \return whether it was written	*/
	bool exportBinary(std::ofstream &stream) const override;

	/*!	\brief reads a record exportBinary() wrote \param stream the stream, binary \param sizeofFloat the file's float
	 * 	size, this program's \return whether the bases' records were read (the position unchecked: ST13)
	 */
	bool importBinary(std::ifstream &stream, uint sizeofFloat) override;

	void dump() const override;		/*!< \brief prints the record to stdout, cout's format left as it was	*/
};

// parked (kept at instrumentsSTEREO's gate): the record of UCLA's PLASTIC data, its definition commented out too
/*
class ObsSTEREO_PLASTIC_UCLA : public ObservationXuBorovsky, public ObservationVelocity{
public:

	hcFloat vp;
	Vec3D pos_HAE;
	hcFloat r;

	ObsSTEREO_PLASTIC_UCLA(string line="");
	ObsSTEREO_PLASTIC_UCLA(const ObsSTEREO_PLASTIC_UCLA &other);
	virtual ~ObsSTEREO_PLASTIC_UCLA();

	ObsSTEREO_PLASTIC_UCLA &operator=(const ObsSTEREO_PLASTIC_UCLA &other);

	virtual ObsSTEREO_PLASTIC_UCLA &operator+=(Observation &other) override;

	virtual ObsSTEREO_PLASTIC_UCLA &operator/=(uint num);
		//< \brief sub-procedure for averaging

	virtual ObsSTEREO_PLASTIC_UCLA *clone() override;

	virtual hcFloat getSpeed();

	virtual bool exportBinary(std::ofstream &stream);

	virtual bool importBinary(std::ifstream &stream, uint sizeofFloat);

	virtual void dump();
};//*/

/*!	\brief a MAG record: STEREO's magnetic field
 *
 * 	**Line** (blank-separated): the date (0, "DD-MM-YYYY") and time (1, "hh:mm:ss.mmm", the milliseconds dropped, UT),
 * 	|B| (2, nT), the field in RTN (19-21, nT), the craft's position (22-24, AU, taken as HAE). -1E30 is a missing value.
 * 	The field is turned from RTN into HAE at the line's position. A line without a valid time of day is reported and
 * 	makes a record of nothing. Averaging sums plainly - a missing value counts as 0 (ST5, deferred). The line check
 * 	passes short lines (ST11, deferred).
 * 	**Binary:** ObservationMagnetometer's record, |B| as an hcFloat, the position as Vec::exportBinary() writes it; the
 * 	two read unchecked (ST13, deferred).
 */
class ObsSTEREO_MAG_1min : public ObservationMagnetometer {
public:

	hcFloat b_abs = 0.0;	/*!< \brief the line's |B| (field 2), as the file gives it						(T)		*/
	Vec3D pos_HAE;			/*!< \brief the craft's position, the line's, HAE cartesian						(m)		*/

	/*!	\brief a record from a line of a MAG file; an empty line makes a record of nothing
	 * 	\param	line	the line
	 */
	explicit ObsSTEREO_MAG_1min(const std::string &line="");

	/*!	\brief adds another MAG record's values, plainly (ST5) \param other a MAG record \return this
	 * 	\throws	std::bad_cast if \p other is of another kind
	 */
	ObsSTEREO_MAG_1min &operator+=(const Observation &other) override;

	/*!	\brief divides the summed values \param num the number of records added \return this	*/
	ObsSTEREO_MAG_1min &operator/=(uint num) override;

	/*!	\brief a copy \return the copy, which the caller owns	*/
	[[nodiscard]] ObsSTEREO_MAG_1min *clone() const override;

	/*!	\brief writes the record (the class's binary layout) \param stream the stream, binary \return whether it was written	*/
	bool exportBinary(std::ofstream &stream) const override;

	/*!	\brief reads a record exportBinary() wrote \param stream the stream, binary \param sizeofFloat the file's float
	 * 	size, this program's \return whether the base's record was read (|B| and the position unchecked: ST13)
	 */
	bool importBinary(std::ifstream &stream, uint sizeofFloat) override;

	void dump() const override;		/*!< \brief prints the record to stdout, cout's format left as it was	*/
};

//------------------------------------------------------------------------------------------------------------
//------------------------------------------------------------------------------------------------------------
//
//                          Instruments
//
//------------------------------------------------------------------------------------------------------------
//------------------------------------------------------------------------------------------------------------
//------------------------------------------------------------------------------------------------------------

// parked (kept at the gate): the instrument of UCLA's PLASTIC data
/*
class InstSTEREO_PLASTIC_UCLA : public InstrumentXuBorovsky, public InstrumentVelocity{
public:

	InstSTEREO_PLASTIC_UCLA(const string &directory="", hcSpacecraft *spacecraft=NULL);
	InstSTEREO_PLASTIC_UCLA(const InstSTEREO_PLASTIC_UCLA &other);
	~InstSTEREO_PLASTIC_UCLA();

	InstSTEREO_PLASTIC_UCLA &operator=(const InstSTEREO_PLASTIC_UCLA &other);

	virtual void loadObservationsVirtual(const hcDate &start, const hcDate &end);

	virtual void dump();
};//*/

/*!	\brief STEREO's PLASTIC: its files' names end with their year, lines beginning with # are comments; its sample
 * 	period 60 s
 */
class InstSTEREO_PLASTIC_1min : public InstrumentXuBorovsky, public InstrumentVelocity{
public:

	/*!	\brief the instrument \param dataDirectory its files \param mount its spacecraft, not owned; may be null	*/
	explicit InstSTEREO_PLASTIC_1min(const std::string &dataDirectory="", hcSpacecraft *mount=nullptr);

	/*!	\brief reads a period's records from the files of its years \param start the period's start \param end its end	*/
	void loadObservationsVirtual(const hcDate &start, const hcDate &end) override;

	/*!	\brief a new, empty ObsSTEREO_PLASTIC_1min: what this instrument's compilations are read into \return the record	*/
	[[nodiscard]] std::unique_ptr<Observation> newObservation() const override;

	void dump() const override;		/*!< \brief prints the instrument to stdout	*/
};

/*!	\brief STEREO's MAG: as PLASTIC's; a line without a valid time of day ends the load (ST6, deferred)	*/
class InstSTEREO_MAG_1min : public InstrumentMagnetometer{
public:

	/*!	\brief the instrument \param dataDirectory its files \param mount its spacecraft, not owned; may be null	*/
	explicit InstSTEREO_MAG_1min(const std::string &dataDirectory="", hcSpacecraft *mount=nullptr);

	/*!	\brief reads a period's records from the files of its years \param start the period's start \param end its end	*/
	void loadObservationsVirtual(const hcDate &start, const hcDate &end) override;

	/*!	\brief a new, empty ObsSTEREO_MAG_1min: what this instrument's compilations are read into \return the record	*/
	[[nodiscard]] std::unique_ptr<Observation> newObservation() const override;

	void dump() const override;		/*!< \brief prints the instrument to stdout	*/
};

/*!	\brief parked (kept at the gate): would unpack CAU's PLASTIC archive into yearly files; declared only - its
 * 	definition is commented out in the source, as it needs ObsSTEREO_PLASTIC_CAU, which no longer exists
 * 	\param	sc	"stereoa" or "stereob"
 */
void unpackPlasticFiles(std::string sc);

#endif
