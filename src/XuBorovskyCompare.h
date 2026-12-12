#ifndef XUBOROVSKYCOMPARE_H
#define XUBOROVSKYCOMPARE_H

#include "src/instrument.h"
#include "src/swregimes.h"
#include "engine/hcSortedList.h"
#include "engine/hcTime.h"
#include "engine/math/hcVec.h"
#include "src/enum.h"

#include <array>
#include <compare>
#include <span>
#include <string>
#include <vector>


/*!	\file
 * 	\brief the comparison of the field a PFSS model maps back from a spacecraft with the field the spacecraft measured,
 * 	binned by Xu and Borovsky's solar wind classification
 *
 * 	For each sample of a period the craft's position is mapped back along the Parker spiral to the source surface; the
 * 	sign of the model's radial field there is compared with the sign of the field measured in situ, and the sample is
 * 	counted, by Carrington rotation and by kind of solar wind, as of correct or false polarity. analyzeXuBorovsky() runs
 * 	one such analysis and writes XuBorovskyCompare::dump() to a file; batchXuBorovsky() runs it over source surface radii
 * 	and ellipticities. createXBplotFile() and createSingleRotXBanalysisFile() gather the files into tables (parked, moved
 * 	here from main.cpp).
 *
 * 	Parked: the batch's one caller, in interpMagField, runs after an exit(1), and MagfieldInsituCompare is never made.
 * 	The analysis needs the rotations' PFSS solutions and the instruments' data. Deferred at the unit's gate, each pinned
 * 	by a test and named where it lives: XB1-XB8, XB10-XB12 (refactor/BUGS.md). The plan and the report are under
 * 	refactor/units/src/XuBorovskyCompare/.
 */

/*!	\brief a sample of the comparison: the field at the back-mapped footpoint and the field in situ, at one instant
 *
 * 	A value type, ordered and compared by its date alone - two samples of one instant are equivalent whatever their
 * 	fields. Polymorphic for XuBorovskySample's toString(); stored by the compares' bins, which copy it.
 */
class MagfieldInsituCompareSample{
public:

	hcDate date			= hcDate(0,0,0,0,0,0);	/*!< \brief the instant sampled													*/
	Vec3D magFoot;		/*!< \brief the model's field at the footpoint, in the grid's basis there (component 0 radial); 0 when the sample has none	*/
	Vec3D magInsitu;	/*!< \brief the field measured in situ, in the solar wind's frame (Vec3D::convVecHAE2SW()), T	*/
	hcFloat speed		= 0.0;					/*!< \brief the solar wind speed, m/s; 0 when there is none						*/

	/*!	\brief a sample
	 * 	\param	when			the instant
	 * 	\param	footField		the model's field at the footpoint
	 * 	\param	insituField		the field in situ, solar wind frame (T)
	 * 	\param	windSpeed		the solar wind speed (m/s)
	 */
	explicit MagfieldInsituCompareSample(const hcDate &when=hcDate(0,0,0,0,0,0), const Vec3D &footField=Vec3D(0.0, 0.0, 0.0),
										 const Vec3D &insituField=Vec3D(0.0, 0.0, 0.0), hcFloat windSpeed=0.0);
	/*!	\brief a copy \param other the sample	*/
	MagfieldInsituCompareSample(const MagfieldInsituCompareSample &other)					= default;
	/*!	\brief a move \param other the sample	*/
	MagfieldInsituCompareSample(MagfieldInsituCompareSample &&other) noexcept				= default;
	virtual ~MagfieldInsituCompareSample()													= default;	/*!< \brief polymorphic	*/
	/*!	\brief copies \param other the sample \return this	*/
	MagfieldInsituCompareSample &operator=(const MagfieldInsituCompareSample &other)			= default;
	/*!	\brief moves \param other the sample \return this	*/
	MagfieldInsituCompareSample &operator=(MagfieldInsituCompareSample &&other) noexcept		= default;

	/*!	\brief whether two samples are of one instant \param other the other sample \return whether their dates are equal	*/
	bool operator==(const MagfieldInsituCompareSample &other) const;

	/*!	\brief the samples' order, by date \param other the other sample \return the order of the dates	*/
	std::weak_ordering operator<=>(const MagfieldInsituCompareSample &other) const;

	/*!	\brief whether the footpoint's field and the field in situ point the same way: component 0 of each, the same sign
	 * 	(0 counts as negative) \return whether the polarity is correct
	 */
	[[nodiscard]] virtual bool correctPolarity() const;

	/*!	\brief the sample as a line: the date, the speed, the two fields (x/y/z), the polarity - tab-separated
	 * 	\return the line
	 */
	[[nodiscard]] virtual std::string toString() const;
};

/*!	\brief a sample with the plasma Xu and Borovsky's classification needs, and its Carrington rotation
 *
 * 	getType() sorts it into one of four kinds of solar wind - ejecta, coronal hole, sector reversal, streamer belt - or
 * 	marks it invalid. A value type as its base.
 */
class XuBorovskySample : public MagfieldInsituCompareSample{
public:

	hcFloat density		= 0.0;	/*!< \brief proton number density, 1/m^3; 0 when there is none					*/
	hcFloat temperature	= 0.0;	/*!< \brief proton temperature, K; 0 when there is none							*/
	uint CRnum			= 0;	/*!< \brief the Carrington rotation the sample is of								*/

	/*!	\brief a sample
	 * 	\param	when			the instant
	 * 	\param	footField		the model's field at the footpoint
	 * 	\param	insituField		the field in situ, solar wind frame (T)
	 * 	\param	windSpeed		the solar wind speed (m/s)
	 * 	\param	protonDensity	the proton number density (1/m^3)
	 * 	\param	temp			the proton temperature (K)
	 * 	\param	rotation		its Carrington rotation
	 */
	explicit XuBorovskySample(const hcDate &when=hcDate(0,0,0,0,0,0), const Vec3D &footField=Vec3D(0.0, 0.0, 0.0),
							  const Vec3D &insituField=Vec3D(0.0, 0.0, 0.0), hcFloat windSpeed=0.0, hcFloat protonDensity=0.0,
							  hcFloat temp=0.0, uint rotation=0);

	/*!	\brief the kind of solar wind, by Xu and Borovsky's four-plasma scheme (the source says 2014)
	 *
	 * 	With B the field in situ (nT), n the density (1/cm^3), T the temperature (eV) and v the speed (km/s):
	 * 	ejecta if 0.841 B n^-0.315 T^-0.222 v^-0.171 > 1, else coronal hole if 8.77e-11 T B^1.42 v^3.44 n^-2.12 > 1,
	 * 	else sector reversal if 0.0561 T B^0.752 v^0.445 n^-1.14 < 1, else streamer belt.
	 * 	\return	0 ejecta, 1 coronal hole, 2 sector reversal, 3 streamer belt; 4 invalid - the speed, the density, the
	 * 			temperature or either field 0
	 */
	[[nodiscard]] uint getType() const;

	/*!	\brief the base's line, then the density, the temperature, the rotation and the kind \return the line	*/
	[[nodiscard]] std::string toString() const override;
};

/*!	\brief the comparison binned by solar wind speed instead: numBins speed bins and one of invalid samples
 *
 * 	Parked: never made by the program, only by its tests. Public data: the bins and their counts, kept by addSample().
 * 	Owns its buffers but has no destructor, so they leak, and its copy leaves out the invalid samples' bin (XB4); 0 bins
 * 	(the default) dies (XB3); the dump of one bin dies (XB5) - deferred.
 */
class MagfieldInsituCompare{
public:

	InstrumentMagnetometer *instMag	= nullptr;	/*!< \brief the magnetometer, not owned											*/
	InstrumentSpeed *instSpeed		= nullptr;	/*!< \brief the speed instrument, not owned										*/
	hcDate start					= hcDate(0,0,0,0,0,0);	/*!< \brief the period's start										*/
	hcDate end						= hcDate(0,0,0,0,0,0);	/*!< \brief the period's end										*/
	hcFloat samplePeriod			= 0.0;		/*!< \brief the time between two samples, s										*/
	methodID method					= METH_SHC;	/*!< \brief the PFSS model: METH_SHC, METH_NUMERIC or METH_ELLIPTICAL			*/
	hcFloat ellipticity				= 0.0;		/*!< \brief the source surface's ellipticity (METH_ELLIPTICAL)					*/
	hcFloat sourceSurfaceRadius		= 0.0;		/*!< \brief the source surface's radius, r_sol									*/
	uint shcOrder					= 0;		/*!< \brief the spherical harmonics' highest order (METH_SHC)					*/
	uint compResR					= 0;		/*!< \brief the grid's shells														*/
	uint compResTheta				= 0;		/*!< \brief the grid's latitudes													*/
	uint compResPhi					= 0;		/*!< \brief the grid's longitudes													*/

	uint numRequestedSamples		= 0;		/*!< \brief the samples added														*/
	uint numAvailableSamplesSpeed	= 0;		/*!< \brief the samples with a speed												*/
	uint numAvailableSamplesMag		= 0;		/*!< \brief the samples with a field in situ										*/

	uint numBins					= 0;		/*!< \brief the speed bins														*/
	hcFloat *binUpperBounds			= nullptr;	/*!< \brief the numBins-1 bounds between the bins, ascending, m/s: bin i below bound i, the last above the last bound; owned	*/

	uint *numAvailableSamples		= nullptr;	/*!< \brief the samples in each bin, numBins+1: the last the invalid ones; owned	*/
	uint *numCorrPolarity			= nullptr;	/*!< \brief the samples of correct polarity in each bin, numBins; owned			*/
	uint *numFalsePolarity			= nullptr;	/*!< \brief the samples of false polarity in each bin, numBins; owned				*/
	hcSortedListStorage<MagfieldInsituCompareSample> *bins = nullptr;	/*!< \brief the samples, by date, numBins+1 bins: the last the invalid ones; owned	*/

	/*!	\brief a compare of a period
	 * 	\param	magnetometer	the magnetometer, not owned
	 * 	\param	speedometer		the speed instrument, not owned
	 * 	\param	numSpeedBins	the speed bins; 0 dies (XB3, deferred)
	 * 	\param	speedBounds		the numSpeedBins-1 bounds between them (m/s), copied
	 * 	\param	periodStart		the period's start
	 * 	\param	periodEnd		its end
	 * 	\param	period			the time between two samples (s)
	 * 	\param	model			the PFSS model
	 * 	\param	ell				the source surface's ellipticity
	 * 	\param	ssRadius		its radius (r_sol)
	 * 	\param	order			the harmonics' highest order
	 * 	\param	shells			the grid's shells
	 * 	\param	latitudes		its latitudes
	 * 	\param	longitudes		its longitudes
	 */
	explicit MagfieldInsituCompare(InstrumentMagnetometer *magnetometer=nullptr, InstrumentSpeed *speedometer=nullptr,
			uint numSpeedBins=0, const hcFloat *speedBounds=nullptr, const hcDate &periodStart=hcDate(),
			const hcDate &periodEnd=hcDate(), hcFloat period=0, methodID model=METH_SHC, hcFloat ell=1.0, hcFloat ssRadius=1.0,
			uint order=0, uint shells=0, uint latitudes=0, uint longitudes=0);

	/*!	\brief a copy of the setup and of the speed bins - not of the invalid samples (XB4, deferred) \param other the compare	*/
	MagfieldInsituCompare(const MagfieldInsituCompare &other);

	/*!	\brief takes the setup and the speed bins - not the invalid samples (XB4, deferred) \param other the compare
	 * 	\return this
	 */
	MagfieldInsituCompare &operator=(const MagfieldInsituCompare &other);

	/*!	\brief counts a sample and bins a copy: by its speed, into the invalid bin without a speed or either field
	 * 	\param	sample	the sample
	 */
	void addSample(const MagfieldInsituCompareSample &sample);

	/*!	\brief the comparison as a report: the setup, the counts, each speed bin's fraction of correct polarities
	 * 	\return	the report; the instruments must be set
	 */
	[[nodiscard]] std::string dump() const;

private:

	void allocate(uint numSpeedBins, const hcFloat *speedBounds);	/*!< \brief the buffers anew, the counts 0	*/
	void copyCounts(const MagfieldInsituCompare &other);			/*!< \brief the counts and the speed bins	*/
};

/*!	\brief the comparison over a period, by Carrington rotation and by kind of solar wind
 *
 * 	Each rotation of #CRnumbers has its counts at its index, and five bins of samples: Xu and Borovsky's four kinds
 * 	(XuBorovskySample::getType()) and the invalid samples. dump() reports the counts and a leave-one-out cross-validation
 * 	over the rotations. Public data: the analysis' record, kept by addSample() and excludeSample().
 *
 * 	Not synchronised: analyzeXuBorovsky()'s threads lock a mutex around it. The instruments are not owned. Deferred at
 * 	the gate: a compare without a magnetometer dies (XB1); its copy says "ass op not implemented" and copies nothing, its
 * 	assignment leaves it as it was, and a move copies (XB2); an unlisted rotation counts for the first and an empty
 * 	list dies (XB8); the cross-validation's median is one element high (XB6) and a rotation without samples is a fold of
 * 	the whole set (XB7).
 */
class XuBorovskyCompare{
public:

	bool valid							= true;			/*!< \brief false when a PFSS solution could not be loaded: the analysis writes no result	*/
	InstrumentMagnetometer *instMag		= nullptr;		/*!< \brief the magnetometer, not owned											*/
	InstrumentXuBorovsky *instXB		= nullptr;		/*!< \brief the plasma instrument, not owned										*/
	hcDate start						= hcDate(0,0,0,0,0,0);	/*!< \brief the period's start										*/
	hcDate end							= hcDate(0,0,0,0,0,0);	/*!< \brief the period's end										*/
	hcFloat samplePeriod				= 0.0;			/*!< \brief the time between two samples, the magnetometer's, s					*/
	methodID method						= METH_SHC;		/*!< \brief the PFSS model: METH_SHC, METH_NUMERIC or METH_ELLIPTICAL			*/
	hcFloat ellipticity					= 0.0;			/*!< \brief the source surface's ellipticity (METH_ELLIPTICAL)					*/
	hcFloat sourceSurfaceRadius			= 0.0;			/*!< \brief the source surface's radius, r_sol									*/
	uint shcOrder						= 0;			/*!< \brief the spherical harmonics' highest order (METH_SHC)					*/
	uint compResR						= 0;			/*!< \brief the grid's shells														*/
	uint compResTheta					= 0;			/*!< \brief the grid's latitudes													*/
	uint compResPhi						= 0;			/*!< \brief the grid's longitudes													*/
	std::string icmeFN;									/*!< \brief the list of the solar wind streams excluded (or analysed alone)		*/

	uint numExcludedSamples				= 0;			/*!< \brief the samples left out for being in (or out of) a listed stream			*/
	std::vector<uint> numRequestedSamples;				/*!< \brief per rotation, the samples added										*/
	std::vector<uint> numValidSamples;					/*!< \brief per rotation, the samples of one of the four kinds					*/
	std::vector<uint> CRnumbers;						/*!< \brief the rotations analysed, ascending - the excluded ones too			*/
	std::vector<uint> excludedRot;						/*!< \brief the rotations excluded													*/

	hcFloat compTime					= 0.0;			/*!< \brief how long the analysis took, s											*/
	uint numThreads						= 1;			/*!< \brief the threads it ran on: NUMTHREADS, one without; 1 for a copy			*/

	/*! \brief per rotation, the samples by kind: 0 ejecta, 1 coronal hole, 2 sector reversal, 3 streamer belt, 4 invalid	*/
	std::vector<std::array<hcSortedListStorage<XuBorovskySample>, 5>> bins;
	std::vector<std::array<uint, 4>> numCorrPolarity;	/*!< \brief per rotation and kind, the samples of correct polarity				*/
	std::vector<std::array<uint, 4>> numFalsePolarity;	/*!< \brief per rotation and kind, the samples of false polarity					*/

	/*!	\brief a compare of a period's rotations
	 * 	\param	magnetometer	the magnetometer, not owned; its sample period is read - a null dies (XB1, deferred)
	 * 	\param	plasma			the plasma instrument, not owned
	 * 	\param	periodStart		the period's start
	 * 	\param	periodEnd		its end
	 * 	\param	excluded		the rotations excluded, copied
	 * 	\param	model			the PFSS model
	 * 	\param	ell				the source surface's ellipticity
	 * 	\param	ssRadius		its radius (r_sol)
	 * 	\param	order			the harmonics' highest order
	 * 	\param	shells			the grid's shells
	 * 	\param	latitudes		its latitudes
	 * 	\param	longitudes		its longitudes
	 * 	\param	streamList		the list of the streams excluded
	 * 	\param	rotations		the rotations analysed, ascending, copied
	 */
	explicit XuBorovskyCompare(InstrumentMagnetometer *magnetometer=nullptr, InstrumentXuBorovsky *plasma=nullptr,
			const hcDate &periodStart=hcDate(), const hcDate &periodEnd=hcDate(), std::span<const uint> excluded={},
			methodID model=METH_SHC, hcFloat ell=1.0, hcFloat ssRadius=1.0, uint order=0, uint shells=0, uint latitudes=0,
			uint longitudes=0, std::string streamList="", std::span<const uint> rotations={});

	/*!	\brief says "ass op not implemented" and copies nothing: a compare of nothing (XB2, deferred) \param other the compare	*/
	XuBorovskyCompare(const XuBorovskyCompare &other);

	/*!	\brief says "ass op not implemented" and leaves this as it was (XB2, deferred) \param other the compare
	 * 	\return this
	 */
	XuBorovskyCompare &operator=(const XuBorovskyCompare &other);

	/*!	\brief counts a sample for its rotation and bins a copy by its kind
	 *
	 * 	A rotation outside the first and the last listed is reported and dropped; one between them but not listed counts
	 * 	for the first, and a compare without rotations dies (XB8, deferred).
	 * 	\param	sample	the sample
	 */
	void addSample(const XuBorovskySample &sample);

	void excludeSample();		/*!< \brief counts a sample left out for its stream										*/

	/*!	\brief the analysis as a report: the setup, the counts over all rotations and per rotation, and the cross-validation
	 *
	 * 	Per kind and for all four: the fraction of correct polarities without each rotation, its "ave. corr." - the
	 * 	fractions' median, one element high (XB6, deferred) - and its "std. error", their standard deviation about that.
	 * 	\return	the report; the instruments and their spacecraft must be set
	 */
	[[nodiscard]] std::string dump() const;
};

/*!	\brief compares a PFSS model's polarity at the back-mapped footpoints with a spacecraft's over a period, and writes the
 * 	report to a file
 *
 * 	The period is widened to whole Carrington rotations; every rotation but the excluded ones must have its solution's
 * 	configuration under inDir. Done before - the result file there - it is not done again. The instruments are loaded
 * 	when both are empty, resampled, and the magnetometer averaged over fifteen samples (ACE's MAG only; the records leak
 * 	and are written under the instrument's compilation's name: XB11, deferred). The samples run on NUMTHREADS threads.
 * 	No magnetometer dies (XB10, deferred). Prints its progress to stdout.
 * 	\param	inDir			the solutions: \<inDir\>/\<rotation\>/\<configuration\>
 * 	\param	outDir			the result's directory; the file named by getFilenameAnalysisXB()
 * 	\param	instrMag		the magnetometer, on its spacecraft
 * 	\param	instrXB			the plasma instrument
 * 	\param	start			the period's start
 * 	\param	end				its end
 * 	\param	numExcluded		the rotations excluded
 * 	\param	excludedRot		which they are
 * 	\param	samplePeriod	the time between two samples (s); 0, the longer of the instruments'
 * 	\param	ellipticity		the source surface's ellipticity: 1, a spherical grid; another, an elliptical one
 * 	\param	ss				the source surface's radius (r_sol)
 * 	\param	regime			a list of solar wind streams, of the instruments' spacecraft; null, none
 * 	\param	excludeRegime	true: leave the listed streams out; false: analyse them alone
 */
void analyzeXuBorovsky(	const std::string &inDir, const std::string &outDir, InstrumentMagnetometer *instrMag, InstrumentXuBorovsky *instrXB,
						hcDate start, hcDate end, uint numExcluded, const uint *excludedRot, hcFloat samplePeriod,
						hcFloat ellipticity, hcFloat ss, SWregime *regime=nullptr, bool excludeRegime=false);

/*!	\brief analyzeXuBorovsky() for 18 source surface radii (1.3 to 3.0 r_sol) times 23 ellipticities (1.1 to 2, 4, their
 * 	inverses, 1), the listed streams left out, the instruments' longer sample period
 * 	\param	dirdata			the solutions
 * 	\param	dirout			the results' directory
 * 	\param	instrMag		the magnetometer
 * 	\param	instrXB			the plasma instrument
 * 	\param	ICME			the streams left out
 * 	\param	start			the period's start
 * 	\param	end				its end
 * 	\param	numExcludedRot	the rotations excluded
 * 	\param	excludedRot		which they are
 */
void batchXuBorovsky(	const std::string &dirdata, const std::string &dirout,
						InstrumentMagnetometer *instrMag, InstrumentXuBorovsky *instrXB,
						SWregime &ICME, const hcDate &start, const hcDate &end, uint numExcludedRot, const uint *excludedRot);

/*!	\brief gathers the analyses' cross-validated fractions into a table per spacecraft and source surface - parked
 *
 * 	For ACE, STEREO-A and STEREO-B and each of 20 source surfaces (1.3 to 3.25 solar radii), a table
 * 	outdir/{craft}_CR{crStart}-{crEnd}_{ss}: a row per ellipticity that has an analysis (getFilenameAnalysisXB() in
 * 	indir) - the ellipticity (0.9 stands for the SHC model, 1.0 for the spherical grid), the five correct fractions
 * 	("ave. corr.") and their five errors ("std. error"), XuBorovskyCompare::dump()'s rows. An analysis without either
 * 	row is reported and left out; a table without rows is removed. Moved from main.cpp at its refactoring.
 * 	\param	indir		the analyses' directory
 * 	\param	outdir		the tables' directory: it must exist
 * 	\param	crStart	the analyses' first Carrington rotation
 * 	\param	crEnd		their last
 * 	\return	false, reported, when a table cannot be written
 */
[[nodiscard]] bool createXBplotFile(const std::string &indir, const std::string &outdir, uint crStart, uint crEnd);

/*!	\brief gathers each rotation's correct fractions over the source surfaces and ellipticities - parked
 *
 * 	For each rotation from crStart to crEnd, five tables dir/{sc}_{rotation}_{ej|ch|sr|sb|all}, one per kind of solar
 * 	wind and one of all: 18 rows of source surfaces (1.3 to 3.0 solar radii) by 21 columns of ellipticities (1/2 to
 * 	2), each the rotation's correct fraction in that analysis (its "frac. corr." row), 0 where the analysis or the
 * 	rotation is missing. Moved from main.cpp at its refactoring.
 * 	\param	dir			the analyses' directory, and the tables'
 * 	\param	sc			the spacecraft's name: "ACE" (MAG_4min, SWESWI), else STEREO's instruments (MAG_1min, PLASTIC)
 * 	\param	crStart	the analyses' first Carrington rotation
 * 	\param	crEnd		their last
 */
void createSingleRotXBanalysisFile(const std::string &dir, const std::string &sc, uint crStart, uint crEnd);

#endif
