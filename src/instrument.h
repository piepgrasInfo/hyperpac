#ifndef INSTRUMENT_H
#define INSTRUMENT_H

#include "engine/hcSortedList.h"
#include "engine/hcCamera.h"

#include "src/grids.h"
#include "engine/hcConstants.h"
#include "engine/hcImage.h"
#include "engine/hcImageFITS.h"
#include "engine/hcProjection.h"
#include "engine/hcTime.h"
#include "engine/hcTools.h"
#include "engine/math/hcVec.h"
#include "src/enum.h"

#include <algorithm>
#include <cmath>
#include <compare>
#include <memory>
#include <string>
#include <type_traits>
#include <vector>

class hcSpacecraft;

/*!	\file
 * 	\brief a spacecraft's instruments and their observations: in-situ magnetic field, solar wind speed, velocity,
 * 	proton density and temperature, and the coronagraph images of an Imager
 *
 * 	An Instrument holds its observations sorted by date, finds the one at a date, averages them into longer samples
 * 	and keeps them in binary compilations next to its data, which the second load reads instead of the data. The
 * 	missions' instruments and their records derive from these: src/instrumentsACE, -STEREO and -Ulysses. Scene 2
 * 	makes Ulysses' three and asks for the solar wind's speed every frame. Imager, its drawing and the download tools
 * 	are parked: nothing calls them. The plan and report are under refactor/units/src/instrument/.
 *
 * 	Units: SI throughout - T, m/s, 1/m^3, K, s; vectors in heliocentric Aries ecliptic (HAE) cartesian coordinates.
 */

/*!	\brief one record of an instrument: when, and which instrument
 *
 * 	A polymorphic value: the kinds below add what they measure, the missions' records (src/instrumentsACE etc.) what
 * 	their files give, and a list of observations holds them by pointer to this base - clone() copies one of its kind.
 * 	Observations compare by date alone. For averaging, a measured value of zero means "missing": the sum of a
 * 	missing and a present value is missing (operator+=), and the sum is divided by the number of records added
 * 	(operator/=).
 *
 * 	**Binary layout** (exportBinary(), each record of an Instrument's compilation): the date as
 * 	hcDate::exportBinary() writes it, then the instrument as an int; the kinds below append their values.
 */
class Observation{
public:

	hcDate date;							/*!< \brief time of measurement																*/
	instrumentID instrument	= INST_NONE;	/*!< \brief instrument identifier															*/

	/*!	\brief a record of an instrument at a date
	 * 	\param	when	the date; 1977-01-01 12:00 TT if not given
	 * 	\param	which	the instrument
	 */
	explicit Observation(const hcDate &when=hcDate(1977,0,0,12,0,0), instrumentID which=INST_NONE);
	Observation(const Observation &other) = default;				/*!< \brief a copy \param other the record				*/
	Observation &operator=(const Observation &other) = default;		/*!< \brief a copy \param other the record \return this	*/
	virtual ~Observation() = default;								/*!< \brief a base of every kind of record				*/

	/*!	\brief whether two records are of the same date \param other the other \return whether	*/
	bool operator==(const Observation &other) const;
	/*!	\brief orders records by date \param other the other \return the order of the dates		*/
	std::strong_ordering operator<=>(const Observation &other) const;

	/*!	\brief adds another record of the same kind, for averaging; the base has nothing to add
	 * 	\param	other	the record
	 * 	\return	this
	 */
	virtual Observation &operator+=([[maybe_unused]] const Observation &other){return *this;};

	/*!	\brief divides the summed values by the number of records added, for averaging; the base has none
	 * 	\param	num		the number of records
	 * 	\return	this
	 */
	virtual Observation &operator/=([[maybe_unused]]uint num){return *this;};

	/*!	\brief a copy of its kind \return the copy, which the caller owns	*/
	[[nodiscard]] virtual Observation *clone() const;

	/*!	\brief the date and the instrument's name, tab-separated \return the line	*/
	[[nodiscard]] virtual std::string toString() const;

	/*!	\brief writes the record (the class's binary layout)
	 * 	\param	stream	the stream, binary
	 * 	\return	whether the date was written
	 */
	virtual bool exportBinary(std::ofstream &stream) const;

	/*!	\brief reads a record exportBinary() wrote
	 * 	\param	stream		the stream, binary
	 * 	\param	sizeofFloat	the size of the file's floats; the kinds with floats read only this program's
	 * 	\return	whether the whole record was read
	 */
	virtual bool importBinary(std::ifstream &stream, uint sizeofFloat);

	/*!	\brief prints the record to stdout, cout's format left as it was	*/
	virtual void dump() const;
};

/*!	\brief a magnetometer's record: the magnetic field
 *
 * 	A virtual base of the missions' magnetometer records. Binary layout: Observation's, then B as Vec::exportBinary()
 * 	writes it.
 *
 * 	alignas(16), as ObservationSpeed: a base is placed by its fields' alignment, its type needs 16 (IN12, IN15).
 */
class alignas(16) ObservationMagnetometer : public virtual Observation{
public:

	Vec3D B;					/*!< \brief magnetic flux in HAE cartesian coordinates											(T)		*/

	/*!	\brief a record without a field
	 * 	\param	when	the date
	 * 	\param	which	the instrument
	 */
	explicit ObservationMagnetometer(const hcDate &when=hcDate(1977,0,0,12,0,0), instrumentID which=INST_NONE);

	/*!	\brief adds another magnetometer's field (missing if either is) \param other a magnetometer record \return this
	 * 	\throws	std::bad_cast if \p other is of another kind
	 */
	ObservationMagnetometer &operator+=(const Observation &other) override;

	/*!	\brief a copy of its kind \return the copy, which the caller owns	*/
	[[nodiscard]] ObservationMagnetometer *clone() const override;

	/*!	\brief divides the summed field \param num the number of records added \return this	*/
	ObservationMagnetometer &operator/=(uint num) override;

	/*!	\brief magnetic flux in HAE cartesian coordinates \return B (T)	*/
	[[nodiscard]] virtual Vec3D getB() const;

	/*!	\brief writes the record \param stream the stream, binary \return whether the date and the field were written	*/
	bool exportBinary(std::ofstream &stream) const override;

	/*!	\brief reads a record \param stream the stream, binary \param sizeofFloat the file's float size
	 * 	\return	whether the whole record was read
	 */
	bool importBinary(std::ifstream &stream, uint sizeofFloat) override;

	void dump() const override;		/*!< \brief prints the record to stdout, cout's format left as it was	*/
};

/*!	\brief a plasma instrument's record: the solar wind's speed
 *
 * 	A virtual base of the density and velocity records below - the missions' plasma records are both, a diamond on
 * 	this class. Binary layout: Observation's, then the speed as an hcFloat.
 *
 * 	alignas(16): as a virtual base the ABI places it by its own fields' alignment (8), its type needs 16 - hcDate's
 * 	int128 in Observation (IN12, refactor/BUGS.md).
 */
class alignas(16) ObservationSpeed : public virtual Observation{
public:

	hcFloat speed	= 0.0;		/*!< \brief the solar wind's (proton) speed											(m/s)	*/

	/*!	\brief a record without a speed
	 * 	\param	when	the date
	 * 	\param	which	the instrument
	 */
	explicit ObservationSpeed(const hcDate &when=hcDate(1977,0,0,12,0,0), instrumentID which=INST_NONE);
	/*!	\brief a copy; copies only: a move would run twice through the diamond below \param other the record	*/
	ObservationSpeed(const ObservationSpeed &other) = default;
	/*!	\brief a copy, as above \param other the record \return this	*/
	ObservationSpeed &operator=(const ObservationSpeed &other) = default;

	/*!	\brief adds another record's speed (missing if either is) \param other a speed record \return this
	 * 	\throws	std::bad_cast if \p other is of another kind
	 */
	ObservationSpeed &operator+=(const Observation &other) override;

	/*!	\brief divides the summed speed \param num the number of records added \return this	*/
	ObservationSpeed &operator/=(uint num) override;

	/*!	\brief a copy of its kind \return the copy, which the caller owns	*/
	[[nodiscard]] ObservationSpeed *clone() const override;

	/*!	\brief the solar wind's speed \return the speed (m/s)	*/
	[[nodiscard]] virtual hcFloat getSpeed() const;

	/*!	\brief writes the record \param stream the stream, binary \return whether the date was written	*/
	bool exportBinary(std::ofstream &stream) const override;

	/*!	\brief reads a record \param stream the stream, binary \param sizeofFloat the file's float size, this program's
	 * 	\return	whether the whole record was read; false, reported, for floats of another size
	 */
	bool importBinary(std::ifstream &stream, uint sizeofFloat) override;

	void dump() const override;		/*!< \brief prints the record to stdout, cout's format left as it was	*/
};

/*!	\brief a plasma record with what Xu and Borovsky's solar wind classification needs: proton density and temperature
 *
 * 	Binary layout: ObservationSpeed's, then the density and the temperature as hcFloats.
 *
 * 	alignas(16), as ObservationSpeed: a base is placed by its fields' alignment, its type needs 16 (IN12, IN15).
 */
class alignas(16) ObservationXuBorovsky : public virtual ObservationSpeed{
public:

	hcFloat densProton	= 0.0;		/*!< \brief proton number density															(1/m^3)	*/
	hcFloat tempProton	= 0.0;		/*!< \brief proton temperature																(K)		*/

	/*!	\brief a record without values
	 * 	\param	when	the date
	 * 	\param	which	the instrument
	 */
	explicit ObservationXuBorovsky(const hcDate &when=hcDate(1977,0,0,12,0,0), instrumentID which=INST_NONE);

	/*!	\brief adds another record's values (each missing if either is) \param other a record of this kind \return this
	 * 	\throws	std::bad_cast if \p other is of another kind
	 */
	ObservationXuBorovsky &operator+=(const Observation &other) override;

	/*!	\brief divides the summed values \param num the number of records added \return this	*/
	ObservationXuBorovsky &operator/=(uint num) override;

	/*!	\brief a copy of its kind \return the copy, which the caller owns	*/
	[[nodiscard]] ObservationXuBorovsky *clone() const override;

	/*!	\brief proton number density \return the density (1/m^3)	*/
	[[nodiscard]] virtual hcFloat getDensity() const;

	/*!	\brief proton temperature \return the temperature (K)	*/
	[[nodiscard]] virtual hcFloat getTemperature() const;

	/*!	\brief writes the record \param stream the stream, binary \return whether the date was written	*/
	bool exportBinary(std::ofstream &stream) const override;

	/*!	\brief reads a record \param stream the stream, binary \param sizeofFloat the file's float size, this program's
	 * 	\return	whether the whole record was read; false, reported, for floats of another size
	 */
	bool importBinary(std::ifstream &stream, uint sizeofFloat) override;

	void dump() const override;		/*!< \brief prints the record to stdout, cout's format left as it was	*/
};

/*!	\brief a plasma record with the solar wind's velocity; its speed is the velocity's length
 *
 * 	Binary layout: ObservationSpeed's, then the velocity as Vec::exportBinary() writes it.
 *
 * 	alignas(16), as ObservationSpeed: as the second base of ACE's and STEREO's plasma records it was placed by its
 * 	fields' alignment (8) at offset 24, its type needs 16 - hcDate's int128 in Observation (IN15, as IN12).
 */
class alignas(16) ObservationVelocity : public virtual ObservationSpeed{
public:

	Vec3D velocity;		/*!< \brief the solar wind's velocity in HAE cartesian coordinates					(m/s)	*/

	/*!	\brief a record without a velocity
	 * 	\param	when	the date
	 * 	\param	which	the instrument
	 */
	explicit ObservationVelocity(const hcDate &when=hcDate(1977,0,0,12,0,0), instrumentID which=INST_NONE);

	/*!	\brief adds another record's velocity and speed (each missing if either is) \param other a velocity record
	 * 	\return	this
	 * 	\throws	std::bad_cast if \p other is of another kind
	 */
	ObservationVelocity &operator+=(const Observation &other) override;

	/*!	\brief divides the summed values \param num the number of records added \return this	*/
	ObservationVelocity &operator/=(uint num) override;

	/*!	\brief a copy of its kind \return the copy, which the caller owns	*/
	[[nodiscard]] ObservationVelocity *clone() const override;

	/*!	\brief the solar wind's velocity in HAE cartesian coordinates \return the velocity (m/s)	*/
	[[nodiscard]] virtual Vec3D getVelocity() const;

	/*!	\brief the velocity's length, not the speed member \return the speed (m/s)	*/
	[[nodiscard]] hcFloat getSpeed() const override;

	/*!	\brief writes the record \param stream the stream, binary \return whether the date and the velocity were written	*/
	bool exportBinary(std::ofstream &stream) const override;

	/*!	\brief reads a record \param stream the stream, binary \param sizeofFloat the file's float size, this program's
	 * 	\return	whether the whole record was read; false, reported, for floats of another size
	 */
	bool importBinary(std::ifstream &stream, uint sizeofFloat) override;

	void dump() const override;		/*!< \brief prints the record to stdout, cout's format left as it was	*/
};

/*!	\brief an imager's record: the image file taken at the date
 *
 * 	A line of an Imager's config: the date as hcDate::toString() writes it, the file and the instrument's name,
 * 	tab-separated (toString()). Images are not averaged and have no binary record of their own.
 */
class ObservationImage : public Observation{
public:

	std::string filename;		/*!< \brief the image, a FITS file															*/

	/*!	\brief an image's record
	 * 	\param	when	when it was taken
	 * 	\param	which	the imager
	 * 	\param	file	the image
	 */
	explicit ObservationImage(const hcDate &when=hcDate(1977,0,0,12,0,0), instrumentID which=INST_NONE, std::string file="");

	/*!	\brief an image's record from a config line (toString()'s form); a line of fewer than three fields is
	 * 	reported and leaves the record without a file
	 * 	\param	line	the line
	 */
	explicit ObservationImage(const std::string &line);

	/*!	\brief images are not averaged \param other ignored \return this	*/
	ObservationImage &operator+=([[maybe_unused]] const Observation &other) override{return *this;};

	/*!	\brief images are not averaged \param num ignored \return this	*/
	ObservationImage &operator/=([[maybe_unused]]uint num) override{return *this;};

	/*!	\brief a copy, the file's name with it \return the copy, which the caller owns	*/
	[[nodiscard]] ObservationImage *clone() const override;

	/*!	\brief the config line: date, file, instrument, tab-separated \return the line	*/
	[[nodiscard]] std::string toString() const override;

	void dump() const override;		/*!< \brief prints the record to stdout	*/
};

/*!	\brief an instrument on a spacecraft and its observations, sorted by date
 *
 * 	Abstract: a mission's instrument says how its data files are read (loadObservationsVirtual()) and what records
 * 	they make (newObservation()). loadObservations() reads a binary compilation of the period instead when there is
 * 	one, and writes it when there was none. The kinds below - magnetometer, speed, velocity, density and temperature
 * 	- derive from it virtually and look their values up at a date; the missions' instruments combine them.
 *
 * 	Owns its observations, each of its own kind; the spacecraft it is mounted on is not owned and may be null (it
 * 	then has no position). A copy clones the observations; there is no move - a copy is made instead. Not
 * 	thread-safe.
 *
 * 	**Compilations** are written to \<directory\>/compilations/\<start\>_to_\<end\>_cad\<period\> - the dates as
 * 	hcDate::toString() writes them, the sample period with two decimals. Binary layout: the size of hcFloat as a
 * 	uint, the instrument's id as an int, the sample period as an hcFloat, the directory's length as a uint and its
 * 	characters, the number of records as a uint, then each record as its exportBinary() writes it.
 */
class Instrument{
public:

	instrumentID id			= INST_NONE;			/*!< \brief identifier of instrument												*/
	hcFloat samplePeriod	= 0.0;					/*!< \brief sample period of instrument, 0 if not constant	(s)						*/
	hcSortedListStorage<std::string> observationFiles;	/*!< \brief the files in its directory, but subdirectories, info and config files	*/
	std::string directory;								/*!< \brief directory that contains all the observations of the instrument			*/
	hcSortedListStorage<Observation> observations;	/*!< \brief its observations, sorted by date; owned								*/
	hcSpacecraft *spacecraft	= nullptr;			/*!< \brief not-owning pointer to mount												*/

	/*!	\brief an instrument, the files of its directory listed
	 * 	\param	which			the instrument
	 * 	\param	period			its sample period (s), 0 if not constant
	 * 	\param	dataDirectory	where its data are; none if empty, a missing one reported
	 * 	\param	mount			its spacecraft, not owned; may be null
	 */
	explicit Instrument(instrumentID which=INST_NONE, hcFloat period=0.0, const std::string &dataDirectory="", hcSpacecraft *mount=nullptr);
	/*!	\brief a copy, the observations cloned \param other the instrument	*/
	Instrument(const Instrument &other);
	/*!	\brief a copy, the observations cloned \param other the instrument \return this	*/
	Instrument &operator=(const Instrument &other);

	virtual ~Instrument() = default;		/*!< \brief a base of every instrument	*/

	/*!	\brief becomes this instrument, its directory's files listed again; the observations stay
	 * 	\param	which			the instrument
	 * 	\param	period			its sample period (s)
	 * 	\param	dataDirectory	where its data are
	 * 	\param	mount			its spacecraft, not owned; may be null
	 */
	void init(instrumentID which, hcFloat period, const std::string &dataDirectory, hcSpacecraft *mount);

	/*!	\brief where the instrument is: its spacecraft's position
	 * 	\param	date	when
	 * 	\return	the position in HAE cartesian coordinates (m); the origin, reported, without a spacecraft
	 */
	[[nodiscard]] virtual Vec3D getPos(const hcDate &date) const;

	/*!	\brief reads the observations of a period from the instrument's data files - what loadObservations() calls
	 * 	when there is no compilation
	 * 	\param	start	the period's start
	 * 	\param	end		its end
	 */
	virtual void loadObservationsVirtual(const hcDate &start, const hcDate &end) = 0;

	/*!	\brief a new, empty observation of this instrument's kind: what a compilation's records are read into
	 *
	 * 	The instruments that keep compilations override it. The base makes none, and importBinary() reads no
	 * 	compilation into an instrument that makes none.
	 * 	\return	the observation, or null
	 */
	[[nodiscard]] virtual std::unique_ptr<Observation> newObservation() const;

	/*!	\brief loads a period's observations: from its compilation if there is one it can read, otherwise from the
	 * 	data files, and then writes the compilation
	 * 	\param	start	the period's start
	 * 	\param	end		its end
	 * 	\return	whether observations were loaded (and the compilation read or written)
	 */
	bool loadObservations(const hcDate &start, const hcDate &end);

	/*!	\brief the last observation not after a date, if it is close enough
	 * 	\param	date			when
	 * 	\param	withinSeconds	how far before the date it may be (s); 0 means six hours
	 * 	\return	the observation, the instrument's; null if there is none so close
	 */
	[[nodiscard]] Observation *getObservation(const hcDate &date, hcFloat withinSeconds=0.0) const;

	// parked: hcFloat getSamplePeriod(); - the mean sample period, data gaps skipped

	/*!	\brief writes the observations as a compilation (the class's binary layout)
	 * 	\param	filename	the file; its directories are made
	 * 	\return	whether there were observations and they were written
	 */
	bool exportBinary(const std::string &filename) const;

	/*!	\brief reads a compilation of this instrument; on success the instrument takes its sample period, its
	 * 	directory and its observations, otherwise it stays as it was
	 * 	\param	filename	the file
	 * 	\param	mount		the spacecraft to mount it on, not owned
	 * 	\return	whether it was this program's compilation of this instrument, read whole; reported if not
	 */
	bool importBinary(const std::string &filename, hcSpacecraft *mount);

	/*!	\brief averages the observations into samples of a longer period - each sample from its first observation on,
	 * 	dated by it - from the resampled compilation if there is one it can read, and writes it otherwise
	 * 	\param	period	the new sample period (s), not shorter than the instrument's
	 * 	\return	whether the observations were resampled (and the compilation read or written)
	 */
	bool resample(hcFloat period);

	virtual void dump() const;		/*!< \brief prints the instrument to stdout, cout's format left as it was	*/

private:

	void listFiles();		/*!< \brief lists the directory's files in observationFiles	*/
};

/*!	\brief an instrument measuring the magnetic field	*/
class InstrumentMagnetometer : virtual public Instrument{
public:

	/*!	\brief a magnetometer \param which the instrument \param period its sample period (s)
	 * 	\param	dataDirectory	its data
	 * 	\param	mount			its spacecraft, not owned; may be null
	 */
	explicit InstrumentMagnetometer(instrumentID which=INST_NONE, hcFloat period=0.0, const std::string &dataDirectory="", hcSpacecraft *mount=nullptr);

	/*!	\brief the magnetic field at a date: the observation's within one and a half sample periods
	 * 	\param	date	when
	 * 	\return	the field in HAE cartesian coordinates (T); zero if there is none
	 */
	[[nodiscard]] virtual Vec3D getB(const hcDate &date) const;

	void dump() const override;		/*!< \brief prints the instrument to stdout, cout's format left as it was	*/
};

/*!	\brief an instrument measuring the solar wind's speed
 *
 * 	A virtual base of the velocity and the density instruments below - the missions' plasma instruments are both.
 */
class InstrumentSpeed : virtual public Instrument{
public:

	/*!	\brief a plasma instrument \param which the instrument \param period its sample period (s)
	 * 	\param	dataDirectory	its data
	 * 	\param	mount			its spacecraft, not owned; may be null
	 */
	explicit InstrumentSpeed(instrumentID which=INST_NONE, hcFloat period=0.0, const std::string &dataDirectory="", hcSpacecraft *mount=nullptr);
	/*!	\brief a copy; copies only: a move would run twice through the diamond below \param other the instrument	*/
	InstrumentSpeed(const InstrumentSpeed &other) = default;
	/*!	\brief a copy, as above \param other the instrument \return this	*/
	InstrumentSpeed &operator=(const InstrumentSpeed &other) = default;

	/*!	\brief the solar wind's speed at a date: the observation's within one and a half sample periods
	 * 	\param	date	when
	 * 	\return	the speed (m/s); 0 if there is none
	 */
	[[nodiscard]] virtual hcFloat getSpeed(const hcDate &date) const;

	void dump() const override;		/*!< \brief prints the instrument to stdout, cout's format left as it was	*/
};

/*!	\brief a plasma instrument measuring the solar wind's velocity	*/
class InstrumentVelocity : virtual public InstrumentSpeed{
public:

	/*!	\brief a velocity instrument \param which the instrument \param period its sample period (s)
	 * 	\param	dataDirectory	its data
	 * 	\param	mount			its spacecraft, not owned; may be null
	 */
	explicit InstrumentVelocity(instrumentID which=INST_NONE, hcFloat period=0.0, const std::string &dataDirectory="", hcSpacecraft *mount=nullptr);

	/*!	\brief the solar wind's speed at a date: the length of the observation's velocity
	 * 	\param	date	when
	 * 	\return	the speed (m/s); 0 if there is no velocity observation within one and a half sample periods
	 */
	[[nodiscard]] hcFloat getSpeed(const hcDate &date) const override;

	/*!	\brief the solar wind's velocity at a date: the observation's within one and a half sample periods
	 * 	\param	date	when
	 * 	\return	the velocity in HAE cartesian coordinates (m/s); zero if there is none
	 */
	[[nodiscard]] virtual Vec3D getVelocity(const hcDate &date) const;

	void dump() const override;		/*!< \brief prints the instrument to stdout, cout's format left as it was	*/
};

/*!	\brief a plasma instrument measuring proton density and temperature, for Xu and Borovsky's classification	*/
class InstrumentXuBorovsky : virtual public InstrumentSpeed{
public:

	/*!	\brief a density instrument \param which the instrument \param period its sample period (s)
	 * 	\param	dataDirectory	its data
	 * 	\param	mount			its spacecraft, not owned; may be null
	 */
	explicit InstrumentXuBorovsky(instrumentID which=INST_NONE, hcFloat period=0.0, const std::string &dataDirectory="", hcSpacecraft *mount=nullptr);

	/*!	\brief proton number density at a date: the observation's within one and a half sample periods
	 * 	\param	date	when
	 * 	\return	the density (1/m^3); 0 if there is none
	 */
	[[nodiscard]] virtual hcFloat getDensity(const hcDate &date) const;

	/*!	\brief proton temperature at a date: the observation's within one and a half sample periods
	 * 	\param	date	when
	 * 	\return	the temperature (K); 0 if there is none
	 */
	[[nodiscard]] virtual hcFloat getTemperature(const hcDate &date) const;

	void dump() const override;		/*!< \brief prints the instrument to stdout, cout's format left as it was	*/
};

#ifdef GUI
/*!	\brief a coronagraph: its images listed in a config, its view of the Sun, and the images and magnetic
 * 	line-of-sight maps drawn as it sees them
 *
 * 	Parked: nothing makes one (SOHO's LASCO was its subject). The config lists the images, one ObservationImage line
 * 	each (createConfigFile() writes one from a directory of time-stamped files, renameObservations() names LASCO's
 * 	files so). The view looks from the spacecraft at the Sun's centre; its near and far planes are a radius around
 * 	it, and the images' aspect is the nearest image's. getView() keeps the last view made.
 */
class Imager : public Instrument{
private:
	hcCamera3D view;							/*!< \brief the last view made by getView()								*/
	Vec3D target		= Vec3D(0.0, 0.0, 0.0);	/*!< \brief what it looks at: the Sun's centre								*/

	/*!	\brief reads the config's images; the first valid line makes the instrument, its directory the config's
	 * 	\param	configFN	the config; a missing one reported
	 * 	\param	mount		the spacecraft, not owned
	 */
	void readConfig(const std::string &configFN, hcSpacecraft *mount);

public:

	hcFloat fov			= 0.0;						/*!< \brief field of view (rad)											*/

	/*!	\brief an imager and its config's images
	 * 	\param	fieldOfView	(rad), half a degree if not given
	 * 	\param	configFN	the config listing the images
	 * 	\param	mount		the spacecraft, not owned; set by the config's first image
	 */
	explicit Imager(hcFloat fieldOfView=0.5*2*PI/360.0, const std::string &configFN="", hcSpacecraft *mount=nullptr);

	using Instrument::init;

	/*!	\brief becomes an imager of a config's images, added to those it has
	 * 	\param	fieldOfView	(rad)
	 * 	\param	configFN	the config listing the images
	 * 	\param	mount		the spacecraft, not owned
	 */
	void init(hcFloat fieldOfView, const std::string &configFN, hcSpacecraft *mount);

	/*!	\brief the images are the config's: nothing to load \param start ignored \param end ignored	*/
	void loadObservationsVirtual([[maybe_unused]]const hcDate &start, [[maybe_unused]]const hcDate &end) override {}

	/*!	\brief copies FITS files under their observation time: \<prefix\>_\<date\>[_\<LASCO number\>].fits, the date as
	 * 	hcDate::toString() writes it, from the name's date and the header's TIME-OBS (UTC)
	 * 	\param	inDir		the files
	 * 	\param	outDir		where the copies go
	 * 	\param	regexFN		what a file's name must contain; its groups 1-3 are the year, month and day
	 * 	\param	prefix		the copies' prefix
	 * 	\return	whether both directories exist and every file was copied; reported if not
	 */
	static bool renameObservations(const std::string &inDir, const std::string &outDir, const std::string &regexFN, const std::string &prefix);

	/*!	\brief writes \<inDir\>/config: a line per file named with a date as hcDate::toString() writes it, in date order
	 * 	\param	inDir	the files
	 * 	\param	id		the imager they are of
	 * 	\return	whether the directory exists and holds such files; reported if not
	 */
	static bool createConfigFile(const std::string &inDir, instrumentID id);

	/*!	\brief the image nearest to a date
	 * 	\param	date			when
	 * 	\param	withinSeconds	how far off it may be, either way (s)
	 * 	\return	the image's record, the imager's; null if none is so close
	 */
	[[nodiscard]] ObservationImage *getObservation(const hcDate &date, uint withinSeconds=86400) const;

	/*!	\brief the imager's view of the Sun at a date, kept as the last view
	 * 	\param	date				when
	 * 	\param	radiusAroundTarget	how far before and behind the Sun's centre the near and far planes are (m)
	 * 	\return	the perspective camera, its aspect the nearest image's (within a day; square, reported, without one)
	 */
	hcCamera3D getView(const hcDate &date, hcFloat radiusAroundTarget);

	/*!	\brief the view's axes at a date, each normalised
	 * 	\param	lookDir				towards the target
	 * 	\param	up					the camera's up
	 * 	\param	right				lookDir × up
	 * 	\param	date				when
	 * 	\param	radiusAroundTarget	as for getView()
	 */
	void getBaseVectors(Vec3D &lookDir, Vec3D &up, Vec3D &right, const hcDate &date, hcFloat radiusAroundTarget);

	// parked: Vec3D getTarget(const hcDate &date); - the view's target

	/*!	\brief draws the image nearest to a date (within a day) on a canvas as the imager sees it, where the occulter
	 * 	lets it through
	 *
	 * 	The image's values are scaled from its 5th to its 90th percentile; an RGBA canvas gets them as grey, any other
	 * 	the values themselves.
	 * 	\tparam	T					hcImageRGBA, or an image of values
	 * 	\param	canvas				what it is drawn on
	 * 	\param	occ					where it is drawn: true
	 * 	\param	sizeHor				the canvas's width in the near plane (m)
	 * 	\param	sizeVert			its height (m)
	 * 	\param	date				when
	 * 	\param	radiusAroundTarget	as for getView()
	 * 	\param	fnObservation		set to the image drawn, empty if none
	 * 	\return	whether an image was found and loaded; reported if not
	 */
	template <class T>
	bool drawImage(T &canvas, hcImageBool &occ, hcFloat sizeHor, hcFloat sizeVert,
			const hcDate &date, hcFloat radiusAroundTarget, std::string &fnObservation);

	/*!	\brief a magnetic line-of-sight map: per pixel, 0.1 for each of 100 points along the line of sight through
	 * 	the near and the far plane that lies on a closed field line, within the grid's shell and not behind the
	 * 	occulter
	 * 	\param	canvas				the map
	 * 	\param	occ					the occulter
	 * 	\param	sizeHor				the canvas's width in the near plane (m)
	 * 	\param	sizeVert			its height (m)
	 * 	\param	date				when
	 * 	\param	radiusAroundTarget	as for getView()
	 * 	\param	grid				the field
	 * 	\return	true
	 */
	bool drawMagneticLOS(hcImageFITS &canvas, hcImageBool &occ, hcFloat sizeHor, hcFloat sizeVert,
			const hcDate &date, hcFloat radiusAroundTarget, SphericalGrid &grid);

	/*!	\brief drawMagneticLOS() on NUMTHREADS threads, weighted otherwise: per point the sine of the field's angle to
	 * 	the line of sight, from a closed field line once, from an open one a fifth; elliptical grids too, and the
	 * 	occulted pixels left at 0
	 *
	 * 	Each pixel is written by one thread; the grid is read by all.
	 * 	\param	canvas				the map
	 * 	\param	occ					the occulter
	 * 	\param	sizeHor				the canvas's width in the near plane (m)
	 * 	\param	sizeVert			its height (m)
	 * 	\param	date				when
	 * 	\param	radiusAroundTarget	as for getView()
	 * 	\param	grid				the field
	 * 	\return	true
	 */
	bool drawMagneticLOS_MP(hcImageFITS &canvas, hcImageBool &occ, hcFloat sizeHor, hcFloat sizeVert,
			const hcDate &date, hcFloat radiusAroundTarget, SphericalGrid &grid);

};

template<class T>
bool Imager::drawImage(T &canvas, hcImageBool &occ, hcFloat sizeHor, hcFloat sizeVert,
		const hcDate &date, hcFloat radiusAroundTarget, std::string &fnObservation)
{
	const ObservationImage *obs = getObservation(date);

	if(obs == nullptr)
	{
		PRINTERR("imager " + getStringFromInstrumentID(id) + ": no observation at " + date.toString());
		fnObservation = "";
		return false;
	}

	fnObservation	= obs->filename;
	hcImageFITS obsImg(fnObservation);
	if(obsImg.width == 0)
	{
		PRINTERR("observation '" + fnObservation + "' cannot be loaded");
		fnObservation = "";
		return false;
	}

	const hcCamera3D cam							= getView(date, radiusAroundTarget);
	const Vec3D pos								= getPos(date);

	Vec3D lookDir 							= Vec3D(0.0, 0.0, 0.0) - pos;	lookDir.normalize();
	Vec3D up								= cam.up; 						up.normalize();
	Vec3D right								= lookDir.cp(up); 				right.normalize();

	const percentileDataStruct percentile 		= obsImg.getPercentiles();
	const hcFloat maxV							= percentile.perc90();
	const hcFloat minV							= percentile.perc05();

	const hcFloat colorScale 						= 255 / (maxV-minV);
	const hcPerspectiveProjection3D &projImager	= cam.projection;

	const hcFloat distCam							= (Vec3D(0.0, 0.0, 0.0) - pos).length();
	const hcFloat near							= distCam - radiusAroundTarget;
	hcFloat tfX								= sizeHor /(canvas.width - 1);		// pixel -> world
	hcFloat tfY								= sizeVert/(canvas.height- 1);
	const hcFloat tfx								= (obsImg.width - 1)/(2.0);			// normalized (-1,1) -> pixel
	const hcFloat tfy								= (obsImg.height- 1)/(2.0);

	for(uint x=0; x<canvas.width; ++x)
		for(uint y=0; y<canvas.height; ++y)
		{
			const hcFloat posX	= x*tfX-sizeHor/2.0;
			const hcFloat posY	= y*tfY-sizeVert/2.0;
			const hcFloat posZ	= near;
			const Vec3D posPix	= pos + posZ*lookDir + posX*right + posY*up;	// cartesian world coordinates

			const Vec4D posPixHom	= Vec4D(posPix[0], posPix[1], posPix[2], 1.0);
			Vec4D projC2	= projImager * cam * posPixHom;
			projC2			/= projC2[3];

			const hcFloat projX	= projC2[0];
			const hcFloat projY	= projC2[1];

			if(std::fabs(projX) < 1.0 && std::fabs(projY) < 1.0)
			{
				const auto pixX			= static_cast<uint>((projX + 1.0) * tfx);
				const auto pixY			= static_cast<uint>((projY + 1.0) * tfy);
				hcFloat val			= obsImg(pixX, pixY);
				const auto col			= static_cast<uint>(std::min<hcFloat>(255.0, std::max<hcFloat>(val-minV, 0.0)*colorScale));
				uint color			= char2RGBA8(col, col, col, 255);

				if(occ(x,y))
				{
					if constexpr(std::is_same_v<T, hcImageRGBA>)	// by type: sizeof took hcImageFloat for one (IN10)
						canvas(x,y)	= color;
					else
						canvas(x,y)	= val;
				}
 			}
		}

	return true;
}
#endif //GUI

/*!	\brief blackens what the occulter hides: where it is false, black on an RGBA canvas, 0 on any other
 * 	\tparam	T		hcImageRGBA, or an image of values
 * 	\param	canvas	the canvas
 * 	\param	occ		the occulter, of the canvas's size (reported, and nothing done, if not)
 */
template <class T>
void undrawImage(T &canvas, hcImageBool &occ)
{
	if(canvas.width != occ.width || canvas.height != occ.height)
	{
		PRINTERR("canvas (" + std::to_string(canvas.width) + "/" + std::to_string(canvas.height) + ") and occulter ("
				+ std::to_string(occ.width) + "/" + std::to_string(occ.height) + ") differ in size");
		return;
	}

	for(uint x=0; x<canvas.width; ++x)
		for(uint y=0; y<canvas.height; ++y)
			if(!occ(x,y))
			{
				if constexpr(std::is_same_v<T, hcImageRGBA>)		// by type: sizeof took hcImageFloat for one (IN10)
					canvas(x,y)	= char2RGBA8(0,0,0,255);
				else
					canvas(x,y)	= 0.0f;
			}
}

/*! \brief a file to download: where from, and where to	*/
struct Download
{
	std::string url;		/*!< \brief the archive's address of the file	*/
	std::string file;		/*!< \brief where it is saved	*/
};

/*! \brief the LASCO C1/C2/C3 files a saved search page links to, and where they go in \p directory
 *
 * 	A link is taken only whole: the archive's address of a file and nothing around it. The files go to
 * 	\<directory\>/c\<camera\>/c\<camera\>_level\<level\>_\<yyyymmdd\>_\<number\>.fits.
 * 	\param html		the page, as saved from https://sdac.virtualsolar.org/cgi/search
 * 	\param directory	where the files are saved, by camera
 * 	\return	the downloads, in the page's order
 */
[[nodiscard]] std::vector<Download> findLASCOdownloads(const std::string &html, const std::string &directory);

/*! \brief the EIT files a saved search page links to, and where they go in \p directory
 *
 * 	A link is taken only whole, as for findLASCOdownloads(). The files go to \<directory\>/\<yyyymmdd\>_\<number\>.fits.
 * 	\param html		the page, as saved from https://sdac.virtualsolar.org/cgi/search
 * 	\param directory	where the files are saved
 * 	\return	the downloads, in the page's order
 */
[[nodiscard]] std::vector<Download> findEITdownloads(const std::string &html, const std::string &directory);

/*!	\brief downloads the LASCO files a saved search page links to (findLASCOdownloads()), with wget, no shell
 * 	\param	fn			the page, saved from https://sdac.virtualsolar.org/cgi/search (SOHO LASCO C1/C2/C3)
 * 	\param	directory	where the files go
 * 	\return	whether the page was read and every file arrived; each failure reported
 */
bool downloadLASCOimages(const std::string &fn, const std::string &directory);

/*!	\brief downloads the EIT files a saved search page links to (findEITdownloads()), with wget, no shell, and names
 * 	each \<directory\>/\<wavelength\>_\<date\>.fits from its header (WAVELNTH, and TIME-OBS in UTC)
 * 	\param	fn			the page, saved from https://sdac.virtualsolar.org/cgi/search (SOHO EIT)
 * 	\param	directory	where the files go
 * 	\return	whether the page was read and every file arrived and was renamed; each failure reported
 */
bool downloadEITimages(const std::string &fn, const std::string &directory);

#endif
