#ifndef HCHYPERBOLIC_H
#define HCHYPERBOLIC_H

/*!	\file
 * 	\brief the hyperbolic plane in the hyperboloid model: points, isometries, distances, geodesics, and the Poincaré
 * 		   disc they are drawn in
 *
 * 	**The model.** A point of the hyperbolic plane (curvature -1) is a point (x, y, t) of the upper sheet of the
 * 	hyperboloid t² - x² - y² = 1, t > 0. The Minkowski product <p, q> = t_p t_q - x_p x_q - y_p y_q gives the distance:
 * 	cosh d(p, q) = <p, q>. The origin is (0, 0, 1). The isometries that keep the orientation are the 3 x 3 matrices
 * 	that keep the product and the upper sheet (SO+(2, 1)); they compose by multiplication, and turn and translate
 * 	without the case distinctions of the disc's Möbius maps.
 *
 * 	**The Poincaré disc** is the model the 2D test scene draws in, as hcHline and hcDHypLineSeg2D do: the point
 * 	(x, y, t) is drawn at (x, y) / (1 + t) in the unit disc. It is conformal - angles are drawn true - and draws a
 * 	geodesic as an arc of a circle orthogonal to the unit circle, or a diameter.
 *
 * 	**A frame** is an isometry read as a place and a heading: it carries the origin to the place and the x axis to the
 * 	heading. polar() gives a point by its distance and direction from the origin; a frame times polar() gives it from
 * 	the frame's place, measured from its heading: this is how shapes are drawn about a moving point.
 *
 * 	Plain values in double precision: a point far out - t of some 10⁴ at a distance of 10 - keeps its digits, where the
 * 	float of the 2D vertices would not; points become float only when drawn.
 */

#include <array>

/*!	\brief a point of the hyperbolic plane on the hyperboloid t² - x² - y² = 1 (file documentation)
 *
 * 	A value type, trivially copyable; the default is the origin. Nothing checks that x, y, t lie on the hyperboloid:
 * 	the makers below and the isometries keep them there, up to rounding.
 */
struct hcHypPoint{
    double x = 0.0;     /*!< \brief the first space-like coordinate			*/
    double y = 0.0;     /*!< \brief the second									*/
    double t = 1.0;     /*!< \brief the time-like coordinate, 1 at the origin	*/
};

/*!	\brief the Minkowski product t_a t_b - x_a x_b - y_a y_b; cosh of the distance for two points of the plane
 * 	\param	a	a point
 * 	\param	b	another
 * 	\return	the product, 1 or more for points of the plane
 */
double hypMinkowski(const hcHypPoint &a, const hcHypPoint &b);

/*!	\brief the hyperbolic distance between two points
 * 	\param	a	a point
 * 	\param	b	another
 * 	\return	acosh <a, b>; 0 where rounding puts the product below 1
 */
double hypDistance(const hcHypPoint &a, const hcHypPoint &b);

/*!	\brief the point at a distance from the origin in a direction
 * 	\param	angle		the direction, radians from the x axis, anticlockwise
 * 	\param	distance	the distance
 * 	\return	(sinh d cos a, sinh d sin a, cosh d)
 */
hcHypPoint hypPolar(double angle, double distance);

/*!	\brief where a point is drawn in the Poincaré disc
 * 	\param	p	the point
 * 	\return	(x, y) / (1 + t), inside the unit disc
 */
std::array<double, 2> hypToPoincare(const hcHypPoint &p);

/*!	\brief where a point is drawn in the view of the hyperboloid from (0, 0, -s), on the plane t = 0: a point at
 * 		   distance d from the origin lands at sinh d / (cosh d + s) from the centre, inside the unit disc
 * 	\param	p			the point
 * 	\param	viewpoint	s, 0 or more: 1 is the Poincaré disc (hypToPoincare()), 0 the Klein disc; the farther, the
 * 						smaller what is near the origin and the larger what is far - the view zooms out
 * 	\return	(x, y) / (s + t)
 */
std::array<double, 2> hypProject(const hcHypPoint &p, double viewpoint);

/*!	\brief the point drawn at a place of the Poincaré disc
 * 	\param	u	the place's x, with u² + v² < 1
 * 	\param	v	its y
 * 	\return	(2u, 2v, 1 + u² + v²) / (1 - u² - v²)
 */
hcHypPoint hypFromPoincare(double u, double v);

/*!	\brief an isometry of the hyperbolic plane that keeps the orientation: a matrix of SO+(2, 1) acting on (x, y, t)
 *
 * 	A value type; the default is the identity. Made by the static makers, composed with operator*: (a * b)(p) is
 * 	a(b(p)), b first. Read as a frame (file documentation), translation(angle, d) * rotation(phi) is the place at d in
 * 	the direction angle, heading phi measured in the frame that moved there along the geodesic.
 */
class hcHypIsometry{
public:

    std::array<std::array<double, 3>, 3> m{{{1.0, 0.0, 0.0}, {0.0, 1.0, 0.0}, {0.0, 0.0, 1.0}}};	/*!< \brief rows of the matrix on (x, y, t)	*/

    /*!	\brief the turn about the origin
     * 	\param	angle	radians, anticlockwise
     * 	\return	the rotation
     */
    static hcHypIsometry rotation(double angle);

    /*!	\brief the translation along the geodesic through the origin in a direction: the origin goes to
     * 		   hypPolar(angle, distance), and the geodesic is carried along itself
     * 	\param	angle		the direction, radians from the x axis
     * 	\param	distance	how far, negative backwards
     * 	\return	the translation
     */
    static hcHypIsometry translation(double angle, double distance);

    /*!	\brief the translation that carries the origin to a point along the geodesic between them
     * 	\param	p	the point
     * 	\return	the translation; the identity for the origin
     */
    static hcHypIsometry translationTo(const hcHypPoint &p);

    /*!	\brief the point reflection in the origin, the half turn: (x, y, t) to (-x, -y, t)
     * 	\return	rotation(pi), exactly
     */
    static hcHypIsometry halfTurn();

    /*!	\brief the isometry applied to a point
     * 	\param	p	the point
     * 	\return	the image
     */
    [[nodiscard]] hcHypPoint operator()(const hcHypPoint &p) const;

    /*!	\brief the composition: this after other
     * 	\param	other	applied first
     * 	\return	the composed isometry
     */
    [[nodiscard]] hcHypIsometry operator*(const hcHypIsometry &other) const;

    /*!	\brief the inverse: J mᵀ J with J = diag(-1, -1, 1), exact for a matrix of SO+(2, 1)
     * 	\return	the inverse isometry
     */
    [[nodiscard]] hcHypIsometry inverse() const;

    /*!	\brief the image of the origin: the frame's place
     * 	\return	the third column
     */
    [[nodiscard]] hcHypPoint origin() const;
};

/*!	\brief the direction from one point to another, as an angle at the first point measured in a frame there
 * 	\param	frame	a frame (file documentation); its place is the first point
 * 	\param	to		the other point, not the frame's place
 * 	\return	the angle, radians, of the geodesic's start, in (-pi, pi]
 */
double hypDirection(const hcHypIsometry &frame, const hcHypPoint &to);

/*!	\brief the frame at a point heading for another, along the geodesic between them
 * 	\param	from	the frame's place
 * 	\param	to		where it heads; not the same point
 * 	\return	translationTo(from) * rotation(the direction to \c to there)
 */
hcHypIsometry hypFrameTowards(const hcHypPoint &from, const hcHypPoint &to);

/*!	\brief the point a fraction of the way along the geodesic from one point to another
 * 	\param	a	the start
 * 	\param	b	the end
 * 	\param	s	the fraction: 0 at a, 1 at b, outside [0, 1] beyond them
 * 	\return	the point at s d(a, b) from a towards b
 */
hcHypPoint hypLerp(const hcHypPoint &a, const hcHypPoint &b, double s);

/*!	\brief a segment of a geodesic, kept in the frame that puts it on the x axis: from the origin to (sinh L, 0, cosh L)
 *
 * 	Made once, asked often: the distance of a point from it, and which side of it the point lies on.
 */
class hcHypSegment{
public:

    hcHypIsometry frame;            /*!< \brief carries the origin to the start and the x axis along the segment	*/
    hcHypIsometry toFrame;          /*!< \brief its inverse: points into the segment's frame						*/
    double length = 0.0;            /*!< \brief its hyperbolic length												*/

    hcHypSegment() = default;       /*!< \brief a segment of length zero at the origin								*/

    /*!	\brief the segment between two points
     * 	\param	a	its start
     * 	\param	b	its end; the same point as a gives a segment of length zero, heading along x
     */
    hcHypSegment(const hcHypPoint &a, const hcHypPoint &b);

    /*!	\brief how far a point is from the segment: from its nearest point, an end or between them
     * 	\param	p		the point
     * 	\param	side	if not nullptr, receives +1 when p lies to the left of the segment (seen from its start
     * 					towards its end), -1 to the right, 0 on its geodesic
     * 	\return	the distance
     */
    double distance(const hcHypPoint &p, int *side = nullptr) const;

    /*!	\brief a point near the segment: at a distance to one side of its point at a parameter
     * 	\param	s		where along it, a fraction of its length
     * 	\param	offset	how far to the left (negative: to the right), along the perpendicular
     * 	\return	the point
     */
    [[nodiscard]] hcHypPoint offsetPoint(double s, double offset) const;
};

#endif // HCHYPERBOLIC_H
