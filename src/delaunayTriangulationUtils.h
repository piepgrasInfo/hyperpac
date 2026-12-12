#ifndef DELAUNAYTRIANGULATIONUTILS_H
#define DELAUNAYTRIANGULATIONUTILS_H

#include "engine/math/hcVec.h"
#include "engine/hcProjection.h"
// parked (kept at the gate): an include of the field lines' tubes, which use these points
//#include "src/fluxtube.h"
#include <cstdio>
#include <memory>

/*!	\file
 * 	\brief the points a spherical Delaunay triangulation is made of, their projection onto a tangent plane, and what
 * 	a point carries besides its position - for field lines, the solar wind they give
 *
 * 	Reached today through the Delaunay application (scene 3, which traps on its first frame - the triangulation's
 * 	unit) and the field-line tubes (Fluxtube, made only by VisMagfield, which nothing makes). The plan and the report
 * 	are under refactor/units/src/delaunayTriangulationUtils/.
 */

inline bool debugTriang = false;    /*!< \brief the triangulation's debugging traces and dumps (moved from engine/negotiator)	*/

class DelPointPayload;

/*!	\brief a point of a spherical Delaunay triangulation: a position, its direction on the unit sphere, and a payload
 *
 * 	**Position.** The triangulation works on the unit sphere: \c coordsCart is the direction of the position given,
 * 	\c coordsSpher the position (r, theta, phi) - m and rad - and \c radius its r, kept for what is triangulated at a
 * 	height. **Identity.** Points are compared by address (operator==, isOnList()); \c id numbers the points made since
 * 	the last resetID() - the triangulation's numbering.
 *
 * 	**Payload.** What the point carries besides its position, owned: none for a plain position, DelPointPayload for
 * 	class 0, DelPointPayloadMag for a field line (class 1). Not copied (DU3). Not thread-safe: the id counter is
 * 	shared.
 */
class DelPoint{
public:

    static uint idCounter;					/*!< \brief the next point's id	*/
    uint id = idCounter++;  				/*!< \brief the point's number: the points made since the last resetID() before it	*/

    float radius = 0.0f;    				/*!< \brief the position's r, in m - left aside by the triangulation				*/
    Vec3D coordsSpher;      				/*!< \brief the position (r, theta, phi), in m and rad							*/
    Vec3D coordsCart;       				/*!< \brief the direction on the unit sphere, cartesian - what is triangulated	*/
    std::unique_ptr<DelPointPayload> payload;	/*!< \brief what it carries besides its position; null for none		*/

    DelPoint() = default;					/*!< \brief no position, no payload; the next id							*/

    /*!	\brief a point carrying a payload of a class
     * 	\param	pos		the position (r, theta, phi)
     * 	\param	classID	0 a plain payload, 1 a field line's with a zero field; any other reported, no payload (DU2)
     */
    DelPoint(const Vec3D &pos, uint classID);

    DelPoint(const DelPoint &other) = delete;					/*!< \brief not copied (DU3): the copy's payload stayed the original's	*/
    DelPoint &operator=(const DelPoint &other) = delete;		/*!< \brief not copied (DU3): the implicit one shared the payload		*/

    /*!	\brief a point on a field line
     * 	\param	pos		the position (r, theta, phi)
     * 	\param	magVec	the field there, spherical components
     */
    DelPoint(const Vec3D &pos, const Vec3D &magVec);

    /*!	\brief a plain position, no payload
     * 	\param	pos		the position (r, theta, phi)
     */
    explicit DelPoint(const Vec3D &pos);

    /*!	\brief identity, not position
     * 	\param	other	the other point
     * 	\return	whether it is this point
     */
    [[nodiscard]] bool operator==(const DelPoint &other) const;

    /*!	\brief the angle between the two points' directions, the radius ignored
     * 	\param	p2	the other point
     * 	\return	the angle in rad, 0 to pi: their distance on the unit sphere
     */
    [[nodiscard]] float dist(\
            const DelPoint &p2) const;

    /*!	\brief the side of the great-circle arc p1 -> p2 the point lies on: the side p1 x p2 points to, i.e.
     * 	det(point, p1, p2) > 1E-8 - for an arc eastwards along the equator, north
     * 	\param	p1	the arc's start
     * 	\param	p2	its end
     * 	\return	whether the point is on that side; on the great circle (the planes' angle within num_eps) it is not
     */
    [[nodiscard]] bool isLeftOf(\
            const DelPoint &p1, const DelPoint &p2) const;

    /*!	\brief whether this point - not its position - is among a list's first entries
     * 	\param	list		the points
     * 	\param	numElements	how many to look at
     * 	\return	whether it is one of them
     */
    [[nodiscard]] bool isOnList(DelPoint **list, uint numElements) const;

    /*!	\brief orders points by their azimuth about this one, this point the pole - for a point on the equator: the
     * 	ones south, east, north, west of it; their \c coordsCart used as scratch and restored
     * 	\param	list	the points, reordered
     * 	\param	numElem	how many; fewer than two are left as they are (DU4)
     */
    void sortPointsAround(DelPoint **list, uint numElem) const;

    static void resetID(){idCounter = 0;}	/*!< \brief the next point gets id 0									*/

    void dump() const;						/*!< \brief prints the id and the position, in r_sol and pi, to stdout		*/

    /*!	\brief writes a line "id \\t theta / pi \\t phi / pi"
     * 	\param	file	the file, open for writing; not checked
     */
    void dumpToFile(FILE *file) const;

private:

    void setPosition(const Vec3D &pos);		/*!< \brief the position, its direction on the unit sphere and its radius	*/
};

/*!	\brief a point projected stereographically onto the plane tangent to the unit sphere at the projection's tangent
 * 	point
 *
 * 	Refers to its point and the projection, owns neither; made from both, never copied (DU5).
 */
class DelPointPr{
public:

    DelPoint *parent = nullptr;				/*!< \brief the point; not owned										*/
    // parked (kept at the gate): the tangent point, which the projection holds now
    //Vec3D *tangentPos;  /*!< \brief cartesian coordinates of tangent point of plane on unit sphere */
    hcProjectionStereo *projection = nullptr;	/*!< \brief the projection; not owned								*/
    Vec2D planarPos;    					/*!< \brief the point's position on the tangent plane					*/

    DelPointPr() = delete;											/*!< \brief no projected point without a point (DU5)	*/
    DelPointPr(const DelPointPr &other) = delete;					/*!< \brief not copied (DU5)							*/

    /*!	\brief the point projected
     * 	\param	parentIn		the point
     * 	\param	projectionIn	the projection, set up for the unit sphere
     */
    DelPointPr(DelPoint *parentIn, hcProjectionStereo *projectionIn);

    DelPointPr &operator=(const DelPointPr &other) = delete;		/*!< \brief not copied (DU5)							*/

    void dump() const;						/*!< \brief prints its point's id and the planar position to stdout	*/
};

/*!	\brief what a point carries besides its position: the base, which carries nothing but its point
 *
 * 	Owned by its point (DelPoint::payload) and deleted through this base. Copied by clone(), of its kind - the copy
 * 	names the same point; nothing clones since DU3.
 */
class DelPointPayload{
public:

    DelPoint *parent = nullptr;				/*!< \brief the point that owns it; not owned							*/

    /*!	\brief a payload of a point
     * 	\param	parentIn	the point
     */
    explicit DelPointPayload(DelPoint *parentIn);

    /*!	\brief a copy, naming the same point
     * 	\param	other	the payload
     */
    DelPointPayload(const DelPointPayload &other) = default;
    virtual ~DelPointPayload() = default;		/*!< \brief virtual: points delete their payloads through this base (DU1)	*/

    /*!	\brief a copy of its kind
     * 	\return	it, naming the same point
     */
    [[nodiscard]] virtual std::unique_ptr<DelPointPayload> clone() const{return std::make_unique<DelPointPayload>(*this);}
};

class Magline3D;

/*!	\brief a point on a field line and the solar wind it gives
 *
 * 	The characteristics - field strength, flux tube expansion factor, wind speed - start at 0, "no value", and are
 * 	set by determineCharacteristics() from the field line. The field line is referred to, not owned.
 */
class DelPointPayloadMag : public DelPointPayload{
public:

    Vec3D magVec;       					/*!< \brief the field at the point, spherical components, in the field line's unit (G)	*/
    Magline3D *magline = nullptr;			/*!< \brief the field line through the point; not owned						*/
    float fte = 0.0f;   					/*!< \brief the flux tube expansion factor, (r_sol / r)^2 (B_r(r_sol) / B_r(r))^2	*/
    float swspeed = 0.0f;					/*!< \brief the solar wind speed, 267.5 + 410 / fte^(2/5), in km/s			*/
    float magFieldStrength = 0.0f;			/*!< \brief |magVec|													*/

    /*!	\brief a copy, naming the same point and field line, with the same values
     * 	\param	payload	the payload
     */
    DelPointPayloadMag(const DelPointPayloadMag &payload) = default;

    /*!	\brief a field line's payload without the line yet
     * 	\param	parentIn	the point
     * 	\param	magVecIn	the field at the point, spherical components
     */
    DelPointPayloadMag(DelPoint *parentIn, const Vec3D &magVecIn);

    /*!	\brief a copy of its kind
     * 	\return	it, naming the same point and field line
     */
    [[nodiscard]] std::unique_ptr<DelPointPayload> clone() const override{return std::make_unique<DelPointPayloadMag>(*this);}

    /*!	\brief the field and the characteristics at the point's height, from the field line - the photosphere's end the
     * 	line's first sample; all 0 without a line, or with one that does not reach the height (DU7)
     * 	\param	debug	prints the characteristics to stdout
     */
    void determineCharacteristics(bool debug = false);
};

#endif // DELAUNAYTRIANGULATIONUTILS_H
