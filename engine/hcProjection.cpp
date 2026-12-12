#include "engine/hcProjection.h"
#include "engine/hcWindowState.h"
#include "engine/math/hcVec.h"
#include "engine/math/hcVecConstants.h"
#include "engine/hcConstants.h"
#include "engine/hcTools.h"

#include <algorithm>
#include <cmath>
#include <cstdio>

namespace {

constexpr float minFOV = static_cast<float>(5 	* 2*PI/360);	// the narrowest field of view changeFOV() sets
constexpr float maxFOV = static_cast<float>(160 * 2*PI/360);	// the widest

}	// namespace

// stereoProj(), declared in the header, parked as decided: its definition below never compiled - it uses a
// projMat that exists nowhere; hcProjectionStereo is the working stereographic projection
/*
void stereoProj(const Vec2D &tangent, const Vec3D &sphereCenter, const Vec3D &pos, double sphereRadius){

    Vec3D cartTangentPoint;
    cartTangentPoint[0] = sphereRadius;
    cartTangentPoint[1] = tangent[0];
    cartTangentPoint[2] = tangent[1];
    cartTangentPoint.convertSphericalCoordsToCartesian();
    cartTangentPoint.plus(sphereCenter);


    Vec4D homPos(pos);
    Vec4D result;

    projMat.mult(homPos, &result);
    result.scale(1 / result[3]);
} //*/

//------------------------------------------------------------------------------------------------------------
//------------------------------------------------------------------------------------------------------------
//------------------------------------------------------------------------------------------------------------
//
//                          hcProjectionStereo
//
//------------------------------------------------------------------------------------------------------------
//------------------------------------------------------------------------------------------------------------
//------------------------------------------------------------------------------------------------------------

hcProjectionStereo::hcProjectionStereo(const Vec2D &tangent, const Vec3D &centre, double radius)
{
    init(tangent, centre, radius);
}

void hcProjectionStereo::init(const Vec2D &tangent, const Vec3D &centre, double radius){

    this->sphereRadius = radius;
    this->sphereCenter = centre;

    Vec3D cartTangentPoint;
    cartTangentPoint(0) = radius;
    cartTangentPoint(1) = tangent[0];
    cartTangentPoint(2) = tangent[1];
    cartTangentPoint	= cartTangentPoint.convCoordSpher2Cart();
    cartTangentPoint	+= centre;
    this->tangentPoint	= cartTangentPoint;

    Vec3D focus = centre;					// the tangent point's antipode, 2 centre - tangent point: the projection's centre
    focus		+= centre;
    focus		-= cartTangentPoint;

    Vec3D dir, placeholder, up, right;
    dir = cartTangentPoint;
    dir -= focus;

    e3z.cp(dir, placeholder);
    if (placeholder.isNullVector())
    {
        dir.cp(e3x, placeholder);
        up	= -placeholder;
        dir.cp(up, right);
    }
    else
    {
        dir.cp(e3z, up);
        up.cp(dir, placeholder);
        right = -placeholder;
    }

    dir.normalize();
    up.normalize();
    right.normalize();

    const Vec3D T(cartTangentPoint);

    Vec3D K(T);
    K -= focus;

    const Vec3D C(centre);

    const Vec3D r(right);
    const Vec3D u(up);

    const double Tr = T.sp_double(r);
    const double Tu = T.sp_double(u);

    const double Kr = K.sp_double(r);
    const double Ku = K.sp_double(u);

    const double K2 = K.sp_double(K);

    const double Cr = C.sp_double(r);
    const double Cu = C.sp_double(u);
    const double KC = K.sp_double(C);
    const double KT = K.sp_double(T);

    this->content[0]  = static_cast<float>(r[0] - K[0] *  Kr / K2);
    this->content[1]  = static_cast<float>(r[1] - K[1] *  Kr / K2);
    this->content[2]  = static_cast<float>(r[2] - K[2] *  Kr / K2);
    this->content[3]  = static_cast<float>(Tr - 2 * Cr + (Kr / K2) * (2 * KC - KT));

    this->content[4]  = static_cast<float>(u[0] - K[0] *  Ku / K2);
    this->content[5]  = static_cast<float>(u[1] - K[1] *  Ku / K2);
    this->content[6]  = static_cast<float>(u[2] - K[2] *  Ku / K2);
    this->content[7]  = static_cast<float>(Tu - 2 * Cu + (Ku / K2) * (2 * KC - KT));

    this->content[8]  = 0;
    this->content[9]  = 0;
    this->content[10] = 0;
    this->content[11] = 0;

    this->content[12] = static_cast<float>(K[0] / K2);
    this->content[13] = static_cast<float>(K[1] / K2);
    this->content[14] = static_cast<float>(K[2] / K2);
    this->content[15] = static_cast<float>((- 2 * KC + KT) / K2);

}

void hcProjectionStereo::project(const Vec3D &in, Vec2D &out) const{

    Vec4D inVec;

    for(uint i=0;i<3;++i)
        inVec(i) = in[i];
    inVec(3) = 1.0;

    Vec4D outVec 	= *this * inVec;
    outVec			*= (1 / outVec[3]);

    for(uint i=0;i<2;++i)
        out(i) = outVec[i];

}

//------------------------------------------------------------------------------------------------------------
//------------------------------------------------------------------------------------------------------------
//------------------------------------------------------------------------------------------------------------
//
//                          hcProjectionOrthographic3D
//
//------------------------------------------------------------------------------------------------------------
//------------------------------------------------------------------------------------------------------------
//------------------------------------------------------------------------------------------------------------

hcOrthographicProjection3D::hcOrthographicProjection3D(	float nearPlane, float farPlane,
            											float leftPlane, float rightPlane,
            											float bottomPlane, float topPlane)
{
    planes(0) = leftPlane;
    planes(1) = rightPlane;
    planes(2) = bottomPlane;
    planes(3) = topPlane;
    planes(4) = nearPlane;
    planes(5) = farPlane;
    update();
}

void hcOrthographicProjection3D::update(){

    left 	= planes[0];
    right 	= planes[1];
    bottom 	= planes[2];
    top 	= planes[3];
    near 	= planes[4];
    far 	= planes[5];

    content[0] = 2 / (right - left);
    content[3] = - (right + left) / (right - left);
    content[5] = 2 / (top - bottom);
    content[7] = - (top + bottom) / (top - bottom);
    content[10] = -2 / (far - near);
    content[11] = - (far + near)  / (far - near);
    content[15] = 1;
}

//------------------------------------------------------------------------------------------------------------
//------------------------------------------------------------------------------------------------------------
//------------------------------------------------------------------------------------------------------------
//
//                          hcProjectionPerspective3D
//
//------------------------------------------------------------------------------------------------------------
//------------------------------------------------------------------------------------------------------------
//------------------------------------------------------------------------------------------------------------

hcPerspectiveProjection3D::hcPerspectiveProjection3D()
{
	if(windowState().aspectRatio == 0.0f)
	{
		PRINTERR("the aspect ratio is not set yet (0): 4/3 assumed");
		planes(0) = static_cast<float>(-0.1 * 4 / 3);
		planes(1) =  static_cast<float>(0.1 * 4 / 3);
	}
	else
	{
		planes(0) = static_cast<float>(-0.1 * windowState().aspectRatio);
		planes(1) =  static_cast<float>(0.1 * windowState().aspectRatio);
	}
	planes(2) = -0.1f;
	planes(3) =  0.1f;
	planes(4) = 0.1f;
	planes(5) = 100000.0;
	update();
}

hcPerspectiveProjection3D::hcPerspectiveProjection3D(float nearPlane, float farPlane,
            float leftPlane, float rightPlane, float bottomPlane, float topPlane)
{
    planes(0) = leftPlane;
    planes(1) = rightPlane;
    planes(2) = bottomPlane;
    planes(3) = topPlane;
    planes(4) = nearPlane;
    planes(5) = farPlane;
    update();
}

void hcPerspectiveProjection3D::update()
{
    left 	= planes[0];
    right 	= planes[1];
    bottom 	= planes[2];
    top 	= planes[3];
    near 	= planes[4];
    far 	= planes[5];

    content[0] 	= 2*near 		/ (right-left);
    content[2] 	= (right+left) 	/ (right-left);
    content[5] 	= 2*near 		/ (top-bottom);
    content[6] 	= (top+bottom) 	/ (top-bottom);
    content[10] = -(far+near)  	/ (far-near);
    content[11] = -2*far*near  	/ (far-near);
    content[14] = -1;
    this->fov 	= 2 * std::atan(1/content[0]);
}

void hcPerspectiveProjection3D::changeFOV(float angle)
{
    const float temp = std::clamp(angle, minFOV, maxFOV);

    // scaled about its centre: the width gives the new angle, and the frustum keeps its shape
    const float scale	= std::tan(temp/2) / std::tan(fov/2);
    const float centreX	= (planes[0] + planes[1]) / 2;
    const float centreY	= (planes[2] + planes[3]) / 2;
    planes(0) = centreX + (planes[0] - centreX) * scale;
    planes(1) = centreX + (planes[1] - centreX) * scale;
    planes(2) = centreY + (planes[2] - centreY) * scale;
    planes(3) = centreY + (planes[3] - centreY) * scale;
    update();
}

void hcPerspectiveProjection3D::dump() const
{
    printf("Dumping hcPerspectiveProjection3D:\n");
    printf("near:\t%E\n", near);
    printf("far:\t%E\n", far);
    printf("left:\t%E\n", left);
    printf("right:\t%E\n", right);
    printf("bottom:\t%E\n", bottom);
    printf("top: %E\n", top);
    hcProjection::dump();
}

//------------------------------------------------------------------------------------------------------------
//------------------------------------------------------------------------------------------------------------
//------------------------------------------------------------------------------------------------------------
//
//                          hcProjectionPerspective4D
//
//------------------------------------------------------------------------------------------------------------
//------------------------------------------------------------------------------------------------------------
//------------------------------------------------------------------------------------------------------------

hcPerspectiveProjection4D::hcPerspectiveProjection4D()
{
    if(windowState().aspectRatio == 0.0f)
    {
        PRINTERR("the aspect ratio is not set yet (0): 4/3 assumed");
        planes(0) = static_cast<float>(-0.1 * 4 / 3);
        planes(1) =  static_cast<float>(0.1 * 4 / 3);
    }
    else
    {
        planes(0) = static_cast<float>(-0.1 * windowState().aspectRatio);
        planes(1) =  static_cast<float>(0.1 * windowState().aspectRatio);
    }

    planes(2) = -0.1f;
    planes(3) =  0.1f;
    planes(4) = 0.1f;
    planes(5) = 11000.0;
    planes(6) = -0.1f;
    planes(7) = 0.1f;
    update();
}

hcPerspectiveProjection4D::hcPerspectiveProjection4D(	float nearPlane, float farPlane,
            											float leftPlane, float rightPlane,
            											float bottomPlane, float topPlane,
            											float anaPlane, float kataPlane, const char * /*msg*/)
{
    planes(0) = leftPlane;
    planes(1) = rightPlane;
    planes(2) = bottomPlane;
    planes(3) = topPlane;
    planes(4) = nearPlane;
    planes(5) = farPlane;
    planes(6) = anaPlane;
    planes(7) = kataPlane;
    update();
}


void hcPerspectiveProjection4D::update(){

    left        = planes[0];
    right       = planes[1];
    bottom      = planes[2];
    top         = planes[3];
    near        = planes[4];
    far         = planes[5];
    ana         = planes[6];
    kata        = planes[7];

    content[0]  = 2*ana / (right-left);
    content[3]  = (right+left) / (right-left);
    content[6]  = 2*ana / (top-bottom);
    content[8]  = (top+bottom)/(top-bottom);
    content[12] = 2*ana / (far-near);
    content[13] = (far+near) / (far-near);
    content[18] = -(kata+ana) / (kata-ana);
    content[19] = -2*kata*ana / (kata-ana);
    content[23] = -1;
    this->fov   = 2 * std::atan(1/content[0]);
}

void hcPerspectiveProjection4D::changeFOV(float angle){

    const float temp = std::clamp(angle, minFOV, maxFOV);

    const float old_width = 2 * std::tan(fov/2) * ana;
    const float new_width = 2 * std::tan(temp/2) * ana;

    const float diff		= new_width - old_width;
    planes(0)       -= diff / 2;			// the planes: update() rewrites the named members from them
    planes(1)       += diff / 2;
    planes(3)       += diff / 2;
    planes(2)       -= diff / 2;
    planes(5)       += diff / 2;
    planes(4)       -= diff / 2;
    update();
}

void hcPerspectiveProjection4D::dump() const{

    printf("Dumping hcPerspProjection4D:\n");
    printf("near: %E\n", near);
    printf("far: %E\n", far);
    printf("left: %E\n", left);
    printf("right: %E\n", right);
    printf("bottom: %E\n", bottom);
    printf("top: %E\n", top);
    printf("ana: %E\n", ana);
    printf("kata: %E\n", kata);
    hcProjection::dump();

}

//------------------------------------------------------------------------------------------------------------
//------------------------------------------------------------------------------------------------------------
//------------------------------------------------------------------------------------------------------------
//
//                          hcPerspectiveProjection5D
//
//------------------------------------------------------------------------------------------------------------
//------------------------------------------------------------------------------------------------------------
//------------------------------------------------------------------------------------------------------------

hcPerspectiveProjection5D::hcPerspectiveProjection5D(	float nearPlane, float farPlane,
            											float leftPlane, float rightPlane,
            											float bottomPlane, float topPlane,
            											float anaPlane, float kataPlane,
            											float qNearPlane, float qFarPlane)
{
    planes(0) = leftPlane;
    planes(1) = rightPlane;
    planes(2) = bottomPlane;
    planes(3) = topPlane;
    planes(4) = nearPlane;
    planes(5) = farPlane;
    planes(6) = anaPlane;
    planes(7) = kataPlane;
    planes(8) = qNearPlane;
    planes(9) = qFarPlane;
    update();
}

void hcPerspectiveProjection5D::update(){

    left        = planes[0];
    right       = planes[1];
    bottom      = planes[2];
    top         = planes[3];
    near        = planes[4];
    far         = planes[5];
    ana         = planes[6];
    kata        = planes[7];
    qNear       = planes[8];
    qFar        = planes[9];

    // as hcPerspectiveProjection4D's, one axis up: row, then column, of the 6 × 6 matrix
    content[0]  = 2*qNear / (right-left);       // (0, 0) and (0, 4): x
    content[4]  = (right+left) / (right-left);
    content[7]  = 2*qNear / (top-bottom);       // (1, 1) and (1, 4): y
    content[10] = (top+bottom) / (top-bottom);
    content[14] = 2*qNear / (far-near);         // (2, 2) and (2, 4): z
    content[16] = (far+near) / (far-near);
    content[21] = 2*qNear / (kata-ana);         // (3, 3) and (3, 4): w
    content[22] = (kata+ana) / (kata-ana);
    content[28] = -(qFar+qNear) / (qFar-qNear); // (4, 4) and (4, 5): the depth
    content[29] = -2*qFar*qNear / (qFar-qNear);
    content[34] = -1;                           // (5, 4)
    this->fov   = 2 * std::atan(1/content[0]);
}

void hcPerspectiveProjection5D::dump() const{

    printf("Dumping hcPerspectiveProjection5D:\n");
    printf("x: %E … %E, y: %E … %E, z: %E … %E, w: %E … %E, depth along q: %E … %E\n",
           left, right, bottom, top, near, far, ana, kata, qNear, qFar);
    hcProjection<5>::dump();
}
