#ifndef HCLINE_H
#define HCLINE_H

/*!	\file
 * 	\brief straight lines in n dimensions, with the 2D and 3D forms and their intersections
 *
 * 	A line is `pos + lambda * dir`. **The two derived classes are built differently**: hcLine2D from a
 * 	point and a direction, hcLine3D from two points — its direction is `p1 - p0`, so lambda 0 and 1 are
 * 	the two points.
 *
 * 	\par CUDA
 * 	Members marked \c HC_HOST_DEVICE are device-callable. hcLine3D::getIntersectionsWithSphere() is
 * 	host only: it uses Vec3D's spherical conversions, which compute in long double.
 */

#include "engine/hcHostDevice.h"
#include "engine/math/hcVec.h"
#include "engine/math/hcMatrix.h"
#include "engine/math/hcPlane.h"

#include <cmath>
#include <cstdio>

/*!	\brief a straight line in \c dim dimensions: pos + lambda * dir
 * 	\tparam	dim		the dimension
 *
 * 	A value type: two public vectors, rule of zero, trivially copyable. A default-constructed line is
 * 	degenerate — both vectors null. \c dir need not be unit length; lambda is measured in multiples of it.
 */
template<uint dim>
class hcLine{
public:

    Vec<dim, hcFloat> pos;						/*!< \brief a point on the line, lambda = 0		*/
    Vec<dim, hcFloat> dir;						/*!< \brief its direction, of any length			*/

    hcLine() = default;							/*!< \brief the degenerate line: both vectors null	*/

    /*!	\brief the line through a point in a direction
     * 	\param	point		the point, lambda = 0
     * 	\param	direction	the direction
     */
    HC_HOST_DEVICE hcLine(const Vec<dim, hcFloat> &point, const Vec<dim, hcFloat> &direction);

    /*!	\brief where this line meets another
     * 	\param	l		the other line
     * 	\param	result	receives the intersection point for 1, this line's \c pos for 2
     * 	\return 1 for one intersection; 2 when they are the same line; 0 when they do not meet — parallel,
     * 			or, above two dimensions, skew
     * 	\note	In 2D the equations are solved by Matrix::solveSLE(). Above 2D they are overdetermined, and
     * 			the closest points of the two lines are compared instead, within 1E-6.
     */
    HC_HOST_DEVICE int intersectsL(const hcLine<dim> &l, Vec<dim, hcFloat> &result) const;

    /*!	\brief whether a point lies on this line
     * 	\param	vec		the point
     * 	\param	result	receives the point's lambda when it does
     * 	\return 1 when the point lies on the line within 1E-7 per coordinate, else 0
     */
    HC_HOST_DEVICE int intersectsP(const Vec<dim, hcFloat> &vec, float &result) const;

    /*!	\brief sets the line through two points: pos = point1, dir = point2 - point1
     * 	\param	point1	the first point, lambda = 0
     * 	\param	point2	the second, lambda = 1
     * 	\return 1; 0, with an error printed and the line left as it was, when the points are closer than
     * 			num_eps
     */
    HC_HOST_DEVICE int createLineThroughPoints(const Vec<dim, hcFloat> &point1, const Vec<dim, hcFloat> &point2);

    /*!	\brief the lambda of the point on the line closest to a given one
     * 	\param	point	the point
     * 	\return dir . (point - pos) / dir . dir
     */
    [[nodiscard]] HC_HOST_DEVICE float pointProjection(const Vec<dim, hcFloat> &point) const;

    /*!	\brief sets point and direction
     * 	\param	vec1	the point
     * 	\param	vec2	the direction
     */
    HC_HOST_DEVICE void set(const Vec<dim, hcFloat> &vec1, const Vec<dim, hcFloat> &vec2);

    /*!	\brief sets the point
     * 	\param	vec		the point
     * 	\return 1, always
     */
    HC_HOST_DEVICE int setV1(const Vec<dim, hcFloat> &vec);

    /*!	\brief sets the direction
     * 	\param	vec		the direction
     * 	\return 1, always
     */
    HC_HOST_DEVICE int setV2(const Vec<dim, hcFloat> &vec);

    /*!	\brief the point at a parameter
     * 	\param	lambda	the parameter
     * 	\return pos + lambda * dir
     */
    [[nodiscard]] HC_HOST_DEVICE Vec<dim, hcFloat> getPos(hcFloat lambda) const;

    /*!	\brief prints the dimension, the point and the direction to stdout	*/
    HC_HOST_DEVICE void dump() const;
};

//------------------------------------------------------------------------------------------------------------
//------------------------------------------------------------------------------------------------------------
//------------------------------------------------------------------------------------------------------------
//
//                          Line
//
//------------------------------------------------------------------------------------------------------------
//------------------------------------------------------------------------------------------------------------
//------------------------------------------------------------------------------------------------------------

template<uint dim>
hcLine<dim>::hcLine(const Vec<dim, hcFloat> &point, const Vec<dim, hcFloat> &direction) :
	pos(point), dir(direction)
{}

template<uint dim>
void hcLine<dim>::set(const Vec<dim, hcFloat> &vec1, const Vec<dim, hcFloat> &vec2)
{
	pos = vec1;
	dir = vec2;
}

template<uint dim>
int hcLine<dim>::intersectsP(const Vec<dim, hcFloat> &vec, float &result) const
{
    float eps = 1E-7;

	result = 0.0;
	for(uint i=0; i<dim; ++i)
		if(fabs(dir.content[i]) > eps)
		{
			result = (vec.content[i] - pos.content[i]) / dir.content[i];
			break;
		}

	for(uint i=0; i<dim; ++i)
	{
		if(fabs(dir.content[i]) < eps)
		{
			if(fabs(vec.content[i] - pos.content[i]) > eps)
				return 0;
		}
		else
			if (fabs(result-(vec.content[i] - pos.content[i]) / dir.content[i]) > eps) // there is no solution in this case
				return 0;
	}

    return 1;
}

template<uint dim>
int hcLine<dim>::intersectsL(const hcLine<dim> &l, Vec<dim, hcFloat> &result) const
{
	if constexpr (dim > 2)
	{
		// pos + lambda dir and l.pos + mu l.dir: in more than two dimensions the equations are
		// overdetermined, so find the closest points (the 2x2 normal equations) and ask whether they meet
		constexpr hcFloat eps = 1E-6;								// solveSLE's tolerance
		const Vec<dim, hcFloat> w = pos - l.pos;
		const hcFloat a = dir.sp(dir), b = dir.sp(l.dir), c = l.dir.sp(l.dir);
		const hcFloat d = dir.sp(w), e = l.dir.sp(w);
		const hcFloat denom = a*c - b*b;							// |dir|^2 |l.dir|^2 sin^2 of the angle

		if(denom <= eps*eps * a*c)									// parallel
		{
			const Vec<dim, hcFloat> offset = w - dir * (d / a);		// w without its part along dir
			if(offset.length() >= eps)
				return 0;
			result = pos;
			return 2;												// the same line
		}

		const hcFloat lambda	= (b*e - c*d) / denom;
		const hcFloat mu		= (a*e - b*d) / denom;
		const Vec<dim, hcFloat> here	= getPos(lambda);
		const Vec<dim, hcFloat> there	= l.getPos(mu);
		if((here - there).length() >= eps)
			return 0;												// skew
		result = here;
		return 1;
	}

	else
	{
		Vec<dim, hcFloat> tv1(l.pos);
		Vec<dim, hcFloat> tv2;
		Vec<dim, hcFloat> res;
		tv2	-= l.dir;
		tv1	-= pos;
		Matrix<dim, 3, hcFloat> m;
		for(uint i=0; i<dim; ++i)
		{
			m(i, 0) = dir[i];
			m(i, 1)	= tv2[i];
			m(i, 2) = tv1[i];
		}
		uint erg = m.solveSLE(res); // TODO: actually, we don't need the entire result-vector, the first entry would suffice -> make more efficient?
		if (erg == 1)
		{
			result 	= getPos(res(0));
			return 1;
		}
		else if (erg == 2)
		{
			for(uint i=0; i<dim; ++i)
				result(i) = pos[i];
			return 2;
		}
		else
			return 0;
	}
}

template<uint dim>
float hcLine<dim>::pointProjection(const Vec<dim, hcFloat> &point) const
{
    Vec<dim, hcFloat> temp 	= point;
    temp			-= pos;
    return(dir.sp(temp) / dir.sp(dir));
}

template<uint dim>
int hcLine<dim>::createLineThroughPoints(const Vec<dim, hcFloat> &point1, const Vec<dim, hcFloat> &point2)
{
    Vec<dim, hcFloat> direction(point2);
    direction -= point1;

    if(direction.length() < num_eps)
    {
        printf("ERROR! Line::createLineThroughPoints: Points are (nearly) identical!\n");
        point1.dump();
        point2.dump();
        return 0;
    }
    pos	= point1;
    dir = direction;
    return 1;
}

template<uint dim>
Vec<dim, hcFloat> hcLine<dim>::getPos(hcFloat lambda) const
{
	Vec<dim, hcFloat> retval;

    for(uint i=0; i<dim; ++i)
        retval(i) = pos[i] + lambda * dir[i];

    return retval;
}

template<uint dim>
int hcLine<dim>::setV1(const Vec<dim, hcFloat> &vec){

	pos = vec;
	return 1;
}

template<uint dim>
int hcLine<dim>::setV2(const Vec<dim, hcFloat> &vec)
{
	dir = vec;
	return 1;
}

template<uint dim>
void hcLine<dim>::dump() const
{
    printf("Dumping hcLine (dim=%u):\n", dim);
    printf("pos: ");
    pos.dump();
    printf("dir: ");
    dir.dump();
}


template<uint dim> class hcSphere;

/*!	\brief a line in the plane, **from a point and a direction**	*/
class hcLine2D : public hcLine<2>{
public:

    /*!	\brief the line through a point in a direction; by default through the origin along (1, 1)
     * 	\param	point		the point
     * 	\param	direction	the direction
     */
    explicit hcLine2D(const Vec2D &point = Vec2D(0.0, 0.0),
                      const Vec2D &direction = Vec2D(1.0, 1.0));

    /*!	\brief the same, from components: a point (x1, y1) and a direction (x2, y2) — not two points
     * 	\param	x1	the point's x
     * 	\param	y1	the point's y
     * 	\param	x2	the direction's x
     * 	\param	y2	the direction's y
     */
    hcLine2D(float x1, float y1, float x2, float y2);
};

/*!	\brief a line in space, **from two points**, with plane and sphere intersections	*/
class hcLine3D : public hcLine<3>{
public:

    /*!	\brief the line through two points: pos = pos0, dir = pos1 - pos0
     * 	\param	pos0	the first point, lambda = 0
     * 	\param	pos1	the second, lambda = 1
     */
    HC_HOST_DEVICE explicit hcLine3D(const Vec3D &pos0 = Vec3D(0.0, 0.0, 0.0),
                                     const Vec3D &pos1 = Vec3D(1.0, 1.0, 1.0));

    /*!	\brief sets the line through two points, as the constructor does
     * 	\param	pos0	the first point
     * 	\param	pos1	the second
     */
    HC_HOST_DEVICE void init(const Vec3D &pos0, const Vec3D &pos1);

    /*!	\brief the parameters at which the line meets a sphere
     * 	\param	sphere			the sphere
     * 	\param	result0			receives the smaller lambda, or the tangent point's
     * 	\param	result1			receives the larger
     * 	\param	getInsidePos	ignored; see getIntersectionsWithSphere()
     * 	\return 2 for two intersections, 1 for a tangent (the lambdas within 1E-6), 0 for a miss
     * 	\warning Computes in float: from far away — 1 AU from the sun — the discriminant loses about 0.3%,
     * 			 which decides hit or miss near the limb (H4 in refactor/BUGS.md, open by decision).
     */
    HC_HOST_DEVICE int intersectsSphere3D(const hcSphere<3> &sphere, hcFloat &result0, hcFloat &result1, bool getInsidePos) const;

    /*!	\brief where the line meets a plane
     * 	\param	plane	the plane
     * 	\param	result	receives 1 for one point, 2 when the line lies in the plane, 0 when it is parallel
     * 					to it and misses
     * 	\return the point for 1, the line's \c pos for 2, the origin for 0
     */
    [[nodiscard]] HC_HOST_DEVICE Vec3D intersectsPlane3D(const hcPlane3D &plane, uint &result) const;

    /*!	\brief the points where the line pierces a sphere, nudged a relative 1E-6 off its surface
     * 	\param	sphere			the sphere
     * 	\param	result0			receives the first point, or the tangent point
     * 	\param	result1			receives the second point; the origin for a tangent
     * 	\param	getInsidePos	true to nudge the points just inside the sphere, false just outside; the
     * 							tangent point is not nudged
     * 	\return 2 for two points, 1 for a tangent, 0 for a miss or when the nudged points fail the
     * 			function's own inside/outside check
     */
    int getIntersectionsWithSphere(const hcSphere<3> &sphere, Vec3D &result0, Vec3D &result1, bool getInsidePos=false) const;
};


#endif
