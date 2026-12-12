#ifndef HCPLANE_H
#define HCPLANE_H

/*!	\file
 * 	\brief planes in 3D space, given by a point and a unit normal
 */

#include "engine/math/hcVec.h"

/*!	\brief an N-dimensional plane: a placeholder
 *
 * 	Empty — no members, no users. Kept, by decision, as the place an N-dimensional generalisation of
 * 	hcPlane3D would go.
 */
class hcPlaneND{
public:

};

/*!	\brief a plane in 3D space: a point on it and its unit normal
 *
 * 	A value type like Vec3D: two public vectors, rule of zero, trivially copyable. The normal's sign
 * 	picks a side; two planes that differ only in it are equal (operator==()).
 *
 * 	\par A plane that failed
 * 	The constructors cannot return a status, so a plane whose construction failed shows it in its
 * 	normal: the null vector. init() says so directly, with its return value.
 */
class hcPlane3D{
public:

    Vec3D pos;							/*!< \brief a point on the plane									*/
    Vec3D normal{0.0, 0.0, 1.0};		/*!< \brief the unit normal; null if the plane could not be formed	*/

    /*!	\brief the plane through a point with a given normal; by default the xy plane
     * 	\param	point			a point on the plane
     * 	\param	normalVector	its normal, of any length; a null one is reported and kept
     */
    explicit hcPlane3D(const Vec3D &point = Vec3D(0.0, 0.0, 0.0),
                       const Vec3D &normalVector = Vec3D(0.0, 0.0, 1.0));

    /*!	\brief the plane through three points
     * 	\param	pos0	the first point, which becomes \c pos
     * 	\param	pos1	the second
     * 	\param	pos2	the third
     * 	The normal is (pos1 - pos0) x (pos2 - pos0), normalised: the order of the points picks the side.
     * 	Points that span no plane are reported and leave a null normal; see init().
     */
    hcPlane3D(const Vec3D &pos0, const Vec3D &pos1, const Vec3D &pos2);

    /*!	\brief whether two planes are the same set of points
     * 	\param	other	the plane to compare with
     * 	\return true when the normals are parallel, of either sign, and \c other's point lies in this
     * 			plane, both within num_eps. A plane with a null normal equals every plane through its
     * 			point.
     */
    [[nodiscard]] bool operator==(const hcPlane3D &other) const;

    /*!	\brief sets the plane to the one through a point with a given normal
     * 	\param	point			a point on the plane
     * 	\param	normalVector	its normal, of any length; it is normalised
     * 	\return false, with an error reported, when the normal is null — the point and the null normal
     * 			are kept all the same
     */
    bool init(const Vec3D &point, const Vec3D &normalVector);

    /*!	\brief sets the plane to the one through three points
     * 	\param	pos0	the first point, which becomes \c pos
     * 	\param	pos1	the second
     * 	\param	pos2	the third
     * 	\return false, with an error reported and the plane left as it was, when the points are collinear
     * 			or two of them coincide
     */
    bool init(const Vec3D &pos0, const Vec3D &pos1, const Vec3D &pos2);

    /*!	\brief prints the point and the normal to stdout	*/
    void dump() const;
};

#endif
