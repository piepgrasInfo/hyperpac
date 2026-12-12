#ifndef HELIOMAGFIELD_H
#define HELIOMAGFIELD_H

#include "engine/hcSSObjects.h"

#include "src/DPFSSsolution.h"
#include "src/carRotInfo.h"
#include "engine/hcCamera.h"
#include "engine/hcSet.h"
#include "engine/hcTime.h"
#include "src/enum.h"

class hcProgress;

/*!	\file
 * 	\brief the Sun of the star-system scene with its PFSS solutions, one of them shown for the scene's date
 *
 * 	Scene 2's star system holds one; the DPFSSsolutions it loads draw themselves on it. The plan and the report are
 * 	under refactor/units/src/helioMagfield/.
 */

/*!	\brief the Sun - a planet of the star system, "Sun_h", its mass, radius and rotation axis (Explanatory Supplement
 * 	1992) - carrying PFSS solutions filed by Carrington rotation and observatory
 *
 * 	**Solutions.** \c solutions owns them; \c crInfo files each under its rotation and observatory by its slot;
 * 	\c activeSolutionPtr points into \c solutions at the one shown - the preferred observatory's for the date's rotation,
 * 	another of the rotation's without it, none for a rotation without one - and only that one is visible.
 *
 * 	**Work folder.** The PFSS data folder (scene 2: ../data/PFSS): made with its \c output folder if missing; the solutions'
 * 	files are found from it, the Sun's texture next to its parent.
 *
 * 	Made with its work folder only; not copied (HM1: the other constructors ended the program). Not thread-safe.
 */
class HelioMagfield : public hcPlanet{
public:

    // parked (kept at the gate): the folder as a char array
    //char workDir[1000];
	std::string workDir;						/*!< \brief the PFSS data folder										*/
    crInfoList crInfo;                      	/*!< \brief the solutions filed by rotation and observatory - their slots in \c solutions	*/
    originID preferredObservatory = ORIGIN_WSO;	/*!< \brief whose solution is shown when the rotation has several	*/

    DPFSSsolution *activeSolutionPtr = nullptr;	/*!< \brief the solution shown: a view into \c solutions, none for the date's rotation	*/
    hcSetStorage<DPFSSsolution> solutions;  	/*!< \brief the loaded solutions; owned								*/

    HelioMagfield() = delete;                   /*!< \brief not made without a work folder (HM1: it ended the program)	*/
    HelioMagfield(const HelioMagfield &other) = delete;	/*!< \brief not copied (HM1)						*/

    /*!	\brief the Sun with no solution yet, its work folder (and the folder's output folder) made if missing
     * 	\param	workDirIn	the PFSS data folder
     */
    explicit HelioMagfield(const std::string &workDirIn);

    HelioMagfield &operator=(const HelioMagfield &other) = delete;	/*!< \brief not copied (HM1)		*/

    /*!	\brief computes a PFSS solution (2.5 solar radii, 35 shells) for each magnetogram in a folder, maps the
     * 	solutions in dirData/PFSS/output at the overlay's resolution, and makes the maps a loaded solution draws
     * 	(DPFSSsolution::precomputeDisplayMaps()); what is stored already is not computed again. The rest is parked.
     *
     * 	Draws nothing and needs no GL context: scene 2 runs it on a thread of its own (key X), the program's
     * 	\c --compute without a window. Not to be run twice at once: both would write the same files.
     * 	\param	inDir		the magnetograms' folder
     * 	\param	progress	started with five steps a magnetogram - the solve, two mappings, two maps to draw -, told
     * 						about each, finished at the end, and asked whether to stop; none: not reported, not stopped
     * 	\return	whether it ran to its end: false when it was stopped
     */
    static bool batchRotationComputing(const std::string &inDir, hcProgress *progress = nullptr);

    /*!	\brief the magnetograms batchRotationComputing() would work on
     * 	\param	inDir	the magnetograms' folder
     * 	\return	how many regular files it holds; 0 for a folder that is not there
     */
    [[nodiscard]] static uint numMagnetograms(const std::string &inDir);

    /*!	\brief a precomputed solution loaded, filed under its rotation and observatory, made visible
     * 	\param	fn	its configuration file
     * 	\return	false, reported, when it does not load - not filed
     */
    bool loadSolutionFromConfigFile(const std::string &fn);

    /*!	\brief every solution the superconfig lists loaded (HM5: the last too without a final newline) unless it is
     * 	loaded already - its configuration file's name says so -; the first loaded made active if none is
     * 	\return	false, reported, without a superconfig (getFilename_superconfig())
     */
    bool loadSolutionsFromSuperconfig();

    /*!	\brief the fallback when the preferred observatory has no solution for the rotation: the first of WSO's, KPVT's,
     * 	GONG's, MDI's, HMI's, MDI's daily maps' and the program's own (HM4)
     * 	\param	listEl	the rotation's filing
     * 	\return	that solution; none when the rotation has none
     */
    DPFSSsolution *getRandomSolutionFromListElement(const crListElement &listEl);

    /*!	\brief the next or the previous of the date's rotation's solutions made active, wrapping round - WSO's, KPVT's,
     * 	MDI's, MDI's daily maps', GONG's and HMI's, in that order (not the program's own); nothing with fewer than two;
     * 	for a date whose rotation has nothing filed, the active solution hidden and none active
     * 	\param	date	the date, for its rotation
     * 	\param	dir		forward (true) or back
     */
    void toggleSolutions(const hcDate &date, bool dir);

    /*!	\brief the active solution for a date: kept while it is the date's rotation's, else the preferred observatory's,
     * 	else the fallback's; none for a rotation without solutions - the old one hidden, the new one shown
     * 	\param	date	the date
     */
    void determineActiveSolution(const hcDate &date);

    /*!	\brief the planet updated, the active solution chosen for the date, its grid and maps turned with the Sun
     * 	\param	time	the scene's date
     * 	\param	scaler	hcPlanet's size scaler
     * 	\param	cam		hcPlanet's camera, or none
     */
    void update(const hcDate &time, double scaler=1.0, hcCamera3D *cam=nullptr) override;

    /*!	\brief does nothing: the scene's keys for it (the application calls it)
     * 	\param	window	the window, unused
     */
    void control(GLFWwindow *window) const;
};

#endif // HELIOMAGFIELD_H
