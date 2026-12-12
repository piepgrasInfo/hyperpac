#include "engine/math/hcPlane.h"
#include "engine/math/hcLine.h"
#include "engine/hcTools.h"

#include <cmath>

hcPlane3D::hcPlane3D(const Vec3D &point, const Vec3D &normalVector)
{
    (void)init(point, normalVector);		// a null normal is reported and kept: the plane shows it failed
}

hcPlane3D::hcPlane3D(const Vec3D &pos0, const Vec3D &pos1, const Vec3D &pos2) :
    normal()								// null until init succeeds, so a failed construction shows
{
    (void)init(pos0, pos1, pos2);
}

bool hcPlane3D::operator==(const hcPlane3D &other) const
{
    // the same plane: parallel unit normals, of either sign, and the other's point in this plane
    const Vec3D normalsCross	= normal.cp(other.normal);
    const Vec3D offset			= other.pos - pos;
    return normalsCross.isNullVector() && std::fabs(offset.sp(normal)) < num_eps;
}

bool hcPlane3D::init(const Vec3D &point, const Vec3D &normalVector)
{
	normal 	= normalVector;
	pos 	= point;

    if(normal.isNullVector())
    {
        PRINTERR("the normal is the null vector");
        return false;
    }

    this->normal.normalize();
    return true;
}

bool hcPlane3D::init(const Vec3D &pos0, const Vec3D &pos1, const Vec3D &pos2)
{
    const Vec3D distVec0 = pos1 - pos0;
    const Vec3D distVec1 = pos2 - pos0;

    const hcLine<3> line(pos0, distVec0);

    float result		= 0.0f;
    const int isOnLine	= line.intersectsP(pos2, result);
    if(isOnLine == 1)
    {
        PRINTERR("the three points are collinear and span no plane");
        return false;
    }

    Vec3D cross = distVec0.cp(distVec1);
    constexpr hcFloat minLength = 1E-10;	// normalize()'s threshold, so no plane that used to succeed fails
    if(cross.length() < minLength)			// p0 == p1 or p1 == p2, which the line test above cannot see
    {
        PRINTERR("two of the three points coincide, so they span no plane");
        return false;
    }

    normal = cross.normalize();

    this->pos		= pos0;

    return true;
}

void hcPlane3D::dump() const{

    printf("Dumping hcPlane:\n");
    printf("Position:\n");
    pos.dump();
    printf("Normal:\n");
    normal.dump();
}
