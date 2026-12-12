#include "engine/math/hcRectangle.h"

#include <cstdio>

hcRectangleFlat::hcRectangleFlat(float w, float h) :
    width(w),
    height(h)
{}

void hcRectangleFlat::init(float w, float h){

    width   = w;
    height  = h;
}

void hcRectangleFlat::dump() const{

    printf("Dumping hcRectangleFlat:\n");
    printf("Width: %E\n", width);
    printf("Height: %E\n", height);

}
