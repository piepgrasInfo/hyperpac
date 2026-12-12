#include "engine/math/hcLine.h"
#include "engine/math/hcVec.h"
#include "engine/math/hcSphere.h"

#include <cmath>
#include <cstdio>

//------------------------------------------------------------------------------------------------------------
//------------------------------------------------------------------------------------------------------------
//------------------------------------------------------------------------------------------------------------
//
//                          Line2D
//
//------------------------------------------------------------------------------------------------------------
//------------------------------------------------------------------------------------------------------------
//------------------------------------------------------------------------------------------------------------

hcLine2D::hcLine2D(float x1, float y1, float x2, float y2) :
    hcLine<2>(Vec2D(x1, y1), Vec2D(x2, y2))
{}

hcLine2D::hcLine2D(const Vec2D &point, const Vec2D &direction) :
    hcLine<2>(point, direction)
{}


//------------------------------------------------------------------------------------------------------------
//------------------------------------------------------------------------------------------------------------
//------------------------------------------------------------------------------------------------------------
//
//                          Line3D
//
//------------------------------------------------------------------------------------------------------------
//------------------------------------------------------------------------------------------------------------
//------------------------------------------------------------------------------------------------------------

hcLine3D::hcLine3D(const Vec3D &pos0, const Vec3D &pos1) : hcLine<3>(pos0, pos1-pos0)
{}

void hcLine3D::init(const Vec3D &pos0, const Vec3D &pos1)
{
	this->pos = pos0;
	this->dir = pos1;
	this->dir -= pos0;
}

int hcLine3D::intersectsSphere3D(const hcSphere<3> &sphere, hcFloat &result0, hcFloat &result1,
                                  [[maybe_unused]] bool getInsidePos) const
{
    // TODO H4, left open by decision: the arithmetic is float, which from 1 AU loses about 0.3% of the
    // discriminant (refactor/BUGS.md). The narrowing below is explicit, not changed.
    const float eps = 1E-6f;
    const Vec3D d = this->dir;

    const auto dx    = static_cast<float>(d[0]);
    const auto dy    = static_cast<float>(d[1]);
    const auto dz    = static_cast<float>(d[2]);

    Vec3D p0 	= this->pos;
    p0 			-= sphere.pos;

    const auto px   = static_cast<float>(p0[0]);
    const auto py   = static_cast<float>(p0[1]);
    const auto pz   = static_cast<float>(p0[2]);

    const auto d2    = static_cast<float>(d.sp(d));
    const float r2   = sphere.radius * sphere.radius;
    const auto p2    = static_cast<float>(p0.sp(p0));

    // quadratic extension
    const float first	= - (px * dx + py * dy + pz * dz) / d2;
    float square		= (px * dx + py * dy + pz * dz) / d2;
    square				= square * square;
    const float root	= std::sqrt((r2 - p2) / d2 + square);	// the float overload, as nvcc's global sqrt was

    result0     = first - root;
    result1     = first + root;

    if(std::isnan(result0))
    {
        if(std::isnan(result1))
            return 0;       // there is no real solution to the quadratic equation
        else
        {
            printf("ERROR! Line3D::intersectsSphere3D: this case should not be possible");
            result0 = result1;
            return 1;
        }
    }
    else
    {
        if(fabs(result0 - result1) < eps)   // line tangential to sphere
            return 1;
        else                                // default case with two intersection points
            return 2;
    }
}

Vec3D hcLine3D::intersectsPlane3D(const hcPlane3D &plane, uint &result) const
{
	const hcFloat sp	= this->dir * plane.normal;

	if(std::fabs(sp) < 1E-6)		// plane and line are parallel
	{
		if(std::fabs(plane.normal * (this->pos - plane.pos)) < 1E-6)	// line lies in plane
		{
			result	= 2;
			return this->pos;
		}
		result	= 0;
		return Vec3D(0.0, 0.0, 0.0);
	}

	const Vec3D p1		= plane.pos;
	const Vec3D n		= plane.normal;
	const Vec3D p2		= this->pos;
	const Vec3D d		= this->dir;

	const hcFloat x		= (p1*n - p2*n) / (d*n);
	result			= 1;
	Vec3D retval	= p2 + x*d;
	return retval;
}

int hcLine3D::getIntersectionsWithSphere(const hcSphere<3> &sphere, Vec3D &result0, Vec3D &result1, bool getInsidePos) const
{
    const float eps = 1E-6f;

    hcFloat lambda0 = 0.0, lambda1 = 0.0;
    const int result = intersectsSphere3D(sphere, lambda0, lambda1, getInsidePos);

    if(result == 0)
    {
        result0.zero();
        result1.zero();
        return 0;
    }

    if(result == 2)
    {
        // relative to the sphere's centre: the radius set below is the sphere's
        result0	= getPos(lambda0) - sphere.pos;
        result1	= getPos(lambda1) - sphere.pos;

        result0	= result0.convCoordCart2Spher();
        result1 = result1.convCoordCart2Spher();

        if(getInsidePos)
        {
            result0(0) = sphere.radius - sphere.radius * eps;
            result1(0) = sphere.radius - sphere.radius * eps;
        }
        else
        {
            result0(0) = sphere.radius + sphere.radius * eps;
            result1(0) = sphere.radius + sphere.radius * eps;
        }

        result0 = result0.convCoordSpher2Cart();
        result1 = result1.convCoordSpher2Cart();

        // --------------------------------------------------------------------------------
        // this is just a test and might be omitted for better program performance later on
        // --------------------------------------------------------------------------------
        const Vec3D pos0 = result0.convCoordCart2Spher();
        const Vec3D pos1 = result1.convCoordCart2Spher();

        result0 += sphere.pos;
        result1 += sphere.pos;

        if(getInsidePos)
        {
            if(pos0[0] >= sphere.radius)
            {
                printf("ERROR! Line3D::getIntersectionsWithSphere: Test failed! Position inside sphere requested, but pos0 is outside!\n");
                pos0.dump();
                return 0;
            }
            if(pos1[0] >= sphere.radius)
            {
                printf("ERROR! Line3D::getIntersectionsWithSphere: Test failed! Position inside sphere requested, but pos1 is outside!\n");
                pos1.dump();
                return 0;
            }
        }
        else
        {
            if(pos0[0] <= sphere.radius)
            {
                printf("ERROR! Line3D::getIntersectionsWithSphere: Test failed! Position outside sphere requested, but pos0 is inside!\n");
                pos0.dump();
                return 0;
            }
            if(pos1[0] <= sphere.radius)
            {
                printf("ERROR! Line3D::getIntersectionsWithSphere: Test failed! Position outside sphere requested, but pos1 is inside!\n");
                pos1.dump();
                return 0;
            }
        }
        // --------------------------------------------------------------------------------
        // this is just a test and might be omitted for better program performance later on
        // --------------------------------------------------------------------------------
        return 2;
    }

    if(result == 1)     // TODO: has to be amended in accordance with getInsidePos parameter
    {
        result0 = getPos(lambda0);
        result1	= Vec3D(0.0, 0.0, 0.0);
        return 1;
    }

    printf("ERROR! Line3D::getIntersectionsWithSphere(): This case (result == %i) thould not be possible!\n", result);
    return -1;
}




