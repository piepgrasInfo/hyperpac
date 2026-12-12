#include "engine/hcDFragment5D.h"
#include "engine/hcDObjectND.h"
#include "engine/hcTools.h"

#include <algorithm>
#include <array>
#include <bit>
#include <cstdio>
#include <string>
#include <utility>

void rotateFixingAxis(MatrixNxN<6, hcFloat> &tf, uint axis, hcFloat angle){

    if(axis >= 5)
    {
        PRINTERR("5D has no axis " + std::to_string(axis) + ": nothing turned");
        return;
    }

    std::array<uint, 4> others = {};            // the four axes it turns, in order
    for(uint k=0, n=0; k<5; ++k)
        if(k != axis)
            others[n++] = k;
    tf.rotatePlane(others[0], others[1], angle);
    tf.rotatePlane(others[2], others[3], angle);
}

//------------------------------------------------------------------------------------------------------------
//------------------------------------------------------------------------------------------------------------
//------------------------------------------------------------------------------------------------------------
//
//                          hcDFragment5D
//
//------------------------------------------------------------------------------------------------------------
//------------------------------------------------------------------------------------------------------------
//------------------------------------------------------------------------------------------------------------

void hcDFragment5D::dump() const{

    printf("Dumping hcDFragment5D:\n");
    hcDFragmentND<5, 8>::dump();
}

//------------------------------------------------------------------------------------------------------------
//------------------------------------------------------------------------------------------------------------
//------------------------------------------------------------------------------------------------------------
//
//                          CubeSimple5D
//
//------------------------------------------------------------------------------------------------------------
//------------------------------------------------------------------------------------------------------------
//------------------------------------------------------------------------------------------------------------

CubeSimple5D::CubeSimple5D(hcFloat length) :
    sideLength(static_cast<float>(length))
{
    makeMesh();
}

void CubeSimple5D::dump() const{

    printf("Dumping CubeSimple5D: side %E\n", sideLength);
    hcDFragment5D::dump();
}

void CubeSimple5D::makeMesh(){

    // the unit hypercube of hcDObjectND.h, about the origin: 32 corners, 480 indices
    uint numVert                = 0;
    uint numInd                 = 0;
    Vec<5, hcFloat> *corners    = nullptr;
    uint *indices               = nullptr;
    createSimpleNCube_new(&corners, &indices, numVert, numInd);

    auto *vertices = new VecVertexData5D[numVert];
    for(uint i=0; i<numVert; ++i)
    {
        vertices[i].setPos(corners[i]);
        vertices[i].setColor(nCubeCornerColour(i));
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

//------------------------------------------------------------------------------------------------------------
//------------------------------------------------------------------------------------------------------------
//------------------------------------------------------------------------------------------------------------
//
//                          hcDProjected5DObject
//
//------------------------------------------------------------------------------------------------------------
//------------------------------------------------------------------------------------------------------------
//------------------------------------------------------------------------------------------------------------

hcDProjected5DObject::hcDProjected5DObject(hcDFragment5D frag, const hcPerspectiveProjection5D &proj) :
    original(std::move(frag)),
    projection(proj)
{
    makeMesh();
}

void hcDProjected5DObject::update(){

    if(numVertices != original.numVertices || numIndices != original.numIndices)
    {
        makeMesh();                             // another shape: arrays of other sizes
        return;
    }

    for(uint i=0; i<numVertices; ++i)
        vbo_frag_data[i] = project(original.vbo_frag_data[i]);
    std::copy_n(original.ibo_frag_data, numIndices, ibo_frag_data);
    drawOptions = original.drawOptions;
    createVBOGPUdata();                         // the float copy follows the vertices
}

void hcDProjected5DObject::dump() const{

    printf("Dumping hcDProjected5DObject:\n");
    projection.dump();
    hcDFragment4D::dump();
}

VecVertexData4D hcDProjected5DObject::project(const VecVertexData5D &vertex) const{

    Vec<6, float> pos;
    for(uint k=0; k<5; ++k)
        pos(k) = vertex[k];
    pos(5) = 1.0f;

    Vec<6, float> projected = projection * (original.TFfrag * pos);
    projected *= 1 / projected[4];              // along the fifth axis, as hcDProjected4DObject along the fourth

    VecVertexData4D out;
    out.setPos(projected[0], projected[1], projected[2], projected[3]);
    out.setTex(vertex[5], vertex[6]);
    out.setColor(std::bit_cast<uint>(vertex[7]));
    return out;
}

void hcDProjected5DObject::makeMesh(){

    if(original.numVertices == 0)
    {
        PRINTERR("the 5D fragment has no vertices: nothing to project");
        clear();
        return;
    }

    auto *vertices  = new VecVertexData4D[original.numVertices];
    auto *indices   = new uint[original.numIndices];
    for(uint i=0; i<original.numVertices; ++i)
        vertices[i] = project(original.vbo_frag_data[i]);
    std::copy_n(original.ibo_frag_data, original.numIndices, indices);

    // takes the arrays over; fails only without vertices, excluded above
    createFragmentByArrayTF(vertices, indices, original.numVertices, original.numIndices, original.drawOptions);
}
