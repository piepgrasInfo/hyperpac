#ifndef HCCIRCLE_H
#define HCCIRCLE_H

/*!	\file
 * 	\brief circles: hcCircle in any dimension (the base of hcSphere), and hcCircleFlat, a circle in the
 * 		   plane with its line and circle intersections, which hcHline's hyperbolic lines build on
 *
 * 	\par Precision
 * 	Both store the radius as \c float whatever \c hcFloat is, and hcCircleFlat's intersections compute
 * 	in float — part of H4 in refactor/BUGS.md, left open by decision. Tangency is decided by exact float
 * 	equality, so in practice only round numbers produce it.
 */

#include "engine/hcHostDevice.h"
#include "engine/math/hcVec.h"
#include "engine/math/hcLine.h"

#include <cmath>
#include <cstdio>

/*!	\brief a circle, or in more dimensions a sphere's surface: a centre and a radius
 * 	\tparam	dim		the dimension of the space
 *
 * 	A value type: public members, rule of zero, trivially copyable. A default-constructed circle has
 * 	radius 0 at the origin.
 */
template<uint dim>
class hcCircle{
public:

    Vec<dim, hcFloat> pos;					/*!< \brief the centre												*/
    float radius = 0.0f;					/*!< \brief the radius, stored as float (see the file documentation)	*/

    hcCircle() = default;					/*!< \brief radius 0 at the origin									*/

    /*!	\brief a circle from centre and radius
     * 	\param	centre	the centre
     * 	\param	r		the radius, converted to float
     */
    HC_HOST_DEVICE hcCircle(const Vec<dim, hcFloat> &centre, hcFloat r);

    /*!	\brief sets centre and radius
     * 	\param	centre	the centre
     * 	\param	r		the radius, converted to float
     */
    HC_HOST_DEVICE void init(const Vec<dim, hcFloat> &centre, hcFloat r);

    /*!	\brief prints centre and radius to stdout	*/
    HC_HOST_DEVICE void dump() const;
};

/***************************************************************************************
 *  Circle
 **************************************************************************************/

template<uint dim>
hcCircle<dim>::hcCircle(const Vec<dim, hcFloat> &centre, hcFloat r) :
    pos(centre), radius(static_cast<float>(r))		// float, whatever hcFloat is: part of H4 (refactor/BUGS.md)
{}

template<uint dim>
void hcCircle<dim>::init(const Vec<dim, hcFloat> &centre, hcFloat r){

    radius 	= static_cast<float>(r);
    pos 	= centre;
}

template<uint dim>
void hcCircle<dim>::dump() const{

    printf("Dumping Circle:\n");
    printf("Center:\n");
    pos.dump();
    printf("Radius: %E\n\n", radius);
}


/*!	\brief a circle in the plane, with its intersections with lines and other circles
 * 	\tparam	dim		must be 2: the interface takes Vec2D, so no other dimension compiles
 *
 * 	A value type like hcCircle. hcHline derives its hyperbolic lines from it — the unit circle is the
 * 	Poincaré disc's boundary — and hcDCircle2D draws it.
 */
template<uint dim>
class hcCircleFlat{
public:

    Vec<dim, hcFloat> pos;					/*!< \brief the centre						*/
    float radius = 1.0f;					/*!< \brief the radius, stored as float		*/

    /*!	\brief a circle from centre and radius; by default the unit circle
     * 	\param	centre	the centre
     * 	\param	r		the radius
     */
    explicit hcCircleFlat(const Vec2D &centre = Vec2D(0.0, 0.0), float r = 1.0f);

    /*!	\brief sets centre and radius
     * 	\param	centre	the centre
     * 	\param	r		the radius
     */
    void init(const Vec2D& centre, float r);

    /*!	\brief sets centre and radius; the same as init()
     * 	\param	centre	the centre
     * 	\param	r		the radius
     */
    void set(const Vec2D& centre, float r);

    /*!	\brief where a line meets the circle
     * 	\param	line	the line
     * 	\param	result0	receives the first point, or the tangent point
     * 	\param	result1	receives the second point; untouched for a tangent
     * 	\return **1 for two points, 2 for a tangent** — the other way round from hcLine3D's — and 0 for a
     * 			miss
     */
    int intersectsL2D(const hcLine2D &line, Vec2D &result0, Vec2D &result1) const;

    /*!	\brief where another circle meets this one
     * 	\param	circle		the other circle
     * 	\param	result0		receives the first point, or the touching point
     * 	\param	result1		receives the second point
     * 	\param	resultline	receives the line through the two points: its \c pos the chord's midpoint
     * 	\return 1 for two points, 2 when the circles touch (from outside or inside), 0 when they are apart
     * 			or one lies inside the other
     */
    int intersectsC2D(const hcCircleFlat &circle, Vec2D &result0, Vec2D &result1, hcLine2D &resultline) const;

    /*!	\brief the tangent at a point of the circle: the radius vector turned a quarter counterclockwise
     * 	\param	in		the point; **not checked** to lie on the circle
     * 	\param	result	receives the tangent, as long as the radius
     * 	\return 1, always
     */
    int getTangentVecForced(const Vec2D &in, Vec2D &result) const;
};

/***************************************************************************************
 *  CircleFlat
 **************************************************************************************/

template<uint dim>
hcCircleFlat<dim>::hcCircleFlat(const Vec2D &centre, float r) :
    pos(centre), radius(r)
{}

template<uint dim>
void hcCircleFlat<dim>::init(const Vec2D &centre, float r){

    pos       = centre;
    radius    = r;
}

template<uint dim>
void hcCircleFlat<dim>::set(const Vec2D& centre, float r)
{
    init(centre, r);
}

template<uint dim>
int hcCircleFlat<dim>::intersectsL2D(const hcLine2D &line, Vec2D &result0, Vec2D &result1) const
{
	// the following stuff is obtained by inserting equation for line p = (v1 + t * v2)
	// into cirlce equation (p - pos_circle)^2 = radius^2
	// after fiddeling around a bit, the following variables offer themselves
	// computed in float, as it always was; the conversions are explicit
	Vec<dim, hcFloat> diffvec(line.pos);
	diffvec			-= pos;
	const auto s2 			= static_cast<float>(line.dir.sp(line.dir));
	const auto diff2 		= static_cast<float>(diffvec.sp(diffvec));
	const float numerator 	= 1 / s2;
	const auto quadterm 	= static_cast<float>(- diffvec.sp(line.dir) * numerator);
	const float test 		= (radius * radius - diff2) * numerator + quadterm * quadterm;

	if(test < 0)                         // no intersection
		return 0;
	else if (test == 0)
	{
		result0 = line.getPos(quadterm);   // tangential point
		return 2;
	}
	else
	{
		// the double square root the unqualified sqrt(float) always resolved to here
		const auto root 	= static_cast<float>(std::sqrt(static_cast<double>(test)));
		const float lambda0 = quadterm + root;
		const float lambda1 = quadterm - root;
		result0			= line.getPos(lambda0);
		result1			= line.getPos(lambda1);
		return 1;
	}
}

template<uint dim>
int hcCircleFlat<dim>::intersectsC2D(const hcCircleFlat &circle, Vec2D &result0, Vec2D &result1, hcLine2D &resultline) const{

	Vec<dim, hcFloat> diffvec(circle.pos);
	diffvec		-= pos;
	const auto dist 	= static_cast<float>(diffvec.length());

	if ((dist < circle.radius + radius) && (dist > std::abs(radius - circle.radius)))       // main case, intersection with two points
	{
		const float inv_dist 	= 1 / dist;
		// position of midpoint of chord connecting the intersection-points
		// relative to this->pos
		const auto chordpos 	= static_cast<float>(0.5 * (dist + inv_dist * (radius * radius - circle.radius * circle.radius)));
		diffvec.scale(chordpos / dist);

		resultline.pos 	= pos;
		resultline.pos	+= diffvec;			// v1 now holds the pos.vector to the midpoint of chord

		if (diffvec.content[0] == 0)      	// now get a vector perp. to diffvec as v2
			resultline.dir = Vec2D(1.0, 0.0);
		else
			resultline.dir = Vec2D(- diffvec.content[1] / diffvec.content[0], hcFloat{1});

		this->intersectsL2D(resultline, result0, result1);
		return 1;
	}
	else
	{
		if ((dist == circle.radius + radius) || (dist == std::abs(radius - circle.radius))) // circles touch each other
		{
			// towards the other centre — except when this circle touches the inside of a larger one,
			// whose surface is on the far side of this centre
			const bool insideTheOther = dist < circle.radius + radius && radius < circle.radius;
			diffvec.scale((insideTheOther ? -radius : radius) / dist);
			result0 = pos;
			result0 += diffvec;
			return 2;
		}
		else                                                                             // no intersection
			return 0;
	}
}

template<uint dim>
int hcCircleFlat<dim>::getTangentVecForced(const Vec2D &in, Vec2D &result) const{

	Vec2D tempvec 	= in;
	tempvec 		-= pos;

    result(0) 		= -tempvec[1];
    result(1) 		=  tempvec[0];
    return 1;
}

#endif
