#include "engine/hcDFragment4D.h"
#include "engine/hcDObjectND.h"

#include <cstdio>

//------------------------------------------------------------------------------------------------------------
//------------------------------------------------------------------------------------------------------------
//------------------------------------------------------------------------------------------------------------
//
//                          hcDFragment4D
//
//------------------------------------------------------------------------------------------------------------
//------------------------------------------------------------------------------------------------------------
//------------------------------------------------------------------------------------------------------------

void hcDFragment4D::dump() const{

    printf("Dumping hcDFragment4D:\n");
    hcDFragmentND<4, 7>::dump();
}

//------------------------------------------------------------------------------------------------------------
//------------------------------------------------------------------------------------------------------------
//------------------------------------------------------------------------------------------------------------
//
//                          CubeSimple4D
//
//------------------------------------------------------------------------------------------------------------
//------------------------------------------------------------------------------------------------------------
//------------------------------------------------------------------------------------------------------------

CubeSimple4D::CubeSimple4D(hcFloat length) :
    sideLength(static_cast<float>(length))
{
    makeMesh();
}

void CubeSimple4D::dump() const{

    printf("Dumping CubeSimple4D: side %E\n", sideLength);
    hcDFragment4D::dump();
}

void CubeSimple4D::makeMesh(){

    // the unit hypercube of hcDObjectND.h, about the origin: 16 corners, 144 indices
    uint numVert                = 0;
    uint numInd                 = 0;
    Vec<4, hcFloat> *corners    = nullptr;
    uint *indices               = nullptr;
    createSimpleNCube_new(&corners, &indices, numVert, numInd);

    const uint colours[16] = {char2RGBA8(255,   0,   0, 30), char2RGBA8(255,   0, 255, 30),    // corner by corner,
                              char2RGBA8(255, 255,   0, 30), char2RGBA8(255, 255, 255, 30),    // mostly transparent
                              char2RGBA8(  0,   0,   0, 30), char2RGBA8(  0,   0, 255, 30),
                              char2RGBA8(  0, 255,   0, 30), char2RGBA8(  0, 255, 255, 30),
                              char2RGBA8(  0, 255, 255, 30), char2RGBA8(  0, 255,   0, 30),
                              char2RGBA8(  0,   0, 255, 30), char2RGBA8(  0,   0,   0, 30),
                              char2RGBA8(255, 255, 255, 30), char2RGBA8(  0,   0,   0, 30),
                              char2RGBA8(255,   0, 255, 30), char2RGBA8(255,   0,   0, 30)};
    auto *vertices = new VecVertexData4D[numVert];
    for(uint i=0; i<numVert; ++i)
    {
        vertices[i].setPos(corners[i]);
        vertices[i].setColor(colours[i]);
    }
    delete [] corners;                          // copied: the fragment keeps its own

    hcDrawOptions draw;
    draw.backfaceCulling        = false;
    draw.depthTest              = false;
    draw.useTexColor            = false;
    draw.color                  = char2RGBA8(233, 233, 233, 255);

    // takes the arrays over; fails only without vertices, which a hypercube has
    createFragmentByArrayTF(vertices, indices, numVert, numInd, draw);

    TFfrag.scale(sideLength);                   // every entry: the homogeneous one too
}
