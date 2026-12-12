#include "engine/hcDObject4D.h"

#include <cstdio>

void hcDObject4D::dump() const{

    printf("Dumping hcDObject4D.\n");
    hcDObjectND<4, 7>::dump();
}
