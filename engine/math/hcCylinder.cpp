#include "engine/math/hcCylinder.h"

#include <cstdio>

hcCylinder::hcCylinder(hcFloat r, hcFloat h) :
    radius(r),
    height(h)
{}

void hcCylinder::init(hcFloat r, hcFloat h){

    radius    = r;
    height    = h;
}

void hcCylinder::dump() const{

    printf("Dumping hcCylinder:\n");
    printf("Radius: %E\nHeight: %E\n", radius, height);
}
