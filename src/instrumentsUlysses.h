#ifndef INSTRUMENTSULYSSES_H
#define INSTRUMENTSULYSSES_H

#include "src/instrument.h"
#include "engine/hcTime.h"
#include "engine/math/hcVec.h"

/*!	\file
 * 	\brief Ulysses' instruments and their records: SWICS (ion composition), SWOOPS (solar wind plasma) and VHM/FGM
 * 	(magnetic field), read from the mission's text files
 *
 * 	Scene 2 mounts the three on Ulysses and asks SWICS's speed every frame (interpMagField); their data directories
 * 	are not in the repository, so they hold no records there. Each record is one line of its instrument's files, the
 * 	times UT; vectors are turned into HAE at the craft's position from its trajectory. The records keep their own
 * 	fields in an Instrument's compilations, after their bases' (each class says what it appends). unpackSWOOPS()
 * 	made SWOOPS's yearly files from the mission's archive: parked. The plan and report are under
 * 	refactor/units/src/instrumentsUlysses/.
 */

//------------------------------------------------------------------------------------------------------------
//------------------------------------------------------------------------------------------------------------
//------------------------------------------------------------------------------------------------------------
//
//                          Observations
//
//------------------------------------------------------------------------------------------------------------
//------------------------------------------------------------------------------------------------------------
//------------------------------------------------------------------------------------------------------------

/*!	\brief a SWICS record: the densities, speeds and temperatures of eight ions
 *
 * 	**Line:** a blank, the date - year (four digits), day of year (from 1), hour, minute, second, UT - then for alpha,
 * 	C6+, O6+, Ne8+, Mg10+, Si9+, Si10+ and Fe11+ each a density, a speed (km/s) and a temperature (K). The densities
 * 	are kept as the file gives them, alpha's divided by 10^6 - their units are not verified (the plan: no data file
 * 	here). The record's speed is the alpha particles' (a TODO: it stands for the wind's). Averaging sums every value.
 * 	**Binary:** ObservationSpeed's record, then the 24 values as hcFloats in the line's order.
 */
class ObsULYSSES_SWICS : public ObservationSpeed{
public:

	hcFloat densAlpha = 0.0;	/*!< \brief alpha density, the file's divided by 10^6								*/
	hcFloat densC6 = 0.0;		/*!< \brief C6+ density, as the file gives it										*/
	hcFloat densO6 = 0.0;		/*!< \brief O6+ density, as the file gives it										*/
	hcFloat densNE8 = 0.0;	/*!< \brief Ne8+ density, as the file gives it										*/
	hcFloat densMG10 = 0.0;	/*!< \brief Mg10+ density, as the file gives it										*/
	hcFloat densSI9 = 0.0;	/*!< \brief Si9+ density, as the file gives it										*/
	hcFloat densSI10 = 0.0;	/*!< \brief Si10+ density, as the file gives it										*/
	hcFloat densFE11 = 0.0;	/*!< \brief Fe11+ density, as the file gives it										*/

	hcFloat velAlpha = 0.0;	/*!< \brief alpha speed									(m/s)		*/
	hcFloat velC6 = 0.0;		/*!< \brief C6+ speed									(m/s)		*/
	hcFloat velO6 = 0.0;		/*!< \brief O6+ speed									(m/s)		*/
	hcFloat velNE8 = 0.0;		/*!< \brief Ne8+ speed									(m/s)		*/
	hcFloat velMG10 = 0.0;	/*!< \brief Mg10+ speed									(m/s)		*/
	hcFloat velSI9 = 0.0;		/*!< \brief Si9+ speed									(m/s)		*/
	hcFloat velSI10 = 0.0;	/*!< \brief Si10+ speed									(m/s)		*/
	hcFloat velFE11 = 0.0;	/*!< \brief Fe11+ speed									(m/s)		*/

	hcFloat tempAlpha = 0.0;	/*!< \brief alpha temperature							(K)			*/
	hcFloat tempC6 = 0.0;		/*!< \brief C6+ temperature								(K)			*/
	hcFloat tempO6 = 0.0;		/*!< \brief O6+ temperature								(K)			*/
	hcFloat tempNE8 = 0.0;	/*!< \brief Ne8+ temperature							(K)			*/
	hcFloat tempMG10 = 0.0;	/*!< \brief Mg10+ temperature							(K)			*/
	hcFloat tempSI9 = 0.0;	/*!< \brief Si9+ temperature							(K)			*/
	hcFloat tempSI10 = 0.0;	/*!< \brief Si10+ temperature							(K)			*/
	hcFloat tempFE11 = 0.0;	/*!< \brief Fe11+ temperature							(K)			*/

	/*!	\brief a record from a line of a SWICS file; an empty line makes a record of nothing, a line of fewer fields
	 * 	too, reported
	 * 	\param	line	the line
	 */
	explicit ObsULYSSES_SWICS(const std::string &line="");

	/*!	\brief adds another SWICS record's values, for averaging \param other a SWICS record \return this
	 * 	\throws	std::bad_cast if \p other is of another kind
	 */
	ObsULYSSES_SWICS &operator+=(const Observation &other) override;

	/*!	\brief divides the summed values \param records the number of records added \return this	*/
	ObsULYSSES_SWICS &operator/=(uint records) override;

	/*!	\brief a copy \return the copy, which the caller owns	*/
	[[nodiscard]] ObsULYSSES_SWICS *clone() const override;

	/*!	\brief writes the record (the class's binary layout) \param stream the stream, binary \return whether it was written	*/
	bool exportBinary(std::ofstream &stream) const override;

	/*!	\brief reads a record exportBinary() wrote \param stream the stream, binary \param sizeofFloat the file's float
	 * 	size, this program's \return whether the whole record was read
	 */
	bool importBinary(std::ifstream &stream, uint sizeofFloat) override;

	/*!	\brief the record as its file's line, which a record reads back \return the line	*/
	[[nodiscard]] std::string toString() const override;

	void dump() const override;		/*!< \brief prints the record to stdout	*/
};

/*!	\brief a SWOOPS record: the solar wind's protons and alphas
 *
 * 	**Line:** a blank, the date - year (two digits), day of year (from 1), hour, minute, second, UT - the distance (AU),
 * 	heliographic latitude and longitude (deg), proton and alpha density (1/cm^3), two proton temperatures (K), the
 * 	velocity in RTN (km/s) and a quality condition. The record keeps the line's position and velocity as they are, in
 * 	SI; its velocity in HAE is turned at the craft's position, when one is given - the loader gives the trajectory's -
 * 	and zero otherwise. Its speed is the RTN velocity's length. Averaging sums the values and ands the conditions.
 * 	**Binary:** ObservationVelocity's record, then the HAE position, the heliographic position and the RTN velocity as
 * 	Vec::exportBinary() writes them, the two densities and temperatures as hcFloats, and the condition as a byte.
 */
class ObsULYSSES_SWOOPS : public ObservationVelocity{
public:

	Vec3D pos_HAE;				/*!< \brief the craft's position given at construction, HAE cartesian; zero if none	(m)		*/
	Vec3D posHG;				/*!< \brief the line's position: distance (m), heliographic latitude and longitude (rad)	*/
	Vec3D velRTN;				/*!< \brief the line's velocity: radial, tangential, normal							(m/s)	*/
	hcFloat densProt = 0.0;		/*!< \brief proton density															(1/m^3)	*/
	hcFloat densAlpha = 0.0;	/*!< \brief alpha density															(1/m^3)	*/
	hcFloat tempLarge = 0.0;	/*!< \brief the line's larger proton temperature									(K)		*/
	hcFloat tempSmall = 0.0;	/*!< \brief its smaller proton temperature											(K)		*/
	bool condition = false;		/*!< \brief the line's quality condition: not 0											*/

	/*!	\brief a record from a line of a SWOOPS file; an empty line makes a record of nothing, a line of fewer fields
	 * 	too, reported
	 * 	\param	line		the line
	 * 	\param	posSC_HAE	the craft's position at the line's date, HAE cartesian (m): the RTN frame's; zero for none
	 */
	explicit ObsULYSSES_SWOOPS(const std::string &line="", const Vec3D &posSC_HAE=Vec3D(0.0,0.0,0.0));

	/*!	\brief adds another SWOOPS record's values, for averaging \param other a SWOOPS record \return this
	 * 	\throws	std::bad_cast if \p other is of another kind
	 */
	ObsULYSSES_SWOOPS &operator+=(const Observation &other) override;

	/*!	\brief divides the summed values \param records the number of records added \return this	*/
	ObsULYSSES_SWOOPS &operator/=(uint records) override;

	/*!	\brief a copy \return the copy, which the caller owns	*/
	[[nodiscard]] ObsULYSSES_SWOOPS *clone() const override;

	/*!	\brief writes the record (the class's binary layout) \param stream the stream, binary \return whether it was written	*/
	bool exportBinary(std::ofstream &stream) const override;

	/*!	\brief reads a record exportBinary() wrote \param stream the stream, binary \param sizeofFloat the file's float
	 * 	size, this program's \return whether the whole record was read
	 */
	bool importBinary(std::ifstream &stream, uint sizeofFloat) override;

	/*!	\brief the craft's position given at construction \return pos_HAE (m, HAE)	*/
	[[nodiscard]] Vec3D getPos() const;

	/*!	\brief the record as its file's line, which a record reads back \return the line	*/
	[[nodiscard]] std::string toString() const override;

	void dump() const override;		/*!< \brief prints the record to stdout	*/
};

/*!	\brief a VHM/FGM record: the magnetic field, averaged over the vectors measured
 *
 * 	**Line:** after a blank if there is one, the year (two digits), the day of year (from 1) and the hour, fractional,
 * 	UT, then the field in RTN (nT), its mean magnitude (nT) and the number of vectors averaged. The field is turned into
 * 	HAE at the craft's position. Averaging averages the magnitude and sums the counts.
 * 	**Binary:** ObservationMagnetometer's record, then the magnitude as an hcFloat and the count as a uint.
 */
class ObsULYSSES_VHMFGM : public ObservationMagnetometer {
public:

	hcFloat mag = 0.0;		/*!< \brief mean magnitude of the vectors behind B, as the file gives it			(nT)	*/
	uint num = 0;			/*!< \brief the number of full-resolution vectors behind B								*/

	/*!	\brief a record from a line of a VHM/FGM file; an empty line makes a record of nothing, a line of fewer
	 * 	fields too, reported
	 * 	\param	line		the line
	 * 	\param	posSC_HAE	the craft's position at the line's date, HAE cartesian (m): the RTN frame's
	 */
	explicit ObsULYSSES_VHMFGM(const std::string &line="", const Vec3D &posSC_HAE=Vec3D(0.0,0.0,0.0));

	/*!	\brief adds another VHM/FGM record's field, magnitude and count \param other a VHM/FGM record \return this
	 * 	\throws	std::bad_cast if \p other is of another kind
	 */
	ObsULYSSES_VHMFGM &operator+=(const Observation &other) override;

	/*!	\brief divides the summed field and magnitude; the count stays the total \param records the number of records added
	 * 	\return	this
	 */
	ObsULYSSES_VHMFGM &operator/=(uint records) override;

	/*!	\brief a copy \return the copy, which the caller owns	*/
	[[nodiscard]] ObsULYSSES_VHMFGM *clone() const override;

	/*!	\brief writes the record (the class's binary layout) \param stream the stream, binary \return whether it was written	*/
	bool exportBinary(std::ofstream &stream) const override;

	/*!	\brief reads a record exportBinary() wrote \param stream the stream, binary \param sizeofFloat the file's float
	 * 	size, this program's \return whether the whole record was read
	 */
	bool importBinary(std::ifstream &stream, uint sizeofFloat) override;

	void dump() const override;		/*!< \brief prints the record to stdout	*/
};

//------------------------------------------------------------------------------------------------------------
//------------------------------------------------------------------------------------------------------------
//------------------------------------------------------------------------------------------------------------
//
//                          Instruments
//
//------------------------------------------------------------------------------------------------------------
//------------------------------------------------------------------------------------------------------------
//------------------------------------------------------------------------------------------------------------

/*!	\brief Ulysses' SWICS: its files are named ...YY.dat, the year in two digits
 *
 * 	Its sample period is 0, so the getters take a record up to six hours old (a TODO, the plan). Its speed is the
 * 	alpha particles' (see ObsULYSSES_SWICS).
 */
class InstULYSSES_SWICS : public InstrumentSpeed{
public:

	/*!	\brief the instrument \param dataDirectory its files \param mount its spacecraft, not owned; may be null	*/
	explicit InstULYSSES_SWICS(const std::string &dataDirectory="", hcSpacecraft *mount=nullptr);

	/*!	\brief reads a period's records from the files of its years \param start the period's start \param end its end	*/
	void loadObservationsVirtual(const hcDate &start, const hcDate &end) override;

	/*!	\brief a new, empty ObsULYSSES_SWICS: what this instrument's compilations are read into \return the record	*/
	[[nodiscard]] std::unique_ptr<Observation> newObservation() const override;

	void dump() const override;		/*!< \brief prints the instrument to stdout	*/
};

/*!	\brief Ulysses' SWOOPS: its files are named by their year in four digits, as unpackSWOOPS() writes them
 *
 * 	The records' velocities are turned into HAE at the craft's position from its trajectory. Its sample period is 0,
 * 	as SWICS's.
 */
class InstULYSSES_SWOOPS : public InstrumentVelocity{
public:

	/*!	\brief the instrument \param dataDirectory its files \param mount its spacecraft, not owned; may be null	*/
	explicit InstULYSSES_SWOOPS(const std::string &dataDirectory="", hcSpacecraft *mount=nullptr);

	/*!	\brief reads a period's records from the files of its years \param start the period's start \param end its end	*/
	void loadObservationsVirtual(const hcDate &start, const hcDate &end) override;

	/*!	\brief a new, empty ObsULYSSES_SWOOPS: what this instrument's compilations are read into \return the record	*/
	[[nodiscard]] std::unique_ptr<Observation> newObservation() const override;

	void dump() const override;		/*!< \brief prints the instrument to stdout	*/
};

/*!	\brief Ulysses' magnetometers, VHM and FGM: their files are named ...YY.dat, the year in two digits
 *
 * 	The records' fields are turned into HAE at the craft's position from its trajectory. Its sample period is 0.
 */
class InstULYSSES_VHMFGM : public InstrumentMagnetometer{
public:

	/*!	\brief the instrument \param dataDirectory its files \param mount its spacecraft, not owned; may be null	*/
	explicit InstULYSSES_VHMFGM(const std::string &dataDirectory="", hcSpacecraft *mount=nullptr);

	/*!	\brief reads a period's records from the files of its years \param start the period's start \param end its end	*/
	void loadObservationsVirtual(const hcDate &start, const hcDate &end) override;

	/*!	\brief a new, empty ObsULYSSES_VHMFGM: what this instrument's compilations are read into \return the record	*/
	[[nodiscard]] std::unique_ptr<Observation> newObservation() const override;

	void dump() const override;		/*!< \brief prints the instrument to stdout	*/
};

/*!	\brief makes SWOOPS's yearly files from the mission's archive: unzips every bamionYY.zip (without a shell), reads
 * 	the daily files uYYDDDbam.dat and writes each year's records, in date order, to \<outDir\>/\<year\>
 *
 * 	Parked: nothing calls it. A line that is no record is skipped.
 * 	\param	packedDir	the archive; the daily files are unzipped into it
 * 	\param	outDir		where the yearly files go
 * 	\return	whether every archive was unzipped and every file written; each failure reported
 */
bool unpackSWOOPS(const std::string &packedDir="../data/instruments/ulysses/swoops_ion/packed",
				  const std::string &outDir="../data/instruments/ulysses/swoops_ion");

#endif
