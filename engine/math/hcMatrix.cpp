#include "engine/math/hcVec.h"
#include "engine/math/hcMatrix.h"
#include "engine/hcConstants.h"		// PI

#include <cmath>

#ifdef GUI
#include "engine/hcQuaternion.h"
#endif

//------------------------------------------------------------------------------------------------------------
//------------------------------------------------------------------------------------------------------------
//------------------------------------------------------------------------------------------------------------
//
//                          Matrix2x2
//
//------------------------------------------------------------------------------------------------------------
//------------------------------------------------------------------------------------------------------------
//------------------------------------------------------------------------------------------------------------

//------------------------------------------------------------------------------------------------------------
//------------------------------------------------------------------------------------------------------------
//------------------------------------------------------------------------------------------------------------
//
//                          Matrix3x3
//
//------------------------------------------------------------------------------------------------------------
//------------------------------------------------------------------------------------------------------------
//------------------------------------------------------------------------------------------------------------

void Matrix3x3::convertSphericalToCartesian(const Vec3D &cartPos)
{
	const Vec3D posS	= cartPos.convCoordCart2Spher();
    const double t	= posS[1];
    const double p	= posS[2];

    this->loadZeroes();

    content[0] = static_cast<hcFloat>(sinl(t) * cosl(p));
    content[1] = static_cast<hcFloat>(cosl(t) * cosl(p));
    content[2] = static_cast<hcFloat>(-sinl(p));

    content[3] = static_cast<hcFloat>(sinl(t) * sinl(p));
    content[4] = static_cast<hcFloat>(cosl(t) * sinl(p));
    content[5] = static_cast<hcFloat>(cosl(p));

    content[6] = static_cast<hcFloat>(cosl(t));
    content[7] = static_cast<hcFloat>(-sinl(t));
    content[8] = 0.0;
}

void Matrix3x3::convertCartesianToSpherical(const Vec3D &cartPos)
{

	const Vec3D posS	= cartPos.convCoordCart2Spher();
	const double t	= posS[1];
	const double p	= posS[2];

    content[0] = static_cast<hcFloat>(sinl(t) * cosl(p));
    content[1] = static_cast<hcFloat>(sinl(t) * sinl(p));
    content[2] = static_cast<hcFloat>(cosl(t));

    content[3] = static_cast<hcFloat>(cosl(t) * cosl(p));
    content[4] = static_cast<hcFloat>(cosl(t) * sinl(p));
    content[5] = static_cast<hcFloat>(-sinl(t));

    content[6] = static_cast<hcFloat>(-sinl(p));
    content[7] = static_cast<hcFloat>(cosl(p));
    content[8] = 0.0;
}

template<class S>
void Matrix3x3::loadRotationX(S theta)
{
	loadZeroes();
	content[0]	= 1.0;
	content[4]	= static_cast<hcFloat>(cosl(theta));
	content[5]	= static_cast<hcFloat>(-sinl(theta));
	content[7]	= static_cast<hcFloat>(sinl(theta));
	content[8]	= static_cast<hcFloat>(cosl(theta));
}

template<class S>
void Matrix3x3::loadRotationY(S theta)
{
	loadZeroes();
	content[0]	= static_cast<hcFloat>(cosl(theta));
	content[2]	= static_cast<hcFloat>(sinl(theta));
	content[4]	= 1.0;
	content[6]	= static_cast<hcFloat>(-sinl(theta));
	content[8]	= static_cast<hcFloat>(cosl(theta));
}

template<class S>
void Matrix3x3::loadRotationZ(S theta)
{
	loadZeroes();
	content[0]	= static_cast<hcFloat>(cosl(theta));
	content[1]	= static_cast<hcFloat>(-sinl(theta));
	content[3]	= static_cast<hcFloat>(sinl(theta));
	content[4]	= static_cast<hcFloat>(cosl(theta));
	content[8]	= 1.0;
}

template<class S>
void Matrix3x3::rotateAroundAxis(Vec3D axis, S angle)
{
	const auto cost	= static_cast<hcFloat>(cosl(angle));
	const auto sint	= static_cast<hcFloat>(sinl(angle));
	axis.scale(1.0/axis.length());
	const hcFloat ux		= axis[0];
	const hcFloat uy		= axis[1];
	const hcFloat uz		= axis[2];

	operator()(0, 0) 	= cost + ux*ux*(1-cost);
	operator()(0, 1) 	= ux*uy*(1-cost)-uz*sint;
	operator()(0, 2) 	= ux*uz*(1-cost)+uy*sint;

	operator()(1, 0) 	= uy*ux*(1-cost)+uz*sint;
	operator()(1, 1) 	= cost+uy*uy*(1-cost);
	operator()(1, 2) 	= uy*uz*(1-cost)-ux*sint;

	operator()(2, 0) 	= uz*ux*(1-cost)-uy*sint;
	operator()(2, 1) 	= uz*uy*(1-cost)+ux*sint;
	operator()(2, 2) 	= cost+uz*uz*(1-cost);
}

// the passive Euler transformation; see Madelung 1964, Die mathematischen Hilfsmittel des Physikers,
// and Fränz & Harper 2002, Heliospheric coordinate systems
template<class S>
void Matrix3x3::loadEulerTransform(S omega, S theta, S phi)
{
	loadZeroes();
	content[0]	=  static_cast<hcFloat>(cosl(phi)*cosl(omega) - sinl(phi)*sinl(omega)*cosl(theta));
	content[1]	=  static_cast<hcFloat>(cosl(phi)*sinl(omega) + sinl(phi)*cosl(omega)*cosl(theta));
	content[2]	=  static_cast<hcFloat>(sinl(phi)*sinl(theta));

	content[3]	= static_cast<hcFloat>(-sinl(phi)*cosl(omega) - cosl(phi)*sinl(omega)*cosl(theta));
	content[4]	= static_cast<hcFloat>(-sinl(phi)*sinl(omega) + cosl(phi)*cosl(omega)*cosl(theta));
	content[5]	=  static_cast<hcFloat>(cosl(phi)*sinl(theta));

	content[6]	=  static_cast<hcFloat>(sinl(omega)*sinl(theta));
	content[7]	= static_cast<hcFloat>(-cosl(omega)*sinl(theta));
	content[8]	=  static_cast<hcFloat>(cosl(theta));
}

//------------------------------------------------------------------------------------------------------------
//------------------------------------------------------------------------------------------------------------
//------------------------------------------------------------------------------------------------------------
//
//                          Matrix4x4
//
//------------------------------------------------------------------------------------------------------------
//------------------------------------------------------------------------------------------------------------
//------------------------------------------------------------------------------------------------------------

void Matrix4x4::loadTFMatrix(const Vec3D &right, const Vec3D &up, const Vec3D &back, const Vec3D &pos){

    const uint n = 4;
    for(uint i=0;i<n-1;++i)
    {
        this->content[i*n+0] = right.content[i];
        this->content[i*n+1] = up.content[i];
        this->content[i*n+2] = back.content[i];
        this->content[i*n+3] = pos.content[i];
    }
    this->content[3*4 + 0] = 0.0;
    this->content[3*4 + 1] = 0.0;
    this->content[3*4 + 2] = 0.0;
    this->content[3*4 + 3] = 1.0;

}

template<class S>
void Matrix4x4::rotatex(S phi){

    Matrix4x4 rotmat;
    rotmat.content[0] 	= 1;
    rotmat.content[5] 	= static_cast<hcFloat>(cosl(phi));
    rotmat.content[6] 	= static_cast<hcFloat>(-sinl(phi));
    rotmat.content[9] 	= static_cast<hcFloat>(sinl(phi));
    rotmat.content[10] 	= static_cast<hcFloat>(cosl(phi));
    rotmat.content[15] 	= 1;
    *this = rotmat * *this;
}

template<class S>
void Matrix4x4::rotatey(S phi){

    Matrix4x4 rotmat;
    rotmat.content[0] 	= static_cast<hcFloat>(cosl(phi));
    rotmat.content[2] 	= static_cast<hcFloat>(sinl(phi));
    rotmat.content[5] 	= 1;
    rotmat.content[8] 	= static_cast<hcFloat>(-sinl(phi));
    rotmat.content[10] 	= static_cast<hcFloat>(cosl(phi));
    rotmat.content[15] 	= 1;
    *this = rotmat * *this;
}

template<class S>
void Matrix4x4::rotatez(S phi){

    Matrix4x4 rotmat;
    rotmat.content[0] 	= static_cast<hcFloat>(cosl(phi));
    rotmat.content[1] 	= static_cast<hcFloat>(-sinl(phi));
    rotmat.content[4] 	= static_cast<hcFloat>(sinl(phi));
    rotmat.content[5] 	= static_cast<hcFloat>(cosl(phi));
    rotmat.content[10] 	= 1;
    rotmat.content[15] 	= 1;
    *this = rotmat * *this;
}

// http://math.stackexchange.com/questions/293116/rotating-one-3-vector-to-another
// Rodrigues rotation formula
void Matrix4x4::rotateAtoB(const Vec3D &a, const Vec3D &b)
{
    const double eps  = 1E-9;

    const double theta2 = a.getAngle2(b);				// atan2 form: accurate near 0 and pi, where it matters here

    if(theta2 < eps)
    {
        loadIdentity();
        return;
    }

    Vec3D x;
    if(PI - theta2 < eps)
    {
        // antiparallel: a half-turn about any axis perpendicular to a will do. Cross a with the
        // coordinate axis along which it is smallest, which is the one furthest from parallel to it.
        Vec3D e;
        if(fabs(a[0]) < fabs(a[1]))
        	e = fabs(a[0]) < fabs(a[2]) ? Vec3D(1.0, 0.0, 0.0) : Vec3D(0.0, 0.0, 1.0);
        else
        	e = fabs(a[1]) < fabs(a[2]) ? Vec3D(0.0, 1.0, 0.0) : Vec3D(0.0, 0.0, 1.0);
        x = a.cp(e);
    }
    else
        x = a.cp(b);
    x.normalize();

    Matrix3x3 A;
    A.content[0] =  0.0;
    A.content[1] = -x[2];
    A.content[2] =  x[1];
    A.content[3] =  x[2];
    A.content[4] =  0.0;
    A.content[5] = -x[0];
    A.content[6] = -x[1];
    A.content[7] =  x[0];
    A.content[8] =  0.0;

    Matrix3x3 rot;
    rot.loadIdentity();

    rot += sinl(theta2) * A + (1 - cosl(theta2)) * A * A;

    this->loadZeroes();
    this->operator()(0, 0) = rot(0, 0);
    this->operator()(0, 1) = rot(0, 1);
    this->operator()(0, 2) = rot(0, 2);

    this->operator()(1, 0) = rot(1, 0);
    this->operator()(1, 1) = rot(1, 1);
    this->operator()(1, 2) = rot(1, 2);

    this->operator()(2, 0) = rot(2, 0);
    this->operator()(2, 1) = rot(2, 1);
    this->operator()(2, 2) = rot(2, 2);

    this->operator()(3, 3) = 1.0;
}

#ifdef GUI
void Matrix4x4::set(const aiMatrix4x4 &mat){

    content[0] 	= mat.a1;
    content[1] 	= mat.a2;
    content[2] 	= mat.a3;
    content[3] 	= mat.a4;

    content[4]	= mat.b1;
    content[5] 	= mat.b2;
    content[6] 	= mat.b3;
    content[7] 	= mat.b4;

    content[8] 	= mat.c1;
    content[9] 	= mat.c2;
    content[10] = mat.c3;
    content[11] = mat.c4;

    content[12] = mat.d1;
    content[13] = mat.d2;
    content[14] = mat.d3;
    content[15] = mat.d4;
}
#endif

#ifdef GUI
void Matrix4x4::scaleRotTrans(const Vec3D &scale, const hcQuaternion &rot, const Vec3D &trans){

    content[0] 	= scale[0];
    content[1] 	= 0.0;
    content[2] 	= 0.0;
    content[3] 	= 0.0;

    content[4] 	= 0.0;
    content[5] 	= scale[1];
    content[6] 	= 0.0;
    content[7] 	= 0.0;

    content[8] 	= 0.0;
    content[9] 	= 0.0;
    content[10] = scale[2];
    content[11] = 0.0;

    content[12] = 0.0;
    content[13] = 0.0;
    content[14] = 0.0;
    content[15] = 1.0;

    Matrix4x4 rotation;
    rot.toMatrix(rotation);

    *this = rotation * *this;

    translate(trans[0], trans[1], trans[2]);
}
#endif

//------------------------------------------------------------------------------------------------------------
//------------------------------------------------------------------------------------------------------------
//------------------------------------------------------------------------------------------------------------
//
//                          Matrix5x5
//
//------------------------------------------------------------------------------------------------------------
//------------------------------------------------------------------------------------------------------------
//------------------------------------------------------------------------------------------------------------

// TODO M5, left open by decision: the last row is written to indices 12 to 16 — the 4x4 layout — i.e.
// into rows 2 and 3, and row 4 is never set. No caller.
void Matrix5x5::loadTFMatrix(const Vec4D &right, const Vec4D &up, const Vec4D &back, const Vec4D &over, const Vec4D &pos){

    const uint n = 5;
    for(uint i=0;i<n-1;++i)
    {
        this->content[i*n+0] = right[i];
        this->content[i*n+1] = up[i];
        this->content[i*n+2] = back[i];
        this->content[i*n+3] = over[i];
        this->content[i*n+4] = pos[i];
    }
    this->content[3*4 + 0] = 0.0;
    this->content[3*4 + 1] = 0.0;
    this->content[3*4 + 2] = 0.0;
    this->content[3*4 + 3] = 0.0;
    this->content[3*4 + 4] = 1.0;

}

template<class S>
void Matrix5x5::rotateXY(S phi){

    Matrix5x5 rotmat;
    rotmat.content[0] 	= static_cast<hcFloat>(cosl(phi));
    rotmat.content[1] 	= static_cast<hcFloat>(sinl(phi));
    rotmat.content[5] 	= static_cast<hcFloat>(-sinl(phi));
    rotmat.content[6] 	= static_cast<hcFloat>(cosl(phi));
    rotmat.content[12] 	= 1.0;
    rotmat.content[18] 	= 1.0;
    rotmat.content[24] 	= 1.0;
    *this = rotmat * *this;
}

template<class S>
void Matrix5x5::rotateXZ(S phi){

    Matrix5x5 rotmat;
    rotmat.content[0] 	= static_cast<hcFloat>(cosl(phi));
    rotmat.content[2] 	= static_cast<hcFloat>(-sinl(phi));
    rotmat.content[6] 	= 1.0;
    rotmat.content[10] 	= static_cast<hcFloat>(sinl(phi));
    rotmat.content[12] 	= static_cast<hcFloat>(cosl(phi));
    rotmat.content[18] 	= 1.0;
    rotmat.content[24] 	= 1.0;
    *this = rotmat * *this;
}

template<class S>
void Matrix5x5::rotateYZ(S phi){

    Matrix5x5 rotmat;
    rotmat.content[0] 	= 1.0;
    rotmat.content[6] 	= static_cast<hcFloat>(cosl(phi));
    rotmat.content[7] 	= static_cast<hcFloat>(sinl(phi));
    rotmat.content[11] 	= static_cast<hcFloat>(-sinl(phi));
    rotmat.content[12] 	= static_cast<hcFloat>(cosl(phi));
    rotmat.content[18] 	= 1.0;
    rotmat.content[24] 	= 1.0;
    *this = rotmat * *this;
}

template<class S>
void Matrix5x5::rotateYW(S phi){

    Matrix5x5 rotmat;
    rotmat.content[0] 	= 1.0;
    rotmat.content[6] 	= static_cast<hcFloat>(cosl(phi));
    rotmat.content[8] 	= static_cast<hcFloat>(-sinl(phi));
    rotmat.content[12] 	= 1.0;
    rotmat.content[16] 	= static_cast<hcFloat>(sinl(phi));
    rotmat.content[18] 	= static_cast<hcFloat>(cosl(phi));
    rotmat.content[24] 	= 1.0;
    *this = rotmat * *this;
}

template<class S>
void Matrix5x5::rotateXW(S phi){

    Matrix5x5 rotmat;
    rotmat.content[0] 	= static_cast<hcFloat>(cosl(phi));
    rotmat.content[3] 	= static_cast<hcFloat>(sinl(phi));
    rotmat.content[6] 	= 1.0;
    rotmat.content[12] 	= 1.0;
    rotmat.content[15] 	= static_cast<hcFloat>(-sinl(phi));
    rotmat.content[18] 	= static_cast<hcFloat>(cosl(phi));
    rotmat.content[24] 	= 1.0;
    *this = rotmat * *this;
}

template<class S>
void Matrix5x5::rotateZW(S phi){

    Matrix5x5 rotmat;
    rotmat.content[0] 	= 1.0;
    rotmat.content[6] 	= 1.0;
    rotmat.content[12] 	= static_cast<hcFloat>(cosl(phi));
    rotmat.content[13] 	= static_cast<hcFloat>(-sinl(phi));
    rotmat.content[17] 	= static_cast<hcFloat>(sinl(phi));
    rotmat.content[18] 	= static_cast<hcFloat>(cosl(phi));
    rotmat.content[24] 	= 1.0;
    *this = rotmat * *this;
}

//------------------------------------------------------------------------------------------------------------
//------------------------------------------------------------------------------------------------------------
//------------------------------------------------------------------------------------------------------------
//
//                          Explicit template instantiation
//
//------------------------------------------------------------------------------------------------------------
//------------------------------------------------------------------------------------------------------------
//------------------------------------------------------------------------------------------------------------

template void Matrix3x3::loadRotationX<float>(float theta);
template void Matrix3x3::loadRotationY<float>(float theta);
template void Matrix3x3::loadRotationZ<float>(float theta);
template void Matrix3x3::rotateAroundAxis<float>(Vec3D axis, float theta);
template void Matrix3x3::loadEulerTransform<float>(float omega, float theta, float phi);

template void Matrix3x3::loadRotationX<double>(double theta);
template void Matrix3x3::loadRotationY<double>(double theta);
template void Matrix3x3::loadRotationZ<double>(double theta);
template void Matrix3x3::rotateAroundAxis<double>(Vec3D axis, double theta);
template void Matrix3x3::loadEulerTransform<double>(double omega, double theta, double phi);

template void Matrix3x3::loadRotationX<long double>(long double theta);
template void Matrix3x3::loadRotationY<long double>(long double theta);
template void Matrix3x3::loadRotationZ<long double>(long double theta);
template void Matrix3x3::rotateAroundAxis<long double>(Vec3D axis, long double theta);
template void Matrix3x3::loadEulerTransform<long double>(long double omega, long double theta, long double phi);

template void Matrix4x4::rotatex<float>(float phi);
template void Matrix4x4::rotatey<float>(float phi);
template void Matrix4x4::rotatez<float>(float phi);

template void Matrix4x4::rotatex<double>(double phi);
template void Matrix4x4::rotatey<double>(double phi);
template void Matrix4x4::rotatez<double>(double phi);

template void Matrix4x4::rotatex<long double>(long double phi);
template void Matrix4x4::rotatey<long double>(long double phi);
template void Matrix4x4::rotatez<long double>(long double phi);

template void Matrix5x5::rotateXY<float>(float phi);
template void Matrix5x5::rotateXZ<float>(float phi);
template void Matrix5x5::rotateYZ<float>(float phi);
template void Matrix5x5::rotateYW<float>(float phi);
template void Matrix5x5::rotateXW<float>(float phi);
template void Matrix5x5::rotateZW<float>(float phi);

template void Matrix5x5::rotateXY<double>(double phi);
template void Matrix5x5::rotateXZ<double>(double phi);
template void Matrix5x5::rotateYZ<double>(double phi);
template void Matrix5x5::rotateYW<double>(double phi);
template void Matrix5x5::rotateXW<double>(double phi);
template void Matrix5x5::rotateZW<double>(double phi);
