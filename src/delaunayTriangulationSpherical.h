#ifndef DELAUNAYTRIANGULATIONSPHERICAL_H
#define DELAUNAYTRIANGULATIONSPHERICAL_H

#include "src/delaunayTriangulationUtils.h"
#include "src/delaunayVertex.h"
#include "src/wrTriangle.h"
#include "engine/hcProjection.h"
#include "engine/hcSet.h"
#include "engine/math/hcVec.h"
#include "engine/hcDObject3D.h"

#include <vector>

/*!	\file
 * 	\brief a Delaunay triangulation of points on a sphere - by insertion (Bowyer-Watson) or by Triangle on a stereographic
 * 	projection - subdivided and drawn; for field lines, the flux through it and the solar wind over it
 *
 * 	Used by the Delaunay application (scene 3: Triangle's on its first frame, insertion and subdivision on Page Up and
 * 	Down) and by the field-line tubes (Fluxtube, parked). The plan and the report are under
 * 	refactor/units/src/delaunayTriangulationSpherical/.
 */

/*!	\brief what a field-line triangulation's surface is coloured by: the expansion factor, the field strength, the wind
 * 	speed, or nothing
 */
enum textureIdentifier {
    TEX_FTE,            /*!< \brief the flux-tube expansion factor												*/
    TEX_FIELDSTRENGTH,  /*!< \brief the field strength at the point's height									*/
    TEX_SWSPEED,        /*!< \brief the solar-wind speed derived from the expansion factor						*/
    TEX_NONE            /*!< \brief uncoloured																	*/
};
using textureID = textureIdentifier;	/*!< \brief the colouring's name in the callers (Fluxtube)							*/

/*!	\brief what of a tube Fluxtube draws: the wire, the surface or both	*/
enum primitiveIdentifier {
    PRIM_WIRE,          /*!< \brief the triangles' sides														*/
    PRIM_SURF,          /*!< \brief the triangles filled														*/
    PRIM_BOTH           /*!< \brief both																		*/
};
using primID = primitiveIdentifier;		/*!< \brief its name in the callers										*/

/*!	\brief whether Fluxtube draws the field lines with a tube	*/
enum maglineDrawer {
    MAGLINE_DRAW,       /*!< \brief the field lines drawn														*/
    MAGLINE_NODRAW      /*!< \brief not drawn																	*/
};
using magID = maglineDrawer;			/*!< \brief its name in the callers										*/

/*!	\brief a Delaunay triangulation of points on a sphere, its triangles linked to their neighbours
 *
 * 	**Building it.** By insertion (createTriangulation(), insertDataPoint()): the first three points make a triangle,
 * 	each further point removes the triangles whose circumcircle holds it - the cavity - and joins the cavity's rim to
 * 	itself, then extends the convex hull. Or by Triangle (createTriangulation_proj()): the points projected
 * 	stereographically onto the plane tangent at their mean direction, which maps circles to circles - Triangle's planar
 * 	Delaunay triangulation is one on the sphere. Both give 2n - 2 - h triangles for n points, h on the boundary, and no
 * 	point inside a circumcircle. subdivideTriangulation() then inserts the midpoints of the largest triangle's sides.
 *
 * 	**Ownership.** The triangles (DelVert) are the triangulation's, in \c vertices; the points are the caller's - \c
 * 	points refers to them - and so are the subdivision's new points once inserted (handed to the caller's storage).
 * 	Insertion's new triangles are raw until the storage takes them or a failure deletes them. The class (\c classID)
 * 	is the points' and the triangles' payload: 0 plain, 1 field lines. Not copied (TS10); not thread-safe.
 *
 * 	**Public data.** The lists, counts and storages are public: Fluxtube reads the boundary, the centre of mass and
 * 	the triangles' payloads; nothing outside writes them. The counts stand beside the boundary vectors, which are
 * 	sized for the worst case.
 *
 * 	**Debugging.** With \c debugTriang set, the insertion traces itself on stdout and in "../delTriLog", next to the
 * 	working folder - on stdout alone, reported, where that cannot be written.
 */
class SphericalDelaunyTriangulation{
public:

    uint    classID = 0;                	/*!< \brief the points' and the triangles' payload: 0 plain, 1 field lines			*/
    float   area = 0.0f;                	/*!< \brief the triangles' area summed by computeArea(), in m^2						*/
    uint    numBoundaryVertices = 0;    	/*!< \brief the triangles with a side on the boundary, as findBoundaryVertices() counted	*/
    std::vector<DelVert *> boundaryVertices;	/*!< \brief those triangles, the first \c numBoundaryVertices entries		*/
    uint    numBoundaryPoints = 0;      	/*!< \brief the points on the boundary, as findBoundaryPoints() counted			*/
    std::vector<DelPoint *> boundaryPoints;	/*!< \brief those points, the first \c numBoundaryPoints entries					*/
    hcSet<DelPoint>         points;     	/*!< \brief the points in the triangulation; the caller's						*/
    hcSetStorage<DelVert>   vertices;   	/*!< \brief the triangles; the triangulation's									*/
    hcSetStorage<DelPointPr> projections;	/*!< \brief parked: never filled - projPoints holds the projection				*/
    uint    numTooFlat = 0;					/*!< \brief triangles refused as too flat; only the convex hull's flatness test counts, and it is parked - always 0	*/
    Vec3D   centerOfMass;               	/*!< \brief the points' mean direction at the first point's radius (r, theta, phi), as getCenterOfMass() left it	*/

    hcProjectionStereo stereoProjection;	/*!< \brief createTriangulation_proj()'s projection, at the points' mean direction	*/
    hcSetStorage<DelPointPr> projPoints;	/*!< \brief the points projected by it; the storage's								*/
    Vec3D centerOfPoints;					/*!< \brief the points' mean, spherical (r, theta, phi); its direction is the projection's tangent point	*/
    hcWrapTriangle triangleStruct;			/*!< \brief Triangle, for createTriangulation_proj()								*/

    /*!	\brief an empty triangulation
     * 	\param	numMaxVerts	the triangles to make room for (the storages grow)
     * 	\param	classIDIn	the payload: 0 plain, 1 field lines
     */
    SphericalDelaunyTriangulation(uint numMaxVerts, uint classIDIn);

    SphericalDelaunyTriangulation(const SphericalDelaunyTriangulation &other) = delete;				/*!< \brief not copied (TS10)	*/
    SphericalDelaunyTriangulation &operator=(const SphericalDelaunyTriangulation &other) = delete;	/*!< \brief not copied (TS10)	*/
    virtual ~SphericalDelaunyTriangulation();	/*!< \brief the triangles freed; virtual for MaglineTriangulation			*/

    /*!	\brief emptied, with room for triangles and three times as many points
     * 	\param	numMaxVerts	the triangles
     */
    void init(uint numMaxVerts);

    /*!	\brief how many of a list's triangles have a side between two points
     * 	\param	list		the triangles; null entries skipped
     * 	\param	numElements	how many to look at
     * 	\param	p1			one end
     * 	\param	p2			the other
     * 	\return	the count
     */
    [[nodiscard]] static uint numOfVerticesContainingLine(DelVert **list, uint numElements, DelPoint *p1, DelPoint *p2);

    /*!	\brief the convex hull's step for one side of a boundary triangle: when the side has no neighbour and the new point
     * 	lies beyond it, the triangle of the point and the side's ends is made, linked, and kept
     * 	\param	vertex				the boundary triangle
     * 	\param	neighborVertex		its neighbour across the side, or null
     * 	\param	edgeNumber			the side: 0, 1 or 2
     * 	\param	newPoint			the point being inserted
     * 	\param	point0				the side's first end
     * 	\param	point1				its second
     * 	\param	newVertices			the insertion's new triangles, appended to
     * 	\param	numNewVertices		their count, advanced
     * 	\param	numMaxNewVerts		the most there may be
     * 	\param	maxTriangleFlatness	parked: the flatness test is replaced by if(true)
     * 	\param	delTriLog			the debug log, or null
     * 	\return	false when the link fails, or, reported, when the list is full (TS4)
     */
    bool createNewConvexHullTriangle(
            DelVert *vertex, DelVert *neighborVertex, uint edgeNumber, DelPoint *newPoint, DelPoint *point0, DelPoint *point1,
            DelVert **newVertices, uint *numNewVertices, uint numMaxNewVerts, float maxTriangleFlatness, FILE *delTriLog);

    /*!	\brief inserts a point: the cavity of triangles whose circumcircle holds it removed and its rim joined to the point,
     * 	then the convex hull extended
     * 	\param	point	the point; stays the caller's
     * 	\param	valid	(out) false when a failure left the triangulation broken
     * 	\return	whether it was inserted; false with \p valid true when it was refused and nothing changed - more than 100 new
     * 			triangles (TS4) or one of no area
     */
    bool insertDataPoint(DelPoint *point, bool *valid);

    /*!	\brief the triangulation of all the points by Triangle, on their stereographic projection at their mean direction
     * 	\param	dataPointStorage	the points; they stay the caller's
     * 	\return	whether triangles were made (TS1)
     */
    bool createTriangulation_proj(hcSet<DelPoint> &dataPointStorage);

    /*!	\brief the triangulation of all the points by insertion: a triangle of the first three, then the rest one by one -
     * 	a point refused is left out
     * 	\param	dataPointStorage	the points; they stay the caller's
     * 	\return	false, reported, for fewer than three points or when an insertion broke the triangulation
     */
    bool createTriangulation(hcSet<DelPoint> &dataPointStorage);

    /*!	\brief parked: inserts a storage's points into the triangulation - called only in a commented-out
     * 	block of the Delaunay application (fewerPoints)
     * 	\param	newDataPoints	the points
     * 	\return	false when the triangles' storage is full (reported) or an insertion broke the triangulation
     */
    bool insertDataPointsFromStorage(hcSet<DelPoint> &newDataPoints);

    /*!	\brief inserts the midpoints of the largest triangle's sides while its area over r^2 exceeds the limit, the
     * 	first one marked for the export; stops, reported, when no midpoint of a step is inserted, the triangulation
     * 	breaks, or no triangle has an area (TS9)
     * 	\param	dataPointStorage	the caller's points: the inserted midpoints are handed to it (TS3)
     * 	\param	maxTriangleArea		the largest area over r^2 left
     * 	\param	numPoints			the most midpoints to try, inserted or not
     */
    void subdivideTriangulation(hcSet<DelPoint> &dataPointStorage, float maxTriangleArea, uint numPoints = 1000);

    /*!	\brief the triangulation as three GL objects, made anew: the surface (green, a subdivision's marked triangle
     * 	purple), the wire of the sides, the Voronoi vertices - each triangle's circumcentre at the sphere's radius
     * 	\param	visObjSurf		the surface
     * 	\param	visObjWire		the wire
     * 	\param	visObjVoronoi	the circumcentres, as points
     * 	\param	scale			drawing units per m
     */
    void exportTriangulation(hcDObject3D &visObjSurf, hcDObject3D &visObjWire, hcDObject3D &visObjVoronoi, float scale) const;

    void computeArea();						/*!< \brief each triangle's area computed, and their sum in \c area			*/

    /*!	\brief the largest triangle, by the areas last computed - when each was made, or by computeArea()
     * 	\return	it; null when none has an area
     */
    [[nodiscard]] DelVert *getLargestTriangle() const;

    /*!	\brief the largest triangle's area, as last computed
     * 	\return	it, in m^2; 0 without triangles
     */
    [[nodiscard]] float getLargestTriangleArea() const;

    /*!	\brief the sphere's radius: the first triangle's first point's
     * 	\return	it, in m; 0 without triangles
     */
    [[nodiscard]] float getRadiusOfSphere() const;

    void findBoundaryVertices();			/*!< \brief the triangles with a side on the boundary, into \c boundaryVertices	*/

    void findBoundaryPoints();				/*!< \brief findBoundaryVertices(), then the boundary's points into \c boundaryPoints	*/

    /*!	\brief the points' mean direction at the first point's radius, kept in \c centerOfMass
     * 	\return	\c centerOfMass; zero without points (TS12)
     */
    Vec3D &getCenterOfMass();

    void dumpVerticesAndPointsToFile() const;	/*!< \brief debug: the triangles and the points into "../delTriVertices" and "../delTriPoints"; reported when they do not open (TS11)	*/

private:

    void clear();							/*!< \brief the triangles freed, the lists and counts emptied			*/

    /*!	\brief marks a point as in the triangulation
     * 	\param	point	the point
     * 	\return	false, reported, when there is no room (the set grows, so never)
     */
    bool appendPoint(DelPoint *point);
};

/*!	\brief a triangulation of field lines at a height: the points carry field-line payloads (class 1), and the
 * 	triangulation the flux through the triangles of a tube and the solar wind over them
 */
class MaglineTriangulation : public SphericalDelaunyTriangulation{
public:

    float flux = 0.0f;      				/*!< \brief the flux through the triangles marked part of a tube, as detVertexCharacteristics() summed it	*/

    /*!	\brief an empty field-line triangulation
     * 	\param	numMaxVerts	the triangles to make room for
     */
    explicit MaglineTriangulation(uint numMaxVerts);

    void detVertexCharacteristics();		/*!< \brief the areas computed; the flux summed over the triangles marked part of a tube: area times the mean B_r	*/

    /*!	\brief each point's characteristics from its field line (DelPointPayloadMag::determineCharacteristics())
     * 	\param	debug	prints them
     */
    void detPointCharacteristics(bool debug = false);

    /*!	\brief the centre of mass, the points' characteristics, then the triangles'
     * 	\param	debug	prints the points'
     */
    void determineCharacteristics(bool debug = false);

    /*!	\brief the triangulation as the base's three objects, each corner of the surface coloured by its point's
     * 	characteristic - red in proportion to (value - min) / (max - min), also its texture coordinate (TS6, TS13) - blue
     * 	outside a tube, purple when marked; the wire black; the centre of mass added to the Voronoi points
     * 	\param	visObjSurf		the surface
     * 	\param	visObjWire		the wire
     * 	\param	visObjVoronoi	the circumcentres and the centre of mass, as points
     * 	\param	scale			drawing units per m
     * 	\param	id				the characteristic
     */
    void exportTriangulation(
            hcDObject3D &visObjSurf, hcDObject3D &visObjWire, hcDObject3D &visObjVoronoi, float scale, textureID id) const;

};

#endif // DELAUNAYTRIANGULATIONSPHERICAL_H
