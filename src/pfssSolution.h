#ifndef PFSSSOLUTION_H
#define PFSSSOLUTION_H

#include "engine/hcTools.h"

#include "src/synPhotMagfield.h"
#include "src/laplaceSolver.h"
#include "src/magMapping.h"

#include "src/enum.h"
#include "src/pfssSolutionInfo.h"

#ifdef GUI
#include "src/footpointData.h"
#include "engine/hcImage.h"
#include "engine/hcImageFITS.h"
#include "engine/hcOrbit.h"
#include "engine/hcSortedList.h"
#include "engine/hcTime.h"
#include "src/instrument.h"
#endif

class hcProgress;

/*!	\file
 * 	\brief a PFSS solution - its magnetogram, its solver's grid and its description - computed, saved, loaded and
 * 	mapped; the batches and studies over many (pfssSolution_batches.cpp)
 *
 * 	Live: the program loads stored solutions (load(), at the start of the interplanetary scene and on its key I) and
 * 	computes them (the batches, from HelioMagfield::batchRotationComputing(): the scene's key X and the program's
 * 	\c --compute). The studies are parked. The plan, the report and the deferred findings' write-ups are under
 * 	refactor/units/src/pfssSolution/.
 */

/*!	\brief a solution of the PFSS model: the photosphere's magnetogram, the solver and its grid - the potential and the
 * 	field - and the description that names its files
 *
 * 	**Its files** are in dirData/PFSS/output/{rotation}/ (the global dirData), named after the description
 * 	(getFilename_pfssSolutionConfig() and its siblings): the configuration - lines "option value", its numbers with 6
 * 	significant digits - the grid (SphericalGrid::exportEntireGrid()), the magnetogram as remeshed to the grid, and the
 * 	magnetic mappings mapHeightLevel() makes. dirData/PFSS/superconfig.cfg lists every configuration once. The
 * 	coefficients by spherical harmonics and the mappings getMagneticMappingFilename() names go to dirData/{rotation}/,
 * 	which nobody creates (PS3, deferred).
 *
 * 	**Ownership:** the members own themselves. Not copied - its solver is not (LaplaceSolver's LS1) - nor moved; the
 * 	base of DPFSSsolution. Public data. Not thread-safe.
 *
 * 	**Deferred** (the PDFs in refactor/units/src/pfssSolution/): the Stanford
 * 	comparison's message (PS2), the files beside the solution (PS3), the studies' and comparisons' calls (PS4, PS5).
 * 	**Open** (refactor/BUGS.md): the footpoint analysis (PS6, PS7), rescaleAnalysis (PS8).
 */
class PFSSsolution{
public:

	methodID method = METH_UNKNOWN;	/*!< \brief parked: never read - the description's method is the solution's				*/

    LaplaceSolver solver;           /*!< \brief the solver and its grid: the potential and the field						*/
    PFSSsolutionInfo info;    		/*!< \brief the description: rotation, instrument, model, method, source surface, grid	*/
    SynPhotMagfield photBoundary;   /*!< \brief the magnetogram, remeshed to the grid's latitudes and longitudes			*/
    hcProgress *progress = nullptr;	/*!< \brief whom computeKielGrid() and mapHeightLevel() tell how far they are - a step
    									 each, skipped when its result is stored - and ask whether to stop; not owned,
    									 none by default																	*/

    PFSSsolution() = default;                   /*!< \brief no grid, no solution										*/
    PFSSsolution(const PFSSsolution &other) = delete;	/*!< \brief not copied: its solver is not (LaplaceSolver's LS1)	*/
    virtual ~PFSSsolution() = default;			/*!< \brief virtual: DPFSSsolution derives							*/

    /*!	\brief whether the global dirData is set, reported when not
     * 	\return	whether it is
     */
    [[nodiscard]] static bool isDirSet();

    /*!	\brief the remeshed magnetogram's file
     * 	\return	its path in dirData/PFSS/output/{rotation}/, named after the description
     */
    [[nodiscard]] std::string getFilenamePhotMagfield() const;

    /*!	\brief the grid's file
     * 	\return	its path in dirData/PFSS/output/{rotation}/, named after the description
     */
    [[nodiscard]] std::string getFilenameGrid() const;

    /*!	\brief the configuration's file
     * 	\return	its path in dirData/PFSS/output/{rotation}/, named after the description
     */
    [[nodiscard]] std::string getFilenameConfig() const;

    PFSSsolution &operator=(const PFSSsolution &other) = delete;	/*!< \brief not copied: its solver is not (LaplaceSolver's LS1)	*/

    /*!	\brief the solver
     * 	\return	the solver member
     */
    LaplaceSolver &getSolver();

    /*!	\brief loads a magnetogram for the description's grid: remeshed to its latitudes and longitudes, the solver's
     * 	grid built, the magnetogram's description taken over, saved as getFilenamePhotMagfield() and loaded back - a
     * 	stored one that loads is loaded instead and not written again: it may be open elsewhere (PS12)
     * 	\param	filename	the magnetogram, a file of an instrument SynPhotMagfield knows
     * 	\param	seed		0, or the seed of a noise of 10 % added before the remesh (the noise's influence studied)
     * 	\param	scaleMethod	the remesh's method (SynPhotMagfield::remeshImage())
     * 	\return	whether every step succeeded
     */
    bool loadPhotBoundary(const std::string &filename, uint seed=0, uint scaleMethod=7);

    /*!	\brief writes the grid and the configuration and lists the configuration in the superconfig
     * 	\return	false for a magnetogram's file that does not exist, an unset dirData, a rotation below 1600 (reported)
     */
    bool save();

    /*!	\brief loads a stored solution: the description from the configuration's file name and numbers, the magnetogram,
     * 	the grid; solved
     * 	\param	cfgFN	the configuration
     * 	\return	false for a file that is missing or does not read (reported)
     */
    bool load(const std::string &cfgFN);

    /*!	\brief the solution by spherical harmonics: the coefficients of an order from a magnetogram, the field they give
     * 	evaluated on the grid, saved
     *
     * 	It would skip the work if its coefficient file existed, but it writes it where no folder is (PS3, deferred), so
     * 	it computes every time.
     * 	\param	filename	the magnetogram
     * 	\param	order		the coefficients' highest order
     * 	\param	r_ss		the source surface's radius, in m
     * 	\param	compResR	the grid's shells
     * 	\return	false for a missing magnetogram, an unset dirData or a magnetogram that does not load
     */
    bool computeKielSHC(const std::string &filename, uint order, hcFloat r_ss, uint compResR);

    /*!	\brief the solution by finite differences (LaplaceSolver::computeSolution(): the GPU in a build with CUDA), saved;
     * 	a grid already stored is loaded instead
     * 	\param	filename	the magnetogram
     * 	\param	optionalID	unused
     * 	\param	r_ss		the source surface's radius, in m
     * 	\param	compResR	the grid's shells
     * 	\param	ell			the source surface's ellipticity, 1 a sphere
     * 	\param	scaleMethod	the remesh's method
     * 	\return	false for a missing magnetogram, an unset dirData, a magnetogram that does not load, a failed or a
     * 			stopped solve (\c progress) - nothing is saved then
     */
    bool computeKielGrid(const std::string &filename, const std::string &optionalID, hcFloat r_ss,
    		uint compResR, hcFloat ell, uint scaleMethod=7);

    /*!	\brief a magnetic mapping at a height - field lines from a grid of start points - loaded if its file exists,
     * 	otherwise computed and saved; its images of polarity, expansion factor and field exported
     * 	\param	height			the height, in m
     * 	\param	maxSinLat		the start points' highest sine of latitude
     * 	\param	numTheta		the start points' latitudes; 0 for the grid's own latitudes and longitudes
     * 	\param	numPhi			their longitudes
     * 	\param	sinLatFormat	whether the latitudes are equally spaced in their sine
     * 	\param	compCoords		whether in the grid's computational coordinates
     * 	\return	false for an unset dirData, a stored mapping that does not load, or a tracing that was stopped
     * 			(\c progress) - nothing is saved then
     */
    bool mapHeightLevel(hcFloat height, hcFloat maxSinLat, uint numTheta, uint numPhi,
    		bool sinLatFormat=true, bool compCoords=true);

    /*!	\brief the name of a mapping's file
     * 	\param	magmap	the mapping
     * 	\return	its path in dirData/{rotation}/ - not the folder mapHeightLevel() writes to (PS3, deferred); empty for an
     * 			unset dirData
     */
    [[nodiscard]] std::string getMagneticMappingFilename(const MagMapping &magmap) const;

    // parked (kept at the gate): the output directory set per solution
    //bool setOutDir(const string &outDir);
		/*!< sets output directory for solution storage															*/

    /*!	\brief mappings at the source surface and the photosphere - in other than computational coordinates the source
     * 	surface's too - and with intermediate heights two between; reports the time taken
     * 	\param	numTheta							the start points' latitudes (mapHeightLevel())
     * 	\param	numPhi								their longitudes
     * 	\param	computeIntermediateHeightLevels	whether the two heights between are mapped
     * 	\param	sinLatFormat						whether the latitudes are equally spaced in their sine
     * 	\param	compCoords							whether in the grid's computational coordinates
     * 	\return	false when a mapping fails
     */
    bool multiMapSolution(	uint numTheta, uint numPhi, bool computeIntermediateHeightLevels,
    						bool sinLatFormat, bool compCoords);

    /*!	\brief parked, not working: a CSSS file evaluated on a grid (SphericalGrid::evaluateCSSS() evaluates the PFSS
     * 	formula with its coefficients), saved and mapped - its description's ellipticity of 0 is refused by the solver,
     * 	so it never gets past the magnetogram (PS11, deferred)
     * 	\param	boundaryFN				the magnetogram
     * 	\param	coeffFN					the CSSS coefficients
     * 	\param	compRadialRes			the grid's shells
     * 	\param	imgThetaRes				the mappings' latitudes
     * 	\param	imgPhiRes				their longitudes
     * 	\param	mapIntermediateHeights	whether heights between are mapped
     */
    void loadAndMapCSSS(const char *boundaryFN, const char *coeffFN,
    		uint compRadialRes, uint imgThetaRes, uint imgPhiRes, bool mapIntermediateHeights);

    /*!	\brief computeKielSHC(), then multiMapSolution()
     * 	\param	filename				the magnetogram
     * 	\param	order					the coefficients' highest order
     * 	\param	r_ss					the source surface's radius, in m
     * 	\param	compResR				the grid's shells
     * 	\param	mapResTheta				the mappings' latitudes
     * 	\param	mapResPhi				their longitudes
     * 	\param	mapIntermediateHeights	whether heights between are mapped
     * 	\return	whether both succeeded
     */
    bool computeAndMapKielSHC(const std::string &filename, uint order, hcFloat r_ss,
    		uint compResR, uint mapResTheta, uint mapResPhi, bool mapIntermediateHeights);

    /*!	\brief computeKielGrid(), then multiMapSolution()
     * 	\param	filename				the magnetogram
     * 	\param	optionalID				unused
     * 	\param	r_ss					the source surface's radius, in m
     * 	\param	compResR				the grid's shells
     * 	\param	mapResTheta				the mappings' latitudes
     * 	\param	mapResPhi				their longitudes
     * 	\param	mapIntermediateHeights	whether heights between are mapped
     * 	\param	ellipticity				the source surface's ellipticity, 1 a sphere
     * 	\param	scaleMethod				the remesh's method
     * 	\return	whether both succeeded
     */
    bool computeAndMapKielGrid(const std::string &filename, const char *optionalID, hcFloat r_ss,
    		uint compResR, uint mapResTheta, uint mapResPhi, bool mapIntermediateHeights,
			hcFloat ellipticity, uint scaleMethod=7);

    /*!	\brief load(), then multiMapSolution()
     * 	\param	filename				the configuration
     * 	\param	mapResTheta				the mappings' latitudes
     * 	\param	mapResPhi				their longitudes
     * 	\param	mapIntermediateHeights	whether heights between are mapped
     * 	\return	whether both succeeded
     */
    bool loadAndMapKielGrid(const std::string &filename, uint mapResTheta, uint mapResPhi, bool mapIntermediateHeights=false);

    /*!	\brief Stanford's coefficients (WSO's, in microtesla) evaluated on a grid for a magnetogram, saved and mapped
     *
     * 	A missing file's message prints the name through %s from a std::string (PS2, deferred); its description's
     * 	ellipticity of 0 is refused by the solver, so it never gets past the magnetogram (PS11, deferred); it records
     * 	no computation date (PS10's sibling, with PS2).
     * 	\param	photFilename			the magnetogram
     * 	\param	StanfordCoeffFilename	the coefficients
     * 	\param	compResR				the grid's shells
     * 	\param	imgThetaRes				the mappings' latitudes
     * 	\param	imgPhiRes				their longitudes
     * 	\param	mapIntermediateHeights	whether heights between are mapped
     * 	\return	false for a missing file, an unset dirData or a magnetogram that does not load
     */
	bool loadAndMapStanfordSHC(const std::string &photFilename, const std::string &StanfordCoeffFilename,
			uint compResR, uint imgThetaRes, uint imgPhiRes, bool mapIntermediateHeights);

// ---------------------------------------------------------------------------------------------------------------
// pfssSolution_batches
// ---------------------------------------------------------------------------------------------------------------

	/*!	\brief computeAndMapKielSHC() of order 9 for every regular file of a directory
	 * 	\param	inDir					the directory of magnetograms
	 * 	\param	r_ss					the source surface's radius, in m
	 * 	\param	compResR				the grid's shells
	 * 	\param	mapResTheta				the mappings' latitudes
	 * 	\param	mapResPhi				their longitudes
	 * 	\param	mapIntermediateHeights	whether heights between are mapped
	 * 	\return	false for a missing directory or an unset dirData
	 */
	bool batchKielSHC(const char *inDir, hcFloat r_ss,
			uint compResR, uint mapResTheta, uint mapResPhi, bool mapIntermediateHeights);

	/*!	\brief computeKielGrid() for every regular file of a directory
	 * 	\param	inDir		the directory of magnetograms
	 * 	\param	r_ss		the source surface's radius, in m
	 * 	\param	resCompR	the grid's shells
	 * 	\param	ellipticity	the source surface's ellipticity, 1 a sphere
	 * 	\return	false for a missing directory or an unset dirData; the files after a stop (\c progress) are left
	 */
	bool batchKielGrid(const std::string &inDir, hcFloat r_ss, uint resCompR, hcFloat ellipticity=1.0);

	/*!	\brief loadAndMapKielGrid() for every configuration in the subfolders of a directory
	 * 	\param	outDir					the directory of solutions, one folder per rotation
	 * 	\param	resMapTheta				the mappings' latitudes
	 * 	\param	resMapPhi				their longitudes
	 * 	\param	mapIntermediateHeights	whether heights between are mapped
	 * 	\return	false for an unset dirData or a missing directory; the solutions after a stop (\c progress) are left
	 */
	bool batchMap(const std::string &outDir, uint resMapTheta, uint resMapPhi, bool mapIntermediateHeights);

	/*!	\brief parked study of the solver's threshold: 30 thresholds from 1E-4 to 1E-1 - its call in an older argument
	 * 	order computes nothing (PS4, deferred)
	 * 	\param	filename		the magnetogram
	 * 	\param	compRadialRes	the grid's shells
	 * 	\param	compThetaRes	unused
	 * 	\param	compPhiRes		unused
	 * 	\param	imgThetaRes		the mappings' latitudes
	 * 	\param	imgPhiRes		their longitudes
	 */
	void paramStudyThresh(const char *filename,
			uint compRadialRes, uint compThetaRes, uint compPhiRes,
			uint imgThetaRes,   uint imgPhiRes);

	/*!	\brief parked study of the source surface's height, at 3 r_sol, for every file of a directory - its call in an
	 * 	older argument order computes nothing (PS4, deferred)
	 * 	\param	inDir			the directory of magnetograms
	 * 	\param	compRadialRes	the grid's shells
	 * 	\param	compThetaRes	unused
	 * 	\param	compPhiRes		unused
	 * 	\param	imgThetaRes		the mappings' latitudes
	 * 	\param	imgPhiRes		their longitudes
	 */
	void paramStudyRss(const char *inDir,
			uint compRadialRes, uint compThetaRes, uint compPhiRes,
			uint imgThetaRes,   uint imgPhiRes);

	void paramStudyRes();	/*!< \brief parked study of the grid's shells: 10 to 45, ellipticity 2, on CR 2066's MDI magnetogram	*/

	/*!	\brief parked study of the remesh's eight methods - its call in an older argument order computes nothing (PS4)
	 * 	\param	filename	the magnetogram
	 */
	void paramStudyScaleMethod(const char *filename);

	/*!	\brief parked study of the grid's shells, 10 to 39 - its calls in an older argument order compute nothing (PS4)
	 * 	\param	filename	the magnetogram
	 */
	void paramStudyRadialRes(const char *filename);

	/*!	\brief parked comparison of the analytic field with the grid's interpolation - it calls exit(1) on its first file
	 * 	(PS5, deferred)
	 * 	\param	inDir	the directory of magnetograms
	 */
	void compareAnaInter(const char *inDir);

	/*!	\brief parked comparison of the orders 5 to 35 of the solution by spherical harmonics
	 * 	\param	photFilename			the magnetogram
	 * 	\param	r_ss					the source surface's radius, in m
	 * 	\param	compRadialRes			the grid's shells
	 * 	\param	imgThetaRes				the mappings' latitudes
	 * 	\param	imgPhiRes				their longitudes
	 * 	\param	mapIntermediateHeights	whether heights between are mapped
	 */
	void compareSHCorders(const std::string &photFilename, hcFloat r_ss,
			uint compRadialRes, uint imgThetaRes, uint imgPhiRes, bool mapIntermediateHeights=false);

	/*!	\brief parked comparison of radial distributions - it solves without a magnetogram and names its files with an
	 * 	uninitialised buffer (PS5, deferred)
	 * 	\param	inDir			the directory of the magnetogram synop_Ml_0.2046.fits
	 * 	\param	compRadialRes	the grid's shells
	 * 	\param	compThetaRes	the images' latitudes
	 * 	\param	compPhiRes		unused
	 * 	\param	imgThetaRes		the mappings' latitudes
	 * 	\param	imgPhiRes		their longitudes
	 */
	void compareRdist(const char *inDir,
			uint compRadialRes, uint compThetaRes, uint compPhiRes,
			uint imgThetaRes,   uint imgPhiRes);

	/*!	\brief parked comparison of the solution by spherical harmonics, Stanford's and the grid's - the grid's call
	 * 	passes the ellipticity 0, refused (PS4, deferred)
	 * 	\param	photFilename			the magnetogram
	 * 	\param	StanfordCoeffFilename	Stanford's coefficients
	 * 	\param	compRadialRes			the grid's shells
	 * 	\param	compThetaRes			unused
	 * 	\param	compPhiRes				unused
	 * 	\param	rDistribution			unused
	 * 	\param	geomIncFactor			unused
	 * 	\param	imgThetaRes				the mappings' latitudes
	 * 	\param	imgPhiRes				their longitudes
	 * 	\param	mapIntermediateHeights	whether heights between are mapped
	 */
	void compare2Stanford(const char *photFilename, const char *StanfordCoeffFilename,
			uint compRadialRes, uint compThetaRes, uint compPhiRes, bool rDistribution,
			hcFloat geomIncFactor, uint imgThetaRes, uint imgPhiRes, bool mapIntermediateHeights);

	/*!	\brief parked: EUV brightness at the field lines' footpoints, against random pixels and open against closed field
	 * 	lines, for the rotation's EIT or AIA maps; a summary file, and dirData/footpointData appended
	 * 	\param	latThresh	the highest latitude considered, in rad
	 * 	\return	false without a solution, with a summary already there, without EUV data for the rotation
	 */
	bool footpointAnalysis(hcFloat latThresh=INFINITY);

	/*!	\brief parked: a solution and its footpointAnalysis() for every magnetogram of a directory whose rotation has EUV
	 * 	data and no summary yet
	 * 	\param	inDir		the directory of magnetograms
	 * 	\param	r_ss		the source surface's radius, in m
	 * 	\param	compResR	the grid's shells
	 * 	\param	solutionMethod	METH_NUMERIC or METH_ELLIPTICAL by finite differences, METH_SHC by spherical harmonics
	 * 	\param	ellipticity	the source surface's ellipticity
	 * 	\param	orderSHC	the coefficients' highest order
	 * 	\param	latThresh	the highest latitude considered, in rad
	 * 	\return	false for a missing directory, an unset dirData, a magnetogram that does not load, another method
	 */
	bool batchFootpointAnalysis(	const std::string &inDir, hcFloat r_ss, uint compResR, methodID solutionMethod,
									hcFloat ellipticity, uint orderSHC, hcFloat latThresh=INFINITY);

	/*!	\brief parked: footpointAnalysis() for every stored solution whose rotation has EUV data and no summary yet
	 * 	\param	latThresh	the highest latitude considered, in rad
	 * 	\return	false for an unset dirData
	 */
	bool batchFootpointAnalysisAllComputed(hcFloat latThresh=INFINITY);

// ---------------------------------------------------------------------------------------------------------------
// GUI functions
// ---------------------------------------------------------------------------------------------------------------
#ifdef GUI
	/*!	\brief a footpoint analysis's line added to a file of them, replacing its equal
	 * 	\param	fn		the file, created with its folders
	 * 	\param	data	the analysis
	 * 	\return	true
	 */
	static bool insertFootpointData(const std::string &fn, const FootpointData &data);

	/*!	\brief parked: one EUV map's analysis for footpointAnalysis() - images of its footpoints and open and closed
	 * 	field lines, their statistics; the random sample's draw is not kept inside a finite latitude limit (PS7, open)
	 * 	\param	id			the map's wavelength
	 * 	\param	euv			the map, normalised
	 * 	\param	EIT			whether EIT's (linear in latitude to 83 degrees) or AIA's
	 * 	\param	latThresh	the highest latitude considered, in rad
	 * 	\param	mapBack		the mapping down from the source surface
	 * 	\param	mapForw		the mapping up from the photosphere
	 * 	\param	retval		the analysis
	 * 	\return	false without a solution
	 */
    bool EUVanalysis(	euvID id, hcImageFITS &euv, bool EIT, hcFloat latThresh,
						MagMapping &mapBack, MagMapping &mapForw, FootpointData &retval) const;

	/*!	\brief parked: declared only - its definition is commented out (kept at the gate)
	 * 	\param	dates			the dates
	 * 	\param	solarRotAxis	the sun's axis
	 * 	\param	compResR		the grid's shells
	 * 	\param	mapResTheta		the mappings' latitudes
	 * 	\param	mapResPhi		their longitudes
	 * 	\param	coronagraph		the coronagraph
	 * 	\param	euv				the EUV imager
	 * 	\param	ellipticity		the source surface's ellipticity
	 * 	\return	whether it succeeded
	 */
	bool batchCoronagraphAnalysis(hcSortedList<hcDate> &dates, const hcObliquity &solarRotAxis,
			uint compResR, uint mapResTheta, uint mapResPhi, Imager &coronagraph, Imager &euv, hcFloat ellipticity);

	/*!	\brief parked: declared only - its definition is commented out (kept at the gate)
	 * 	\param	corImg		the coronagraph
	 * 	\param	width		the image's width, in pixels
	 * 	\param	height		its height
	 * 	\param	clipRadius	the view's radius around the sun, in m
	 * 	\param	date		the date
	 * 	\param	fnLOS		the line-of-sight field's file
	 * 	\param	fnImgCor	the coronagraph image's file
	 * 	\return	whether it succeeded
	 */
	bool createWhitelightCorona(Imager &corImg, uint width, uint height, hcFloat clipRadius,
			hcDate date, std::string fnLOS, std::string fnImgCor);

	// parked (kept at the gate): the Imager version, commented out in the source too
	//bool createProjectedView(Imager &corImg, uint width, uint height, uint numMaglX, uint numMaglY,
	//		Imager &photImg, const hcObliquity &solarRotAxis, hcFloat clipRadius, const hcDate &date, bool forwardMap);

	/*!	\brief parked: the field lines of a mapping drawn as seen from 15 r_sol, over an eclipse photograph; a bitmap and
	 * 	an information file in ../data/images/{rotation}/
	 * 	\param	corImg			the coronagraph's image, for the occulter
	 * 	\param	width			the image's width, in pixels
	 * 	\param	height			its height
	 * 	\param	numMaglX		the mapping's longitudes
	 * 	\param	numMaglY		its latitudes
	 * 	\param	photImg			unused
	 * 	\param	solarRotAxis	the sun's axis
	 * 	\param	clipRadius		the view's radius around the sun, in m
	 * 	\param	date			the date
	 * 	\param	forwardMap		whether the mapping goes up from the photosphere
	 * 	\return	false for a stored mapping that does not load
	 */
	bool createProjectedView(hcImageRGBA &corImg, uint width, uint height, uint numMaglX, uint numMaglY,
			hcImageRGBA &photImg, const hcObliquity &solarRotAxis, hcFloat clipRadius, const hcDate &date, bool forwardMap);
#endif

// ---------------------------------------------------------------------------------------------------------------
// pfssSolution_batches end
// ---------------------------------------------------------------------------------------------------------------

    void dump() const;			/*!< \brief prints the description to stdout											*/

private:

    /*!	\brief lists the configuration in the superconfig, once, the others kept
     * 	\return	false when the superconfig's folders cannot be made
     */
    bool insertSolutionInSuperConfig() const;

};

/*!	\brief parked: a rescaled EUV map compared pixel by pixel with its original; images written to the working folder.
 * 	Leaks, and fills 200 slots per output pixel unchecked (PS8, open)
 * 	\param	fn	the EUV map
 */
void rescaleAnalysis(const std::string &fn);

#endif
