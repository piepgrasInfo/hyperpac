#ifndef FILENAMES_H
#define FILENAMES_H

#include "src/enum.h"
#include "src/pfssSolutionInfo.h"

#include <string>

/*!	\file
 * 	\brief the names of the PFSS project's files: solutions, magnetic mappings, EUV maps, analyses
 *
 * 	A solution is named by its parameters, and the name is read back into them:
 *
 * 		2100_WSO_Kiel_PFSS2.50_GridSph_35x87x175_
 *
 * 	is Carrington rotation 2100, WSO's magnetogram (a daily map's ID follows the observatory: MDIDAILY00012345),
 * 	the group that computed it, the model and its source surface in solar radii, the method (GridSph, GridEll with
 * 	its ellipticity, SHC with its order) and the grid points r x theta x phi. The solution's files add an ending
 * 	to it; a magnetic mapping adds its grid, height, coordinates and resolution - SinLatMap1.50comp_res90x180 -
 * 	and lives under dirData/PFSS/output/CR/. Every name is checked against the pattern that reads it back; one
 * 	that does not read back throws std::logic_error. The directories are the globals \c dirData and \c dirConfig.
 *
 * 	Seventeen of the functions are not called today - parked, kept as decided (refactor/units/src/filenames/).
 * 	Not thread-safe while setConfig() changes the directories.
 */

// ---------------------------------------------------------------------------------------------------------------
// configuration
// ---------------------------------------------------------------------------------------------------------------

extern std::string dirData;		/*!< \brief the data directory, "../data/" - the program runs from bin/		*/
extern std::string dirConfig;	/*!< \brief the configuration directory, "../config/"						*/

/*!	\brief reads the data and configuration directories from a file: lines "dirData <dir>", "dirConfig <dir>".
 * 		   The data directory is made if missing. Parked: main.cpp's --config option, which called it, is gone
 * 	\param	filename	the configuration file
 * 	\return	false, reported, for a missing file or entry, a data directory that cannot be made, or a
 * 			configuration directory that does not exist
 */
bool setConfig(const std::string &filename);

/*!	\brief the list of Carrington rotations to work on
 * 	\return	dirConfig/crlist
 */
[[nodiscard]] std::string getFilename_crlist();

// ---------------------------------------------------------------------------------------------------------------
// directories
// ---------------------------------------------------------------------------------------------------------------

/*!	\brief where a rotation's synoptic EUV maps are: EIT's until rotation 2055, AIA's after
 * 	\param	crNum	the Carrington rotation
 * 	\return	../data/photMaps/eit/ or ../data/photMaps/aia/
 */
[[nodiscard]] std::string getDir_EUVdata(uint crNum);

// ---------------------------------------------------------------------------------------------------------------
// PFSS filenames
// ---------------------------------------------------------------------------------------------------------------

/*!	\brief a solution's name, which its files begin with (the file's description says how it reads)
 * 	\param	info	the solution
 * 	\return	the name, ending in '_'; "", reported, for a daily ID of more than eight digits
 * 	\throws	std::logic_error	when the name does not read back (an unknown model or method)
 */
[[nodiscard]] std::string getFilename_pfssSolutionInfo(const PFSSsolutionInfo &info);

/*!	\brief a solution's configuration
 * 	\param	info	the solution
 * 	\return	its name and "config.cfg"
 */
[[nodiscard]] std::string getFilename_pfssSolutionConfig(const PFSSsolutionInfo &info);

/*!	\brief a solution's grid, binary
 * 	\param	info	the solution
 * 	\return	its name and "grid.bin"
 */
[[nodiscard]] std::string getFilename_pfssSolutionBin(const PFSSsolutionInfo &info);

/*!	\brief a solution's spherical harmonic coefficients
 * 	\param	info	the solution
 * 	\return	its name and "harm.coeff"
 */
[[nodiscard]] std::string getFilename_harmonicCoeff(const PFSSsolutionInfo &info);

/*!	\brief a solution's synoptic magnetogram, as the solution keeps it
 * 	\param	info	the solution
 * 	\return	its name and "synPhotMagfield.fits"
 */
[[nodiscard]] std::string getFilename_photMagfield(const PFSSsolutionInfo &info);

/*!	\brief a solution's magnetic mapping at a height, binary
 * 	\param	info			the solution
 * 	\param	height			the mapping's height above the Sun's centre, m
 * 	\param	sinLatFormat	whether its grid is equidistant in sine latitude (SinLat) or latitude (LinLat)
 * 	\param	compCoords		whether it is in computational (comp) or world coordinates (world)
 * 	\param	resTheta		its points in theta
 * 	\param	resPhi			its points in phi
 * 	\return	dirData/PFSS/output/CR/, the solution's name, the mapping's, ".map"
 * 	\throws	std::logic_error	when the name does not read back
 */
[[nodiscard]] std::string getFilename_magMappingBin(	const PFSSsolutionInfo &info, hcFloat height,
									bool sinLatFormat, bool compCoords, uint resTheta, uint resPhi);

/*!	\brief a magnetic mapping's ASCII; parked
 * 	\param	info			the solution
 * 	\param	height			the mapping's height above the Sun's centre, m
 * 	\param	sinLatFormat	whether its grid is equidistant in sine latitude (SinLat) or latitude (LinLat)
 * 	\param	compCoords		whether it is in computational (comp) or world coordinates (world)
 * 	\param	resTheta		its points in theta
 * 	\param	resPhi			its points in phi
 * 	\return	as getFilename_magMappingBin(), ending ".asc"
 */
[[nodiscard]] std::string getFilename_magMappingASCII(	const PFSSsolutionInfo &info, hcFloat height,
									bool sinLatFormat, bool compCoords, uint resTheta, uint resPhi);

/*!	\brief a magnetic mapping's polarity image
 * 	\param	info			the solution
 * 	\param	height			the mapping's height above the Sun's centre, m
 * 	\param	sinLatFormat	whether its grid is equidistant in sine latitude (SinLat) or latitude (LinLat)
 * 	\param	compCoords		whether it is in computational (comp) or world coordinates (world)
 * 	\param	resTheta		its points in theta
 * 	\param	resPhi			its points in phi
 * 	\return	as getFilename_magMappingBin(), ending ".bmp"
 */
[[nodiscard]] std::string getFilename_magMappingImg(	const PFSSsolutionInfo &info, hcFloat height,
									bool sinLatFormat, bool compCoords, uint resTheta, uint resPhi);

/*!	\brief a magnetic mapping's footpoint image; parked
 * 	\param	info			the solution
 * 	\param	height			the mapping's height above the Sun's centre, m
 * 	\param	sinLatFormat	whether its grid is equidistant in sine latitude (SinLat) or latitude (LinLat)
 * 	\param	compCoords		whether it is in computational (comp) or world coordinates (world)
 * 	\param	resTheta		its points in theta
 * 	\param	resPhi			its points in phi
 * 	\return	as getFilename_magMappingBin(), ending "_foot.bmp"
 */
[[nodiscard]] std::string getFilename_magMappingFootImg(	const PFSSsolutionInfo &info, hcFloat height,
										bool sinLatFormat, bool compCoords, uint resTheta, uint resPhi);

/*!	\brief a magnetic mapping's flux tube expansion factors
 * 	\param	info			the solution
 * 	\param	height			the mapping's height above the Sun's centre, m
 * 	\param	sinLatFormat	whether its grid is equidistant in sine latitude (SinLat) or latitude (LinLat)
 * 	\param	compCoords		whether it is in computational (comp) or world coordinates (world)
 * 	\param	resTheta		its points in theta
 * 	\param	resPhi			its points in phi
 * 	\return	as getFilename_magMappingBin(), ending "_expansion.fits"
 */
[[nodiscard]] std::string getFilename_magMappingExpansion(	const PFSSsolutionInfo &info, hcFloat height,
										bool sinLatFormat, bool compCoords, uint resTheta, uint resPhi);

/*!	\brief a magnetic mapping's radial field
 * 	\param	info			the solution
 * 	\param	height			the mapping's height above the Sun's centre, m
 * 	\param	sinLatFormat	whether its grid is equidistant in sine latitude (SinLat) or latitude (LinLat)
 * 	\param	compCoords		whether it is in computational (comp) or world coordinates (world)
 * 	\param	resTheta		its points in theta
 * 	\param	resPhi			its points in phi
 * 	\return	as getFilename_magMappingBin(), ending "_br.fits"
 */
[[nodiscard]] std::string getFilename_magMappingMagfield_r(const PFSSsolutionInfo &info, hcFloat height,
										bool sinLatFormat, bool compCoords, uint resTheta, uint resPhi);

/*!	\brief a magnetic mapping's meridional field
 * 	\param	info			the solution
 * 	\param	height			the mapping's height above the Sun's centre, m
 * 	\param	sinLatFormat	whether its grid is equidistant in sine latitude (SinLat) or latitude (LinLat)
 * 	\param	compCoords		whether it is in computational (comp) or world coordinates (world)
 * 	\param	resTheta		its points in theta
 * 	\param	resPhi			its points in phi
 * 	\return	as getFilename_magMappingBin(), ending "_bt.fits"
 */
[[nodiscard]] std::string getFilename_magMappingMagfield_t(const PFSSsolutionInfo &info, hcFloat height,
										bool sinLatFormat, bool compCoords, uint resTheta, uint resPhi);

/*!	\brief a magnetic mapping's zonal field
 * 	\param	info			the solution
 * 	\param	height			the mapping's height above the Sun's centre, m
 * 	\param	sinLatFormat	whether its grid is equidistant in sine latitude (SinLat) or latitude (LinLat)
 * 	\param	compCoords		whether it is in computational (comp) or world coordinates (world)
 * 	\param	resTheta		its points in theta
 * 	\param	resPhi			its points in phi
 * 	\return	as getFilename_magMappingBin(), ending "_bp.fits"
 */
[[nodiscard]] std::string getFilename_magMappingMagfield_p(const PFSSsolutionInfo &info, hcFloat height,
										bool sinLatFormat, bool compCoords, uint resTheta, uint resPhi);

/*!	\brief a magnetic mapping's expansion factors as a bitmap; parked
 * 	\param	info			the solution
 * 	\param	height			the mapping's height above the Sun's centre, m
 * 	\param	sinLatFormat	whether its grid is equidistant in sine latitude (SinLat) or latitude (LinLat)
 * 	\param	compCoords		whether it is in computational (comp) or world coordinates (world)
 * 	\param	resTheta		its points in theta
 * 	\param	resPhi			its points in phi
 * 	\return	as getFilename_magMappingBin(), ending "_expansion.bmp"
 */
[[nodiscard]] std::string getFilename_magMappingExpansionBitmap(	const PFSSsolutionInfo &info, hcFloat height,
												bool sinLatFormat, bool compCoords, uint resTheta, uint resPhi);

/*!	\brief the collection of the computed solutions
 * 	\return	dirData/PFSS/superconfig.cfg
 */
[[nodiscard]] std::string getFilename_superconfig();

// ---------------------------------------------------------------------------------------------------------------
// in-situ/model comparison analysis filenames
// ---------------------------------------------------------------------------------------------------------------

/*!	\brief a Xu-Borovsky analysis of a spacecraft's in-situ data against a model
 * 	\param	dir			the directory
 * 	\param	scid		the spacecraft
 * 	\param	crStart		its first Carrington rotation
 * 	\param	crEnd		its last
 * 	\param	magID		the magnetometer, a spacecraft's instrument
 * 	\param	xbID		the instrument of the solar wind's speed, a spacecraft's
 * 	\param	ss			the source surface, solar radii
 * 	\param	method		the model's method
 * 	\param	ellipticity	the source surface's, for METH_ELLIPTICAL
 * 	\return	dir/XuBorovsky_ACE_CR2050-CR2060_MAG_4min_SWEPAM_full_rss2.50_Spheric - the instruments without their
 * 			spacecraft's prefix; "", reported, for an instrument that is no spacecraft's
 */
[[nodiscard]] std::string getFilenameAnalysisXB(	const std::string &dir, spacecraftID scid, uint crStart, uint crEnd,
								instrumentID magID, instrumentID xbID, hcFloat ss,
								methodID method, hcFloat ellipticity);

/*!	\brief a solar wind speed analysis, named as getFilenameAnalysisXB()'s but "SWspeed"; parked
 * 	\param	dir			the directory
 * 	\param	scid		the spacecraft
 * 	\param	crStart		its first Carrington rotation
 * 	\param	crEnd		its last
 * 	\param	magID		the magnetometer, a spacecraft's instrument
 * 	\param	xbID		the instrument of the solar wind's speed, a spacecraft's
 * 	\param	ss			the source surface, solar radii
 * 	\param	method		the model's method
 * 	\param	ellipticity	the source surface's, for METH_ELLIPTICAL
 * 	\return	the name; "", reported, for an instrument that is no spacecraft's
 */
[[nodiscard]] std::string getFilenameAnalysisSWspeed(	const std::string &dir, spacecraftID scid, uint crStart, uint crEnd,
									instrumentID magID, instrumentID xbID, hcFloat ss,
									methodID method, hcFloat ellipticity);

// ---------------------------------------------------------------------------------------------------------------
// EUV analysis filenames
// ---------------------------------------------------------------------------------------------------------------

/*!	\brief a rotation's synoptic EUV map: EIT's (series A_a, A_b, A_c by rotation) until 2055, AIA's after
 * 	\param	crNum	the Carrington rotation
 * 	\param	euv		the wavelength
 * 	\return	e.g. ../data/photMaps/eit/CR1975_195A_a.fits, ../data/photMaps/aia/CR2100_193.fits
 */
[[nodiscard]] std::string getFilename_EUVdata(uint crNum, euvID euv);

/*!	\brief the summary of a solution's EUV footpoint analysis
 * 	\param	info		the solution
 * 	\param	latThresh	the analysis's latitude threshold
 * 	\return	the solution's name, "_fpSummary_thresh", the threshold with two decimals, ".fs"
 */
[[nodiscard]] std::string getFilename_EUVfootpointSummary(const PFSSsolutionInfo &info, hcFloat latThresh);

/*!	\brief an EUV map as the analysis keeps it
 * 	\param	obs			the observatory's prefix
 * 	\param	id			the wavelength
 * 	\param	info		the solution, for its rotation and name
 * 	\param	latThresh	the analysis's latitude threshold
 * 	\return	dirData/CR/, the observatory and wavelength, "_lat", the threshold, "_euvmap.fits"
 */
[[nodiscard]] std::string getFilename_EUVimg(const std::string &obs, euvID id, const PFSSsolutionInfo &info, hcFloat latThresh);

/*!	\brief an EUV map at the footpoints of a solution's open field lines (mapped back)
 * 	\param	obs			the observatory's prefix
 * 	\param	id			the wavelength
 * 	\param	info		the solution, for its rotation and name
 * 	\param	latThresh	the analysis's latitude threshold
 * 	\return	as getFilename_EUVimg()'s beginning, then the solution's name and "_backmap.fits"
 */
[[nodiscard]] std::string getFilename_EUVfootpoints(const std::string &obs, euvID id, const PFSSsolutionInfo &info, hcFloat latThresh);

/*!	\brief an EUV map of the photosphere's open field lines (mapped forward)
 * 	\param	obs			the observatory's prefix
 * 	\param	id			the wavelength
 * 	\param	info		the solution, for its rotation and name
 * 	\param	latThresh	the analysis's latitude threshold
 * 	\return	as getFilename_EUVfootpoints(), ending "_forwmapOpen.fits"
 */
[[nodiscard]] std::string getFilename_EUVforwOpen(const std::string &obs, euvID id,	const PFSSsolutionInfo &info, hcFloat latThresh);

/*!	\brief an EUV map of the photosphere's closed field lines (mapped forward)
 * 	\param	obs			the observatory's prefix
 * 	\param	id			the wavelength
 * 	\param	info		the solution, for its rotation and name
 * 	\param	latThresh	the analysis's latitude threshold
 * 	\return	as getFilename_EUVfootpoints(), ending "_forwmapClose.fits"
 */
[[nodiscard]] std::string getFilename_EUVforwClose(const std::string &obs, euvID id, const PFSSsolutionInfo &info, hcFloat latThresh);

/*!	\brief an AIA synoptic map; parked. Takes 171, 195 and 304 - AIA measures 193 rather than 195: which the files
 * 		   were named by, the data would tell
 * 	\param	instDir	the directory
 * 	\param	id		the wavelength
 * 	\param	crNum	the Carrington rotation
 * 	\return	instDir/CR2100_171.fits; "", reported, for another wavelength
 */
[[nodiscard]] std::string getFilename_AIA(const std::string &instDir, euvID id, uint crNum);

// ---------------------------------------------------------------------------------------------------------------
// functions for extracting parameters from filenames
// ---------------------------------------------------------------------------------------------------------------

/*!	\brief a synoptic photospheric magnetogram's observatory, by its file's name: WSO.2100.F.txt,
 * 		   hmi.synoptic_ml...fits, m1900f.fits (KPVT), synop_Ml_0.1900.fits (MDI), mrmqs...c2093_000.fits (GONG),
 * 		   mdisynop.123456.fits and verdaily20100101.fits (daily maps), or a solution's own (OWN); any case
 * 	\param	filename	the file's name, a path allowed
 * 	\return	the observatory; ORIGIN_UNKNOWN, reported, for none of them
 */
[[nodiscard]] originID getOriginIDfromPhotFilename(const std::string &filename);

/*!	\brief reads a solution's parameters from its name (getFilename_pfssSolutionInfo()) anywhere in a file's name.
 * 		   What a name does not hold is set as: the magnetogram's maximum sine latitude 0, the float size the
 * 		   program's. An ellipticity below one is read as one over two decimals (0.75 for 1/1.33)
 * 	\param	filename	the file's name, a path allowed
 * 	\param	info		set to the parameters
 * 	\return	whether a solution's name was found; \p info unchanged if not
 */
bool getParamFromFN_pfssSolutionInfo(		const std::string &filename, PFSSsolutionInfo &info);

/*!	\brief reads a magnetic mapping's parameters, and its solution's, from its file's name
 * 	\param	filename		the file's name, a path allowed
 * 	\param	info			set to the solution's parameters
 * 	\param	height			set to the height, m
 * 	\param	sinLatFormat	set to whether the grid is in sine latitude
 * 	\param	compCoords		set to whether it is in computational coordinates
 * 	\param	resTheta		set to its points in theta
 * 	\param	resPhi			set to its points in phi
 * 	\return	whether the name is a mapping's
 */
bool getParamFromFN_magMapping(		const std::string &filename, PFSSsolutionInfo &info,
									hcFloat &height, bool &sinLatFormat, bool &compCoords,
									uint &resTheta, uint &resPhi);


/*!	\brief whether a file is a solution's configuration, by its name, in any case
 * 	\param	filename	the file's name
 * 	\return	whether it is a solution's name followed by "config.cfg"
 */
[[nodiscard]] bool isFileType_pfssSolutionConfig(const std::string &filename);

/*!	\brief whether a file is a solution's grid, by its name, in any case; parked
 * 	\param	filename	the file's name
 * 	\return	whether it is a solution's name followed by "grid.bin"
 */
[[nodiscard]] bool isFileType_pfssSolutionBin(const std::string &filename);

/*!	\brief whether a file is a solution's harmonic coefficients, by its name, in any case; parked
 * 	\param	filename	the file's name
 * 	\return	whether it is a solution's name followed by "harm.coeff"
 */
[[nodiscard]] bool isFileType_harmonicCoeff(const std::string &filename);

/*!	\brief whether a file is a solution's magnetogram, by its name, in any case; parked
 * 	\param	filename	the file's name
 * 	\return	whether it is a solution's name followed by "synPhotMagfield.fits"
 */
[[nodiscard]] bool isFileType_photMagfield(const std::string &filename);

/*!	\brief whether a file is a binary magnetic mapping, by its name, in any case; parked
 * 	\param	filename	the file's name
 * 	\return	whether it is a mapping's name followed by ".map"
 */
[[nodiscard]] bool isFileType_magMappingBin(const std::string &filename);

/*!	\brief whether a file is an ASCII magnetic mapping, by its name, in any case; parked
 * 	\param	filename	the file's name
 * 	\return	whether it is a mapping's name followed by ".asc"
 */
[[nodiscard]] bool isFileType_magMappingAscii(const std::string &filename);

/*!	\brief whether a file is a magnetic mapping's polarity image, by its name, in any case; parked
 * 	\param	filename	the file's name
 * 	\return	whether it is a mapping's name followed by ".bmp" (not "_foot.bmp")
 */
[[nodiscard]] bool isFileType_magMappingImg(const std::string &filename);

/*!	\brief whether a file is a magnetic mapping's footpoint image, by its name, in any case; parked
 * 	\param	filename	the file's name
 * 	\return	whether it is a mapping's name followed by "_foot.bmp"
 */
[[nodiscard]] bool isFileType_magMappingFootImg(const std::string &filename);


// ---------------------------------------------------------------------------------------------------------------
// file headers
// ---------------------------------------------------------------------------------------------------------------

/*!	\brief the comment lines the program's files begin with: the program, its author, its version, the date; parked
 * 	\return	the lines, each begun with '#' and ended with a newline
 */
[[nodiscard]] std::string getHeader_main();

// planned, kept as decided: a header for the expansion factor images
//string getHeader_expansionFactorImage();


/*!	\brief renames the files of a directory into another; parked
 * 	\todo	declared, never defined (since the initial commit): a call does not link. Kept as decided
 * 	\param	inDir	the directory
 * 	\param	outDir	the directory renamed into
 */
void renameFiles(const std::string &inDir, const std::string &outDir);

#endif
