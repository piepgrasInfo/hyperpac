#ifndef PFSSSOLUTIONINFO_H
#define PFSSSOLUTIONINFO_H

#include "src/enum.h"
#include "src/synPhotMagfield.h"
#include "engine/hcTime.h"

#include <compare>
#include <fstream>
#include <string>

/*!	\file
 * 	\brief what describes a PFSS solution: its synoptic map, the model and method, the source surface, the grid, and its
 * 	computation - the solution's file names are made of it, and its binary record is part of every map file
 *
 * 	The record's bugs are deferred (PI3, PI4, PI5), explained with their fix in
 * 	refactor/units/src/pfssSolutionInfo/binary-record.pdf. The plan and the report are in that directory too.
 */

/*!	\brief the description of a PFSS solution
 *
 * 	The synoptic part (SynopticInfo: the rotation, the map's origin, its sine-latitude format) and what was computed
 * 	from it. A value type: copies and assignments are the generated ones. Two infos describe the same solution when
 * 	they agree in the fields the order compares (operator<=>); the float size and the computation's date, time and
 * 	steps are no part of it. Public data, set by the constructor, init() or the solution that reads its configuration.
 * 	Not synchronised.
 *
 * 	**Binary record** (exportBinary(), inside each map file): the float size as a uint; SynopticInfo's record; the
 * 	model, method and group as ints; rss and ell at the float size; the order and the grid as uints; the date computed
 * 	as hcDate::exportBinary() writes it; the computation time and the steps as uints - 153 bytes with 8-byte floats.
 * 	Deferred: the floats are written as the first sizeofFloat bytes of each double (PI4), the size read back is not
 * 	kept (PI3), and a record cut in its last 8 bytes reads as whole (PI5).
 */
class PFSSsolutionInfo : public SynopticInfo{
public:

    uint sizeofFloat		= 0;						/*!< \brief the floats' size the solution was computed with: 4 float, 8 double; 0 unknown	*/
    modelID model			= MODEL_UNKNOWN;			/*!< \brief the model: potential field or current sheet, source surface	*/
    methodID method			= METH_NUMERIC;				/*!< \brief how it was computed: spherical grid, elliptical grid, harmonics	*/
    groupID group			= GROUP_UNKNOWN;			/*!< \brief whose solution it is											*/
    hcFloat rss				= 0.0;						/*!< \brief the source surface's radius (m)									*/
    hcFloat ell				= 0.0;						/*!< \brief the source surface's ellipticity, 1 a sphere (METH_ELLIPTICAL)	*/
    uint orderSHC			= 0;						/*!< \brief the harmonics' highest order (METH_SHC)							*/
    uint numR				= 0;						/*!< \brief the grid's shells												*/
    uint numTheta			= 0;						/*!< \brief the grid's latitudes											*/
    uint numPhi				= 0;						/*!< \brief the grid's longitudes											*/
    hcDate dateComputed		= hcDate(1970, 0, 0, 0, 0, 0);	/*!< \brief when the solution was computed							*/
    uint computationTime	= 0;						/*!< \brief how long it took (s)											*/
    uint solutionSteps		= 0;						/*!< \brief the solver's iterations until it met its accuracy				*/

    PFSSsolutionInfo() = default;	/*!< \brief no solution: the rotation 0, the model, group and origin unknown	*/

    /*!	\brief a solution's description; the computation's date, time and steps as for no solution
     * 	\param	synInf		the synoptic map's description
     * 	\param	floatSize		the floats' size (bytes)
     * 	\param	solutionModel	the model
     * 	\param	solutionMethod	the method
     * 	\param	solutionGroup	whose solution
     * 	\param	ssRadius		the source surface's radius (m)
     * 	\param	ssEllipticity	its ellipticity
     * 	\param	order			the harmonics' highest order
     * 	\param	shells			the grid's shells
     * 	\param	latitudes		its latitudes
     * 	\param	longitudes		its longitudes
     */
    PFSSsolutionInfo(	const SynopticInfo &synInf, uint floatSize, modelID solutionModel, methodID solutionMethod,
        				groupID solutionGroup, hcFloat ssRadius, hcFloat ssEllipticity, uint order, uint shells, uint latitudes,
        				uint longitudes);

    /*!	\brief whether two describe the same solution: equal in every field the order compares (PI6, fixed)
     * 	\param	other	the other description
     * 	\return	whether they are equal
     */
    bool operator==(const PFSSsolutionInfo &other) const;

    /*!	\brief the order: the rotation, the source surface's radius and ellipticity, the method, the harmonics' order,
     * 	the map's origin, latitude range and daily id, the grid; then the model, the group and the sine-latitude format
     * 	\param	other	the other description
     * 	\return	the order; unordered when a radius or ellipticity is NaN
     */
    std::partial_ordering operator<=>(const PFSSsolutionInfo &other) const;

    /*!	\brief sets the description up again, the computation's date, time and steps kept
     * 	\param	synInf		the synoptic map's description
     * 	\param	floatSize		the floats' size (bytes)
     * 	\param	solutionModel	the model
     * 	\param	solutionMethod	the method
     * 	\param	solutionGroup	whose solution
     * 	\param	ssRadius		the source surface's radius (m)
     * 	\param	ssEllipticity	its ellipticity
     * 	\param	order			the harmonics' highest order
     * 	\param	shells			the grid's shells
     * 	\param	latitudes		its latitudes
     * 	\param	longitudes		its longitudes
     */
    void init(	const SynopticInfo &synInf, uint floatSize, modelID solutionModel, methodID solutionMethod,
    			groupID solutionGroup, hcFloat ssRadius, hcFloat ssEllipticity, uint order, uint shells, uint latitudes,
    			uint longitudes);

    /*!	\brief writes the binary record (the class's layout); rss and ell as the first sizeofFloat bytes of each (PI4)
     * 	\param	stream	the stream, binary
     * 	\return	whether the date was written - SynopticInfo's result is dropped, the stream not asked
     */
    bool exportBinary(std::ofstream &stream);

    /*!	\brief reads a record exportBinary() wrote; its floats at the record's size, which is not kept (PI3)
     * 	\param	stream	the stream, binary
     * 	\return	false for a float size but 4 or 8, or a date not read; a cut after the date reads as whole (PI5)
     */
    bool importBinary(std::ifstream &stream);

    /*!	\brief the footpoint records' ten columns: the rotation (four digits), the method, the origin, rss (r_sol), ell,
     * 	the order, the grid, maxSinLat - each with a blank after
     * 	\return	the line
     */
    [[nodiscard]] std::string toString() const;

    /*!	\brief prints the description to stdout, SynopticInfo's one deeper; cout's format left as it was (PI7, fixed)
     * 	\param	indent	the blanks before each line
     */
    void dump(uint indent=0) const;
};

#endif
