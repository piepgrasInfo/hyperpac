#ifndef EUV_H
#define EUV_H

#include "engine/hcImageFITS.h"
#include "engine/hcSortedList.h"


#ifdef GUI
#include "engine/hcSSObjects.h"
#include "engine/hcStarSystem.h"
#include "src/DPFSSsolution.h"
#include "src/DMagMapping.h"
#include "src/helioMagfield.h"
#include "engine/hcCamera.h"
#include "engine/hcSet.h"
#include "engine/hcTime.h"
#include "src/carRotInfo.h"
#include "src/enum.h"
#include "src/pfssSolution.h"
#endif

/*!	\file
 * 	\brief synoptic EUV maps, and - GUI, parked - EIT's maps as spheres in the star system, with field lines
 *
 * 	EUVdata is a synoptic EUV map read from a FITS file named after its rotation and wavelength - CR2100_193.fits,
 * 	EIT's CR1975_195A_a.fits - which pfssSolution's EUV footpoint analysis compares with a solution's field lines.
 * 	The GUI classes show EIT's maps as spheres around the Sun in the star system and map a solution's field lines up
 * 	to them: an EITcontainer of EITobservations, four DEUVdata spheres each, a solution's mapping an
 * 	EUVmapSolution. Parked - InterplanetaryMagField's container is commented out - and fixed so it would work (EU3,
 * 	EU4, EU5). The plan and report are under refactor/units/src/euv/.
 */

/*!	\brief a synoptic EUV map of one rotation at one wavelength
 *
 * 	A value: copies hold their own pixels. A pixel below zero - no data - is read as 1E-20, which the analysis skips.
 */
class EUVdata{
public:

	uint crNum			= 0;					/*!< \brief the Carrington rotation; 0 for no map							*/
	hcImageFITS data;							/*!< \brief the map: longitude across, latitude up						*/
	uint wavelength		= 0;					/*!< \brief the wavelength, Angstrom; 0 for no map							*/
	hcFloat height		= 0.0;					/*!< \brief where above the photosphere the light comes from, m: 1300 km for
													every wavelength (TODO: each its own)									*/

	EUVdata() = default;						/*!< \brief no map															*/

	/*!	\brief a map read from its file
	 * 	\param	filename	the FITS file, named CRnnnn_www...fits; one that is none is reported, no map
	 */
	explicit EUVdata(const std::string &filename);

	void initNULL();							/*!< \brief no map, its pixels gone										*/
	void clear();								/*!< \brief as initNULL()													*/

	/*!	\brief reads a map: the rotation and wavelength from its name, the pixels from the file
	 * 	\param	filename	the FITS file, named CRnnnn_www...fits
	 * 	\return	false, reported, for a missing file or a name that is no map's; then no map
	 */
	bool init(const std::string &filename);

	void dump() const;							/*!< \brief prints the wavelength and the image to stdout					*/
};

#ifdef GUI
/*!	\brief a solution's field lines mapped up to an EUV map's height, drawn
 *
 * 	The mapping is read from the solution's mapping file at that height if there is one, else computed and written.
 * 	Names the solution and the map, owns neither; neither copyable nor default-constructible.
 */
class EUVmapSolution{
public:

	DMagMapping magmap;							/*!< \brief the field lines at the map's height, 10 x 20, sine latitude	*/
	DPFSSsolution *solution	= nullptr;			/*!< \brief the solution mapped; not owned									*/
	EUVdata *euv			= nullptr;			/*!< \brief the map whose height it is; not owned							*/

	EUVmapSolution() = delete;									/*!< \brief a mapping needs its solution and map	*/
	EUVmapSolution(const EUVmapSolution &other) = delete;		/*!< \brief not copyable							*/

	/*!	\brief the solution's field lines at the map's height
	 * 	\param	compared	the solution
	 * 	\param	map			the EUV map
	 */
	EUVmapSolution(DPFSSsolution &compared,
				   EUVdata &map);

	EUVmapSolution &operator=(const EUVmapSolution &other) = delete;	/*!< \brief not copyable	*/
	EUVmapSolution(EUVmapSolution &&other) = delete;					/*!< \brief not movable	*/
	EUVmapSolution &operator=(EUVmapSolution &&other) = delete;		/*!< \brief not movable	*/

	~EUVmapSolution();							/*!< \brief forgets the solution and the map								*/

	void initNULL();							/*!< \brief no solution, no map											*/
	void clear();								/*!< \brief as initNULL()													*/

	/*!	\brief maps the solution's field lines to the map's height, as the constructor
	 * 	\param	compared	the solution
	 * 	\param	map			the EUV map
	 */
	void init(DPFSSsolution &compared,
			  EUVdata &map);
};

/*!	\brief an EUV map as a sphere around the Sun at its height, with solutions' field lines mapped to it
 *
 * 	A body of the star system (hcPlanet). Owns its map and its mappings; neither copyable nor default-constructible.
 */
class DEUVdata : public hcPlanet{
public:

	EUVdata euv;								/*!< \brief the map													*/
	hcSetStorage<EUVmapSolution> solutions;		/*!< \brief the solutions mapped to it; owned							*/

	DEUVdata() = delete;									/*!< \brief a sphere needs its map				*/
	DEUVdata(const DEUVdata &other) = delete;				/*!< \brief not copyable						*/

	/*!	\brief the sphere of a map
	 * 	\param	euvFN	the map's file; one that is no map is reported, and the sphere has none
	 */
	explicit DEUVdata(const std::string &euvFN);

	~DEUVdata() override;						/*!< \brief takes its mappings out of the sphere							*/

	DEUVdata &operator=(const DEUVdata &other) = delete;	/*!< \brief not copyable						*/
	DEUVdata(DEUVdata &&other) = delete;					/*!< \brief not movable						*/
	DEUVdata &operator=(DEUVdata &&other) = delete;		/*!< \brief not movable						*/

	void initNULL();							/*!< \brief nothing to reset												*/
	void clear();								/*!< \brief takes its mappings out of the sphere							*/

	/*!	\brief reads the map and makes the sphere at its height
	 * 	\param	euvFN	the map's file
	 * 	\return	false, reported, when it is no map: then no sphere
	 */
	bool init(const std::string &euvFN);

	/*!	\brief reads the map
	 * 	\param	filename	the map's file
	 * 	\return	whether it was read
	 */
	bool loadEUV(const std::string &filename);

	/*!	\brief maps a solution's field lines to the sphere, shown
	 * 	\param	solution	the solution
	 * 	\return	the mapping's slot in \c solutions
	 */
	int appendSolution(DPFSSsolution &solution);

	/*!	\brief turns the sphere to the date, as the Sun turns, and the first solution's field lines with it
	 * 	\param	date	the date
	 * 	\param	scaler	the system's scale, as hcPlanet::update
	 * 	\param	cam		the camera, as hcPlanet::update
	 */
	void update(const hcDate &date, double scaler=1.0, hcCamera3D *cam=nullptr) override;

	void dump() const;							/*!< \brief prints that it is one to stdout								*/
};

/*!	\brief EIT's four maps of a rotation - 171, 195, 284, 304 Angstrom - as spheres in the star system
 *
 * 	A sphere is made for each map that loads, from its directory, and appended to the system, which draws and owns
 * 	it; clear() and the destructor take them out again. Observations compare and sort by rotation. Neither copyable
 * 	nor default-constructible; the system must outlive it.
 */
class EITobservation{
public:

	crInfo rotInfo;								/*!< \brief the rotation												*/
	hcStarSystem *starSystem	= nullptr;		/*!< \brief the system its spheres are in; not owned					*/
	DEUVdata *w171				= nullptr;		/*!< \brief the 171 A sphere, the system's; null without its map		*/
	DEUVdata *w195				= nullptr;		/*!< \brief the 195 A sphere										*/
	DEUVdata *w284				= nullptr;		/*!< \brief the 284 A sphere										*/
	DEUVdata *w304				= nullptr;		/*!< \brief the 304 A sphere										*/

	EITobservation() = delete;									/*!< \brief an observation needs its system		*/
	EITobservation(const EITobservation &other) = delete;		/*!< \brief not copyable							*/

	/*!	\brief a rotation's spheres in a system
	 * 	\param	system		the star system, which takes the spheres over; none: no spheres
	 * 	\param	crNum		the rotation
	 * 	\param	directory	where EIT's maps are, named CRnnnn_wwwA_c.fits
	 */
	EITobservation(hcStarSystem *system,
				   uint crNum,
				   const std::string &directory = "../data/photMaps/eit/");

	~EITobservation();							/*!< \brief takes its spheres out of the system, which destroys them		*/

	EITobservation &operator=(const EITobservation &other) = delete;	/*!< \brief not copyable		*/
	EITobservation(EITobservation &&other) = delete;					/*!< \brief not movable		*/
	EITobservation &operator=(EITobservation &&other) = delete;		/*!< \brief not movable		*/

	/*!	\brief whether two are of the same rotation \param other the other \return whether						*/
	[[nodiscard]] bool operator==(const EITobservation &other) const;
	/*!	\brief whether this rotation is later \param other the other \return whether							*/
	[[nodiscard]] bool operator>(const EITobservation &other) const;
	/*!	\brief whether this rotation is not earlier \param other the other \return whether					*/
	[[nodiscard]] bool operator>=(const EITobservation &other) const;
	/*!	\brief whether this rotation is earlier \param other the other \return whether						*/
	[[nodiscard]] bool operator<(const EITobservation &other) const;
	/*!	\brief whether this rotation is not later \param other the other \return whether						*/
	[[nodiscard]] bool operator<=(const EITobservation &other) const;

	void initNULL();							/*!< \brief no system, no spheres - forgotten, not removed				*/
	void clear();								/*!< \brief takes the spheres out of the system, which destroys them		*/

	/*!	\brief makes a rotation's spheres in a system, as the constructor
	 * 	\param	system		the star system
	 * 	\param	crNum		the rotation
	 * 	\param	directory	where EIT's maps are
	 */
	void init(hcStarSystem *system,
			  uint crNum,
			  const std::string &directory = "../data/photMaps/eit/");

	/*!	\brief shows or hides a wavelength's sphere
	 * 	\param	id			the wavelength; others are ignored
	 * 	\param	visibility	whether it is drawn
	 */
	void setVisibility(euvID id, bool visibility);

	/*!	\brief the solution's EUV footpoint analysis (PFSSsolution::footpointAnalysis), at its own resolution
	 * 	\param	solution	the solution
	 * 	\param	numTheta	not passed on
	 * 	\param	numPhi		not passed on
	 * 	\return	the analysis's
	 */
	bool footpointAnalysis(PFSSsolution &solution, uint numTheta, uint numPhi);

	void dump() const;							/*!< \brief prints the rotation to stdout									*/
};

/*!	\brief the EIT observations of a star system, one per rotation, sorted by rotation; owned
 *
 * 	Neither copyable nor default-constructible; the system must outlive it.
 */
class EITcontainer : public hcSortedListStorage<EITobservation>
{
public:

	hcStarSystem *starSystem	= nullptr;		/*!< \brief the system the spheres are in; not owned					*/

	EITcontainer() = delete;									/*!< \brief a container needs its system		*/
	EITcontainer(const EITcontainer &other) = delete;			/*!< \brief not copyable						*/

	/*!	\brief no observations yet, for a system
	 * 	\param	system	the star system
	 */
	explicit EITcontainer(hcStarSystem *system);

	~EITcontainer() override;					/*!< \brief its observations destroyed, their spheres out of the system	*/

	EITcontainer &operator=(const EITcontainer &other) = delete;	/*!< \brief not copyable		*/
	EITcontainer(EITcontainer &&other) = delete;					/*!< \brief not movable		*/
	EITcontainer &operator=(EITcontainer &&other) = delete;		/*!< \brief not movable		*/

	void initNULL();							/*!< \brief nothing to reset												*/
	void clear();								/*!< \brief nothing to clear												*/

	/*!	\brief sets the system
	 * 	\param	system	the star system
	 */
	void init(hcStarSystem *system);

	/*!	\brief an observation for each rotation the field has a solution of
	 * 	\param	magfield	the Sun's field
	 */
	void appendObservedRotations(HelioMagfield *magfield);

	/*!	\brief an observation of a rotation, unless there is one
	 * 	\param	crNum	the rotation
	 * 	\return	false when there is one
	 */
	bool appendObservation(uint crNum);

	/*!	\brief shows or hides a rotation's sphere of a wavelength
	 * 	\param	crNum		the rotation
	 * 	\param	id			the wavelength
	 * 	\param	visibility	whether it is drawn
	 * 	\return	false when the rotation is not observed
	 */
	bool setVisibility(	uint crNum,
						euvID id,
						bool visibility);

	/*!	\brief the footpoint analysis of the solution's rotation, if observed
	 * 	\param	solution	the solution
	 * 	\param	numTheta	passed to the observation
	 * 	\param	numPhi		passed to the observation
	 * 	\return	false, reported, when its rotation is not observed
	 */
	bool footpointAnalysis(PFSSsolution &solution, uint numTheta, uint numPhi);

	void dump() const;							/*!< \brief prints the observations' rotations to stdout					*/
};
#endif

#endif
