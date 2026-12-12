#ifndef INSTRUMENTSACE_H
#define INSTRUMENTSACE_H

#include "src/instrument.h"
#include "engine/hcTime.h"
#include "engine/math/hcVec.h"

/*!	\file
 * 	\brief ACE's instruments and their records: SWEPAM and SWESWI (solar wind plasma) and MAG (the magnetic field, four
 * 	minutes averaged), read from the mission's text files
 *
 * 	Parked: scene 2 would mount SWESWI and MAG on ACE, but ACE's craft is commented out there; XuBorovskyCompare's
 * 	batch analysis would read them. Each record is one line after a file's "BEGIN DATA", its date the line's fractional
 * 	year, UT. The plasma records turn their velocity into HAE with SPICE (GSE2HAE: the kernels must be loaded). Three
 * 	known bugs are deferred, each explained on two pages in the unit's directory: AC1 (velocity-at-1977.pdf) and AC4,
 * 	AC17 (epoch-and-cut-records.pdf). The plan and report are under refactor/units/src/instrumentsACE/.
 */

//------------------------------------------------------------------------------------------------------------
//------------------------------------------------------------------------------------------------------------
//
//                          Observations
//
//------------------------------------------------------------------------------------------------------------
//------------------------------------------------------------------------------------------------------------
//------------------------------------------------------------------------------------------------------------

/*!	\brief a SWEPAM record: ACE's solar wind protons
 *
 * 	**Line** (fields counted from 0): the date's five fields, the fractional year (5, UT), the fractional day, the ACE
 * 	epoch (7, s), proton density (8, 1/cm^3), temperature (9, K), He4 to proton ratio (10), speed (11, km/s), the
 * 	velocity in GSE, RTN and GSM (12-20, km/s), the craft's position in GSE and GSM (21-26, km). -9999.9 is a missing
 * 	value: 0, or a zero vector if one of its three is missing. The velocity in HAE is the RTN velocity turned at the
 * 	craft's position - at 1977's date (AC1, deferred). Averaging sums with the missing rule (a missing value makes the
 * 	sum missing) and divides every value - the epoch too, which it does not sum (AC4, deferred).
 * 	**Binary:** ObservationXuBorovsky's record, ObservationVelocity's record (each with ObservationSpeed's), the speed,
 * 	epoch and ratio as hcFloats, then the velocities in GSM, GSE and RTN and the positions in GSM and GSE as
 * 	Vec::exportBinary() writes them. Its own values are read unchecked (AC17, deferred).
 */
class ObsACE_SWEPAM_full : public ObservationXuBorovsky, public ObservationVelocity{
public:

	hcFloat speedProt = 0.0;		/*!< \brief proton speed							(m/s)													*/
	hcFloat ACEepoch = 0.0;		/*!< \brief seconds since 1996-01-01_00:00:00 UT	(1)														*/
	hcFloat ratioHE4toProt = 0.0;	/*!< \brief ratio of HE4 to protons					(1)														*/
	Vec3D velProton_GSM;	/*!< \brief proton velocity in GSM					(m/s)													*/
	Vec3D velProton_GSE;	/*!< \brief proton velocity in GSE					(m/s)													*/
	Vec3D velProton_RTN;	/*!< \brief proton velocity in RTN					(m/s)													*/
	Vec3D posGSM;			/*!< \brief spacecraft position in GSM				(m)														*/
	Vec3D posGSE;			/*!< \brief spacecraft position in GSE				(m)														*/

	/*!	\brief a record from a line of a SWEPAM file (SPICE's kernels loaded); an empty line makes a record of nothing,
	 * 	a line of fewer than 27 fields too, reported
	 * 	\param	line	the line
	 */
	explicit ObsACE_SWEPAM_full(const std::string &line="");

	/*!	\brief adds another SWEPAM record's values, for averaging \param other a SWEPAM record \return this
	 * 	\throws	std::bad_cast if \p other is of another kind
	 */
	ObsACE_SWEPAM_full &operator+=(const Observation &other) override;

	/*!	\brief divides the summed values - and the epoch (AC4) \param num the number of records added \return this	*/
	ObsACE_SWEPAM_full &operator/=(uint num) override;

	/*!	\brief a copy \return the copy, which the caller owns	*/
	[[nodiscard]] ObsACE_SWEPAM_full *clone() const override;

	/*!	\brief the craft's position at the record's date (SPICE) \return the position in HAE cartesian (m)	*/
	[[nodiscard]] Vec3D getPos() const;

	/*!	\brief writes the record (the class's binary layout) \param stream the stream, binary \return whether it was written	*/
	bool exportBinary(std::ofstream &stream) const override;

	/*!	\brief reads a record exportBinary() wrote \param stream the stream, binary \param sizeofFloat the file's float
	 * 	size, this program's \return whether the bases' records were read (the own values unchecked: AC17)
	 */
	bool importBinary(std::ifstream &stream, uint sizeofFloat) override;

	void dump() const override;		/*!< \brief prints the record to stdout, cout's format left as it was	*/
};

/*!	\brief a SWESWI record: SWEPAM's protons, gaps filled by SWICS
 *
 * 	**Line:** SWEPAM's 27 fields, then the number of 64-s SWEPAM samples used (27), whether SWICS filled a SWEPAM gap
 * 	(28) and SWICS's quality flag (29). Averaging as SWEPAM's; the counts are summed and the flags ored.
 * 	**Binary:** SWEPAM's layout, then the count as an int and the two flags as bools.
 */
class ObsACE_SWESWI : public ObservationXuBorovsky, public ObservationVelocity{
public:

	hcFloat speedProt = 0.0;		/*!< \brief proton speed							(m/s)													*/
	hcFloat ACEepoch = 0.0;		/*!< \brief seconds since 1996-01-01_00:00:00 UT	(1)														*/
	hcFloat ratioHE4toProt = 0.0;	/*!< \brief ratio of HE4 to protons					(1)														*/
	Vec3D velProton_GSM;	/*!< \brief proton velocity in GSM					(m/s)													*/
	Vec3D velProton_GSE;	/*!< \brief proton velocity in GSE					(m/s)													*/
	Vec3D velProton_RTN;	/*!< \brief proton velocity in RTN					(m/s)													*/
	Vec3D posGSM;			/*!< \brief spacecraft position in GSM				(m)														*/
	Vec3D posGSE;			/*!< \brief spacecraft position in GSE				(m)														*/

	int n64 = 0;				/*!< \brief number of swepam64 samples used																	*/
	bool swicsflag = false;			/*!< \brief SWICS filled WEPAM data gap																		*/
	bool qualflag = false;			/*!< \brief SWICS quality flag																				*/

	/*!	\brief a record from a line of a SWESWI file (SPICE's kernels loaded); an empty line makes a record of nothing,
	 * 	a line of fewer than 30 fields too, reported
	 * 	\param	line	the line
	 */
	explicit ObsACE_SWESWI(const std::string &line="");

	/*!	\brief adds another SWESWI record's values, for averaging \param other a SWESWI record \return this
	 * 	\throws	std::bad_cast if \p other is of another kind
	 */
	ObsACE_SWESWI &operator+=(const Observation &other) override;

	/*!	\brief divides the summed values - and the epoch (AC4) \param num the number of records added \return this	*/
	ObsACE_SWESWI &operator/=(uint num) override;

	/*!	\brief a copy \return the copy, which the caller owns	*/
	[[nodiscard]] ObsACE_SWESWI *clone() const override;

	/*!	\brief the craft's position at the record's date (SPICE) \return the position in HAE cartesian (m)	*/
	[[nodiscard]] Vec3D getPos() const;

	/*!	\brief writes the record (the class's binary layout) \param stream the stream, binary \return whether it was written	*/
	bool exportBinary(std::ofstream &stream) const override;

	/*!	\brief reads a record exportBinary() wrote \param stream the stream, binary \param sizeofFloat the file's float
	 * 	size, this program's \return whether the bases' records were read (the own values unchecked: AC17)
	 */
	bool importBinary(std::ifstream &stream, uint sizeofFloat) override;

	void dump() const override;		/*!< \brief prints the record to stdout, cout's format left as it was	*/

	/*!	\brief the record as a tab-separated line: date, epoch, speed, ratio, the velocities, the positions in GSE, GSM,
	 * 	HAE and HGC (SPICE) \return the line
	 */
	[[nodiscard]] std::string toString() const override;
};

/*!	\brief a MAG record: the magnetic field, four minutes averaged
 *
 * 	**Line:** the date's five fields, the fractional year (5, UT), three more, the field in RTN (9-11, nT); -999.9 is a
 * 	missing value, the field then zero. The field is turned into HAE at the craft's position. Binary layout and
 * 	averaging: ObservationMagnetometer's.
 */
class ObsACE_MAG_4min : public ObservationMagnetometer {
public:

	/*!	\brief a record from a line of a MAG file; an empty line makes a record of nothing, a line of fewer than 12
	 * 	fields too, reported
	 * 	\param	line		the line
	 * 	\param	posSC_HAE	the craft's position at the line's date, HAE cartesian (m): the RTN frame's
	 */
	explicit ObsACE_MAG_4min(const std::string &line="", const Vec3D &posSC_HAE=Vec3D(0.0,0.0,0.0));

	/*!	\brief adds another magnetometer record's field \param other a magnetometer record \return this
	 * 	\throws	std::bad_cast if \p other is of another kind
	 */
	ObsACE_MAG_4min &operator+=(const Observation &other) override;

	/*!	\brief divides the summed field \param num the number of records added \return this	*/
	ObsACE_MAG_4min &operator/=(uint num) override;

	/*!	\brief a copy \return the copy, which the caller owns	*/
	[[nodiscard]] ObsACE_MAG_4min *clone() const override;

	/*!	\brief writes the record \param stream the stream, binary \return whether it was written	*/
	bool exportBinary(std::ofstream &stream) const override;

	/*!	\brief reads a record \param stream the stream, binary \param sizeofFloat the file's float size
	 * 	\return	whether the whole record was read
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

/*!	\brief ACE's SWEPAM: its files' names end with their year; its sample period is 0 (a TODO: the getters then take
 * 	six hours); it places itself by its records
 */
class InstACE_SWEPAM_full : public InstrumentXuBorovsky, public InstrumentVelocity{
public:

	/*!	\brief the instrument \param dataDirectory its files \param mount its spacecraft, not owned; may be null	*/
	explicit InstACE_SWEPAM_full(const std::string &dataDirectory="", hcSpacecraft *mount=nullptr);

	/*!	\brief where the craft is: the position its record at the date gives
	 * 	\param	date	when
	 * 	\return	the position in HAE cartesian (m); the origin if there is no record within one and a half periods
	 */
	[[nodiscard]] Vec3D getPos(const hcDate &date) const override;

	/*!	\brief reads a period's records from the files of its years \param start the period's start \param end its end	*/
	void loadObservationsVirtual(const hcDate &start, const hcDate &end) override;

	/*!	\brief a new, empty ObsACE_SWEPAM_full: what this instrument's compilations are read into \return the record	*/
	[[nodiscard]] std::unique_ptr<Observation> newObservation() const override;

	void dump() const override;		/*!< \brief prints the instrument to stdout	*/
};

/*!	\brief ACE's SWESWI: as SWEPAM's, its sample period 720 s	*/
class InstACE_SWESWI : public InstrumentXuBorovsky, public InstrumentVelocity{
public:

	/*!	\brief the instrument \param dataDirectory its files \param mount its spacecraft, not owned; may be null	*/
	explicit InstACE_SWESWI(const std::string &dataDirectory="", hcSpacecraft *mount=nullptr);

	/*!	\brief where the craft is: the position its record at the date gives
	 * 	\param	date	when
	 * 	\return	the position in HAE cartesian (m); the origin if there is no record within one and a half periods
	 */
	[[nodiscard]] Vec3D getPos(const hcDate &date) const override;

	/*!	\brief reads a period's records from the files of its years \param start the period's start \param end its end	*/
	void loadObservationsVirtual(const hcDate &start, const hcDate &end) override;

	/*!	\brief a new, empty ObsACE_SWESWI: what this instrument's compilations are read into \return the record	*/
	[[nodiscard]] std::unique_ptr<Observation> newObservation() const override;

	void dump() const override;		/*!< \brief prints the instrument to stdout	*/
};

/*!	\brief ACE's magnetometer, four-minute averages: its files' names end with their year; its sample period 240 s; the
 * 	records' fields turned at the craft's position from its mount
 */
class InstACE_MAG_4min : public InstrumentMagnetometer{
public:

	/*!	\brief the instrument \param dataDirectory its files \param mount its spacecraft, not owned; may be null	*/
	explicit InstACE_MAG_4min(const std::string &dataDirectory="", hcSpacecraft *mount=nullptr);

	/*!	\brief reads a period's records from the files of its years \param start the period's start \param end its end	*/
	void loadObservationsVirtual(const hcDate &start, const hcDate &end) override;

	/*!	\brief a new, empty ObsACE_MAG_4min: what this instrument's compilations are read into \return the record	*/
	[[nodiscard]] std::unique_ptr<Observation> newObservation() const override;

	void dump() const override;		/*!< \brief prints the instrument to stdout	*/
};

#endif
