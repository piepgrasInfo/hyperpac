#include "engine/hcQuaternion.h"
#include "engine/math/hcMatrix.h"

#include <cmath>

//------------------------------------------------------------------------------------------------------------
//------------------------------------------------------------------------------------------------------------
//------------------------------------------------------------------------------------------------------------
//
//                          hcQuaternion
//
//------------------------------------------------------------------------------------------------------------
//------------------------------------------------------------------------------------------------------------
//------------------------------------------------------------------------------------------------------------

hcQuaternion::hcQuaternion() :
    Vec4D(0.0, 0.0, 0.0, 1.0)
{}


hcQuaternion::hcQuaternion(hcFloat x, hcFloat y, hcFloat z, hcFloat w) :
    Vec4D(x,y,z,w)
{}

#ifdef GUI
hcQuaternion::hcQuaternion(const btQuaternion &other) :
    Vec4D(other.getX(), other.getY(), other.getZ(), other.getW())
{
    normalize();
}
#endif


hcQuaternion operator+(hcQuaternion lhs, const hcQuaternion &rhs){

	lhs += rhs;
	return lhs;
}


hcQuaternion operator-(hcQuaternion lhs, const hcQuaternion &rhs){

	lhs -= rhs;
	return lhs;
}


hcQuaternion operator*(hcQuaternion lhs, hcFloat scale){

	lhs *= scale;
	return lhs;
}


hcQuaternion operator*(hcFloat scale, hcQuaternion lhs){

	lhs *= scale;
	return lhs;
}


hcQuaternion operator/(hcQuaternion lhs, hcFloat scale){

    lhs /= scale;
    return lhs;
}


hcFloat operator*(const hcQuaternion &lhs, const hcQuaternion &rhs){

	return lhs.sp(rhs);
}


void hcQuaternion::set(const hcQuaternion &other){

    Vec4D::set(other[0], other[1], other[2], other[3]);
}

void hcQuaternion::interpolate(const hcQuaternion &start, const hcQuaternion &end, hcFloat factor){

    // below this 1 - cos(theta) the ends are too close for sin(theta) to divide by: linear interpolation
    constexpr hcFloat linearBelow = 1E-4;

    // q and -q are the same rotation: the end is taken on the start's side, so that the arc is the short one
    hcFloat cosTheta = start.sp(end);
    hcQuaternion endOnSameSide(end);
    if(cosTheta < 0.0)
    {
        cosTheta = -cosTheta;
        endOnSameSide *= -1.0;
    }

    hcFloat startWeight = 1.0 - factor;
    hcFloat endWeight = factor;
    if(1.0 - cosTheta > linearBelow)
    {
        const hcFloat theta = std::acos(cosTheta);
        const hcFloat sinTheta = std::sin(theta);
        startWeight = std::sin((1.0 - factor) * theta) / sinTheta;
        endWeight = std::sin(factor * theta) / sinTheta;
    }

    for(uint i=0; i<4; ++i)
        content[i] = startWeight * start[i] + endWeight * endOnSameSide[i];
}


void hcQuaternion::toMatrix(Matrix4x4 &matrix) const{

    matrix.loadIdentity();

    const hcFloat a = content[3];		// w
    const hcFloat b = content[0];		// x
    const hcFloat c = content[1];		// y
    const hcFloat d = content[2];		// z

    // the upper left 3x3 block, row-major
    matrix.content[0] = a*a + b*b - c*c - d*d;
    matrix.content[1] = 2*b*c - 2*a*d;
    matrix.content[2] = 2*b*d + 2*a*c;

    matrix.content[4] = 2*b*c + 2*a*d;
    matrix.content[5] = a*a - b*b + c*c - d*d;
    matrix.content[6] = 2*c*d - 2*a*b;

    matrix.content[8] = 2*b*d - 2*a*c;
    matrix.content[9] = 2*c*d + 2*a*b;
    matrix.content[10] = a*a - b*b - c*c + d*d;
}
