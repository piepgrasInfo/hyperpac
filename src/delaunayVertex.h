#ifndef DELAUNAYVERTEX_H
#define DELAUNAYVERTEX_H

#include "src/delaunayTriangulationUtils.h"
#include "engine/math/hcVec.h"
#include <cstdio>
#include <memory>

/*!	\file
 * 	\brief the triangles of a spherical Delaunay triangulation - its Voronoi vertices - and what a triangle carries:
 * 	for field lines, the mean field and the flux through it
 *
 * 	Reached today through the Delaunay application (which traps on its first frame - the triangulation's unit) and the
 * 	field-line tubes (parked). The plan and the report are under refactor/units/src/delaunayVertex/.
 */

class DelVertPayload;

/*!	\brief a triangle of a spherical Delaunay triangulation, which is a Voronoi vertex: the vector it is
 *
 * 	**Geometry.** Three points (DelPoint), counter-clockwise seen from outside the sphere - det(p0, p1, p2) > 0. The
 * 	triangle *is* the direction of its circumcentre on the unit sphere: the unit normal of the plane through its points'
 * 	directions. The triangulation works on the unit sphere; \c radius is the points' r.
 *
 * 	**Neighbours.** \c vertN is the triangle across the side opposite \c pointN - the side of the other two points - or
 * 	null on the boundary. Linked both ways by setNeighbor().
 *
 * 	**Ownership.** The points and the neighbours are referred to, not owned; the payload is owned - none for
 * 	triangulation 0, a field-line one for 1. Made from its points only; not copied, not moved (DV2; the payload names
 * 	its triangle by address). Not thread-safe: the id counter is shared.
 */
class DelVert : public Vec3D{
public:

    static uint idCounter;					/*!< \brief the next triangle's id	*/
    uint id = idCounter++;  				/*!< \brief the triangle's number: the triangles made since the last resetID() before it	*/

    float radius = 0.0f;    				/*!< \brief its points' r, in m (point0's)								*/
    float circumRadius = 0.0f;				/*!< \brief the angle from the circumcentre to its points, in rad			*/

    float flatness = 0.0f;  				/*!< \brief the longest side times r^2 over the area - large for a sliver	*/
    float area = 0.0f;      				/*!< \brief the area at \c radius, in m^2, by L'Huilier's formula			*/

    DelPoint *point0 = nullptr;				/*!< \brief the first point, counter-clockwise; not owned				*/
    DelPoint *point1 = nullptr;				/*!< \brief the second													*/
    DelPoint *point2 = nullptr;				/*!< \brief the third													*/

    DelVert *vert0 = nullptr;				/*!< \brief the neighbour across the side opposite point0; null on the boundary	*/
    DelVert *vert1 = nullptr;				/*!< \brief the neighbour across the side opposite point1					*/
    DelVert *vert2 = nullptr;				/*!< \brief the neighbour across the side opposite point2					*/

    bool retriangulated0 = false;			/*!< \brief parked: meant to say a side was subdivided by vert0's retriangulation - set and read nowhere	*/
    bool retriangulated1 = false;			/*!< \brief parked: the same for vert1									*/
    bool retriangulated2 = false;			/*!< \brief parked: the same for vert2									*/

    bool marked = false;					/*!< \brief the triangulation's mark - a triangle chosen for subdivision	*/

    std::unique_ptr<DelVertPayload> payload;	/*!< \brief what it carries besides its geometry; null for none		*/

    DelVert() = delete;										/*!< \brief no triangle without points (DV2)		*/
    DelVert(const DelVert &other) = delete;					/*!< \brief not copied (DV2)						*/

    /*!	\brief a triangle of three points: counter-clockwise - the first two swapped when point0 is not left of the
     * 	arc point1 -> point2 - its circumcentre, circumradius, area and flatness; dumped under debugTriang
     * 	\param	point0In		a point
     * 	\param	point1In		another
     * 	\param	point2In		the third
     * 	\param	triangulationID	1 a field-line payload; otherwise none
     */
    DelVert(DelPoint *point0In, DelPoint *point1In, DelPoint *point2In, uint triangulationID);

    DelVert &operator=(const DelVert &other) = delete;		/*!< \brief not copied (DV2)						*/

    /*!	\brief membership by identity
     * 	\param	point	the point
     * 	\return	whether it is one of the triangle's three
     */
    [[nodiscard]] bool hasMember(const DelPoint &point) const;

    /*!	\brief the Delaunay test
     * 	\param	point	the point
     * 	\return	whether it lies strictly inside the circumcircle: nearer the circumcentre than the triangle's points
     */
    [[nodiscard]] bool isPointInCircumSphere(const DelPoint &point) const;

    /*!	\brief whether two triangles share a side, by their points' positions
     * 	\param	vert	the other triangle
     * 	\return	whether at least two of its points stand where two of this one's do
     */
    [[nodiscard]] bool shareEdge(const DelVert &vert) const;

    /*!	\brief links the other triangle across the side they share, and this one into it
     * 	\param	other	the other triangle
     * 	\param	first	whether to link this one into the other too (the call it makes passes false)
     * 	\return	false, reported, when they share no side, the slot is taken, or the side is shared by position but
     * 			not by point (DV6)
     */
    bool setNeighbor(DelVert *other, bool first=true);

    /*!	\brief whether two triangles are linked as neighbours
     * 	\param	other	the other triangle
     * 	\return	whether each lists the other; false when neither (DV3), false and reported when only the other does
     * 			(DV6)
     */
    [[nodiscard]] bool isNeighborOf(const DelVert &other) const;

    void sortPoints();						/*!< \brief parked: declared, never defined							*/

    /*!	\brief the boundary of the triangulation
     * 	\return	whether some side has no neighbour
     */
    [[nodiscard]] bool isOnBoundary() const;

    /*!	\brief whether a point lies beyond a side - left of the side's arc reversed (point2 -> point1 for side 0,
     * 	point0 -> point2 for 1, point1 -> point0 for 2), the triangle being left of the arcs forward
     * 	\param	edge	the side: 0, 1 or 2, opposite the point of that number
     * 	\param	point	the point
     * 	\return	whether it is beyond; false for the side's own ends, and for another side number, reported
     */
    [[nodiscard]] bool isEdgeLeftOfPoint(uint edge, const DelPoint &point) const;

    /*!	\brief the Bowyer-Watson cavity: this triangle and, through the neighbours, every triangle whose circumcircle
     * 	holds the point, each once
     * 	\param	wp		the triangles in the list so far, advanced
     * 	\param	list	the list, with room for them
     * 	\param	point	the point being inserted
     */
    void createDeletionList(uint &wp, DelVert **list, const DelPoint &point);

    /*!	\brief whether this triangle is among a list's first entries
     * 	\param	list		the triangles; null entries skipped
     * 	\param	numElements	how many to look at
     * 	\return	whether it is one of them, by identity
     */
    [[nodiscard]] bool isOnList(DelVert **list, uint numElements) const;

    /*!	\brief the first two of a list's points that are this triangle's, in the list's order
     * 	\param	list		the points; null entries skipped
     * 	\param	numElements	how many to look at
     * 	\param	first		(out) the first found, or null
     * 	\param	second		(out) the second found, or null
     * 	\return	false, reported, with fewer than two
     */
    bool getPointsToTriangulate( DelPoint **list, uint numElements, DelPoint *&first, DelPoint *&second) const;

    /*!	\brief the barycentre: its points' mean direction, in spherical coordinates at point0's radius
     * 	\param	result	(out) it
     */
    void getBarycenter(Vec3D &result) const;

    /*!	\brief the longest side
     * 	\return	its length on the unit sphere, in rad
     */
    [[nodiscard]] float getMaxSideLength() const;

    /*!	\brief the shortest side
     * 	\return	its length on the unit sphere, in rad
     */
    [[nodiscard]] float getMinSideLength() const;

    /*!	\brief the longest side and its points - sides point0-point1, point1-point2, point2-point0, the first of equals
     * 	\param	p0	(out) its first point
     * 	\param	p1	(out) its second
     * 	\return	its length on the unit sphere, in rad
     */
    float getMaxSideLength(DelPoint **p0, DelPoint **p1) const;

    /*!	\brief the shortest side and its points, as getMaxSideLength(DelPoint **, DelPoint **)
     * 	\param	p0	(out) its first point
     * 	\param	p1	(out) its second
     * 	\return	its length on the unit sphere, in rad
     */
    float getMinSideLength(DelPoint **p0, DelPoint **p1) const;

    /*!	\brief the longest side's points, as getMaxSideLength(DelPoint **, DelPoint **)
     * 	\param	p0	(out) its first point
     * 	\param	p1	(out) its second
     */
    void getPointsOfLongestSide(DelPoint **p0, DelPoint **p1) const;

    static void resetID(){idCounter = 0;}	/*!< \brief the next triangle gets id 0								*/

    void dump() const;						/*!< \brief prints the id, the points' and neighbours' ids (-1 none) and the flatness to stdout	*/

    /*!	\brief writes the id, the points' and neighbours' ids (-1 none) and the flatness
     * 	\param	file	the file, open for writing; not checked
     */
    void dumpToFile(FILE *file) const;

    /*!	\brief the area at point0's radius, by L'Huilier's formula from the sides; kept in \c area
     * 	\return	it, in m^2
     */
    float computeArea_double();

    /*!	\brief the flatness - the longest side times r^2 over the area - kept in \c flatness
     * 	\return	it
     */
    float computeFlatness();
};

/*!	\brief what a triangle carries besides its geometry: the base, which carries nothing but its triangle
 *
 * 	Owned by its triangle (DelVert::payload) and deleted through this base. Copied by clone(), of its kind - the copy
 * 	names the same triangle; nothing clones today.
 */
class DelVertPayload{
public:

    DelVert *parent = nullptr;				/*!< \brief the triangle that owns it; not owned						*/

    /*!	\brief a payload of a triangle
     * 	\param	parentIn	the triangle
     */
    explicit DelVertPayload(DelVert *parentIn);

    /*!	\brief a copy, naming the same triangle
     * 	\param	other	the payload
     */
    DelVertPayload(const DelVertPayload &other) = default;

    virtual ~DelVertPayload() = default;		/*!< \brief virtual: triangles delete their payloads through this base (DV1)	*/

    /*!	\brief a copy of its kind
     * 	\return	it, naming the same triangle
     */
    [[nodiscard]] virtual std::unique_ptr<DelVertPayload> clone() const{return std::make_unique<DelVertPayload>(*this);}
};

/*!	\brief a triangle of field lines: the mean field over it and the flux through it
 *
 * 	The triangle's points carry field-line payloads (DelPointPayloadMag). The mean field and the flux start at zero
 * 	and are set by getMeanVec() and getFlux(), in that order.
 */
class DelVertPayloadMag : public DelVertPayload{
public:

    bool isPartOfFluxube = false;			/*!< \brief whether the triangle belongs to a flux tube - fluxtube sets it	*/
    Vec3D meanMagVec;						/*!< \brief the mean field at the circumcentre, spherical components - set by getMeanVec()	*/
    float flux = 0.0f;						/*!< \brief the flux through the triangle, area times B_r - set by getFlux()	*/

    /*!	\brief a field-line payload, no field yet
     * 	\param	parentIn	the triangle
     */
    explicit DelVertPayloadMag(DelVert *parentIn);

    /*!	\brief a copy, naming the same triangle, with the same values (DV4)
     * 	\param	other	the payload
     */
    DelVertPayloadMag(const DelVertPayloadMag &other) = default;

    /*!	\brief a copy of its kind
     * 	\return	it, naming the same triangle
     */
    [[nodiscard]] std::unique_ptr<DelVertPayload> clone() const override{return std::make_unique<DelVertPayloadMag>(*this);}

    void clear();							/*!< \brief parked: declared, never defined							*/

    /*!	\brief the mean of the points' fields - each made cartesian at its point, averaged, and made spherical at the
     * 	circumcentre at the triangle's radius (DV7) - kept in \c meanMagVec
     * 	\return	the address of \c meanMagVec
     */
    Vec3D *getMeanVec();

    /*!	\brief the flux: the area times the mean field's B_r - getMeanVec() first; kept in \c flux
     * 	\return	it
     */
    float getFlux();
};

#endif // DELAUNAYVERTEX_H
