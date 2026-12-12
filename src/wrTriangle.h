#ifndef WRTRIANGLE_H
#define WRTRIANGLE_H

// Triangle's header takes its float and void types from these two macros; they are not left to every includer
#define REAL double		/*!< \brief Triangle's float type, for its header only - undefined after it	*/
#define VOID void		/*!< \brief Triangle's void, for its header only - undefined after it		*/

#ifdef __cplusplus
extern "C" {
#endif

#include "extern/triangle/triangle.h"

#ifdef __cplusplus
}
#endif

#undef REAL
#undef VOID

#include "src/delaunayTriangulationUtils.h"
#include "src/delaunayVertex.h"
#include "engine/hcSet.h"

#include <vector>

/*!	\file
 * 	\brief Jonathan Shewchuk's Triangle (extern/triangle) wrapped for the spherical Delaunay triangulation: planar
 * 	points in, Delaunay triangles and their neighbours out, made into DelVert triangles
 *
 * 	Run by the spherical triangulation's createTriangulation_proj - the Delaunay application's first frame, just before
 * 	its trap (the triangulation's unit). The plan and the report are under refactor/units/src/wrTriangle/.
 */

/*!	\brief a planar Delaunay triangulation by Triangle, of points' stereographic projections, made into DelVert triangles
 *
 * 	**The calls.** init() the projected points, triang(), createDelVertices() - in that order.
 *
 * 	**Ownership.** The three triangulateio structs are Triangle's C interface: \c in's point list is allocated here,
 * 	\c out's and \c vorout's lists by Triangle, all with malloc, and the destructor frees them with free (WT1) - as
 * 	does a second init(). The points are referred to, not owned. Not copied (WT4). Not thread-safe.
 */
class hcWrapTriangle{
public:

    triangulateio in;						/*!< \brief the points Triangle triangulates: their planar positions		*/
    triangulateio out;						/*!< \brief Triangle's triangles, zero-based, and their neighbours (-1 on the hull)	*/
    triangulateio vorout;					/*!< \brief Triangle's Voronoi struct - no v switch, so only its counts	*/

    std::vector<DelPoint *> delPointArray;	/*!< \brief the points, in \c in's order: Triangle's point i is delPointArray[i]	*/

    static constexpr char triangleSwitches[] = "zn";	/*!< \brief the switches: z numbers from 0, n gives the neighbours - terminated, as Triangle reads it (WT2)	*/

    hcWrapTriangle();						/*!< \brief nothing to triangulate yet										*/
    ~hcWrapTriangle();						/*!< \brief Triangle's lists and the wrapper's freed (WT1)					*/
    hcWrapTriangle(const hcWrapTriangle &other) = delete;				/*!< \brief not copied: the lists would be freed twice (WT4)	*/
    hcWrapTriangle &operator=(const hcWrapTriangle &other) = delete;	/*!< \brief not copied (WT4)						*/

    /*!	\brief the points to triangulate, what was there freed first
     * 	\param	pointStorage	the points' projections: their planar positions go in, their points in delPointArray
     */
    void init(const hcSetStorage<DelPointPr> &pointStorage);

    void triang();							/*!< \brief Triangle's Delaunay triangulation of the points, into \c out; Triangle prints its progress	*/

    /*!	\brief the triangles as DelVerts, linked across the sides Triangle says they share
     * 	\param	vertStorage		receives them, made anew for as many; it takes them over
     * 	\param	triangulationID	the triangulation's class: 1 a field-line payload per triangle, otherwise none (WT3)
     */
    void createDelVertices(hcSetStorage<DelVert> &vertStorage, uint triangulationID) const;

    /*!	\brief prints a struct's counts to stdout
     * 	\param	triIO	the struct
     */
    static void dump(const triangulateio &triIO);

private:

    static void initNULL(triangulateio &triIO);		/*!< \brief a struct with nothing: null lists, zero counts		*/
    void initNULL();								/*!< \brief the three structs empty, no points					*/
    static void clear(triangulateio &triIO);		/*!< \brief a struct's lists freed							*/
    void clear();									/*!< \brief the three structs' lists freed, then empty			*/
};

#endif // WRTRIANGLE_H
