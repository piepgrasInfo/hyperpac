#ifndef HCHLINE_H
#define HCHLINE_H

/*!	\file
 * 	\brief geodesics of the Poincaré disc model of the hyperbolic plane
 */

#include "engine/math/hcCircle.h"
#include "engine/math/hcVec.h"

/*!	\brief the geodesic of the Poincaré disc through two points of it
 *
 * 	A geodesic of the disc model has one of two shapes, and the members mean different things in each:
 * 	- **an arc** of a circle orthogonal to the unit circle: \c pos and \c radius are that circle's, and
 * 	  \c phi_i and \c phi_f the angles of the arc's two ends, on the unit circle, as seen from \c pos,
 * 	  between 0 and 2 pi — ordered so that the counterclockwise arc from \c phi_i to \c phi_f is the part
 * 	  inside the disc;
 * 	- **a diameter**, when the two points are in line with the origin (a point at the origin always is),
 * 	  signalled by \c radius == 0: \c pos is the first point, or the second if the first is at the origin,
 * 	  the diameter is the line <tt>pos + t pos</tt>, and \c phi_i, \c phi_f are not angles but the
 * 	  parameters t of its two ends.
 *
 * 	The construction follows http://home.cc.umanitoba.ca/discus/messages/318/390.html: the circle through
 * 	the first point, its inverse in the unit circle and the second point is the geodesic's.
 *
 * 	A value type: rule of zero, trivially copyable. hcDHypLineSeg2D derives from it to draw it.
 */
class hcHLineFlat : public hcCircleFlat<2>{
public:

    float phi_i = 0.0f;		/*!< \brief the first end: an angle for an arc, a line parameter for a diameter	*/
    float phi_f = 0.0f;		/*!< \brief the second end, likewise											*/

    /*!	\brief the geodesic through two points; by default through (0.5, 0) and (0, 0.5)
     * 	\param	a	the first point, inside the unit circle
     * 	\param	b	the second, likewise
     * 	A pair init() refuses leaves the unit circle, hcCircleFlat's default, with both ends at 0.
     */
    explicit hcHLineFlat(const Vec2D &a = Vec2D(0.5, 0.0), const Vec2D &b = Vec2D(0.0, 0.5));

    /*!	\brief sets the geodesic through two points
     * 	\param	a	the first point; its length must not exceed 1
     * 	\param	b	the second, likewise
     * 	\return 1 for an arc, 2 for a diameter; 0, with an error reported and the members left as they
     * 			were, when a point lies outside the disc or both are at the origin
     */
    int init(const Vec2D &a, const Vec2D &b);

    /*!	\brief swaps the ends if needed so that the counterclockwise arc from \c phi_i to \c phi_f is the
     * 		   shorter one, which for an arc is the part inside the disc
     *
     * 	init() calls it; it is meaningful only for the angles of an arc.
     */
    void orderPhi();

    /*!	\brief prints the centre, the ends and the radius to stdout	*/
    void dump() const;
};

#endif
