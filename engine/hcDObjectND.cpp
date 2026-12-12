#include "engine/hcDObjectND.h"
#include "engine/hcTools.h"

#include <bit>

bool numberOf1sEven(uint n){

    return std::popcount(n) % 2 == 0;
}

uint nCubeCornerColour(uint corner){

    const auto level    = static_cast<unsigned char>(255 - 85 * (((corner >> 3) & 1u) + ((corner >> 4) & 1u)));
    const auto channel  = [level](bool upper) { return upper ? level : static_cast<unsigned char>(0); };
    return char2RGBA8(channel(corner & 1u), channel(corner & 2u), channel(corner & 4u), 30);
}
