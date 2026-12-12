#include "engine/hcLightSource.h"

void hcLS::setPos(float x, float y, float z)
{
    pos	= Vec3D(x, y, z);
}

hcDirectionalLS::hcDirectionalLS() :
        shadowCam(hcPerspectiveProjection3D(0.1f, 50.0f, -0.1f, 0.1f, -0.1f, 0.1f))

{}

void hcDirectionalLS::setColor(float r, float g, float b){

    color	= Vec3D(r, g, b);
}

void hcDirectionalLS::setPos(const Vec3D &position){

    this->pos = position;
    shadowCam.setPos(position);
}
