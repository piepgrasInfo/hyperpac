#include "engine/hcDFragment3D.h"
#include "engine/hcDObjectND.h"
#include "engine/math/hcPlane.h"
#include "engine/math/hcCylinder.h"
#include <GL/glew.h>
#include "engine/glDebug.h"
#include "engine/hcConstants.h"
#include "engine/hcCamera.h"
#include "engine/hcTools.h"
#include "engine/math/hcMatrix.h"
#include "engine/math/hcVec.h"
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdio>
#include <string>

namespace {

// the meshes' tables, filled into arrays of their sizes - defined with the shapes that use them
void getCube3Darrays(VecVertexData3D *vboArray, uint *iboArray);
void getSphere3DArrays(VecVertexData3D *vboArray, uint *iboArray, uint los);
void getCylinder3DArrays(VecVertexData3D *vboArray, uint *iboArray, uint los, uint color);

// each triangle's normal, (b - a) x (c - b), set on its three corners: a corner shared by several triangles keeps
// the last one's - flat faces for the simple cube and the projections, whose corners are each on several faces
void setFaceNormals(VecVertexData3D *vertices, const uint *indices, uint numIndices){

    for(uint k=0; k+2<numIndices; k+=3)
    {
        const Vec3D a(vertices[indices[k]][0],   vertices[indices[k]][1],   vertices[indices[k]][2]);
        const Vec3D b(vertices[indices[k+1]][0], vertices[indices[k+1]][1], vertices[indices[k+1]][2]);
        const Vec3D c(vertices[indices[k+2]][0], vertices[indices[k+2]][1], vertices[indices[k+2]][2]);

        Vec3D ab = b;
        ab -= a;
        Vec3D bc = c;
        bc -= b;
        const Vec3D norm = ab.cp(bc);

        for(uint corner=k; corner<k+3; ++corner)
            vertices[indices[corner]].setNorm(norm);
    }
}

}   // namespace

//------------------------------------------------------------------------------------------------------------
//------------------------------------------------------------------------------------------------------------
//------------------------------------------------------------------------------------------------------------
//
//                          hcDFragment3D
//
//------------------------------------------------------------------------------------------------------------
//------------------------------------------------------------------------------------------------------------
//------------------------------------------------------------------------------------------------------------

void hcDFragment3D::dump() const{

    printf("--- Dumping hcDFragment3D (%p):\n", static_cast<const void *>(this));
    hcDFragmentND<3, 9>::dump();
}

//------------------------------------------------------------------------------------------------------------
//------------------------------------------------------------------------------------------------------------
//------------------------------------------------------------------------------------------------------------
//
//                          CubeSimple3D
//
//------------------------------------------------------------------------------------------------------------
//------------------------------------------------------------------------------------------------------------
//------------------------------------------------------------------------------------------------------------

hcDCubeSimple3D::hcDCubeSimple3D(const Vec3D &pos, float side) :
    sideLength(side)
{
    makeMesh(pos);
}

void hcDCubeSimple3D::set(const Vec3D &pos, float side){

    sideLength = side;
    makeMesh(pos);
}

void hcDCubeSimple3D::makeMesh(const Vec3D &pos){

    const uint numVert    = 8;
    const uint numInd     = 36;

    auto *vbo_temp_data  = new VecVertexData3D[numVert];
    auto *ibo_temp_data  = new uint[numInd];

    std::array<Vec3D, 8> tmp_vbo_data;
    createSimpleNCube<3>(tmp_vbo_data.data(), ibo_temp_data);

    for(uint i=0; i<numVert; ++i)
    {
        vbo_temp_data[i].setPos(tmp_vbo_data[i]);
        vbo_temp_data[i].setColor(200, 0, 0, 255);
    }

    setFaceNormals(vbo_temp_data, ibo_temp_data, numInd);

    hcDrawOptions draw;
    draw.computeLighting    = true;
    draw.useTexColor        = false;
    draw.seamlessTextures   = true;
    draw.backfaceCulling    = false;
    draw.color              = char2RGBA8(233,233,233,255);

    createFragmentByArrayTF(vbo_temp_data, ibo_temp_data, numVert, numInd, draw);    // takes the arrays over

    TFfrag.scaleHom(sideLength);                // divides the whole point by 1 / sideLength, the translation too:
    TFfrag.translate(pos / sideLength);         // pos / sideLength puts the centre at pos

}

void hcDCubeSimple3D::dump() const{

    printf("Dumping hcDCubeSimple:\n");
    printf("SideLength: %E!\n", sideLength);
}

//------------------------------------------------------------------------------------------------------------
//------------------------------------------------------------------------------------------------------------
//------------------------------------------------------------------------------------------------------------
//
//                          Cube3D
//
//------------------------------------------------------------------------------------------------------------
//------------------------------------------------------------------------------------------------------------
//------------------------------------------------------------------------------------------------------------

hcDCube3D::hcDCube3D(float side) :
    sideLength(side)
{
    makeMesh();
}

void hcDCube3D::makeMesh(){

    const uint numVert    = 24;
    const uint numInd     = 36;

    auto *vbo_temp_data  = new VecVertexData3D[numVert];
    auto *ibo_temp_data  = new uint[numInd];

    getCube3Darrays(vbo_temp_data, ibo_temp_data);

    hcDrawOptions draw;
    draw.computeLighting    = true;
    draw.useTexColor        = true;
    draw.seamlessTextures   = true;
    draw.color              = char2RGBA8(233,233,233,255);

    createFragmentByArrayTF(vbo_temp_data, ibo_temp_data, numVert, numInd, draw);    // takes the arrays over

    TFfrag.scaleHom(sideLength);

}

namespace {

/*!	\brief a vertex of the cube table below: the unit cube about the origin, each corner three times, once for each
 * 		   face it bounds
 */
struct CubeVertex{
    std::array<float, 3> pos;           /*!< \brief the corner, +-0.5 on each axis									*/
    std::array<float, 2> tex;           /*!< \brief its texture coordinates in the cross-shaped unfolding of the faces	*/
    std::array<float, 3> norm;          /*!< \brief the face's outward normal										*/
};

constexpr std::array<CubeVertex, 24> cubeVertices{{
    {{-0.5f, -0.5f,  0.5f}, {0.33f, 0.75f}, { 0.0f,  0.0f,  1.0f}},   // left-bottom-front
    {{-0.5f, -0.5f,  0.5f}, {0.33f, 0.75f}, { 0.0f, -1.0f,  0.0f}},
    {{-0.5f, -0.5f,  0.5f}, {0.33f, 0.75f}, {-1.0f,  0.0f,  0.0f}},
    {{ 0.5f, -0.5f,  0.5f}, {0.67f, 0.75f}, { 0.0f,  0.0f,  1.0f}},   // right-bottom-front
    {{ 0.5f, -0.5f,  0.5f}, {0.67f, 0.75f}, { 0.0f, -1.0f,  0.0f}},
    {{ 0.5f, -0.5f,  0.5f}, {0.67f, 0.75f}, { 1.0f,  0.0f,  0.0f}},
    {{ 0.5f,  0.5f,  0.5f}, {0.67f,  1.0f}, { 0.0f,  0.0f,  1.0f}},   // right-top-front
    {{ 0.5f,  0.5f,  0.5f}, { 1.0f, 0.75f}, { 1.0f,  0.0f,  0.0f}},
    {{ 0.5f,  0.5f,  0.5f}, {0.67f,  0.0f}, { 0.0f,  1.0f,  0.0f}},
    {{-0.5f,  0.5f,  0.5f}, {0.33f,  1.0f}, { 0.0f,  0.0f,  1.0f}},   // left-top-front
    {{-0.5f,  0.5f,  0.5f}, { 0.0f, 0.75f}, {-1.0f,  0.0f,  0.0f}},
    {{-0.5f,  0.5f,  0.5f}, {0.33f,  0.0f}, { 0.0f,  1.0f,  0.0f}},
    {{-0.5f, -0.5f, -0.5f}, {0.33f,  0.5f}, { 0.0f, -1.0f,  0.0f}},   // left-bottom-rear
    {{-0.5f, -0.5f, -0.5f}, {0.33f,  0.5f}, {-1.0f,  0.0f,  0.0f}},
    {{-0.5f, -0.5f, -0.5f}, {0.33f,  0.5f}, { 0.0f,  0.0f, -1.0f}},
    {{ 0.5f, -0.5f, -0.5f}, {0.67f,  0.5f}, { 0.0f, -1.0f,  0.0f}},   // right-bottom-rear
    {{ 0.5f, -0.5f, -0.5f}, {0.67f,  0.5f}, { 1.0f,  0.0f,  0.0f}},
    {{ 0.5f, -0.5f, -0.5f}, {0.67f,  0.5f}, { 0.0f,  0.0f, -1.0f}},
    {{ 0.5f,  0.5f, -0.5f}, { 1.0f,  0.5f}, { 1.0f,  0.0f,  0.0f}},   // right-top-rear
    {{ 0.5f,  0.5f, -0.5f}, {0.67f, 0.25f}, { 0.0f,  0.0f, -1.0f}},
    {{ 0.5f,  0.5f, -0.5f}, {0.67f, 0.25f}, { 0.0f,  1.0f,  0.0f}},
    {{-0.5f,  0.5f, -0.5f}, { 0.0f,  0.5f}, {-1.0f,  0.0f,  0.0f}},
    {{-0.5f,  0.5f, -0.5f}, {0.33f, 0.25f}, { 0.0f,  0.0f, -1.0f}},
    {{-0.5f,  0.5f, -0.5f}, {0.33f, 0.25f}, { 0.0f,  1.0f,  0.0f}},
}};

// two triangles a face: front, right, bottom, rear, top, left
constexpr std::array<uint, 36> cubeIndices{
     0,  3,  9,  9,  3,  6,
     7,  5, 18, 18,  5, 16,
    15,  4,  1,  1, 12, 15,
    19, 17, 14, 14, 22, 19,
    23, 11,  8,  8, 20, 23,
     2, 10, 13, 13, 10, 21
};

void getCube3Darrays(VecVertexData3D *vboArray, uint *iboArray){

    for(uint i=0; i<cubeVertices.size(); ++i)
    {
        const CubeVertex &vertex = cubeVertices[i];
        vboArray[i].setPos(vertex.pos[0], vertex.pos[1], vertex.pos[2]);
        vboArray[i].setTex(vertex.tex[0], vertex.tex[1]);
        vboArray[i].setNorm(vertex.norm[0], vertex.norm[1], vertex.norm[2]);
    }
    std::copy(cubeIndices.begin(), cubeIndices.end(), iboArray);
}

}   // namespace

void hcDCube3D::dump() const{

    printf("Dumping hcDCube3D: side %E\n", sideLength);
    hcDFragment3D::dump();
}

//------------------------------------------------------------------------------------------------------------
//------------------------------------------------------------------------------------------------------------
//------------------------------------------------------------------------------------------------------------
//
//                          Sphere3D
//
//------------------------------------------------------------------------------------------------------------
//------------------------------------------------------------------------------------------------------------
//------------------------------------------------------------------------------------------------------------

hcDSphere3D::hcDSphere3D(const Vec3D &centre, float r) :
    hcSphere<3>(centre, r)
{
    makeMesh();
}

void hcDSphere3D::init(const Vec3D &centre, float r, uint lines){

    hcSphere<3>::init(centre, r);
    los = lines;
    makeMesh();
}

void hcDSphere3D::makeMesh(){

    const uint numVert    = 2 * (los+1) * (los+2) + 2 * los * (los+1) + 2;
    const uint numInd     = 2 * (los * 36 + los * (los-1) * 12 + 12);

    auto *vbo_temp_data  = new VecVertexData3D[numVert];
    auto *ibo_temp_data  = new uint[numInd];

    getSphere3DArrays(vbo_temp_data, ibo_temp_data, los);

    hcDrawOptions draw;
    draw.computeLighting    = true;
    draw.useTexColor        = true;
    draw.seamlessTextures   = true;
    draw.color              = char2RGBA8(100,233,233,255);

    createFragmentByArrayTF(vbo_temp_data, ibo_temp_data, numVert, numInd, draw);    // takes the arrays over

    TFfrag.scaleHom(radius);                    // divides the whole point by 1 / radius, the translation too:
    TFfrag.translate(pos / radius);             // pos / radius puts the centre at pos

}

/*! \param vboArray Vertex Array
 *  \param iboArray Index Array
 *  \param los
 *
 *  fills the vboArray with 2 * (los+1) * (los+2) + 2 * los * (los+1) + 2 vertices
 *  fills the iboArray with 2 * (los * 36 + los * (los-1) * 12 + 12) indices
 */
namespace {

void getSphere3DArrays(VecVertexData3D *vboArray, uint *iboArray, uint los){

    uint vbo_obj_data_ptr 	= 0;
    uint ibo_obj_data_ptr 	= 0;
    float theta 			= 0;
    float phi 				= 0;
    const auto degSpacingTheta  = static_cast<float>(PI/2 / (los + 1));
    float degSpacingPhi 	= 0;
    uint nv 				= 0;        // number of vertices on one side of the tetrahedron in this line
    uint oi 				= 0;        // number offset for vertex 0 in this line
    uint oip1 				= 0;      	// number offset for vertex 0 in the next line
    uint oim1 				= 0;      	// number offset for vertex 0 in the prev line

    //--------------------------------------------------------------------------------------------
    // upper half sphere
    //--------------------------------------------------------------------------------------------
    for(uint i=0;i<=los;++i)
    {
        theta = degSpacingTheta * static_cast<float>(i+1);
        degSpacingPhi = static_cast<float>(2*PI / (4*(i+1)));
        for(uint j=0;j<(4*(i+1));++j)
        {
            phi = static_cast<float>(j) * degSpacingPhi;
            nv = i + 1;                 // number of vertices on one side of the tetrahedron in this line
            oi = 2 * i * (i+1);         // number offset for vertex 0 in this line
            oip1 = 2 * (i+1) * (i+2);   // number offset for vertex 0 in the next line
            vboArray[vbo_obj_data_ptr].setPos(sinf(theta)*cosf(phi), sinf(theta)*sinf(phi), cosf(theta));
            vboArray[vbo_obj_data_ptr].setTex(static_cast<float>(phi / (2*PI)), static_cast<float>(1.0-theta/PI));
            vboArray[vbo_obj_data_ptr].setNorm(sinf(theta)*cosf(phi), sinf(theta)*sinf(phi), cosf(theta));
            vboArray[vbo_obj_data_ptr].setColor(155, 0, 0, 255);
            ++vbo_obj_data_ptr;
            if(i<los)           // create triangles only if not in the last line of the upper half-sphere
            {
                if(j%nv==0)     // vertex lies on edge of tetrahedron
                {
                    if(j==0)    // first vertex in line
                    {
                        iboArray[ibo_obj_data_ptr++] = oi + j;
                        iboArray[ibo_obj_data_ptr++] = oip1 + (i+2) * 4 - 1;
                        iboArray[ibo_obj_data_ptr++] = oip1;
                    }
                    else
                    {
                        iboArray[ibo_obj_data_ptr++] = oi + j;
                        iboArray[ibo_obj_data_ptr++] = oip1 + j / nv + j - 1;
                        iboArray[ibo_obj_data_ptr++] = oip1 + j / nv + j;
                    }

                }

                iboArray[ibo_obj_data_ptr++] = oi + j;
                iboArray[ibo_obj_data_ptr++] = oip1 + j / nv + j;
                iboArray[ibo_obj_data_ptr++] = oip1 + j / nv + j + 1;

                if(j==4*(i+1)-1)    // last vertex in line
                {
                    iboArray[ibo_obj_data_ptr++] = oi + j;
                    iboArray[ibo_obj_data_ptr++] = oip1 + j / nv + j + 1;
                    iboArray[ibo_obj_data_ptr++] = oi;
                }
                else
                {
                    iboArray[ibo_obj_data_ptr++] = oi + j;
                    iboArray[ibo_obj_data_ptr++] = oip1 + j / nv + j + 1;
                    iboArray[ibo_obj_data_ptr++] = oi + j + 1;
                }
            }
        }
    }

    const uint oh = 2 * los * (los + 1);      // vertex number offset from the upper half-sphere
    const uint numVertsPerHalf = 2 * (los + 1) * (los + 2);

    //--------------------------------------------------------------------------------------------
    // and now for the lower half sphere
    //--------------------------------------------------------------------------------------------

    for(uint i=los;i>0;--i)
    {
        theta = static_cast<float>(PI - degSpacingTheta * static_cast<float>(i));
        degSpacingPhi = static_cast<float>(2*PI / (4*i));
        nv = i;                                             // number of vertices on one side of the tetrahedron in this line
        oi = oh + numVertsPerHalf - 2 * i * (i + 1);        // number offset for vertex 0 in this line
        oim1 = oh + numVertsPerHalf - 2 * (i+1) * (i+2);    // number offset for vertex 0 in the next line
        for(uint j=0;j<4*i;++j)
        {
            phi = static_cast<float>(j) * degSpacingPhi;
            vboArray[vbo_obj_data_ptr].setPos(sinf(theta)*cosf(phi), sinf(theta)*sinf(phi), cosf(theta));
            vboArray[vbo_obj_data_ptr].setTex(static_cast<float>(phi / (2*PI)), static_cast<float>(1.0-theta/PI));
            vboArray[vbo_obj_data_ptr].setNorm(sinf(theta)*cosf(phi), sinf(theta)*sinf(phi), cosf(theta));
            vboArray[vbo_obj_data_ptr].setColor(155, 0, 0, 255);
            ++vbo_obj_data_ptr;

            if(j%nv==0)     // vertex lies on edge of tetrahedron
            {
                if(j==0)    // first vertex in line
                {
                    iboArray[ibo_obj_data_ptr++] = oi + j;
                    iboArray[ibo_obj_data_ptr++] = oim1;
                    iboArray[ibo_obj_data_ptr++] = oim1 + (i+1) * 4 - 1;
                }
                else
                {
                    iboArray[ibo_obj_data_ptr++] = oi + j;
                    iboArray[ibo_obj_data_ptr++] = oim1 + j / nv + j;
                    iboArray[ibo_obj_data_ptr++] = oim1 + j / nv + j - 1;
                }
            }

            iboArray[ibo_obj_data_ptr++] = oi + j;
            iboArray[ibo_obj_data_ptr++] = oim1 + j / nv + j + 1;
            iboArray[ibo_obj_data_ptr++] = oim1 + j / nv + j;

            if(j==4*i-1)    // last vertex in line
            {
                iboArray[ibo_obj_data_ptr++] = oi + j;
                iboArray[ibo_obj_data_ptr++] = oi;
                iboArray[ibo_obj_data_ptr++] = oim1 + j / nv + j + 1;
            }
            else
            {
                iboArray[ibo_obj_data_ptr++] = oi + j;
                iboArray[ibo_obj_data_ptr++] = oi + j + 1;
                iboArray[ibo_obj_data_ptr++] = oim1 + j / nv + j + 1;
            }

        }
    }
    //--------------------------------------------------------------------------------------------
    // and now the caps
    //--------------------------------------------------------------------------------------------
    oi = oh + numVertsPerHalf;
    vboArray[vbo_obj_data_ptr].setPos(0.0, 0.0, -1.0);
    vboArray[vbo_obj_data_ptr].setTex(0.0, 0.0);
    vboArray[vbo_obj_data_ptr].setNorm(0.0, 0.0, -1.0);
    vboArray[vbo_obj_data_ptr].setColor(155, 0, 0, 255);
    ++vbo_obj_data_ptr;
    iboArray[ibo_obj_data_ptr++] = oi;
    iboArray[ibo_obj_data_ptr++] = oi-1;
    iboArray[ibo_obj_data_ptr++] = oi-2;

    iboArray[ibo_obj_data_ptr++] = oi;
    iboArray[ibo_obj_data_ptr++] = oi-2;
    iboArray[ibo_obj_data_ptr++] = oi-3;

    iboArray[ibo_obj_data_ptr++] = oi;
    iboArray[ibo_obj_data_ptr++] = oi-3;
    iboArray[ibo_obj_data_ptr++] = oi-4;

    iboArray[ibo_obj_data_ptr++] = oi;
    iboArray[ibo_obj_data_ptr++] = oi-4;
    iboArray[ibo_obj_data_ptr++] = oi-1;

    vboArray[vbo_obj_data_ptr].setPos(0.0, 0.0, 1.0);
    vboArray[vbo_obj_data_ptr].setTex(0.0, 1.0);
    vboArray[vbo_obj_data_ptr].setNorm(0.0, 0.0, 1.0);
    vboArray[vbo_obj_data_ptr].setColor(155, 0, 0, 255);
    oi = vbo_obj_data_ptr;
    ++vbo_obj_data_ptr;
    iboArray[ibo_obj_data_ptr++] = oi;
    iboArray[ibo_obj_data_ptr++] = 0;
    iboArray[ibo_obj_data_ptr++] = 1;

    iboArray[ibo_obj_data_ptr++] = oi;
    iboArray[ibo_obj_data_ptr++] = 1;
    iboArray[ibo_obj_data_ptr++] = 2;

    iboArray[ibo_obj_data_ptr++] = oi;
    iboArray[ibo_obj_data_ptr++] = 2;
    iboArray[ibo_obj_data_ptr++] = 3;

    iboArray[ibo_obj_data_ptr++] = oi;
    iboArray[ibo_obj_data_ptr++] = 3;
    iboArray[ibo_obj_data_ptr++] = 0;
}

}   // namespace

void hcDSphere3D::dump() const{

    printf("Dumping hcDSphere3D\n");
    hcSphere<3>::dump();
    hcDFragment3D::dump();
}

//------------------------------------------------------------------------------------------------------------
//------------------------------------------------------------------------------------------------------------
//------------------------------------------------------------------------------------------------------------
//
//                          Cylinder3D
//
//------------------------------------------------------------------------------------------------------------
//------------------------------------------------------------------------------------------------------------
//------------------------------------------------------------------------------------------------------------

hcDCylinder3D::hcDCylinder3D(float r, float h, uint sides, uint color){

    makeMesh(r, h, sides, color);
}

void hcDCylinder3D::makeMesh(hcFloat r, hcFloat h, uint sides, uint color){

    if(sides < 3)                               // the caps' fan and the index count need a triangle at least
    {
        PRINTERR("a cylinder of " + std::to_string(sides) + " sides: made with 3");
        sides = 3;
    }

    hcCylinder::init(r, h);
    los = sides;

    const uint numVert    = los * 2;
    const uint numInd     = 3 * numVert + 2 * (3 * (los - 2));

    auto *vbo_temp_data  = new VecVertexData3D[numVert];
    auto *ibo_temp_data  = new uint[numInd];

    hcDrawOptions draw;
    draw.computeLighting    = true;
    draw.useTexColor        = false;
    draw.seamlessTextures   = true;
    draw.color              = color;

    getCylinder3DArrays(vbo_temp_data, ibo_temp_data, los, draw.color);
    createFragmentByArrayTF(vbo_temp_data, ibo_temp_data, numVert, numInd, draw);    // takes the arrays over

    TFfrag.scaleAxis(0, static_cast<float>(r));
    TFfrag.scaleAxis(1, static_cast<float>(r));
    TFfrag.scaleAxis(2, static_cast<float>(h));

}

void hcDCylinder3D::scale(hcFloat r, hcFloat h)
{
	hcCylinder::init(r, h);

	TFfrag.loadIdentity();
	TFfrag.scaleAxis(0, static_cast<float>(r));
	TFfrag.scaleAxis(1, static_cast<float>(r));
	TFfrag.scaleAxis(2, static_cast<float>(h));
}


/*! fills the vboArray with 2 * los vertices
 *  fills the iboArray with 3 * 2 * los + 2 * (3 * (los - 2)) indices
 *
 */
namespace {

void getCylinder3DArrays(VecVertexData3D *vboArray, uint *iboArray, uint los, uint color){

    uint ibo_obj_data_ptr 	= 0;
    const hcFloat deltaphi 	= 2*PI / los;
    hcFloat phi 			= 0;

    for(uint i=0; i<los; ++i)
    {
        const auto angle    = static_cast<float>(phi);
        const float x       = cosf(angle);
        const float y       = sinf(angle);
        const auto around   = static_cast<float>(phi / (2* PI));  // the texture's v

        vboArray[i].setPos(x, y, 0.0f);
        vboArray[i].setTex(0.0f, around);
        vboArray[i].setNorm(x, y, 0.0f);
        vboArray[i].setColor(color);
        vboArray[i+los].setPos(x, y, 1.0f);
        vboArray[i+los].setTex(1.0f, around);
        vboArray[i+los].setNorm(x, y, 0.0f);
        vboArray[i+los].setColor(color);
        phi += deltaphi;

        if(i<los-1)
        {
            iboArray[ibo_obj_data_ptr++] = i;
            iboArray[ibo_obj_data_ptr++] = i+1;
            iboArray[ibo_obj_data_ptr++] = i+los;

            iboArray[ibo_obj_data_ptr++] = i+los;
            iboArray[ibo_obj_data_ptr++] = i+1;
            iboArray[ibo_obj_data_ptr++] = i+los+1;
        }
        else
        {
            iboArray[ibo_obj_data_ptr++] = i;
            iboArray[ibo_obj_data_ptr++] = 0;
            iboArray[ibo_obj_data_ptr++] = i+los;

            iboArray[ibo_obj_data_ptr++] = i+los;
            iboArray[ibo_obj_data_ptr++] = 0;
            iboArray[ibo_obj_data_ptr++] = los;
        }
    }

    // and now the caps
    const uint middle = los / 2;
    for(uint i=0; i<los; ++i)
    {
        if(i<los-1)
        {
            if(i < middle - 1 || i > middle)
            {
                iboArray[ibo_obj_data_ptr++] = i + los;
                iboArray[ibo_obj_data_ptr++] = i + los + 1;
                iboArray[ibo_obj_data_ptr++] = middle + los;

                iboArray[ibo_obj_data_ptr++] = i;
                iboArray[ibo_obj_data_ptr++] = middle;
                iboArray[ibo_obj_data_ptr++] = i+1;
            }
        }
        else
        {
            iboArray[ibo_obj_data_ptr++] = i + los;
            iboArray[ibo_obj_data_ptr++] = los;
            iboArray[ibo_obj_data_ptr++] = middle + los;

            iboArray[ibo_obj_data_ptr++] = i;
            iboArray[ibo_obj_data_ptr++] = middle;
            iboArray[ibo_obj_data_ptr++] = 0;
        }
    }
}

}   // namespace

void hcDCylinder3D::dump() const{

    printf("Dumping hcDCylinder3D:\n");
    hcCylinder::dump();
    hcDFragment3D::dump();

}

//------------------------------------------------------------------------------------------------------------
//------------------------------------------------------------------------------------------------------------
//------------------------------------------------------------------------------------------------------------
//
//                          hcDVector3D
//
//------------------------------------------------------------------------------------------------------------
//------------------------------------------------------------------------------------------------------------
//------------------------------------------------------------------------------------------------------------

namespace {

// the rotation that turns the z axis onto a direction: a vector's cylinder, a plane's thin side
Matrix4x4 zAxisOnto(const Vec3D &normal){

    Matrix4x4 turn;
    turn.rotateAtoB(Vec3D(0.0, 0.0, 1.0), normal);
    return turn;
}

}   // namespace

constexpr float vectorWidth = 0.02f;           // the vector's cylinder's radius

hcDVector3D::hcDVector3D(const Vec3D &vec, uint color) :
    Vec3D(vec),
    hcDCylinder3D(vectorWidth, static_cast<float>(vec.length()), 10, color)
{
    TFfrag = zAxisOnto(vec) * TFfrag;
}

void hcDVector3D::makeMesh(uint color){

    hcDCylinder3D::makeMesh(vectorWidth, static_cast<float>(Vec3D::length()), los, color);
    TFfrag = zAxisOnto(*this) * TFfrag;
}

void hcDVector3D::scale(float factor){

    Vec3D::scale(factor);
    makeMesh(drawOptions.color);
}

void hcDVector3D::dump() const{

    printf("Dumping hcDVector3D:\n");
    Vec3D::dump();
    hcDCylinder3D::dump();
}

//------------------------------------------------------------------------------------------------------------
//------------------------------------------------------------------------------------------------------------
//------------------------------------------------------------------------------------------------------------
//
//                          hcDProjected4DObject
//
//------------------------------------------------------------------------------------------------------------
//------------------------------------------------------------------------------------------------------------
//------------------------------------------------------------------------------------------------------------

hcDProjected4DObject::hcDProjected4DObject(const hcDFragment4D &frag, const hcCamera4D &cam) :
    original(frag),
    camera(cam)
{
    makeMesh();
}

void hcDProjected4DObject::makeMesh(){

    if(original.numVertices == 0)
    {
        PRINTERR("the 4D fragment has no vertices: nothing to project");
        clear();
        drawOptions = original.drawOptions;
        return;
    }

    auto *vertices  = new VecVertexData3D[original.numVertices];
    auto *indices   = new uint[original.numIndices];
    project(vertices, indices);

    // takes the arrays over; fails only without vertices, excluded above
    createFragmentByArrayTF(vertices, indices, original.numVertices, original.numIndices, original.drawOptions);
}

void hcDProjected4DObject::update(){

    if(original.numVertices == 0)
    {
        PRINTERR("the 4D fragment has no vertices: nothing projected");
        return;
    }

    if(numVertices == 0)
    {
        PRINTERR("this projection has no vertices: nothing projected");
        return;
    }

    if(numVertices != original.numVertices || numIndices != original.numIndices)
    {
        makeMesh();                             // another shape: arrays and buffers of other sizes
        return;
    }

    get3DprojArraysFrom4DFrag();                // in place: vertices, indices and the float copy
    drawOptions = original.drawOptions;

    // the buffers keep their sizes: rewritten, not made anew
    glBindVertexArray(vao);
    glBindBuffer(GL_ARRAY_BUFFER,           vbo);
    glBindBuffer(GL_ELEMENT_ARRAY_BUFFER,   ibo);
    const auto vertexBytes  = static_cast<GLsizeiptr>(std::size_t{numVertices} * numFloatsPerVertex * sizeof(GLfloat));
    const auto indexBytes   = static_cast<GLsizeiptr>(std::size_t{numIndices} * sizeof(GLuint));
    glBufferSubData(GL_ARRAY_BUFFER,         0, vertexBytes, vbo_GPU_data);
    glBufferSubData(GL_ELEMENT_ARRAY_BUFFER, 0, indexBytes,  ibo_frag_data);
    glBindVertexArray(0);
    glBindBuffer(GL_ARRAY_BUFFER,           0);
    glBindBuffer(GL_ELEMENT_ARRAY_BUFFER,   0);
    checkOGLError("hcDProjected4DObject::update");
}

void hcDProjected4DObject::get3DprojArraysFrom4DFrag(){

    if(numVertices != original.numVertices || numIndices != original.numIndices)
    {
        PRINTERR("the 4D fragment has " + std::to_string(original.numVertices) + " vertices and "
                 + std::to_string(original.numIndices) + " indices, this one " + std::to_string(numVertices)
                 + " and " + std::to_string(numIndices) + ": nothing projected");
        return;
    }

    project(vbo_frag_data, ibo_frag_data);
    createVBOGPUdata();
}

void hcDProjected4DObject::project(VecVertexData3D *vertices, uint *indices) const{

    Vec<5, float> modelTF;
    Vec<5, float> viewTF;
    Vec<5, float> projTF;
    const MatrixNxN<5, float> &projection = camera.projection;     // the perspective's matrix

    for(uint i=0; i<original.numVertices; ++i)
    {
        const VecVertexData4D &vboEntry = original.vbo_frag_data[i];
        const Vec5D pos(vboEntry[0], vboEntry[1], vboEntry[2], vboEntry[3], 1.0f);
        modelTF = original.TFfrag * pos;
        viewTF	= camera * modelTF;
        projTF	= projection * viewTF;
        projTF	*= 1/projTF[3];

        vertices[i].setPos(projTF[0], projTF[1], projTF[2]);
        vertices[i](8) = vboEntry[6];                           // set color from original 4D object
    }

    for(uint i=0; i<original.numIndices; ++i)
    {
        indices[i] = original.ibo_frag_data[i];
    }

    setFaceNormals(vertices, indices, original.numIndices);
}

void hcDProjected4DObject::dump() const{

    printf("Dumping hcDProjected4DObject:\n");
    camera.dump();
    hcDFragment3D::dump();
}

//------------------------------------------------------------------------------------------------------------
//------------------------------------------------------------------------------------------------------------
//------------------------------------------------------------------------------------------------------------
//
//                          Othotope3D
//
//------------------------------------------------------------------------------------------------------------
//------------------------------------------------------------------------------------------------------------
//------------------------------------------------------------------------------------------------------------

hcDOrthotope3D::hcDOrthotope3D(float w, float h, float d) :
    width(w),
    height(h),
    depth(d)
{
    makeMesh();
}

void hcDOrthotope3D::makeMesh(){

    const uint numVert    = 24;
    const uint numInd     = 36;

    auto *vbo_temp_data  = new VecVertexData3D[numVert];
    auto *ibo_temp_data  = new uint[numInd];

    getCube3Darrays(vbo_temp_data, ibo_temp_data);              // the unit cube's six faces

    hcDrawOptions draw;
    draw.computeLighting    = true;
    draw.useTexColor        = false;
    draw.useBlending        = true;
    draw.depthTest          = false;
    draw.seamlessTextures   = true;
    draw.color              = char2RGBA8(233,233,233,255);

    createFragmentByArrayTF(vbo_temp_data, ibo_temp_data, numVert, numInd, draw);    // takes the arrays over

    TFfrag.scaleAxis(0, width);
    TFfrag.scaleAxis(1, height);
    TFfrag.scaleAxis(2, depth);
}

void hcDOrthotope3D::setTextureScale(float texWidth, float texHeight){

    if(numVertices == 0)
    {
        PRINTERR("the cuboid has no vertices");
        return;
    }

    // the front face's corners - left-bottom, right-bottom, right-top, left-top - each three vertices, one for each
    // face it bounds
    const float u = width / texWidth;
    const float v = height / texHeight;
    const std::array<std::array<float, 2>, 4> corners{{{0.0f, 0.0f}, {u, 0.0f}, {u, v}, {0.0f, v}}};
    for(uint corner=0; corner<4; ++corner)
        for(uint face=0; face<3; ++face)
            vbo_frag_data[3*corner + face].setTex(corners[corner][0], corners[corner][1]);

    createVBOGPUdata();
    pushToGPU();
}

void hcDOrthotope3D::dump() const{

    printf("Dumping hcDOrthotope3D:\n");
    printf("Width: %E\n", width);
    printf("Height: %E\n", height);
    printf("Depth: %E\n", depth);
}

//------------------------------------------------------------------------------------------------------------
//------------------------------------------------------------------------------------------------------------
//------------------------------------------------------------------------------------------------------------
//
//                          LineSeg3D
//
//------------------------------------------------------------------------------------------------------------
//------------------------------------------------------------------------------------------------------------
//------------------------------------------------------------------------------------------------------------

hcDLineSeg3D::hcDLineSeg3D(const hcLine<3> &line, float lambdaStart, float lambdaEnd) :
    hcLine<3>(line),
    lambda_i(lambdaStart),
    lambda_f(lambdaEnd)
{
    makeMesh();
}

void hcDLineSeg3D::makeMesh(){

    const uint numVert    = 2;
    const uint numInd     = 2;

    auto *vbo_temp_data  = new VecVertexData3D[numVert];
    auto *ibo_temp_data  = new uint[numInd];

    Vec3D start;
    Vec3D end;
    start	= getPos(lambda_i);
    end		= getPos(lambda_f);

    vbo_temp_data[0].setPos(start);
    vbo_temp_data[0].setTex(0.0, 0.0);
    vbo_temp_data[1].setPos(end);
    vbo_temp_data[1].setTex(1.0, 0.0);
    ibo_temp_data[0] = 0;
    ibo_temp_data[1] = 1;

    hcDrawOptions draw;
    draw.computeLighting        = true;
    draw.useTexColor            = true;
    draw.seamlessTextures       = true;
    draw.renderingMode          = GL_LINES;
    draw.color                  = char2RGBA8(233,233,233,255);

    createFragmentByArrayTF(vbo_temp_data, ibo_temp_data, numVert, numInd, draw);    // takes the arrays over

}

void hcDLineSeg3D::dump() const
{
    printf("Dumping hcDLineSeg3D:\n");
    hcLine<3>::dump();
}

//------------------------------------------------------------------------------------------------------------
//------------------------------------------------------------------------------------------------------------
//------------------------------------------------------------------------------------------------------------
//
//                          hcDLineStrip3D
//
//------------------------------------------------------------------------------------------------------------
//------------------------------------------------------------------------------------------------------------
//------------------------------------------------------------------------------------------------------------

hcDLineStrip3D::hcDLineStrip3D(uint numPositions, const Vec3D *posData, uint color){

    init(numPositions, posData, color);
}

void hcDLineStrip3D::init(uint numPositions, const Vec3D *posData, uint color)
{
    if(numPositions == 0)                       // a field line or a trajectory of no samples: nothing to draw
    {
        clear();
        return;
    }

    const uint numVert    = numPositions;
    const uint numInd     = numPositions;

    auto *vbo_temp_data  = new VecVertexData3D[numVert];
    auto *ibo_temp_data  = new uint[numInd];

    const Vec3D zero(0.0, 0.0, 0.0);

    for(uint i=0; i<numVert; ++i)
    {
        vbo_temp_data[i].setPos(posData[i]);
        vbo_temp_data[i].setTex(0.0f, 0.0f);
        vbo_temp_data[i].setNorm(zero);
        vbo_temp_data[i].setColor(color);
        ibo_temp_data[i] = i;
    }

    hcDrawOptions draw;
    draw.computeLighting        = false;
    draw.useTexColor            = false;
    draw.renderingMode          = GL_LINE_STRIP;

    // takes the arrays over; fails only without vertices, excluded above
    createFragmentByArrayTF(vbo_temp_data, ibo_temp_data, numVert, numInd, draw);

}

void hcDLineStrip3D::dump() const{

    printf("Dumping hcDLineStrip3D:\n");
    if(numVertices == 0)
    {
        printf("Linestrip empty!\n");
        return;
    }
    printf("number of positions: %u\n", numVertices);
}

//------------------------------------------------------------------------------------------------------------
//------------------------------------------------------------------------------------------------------------
//------------------------------------------------------------------------------------------------------------
//
//                          PointCloud3D
//
//------------------------------------------------------------------------------------------------------------
//------------------------------------------------------------------------------------------------------------
//------------------------------------------------------------------------------------------------------------

hcDPointCloud3D::hcDPointCloud3D(uint numPositions, const Vec3D *posData){

    init(numPositions, posData);
}

void hcDPointCloud3D::init(uint numPositions, const Vec3D *posData){

    if(numPositions == 0)
    {
        PRINTERR("no positions: no point cloud made");
        return;
    }

    const uint numVert    = numPositions;
    const uint numInd     = numPositions;

    auto *vbo_temp_data  = new VecVertexData3D[numVert];
    auto *ibo_temp_data  = new uint[numInd];

    const Vec3D zero(0.0, 0.0, 0.0);

#ifdef PRESENTATION
    const uint color = char2RGBA8(50, 70, 10, 255);
#else
    const uint color = char2RGBA8(200, 250, 10, 255);
#endif

    for(uint i=0; i<numVert; ++i)
    {
        vbo_temp_data[i].setPos(posData[i]);
        vbo_temp_data[i].setTex(zero);
        vbo_temp_data[i].setNorm(zero);
        vbo_temp_data[i].setColor(color);
        ibo_temp_data[i] = i;
    }

    hcDrawOptions draw;
    draw.computeLighting        = false;
    draw.useTexColor            = false;
    draw.renderingMode          = GL_POINTS;

    createFragmentByArrayTF(vbo_temp_data, ibo_temp_data, numVert, numInd, draw);    // takes the arrays over

}

void hcDPointCloud3D::dump() const{

    printf("Dumping hcDPointCloud3D: %u points\n", numVertices);
}

//------------------------------------------------------------------------------------------------------------
//------------------------------------------------------------------------------------------------------------
//------------------------------------------------------------------------------------------------------------
//
//                          hcPlane3D
//
//------------------------------------------------------------------------------------------------------------
//------------------------------------------------------------------------------------------------------------
//------------------------------------------------------------------------------------------------------------

namespace {

constexpr float planeThickness = 1E-4f;         // the cuboid's depth, along the normal

}   // namespace

hcDPlane3D::hcDPlane3D(const Vec3D &planeNormal, float visSize) :
    hcPlane3D(Vec3D(0.0, 0.0, 0.0), planeNormal),
    hcDOrthotope3D(visSize, visSize, planeThickness)
{
    TFfrag = zAxisOnto(planeNormal) * TFfrag;
}

void hcDPlane3D::set(const Vec3D &planeNormal, float visSize){

    hcPlane3D::init(Vec3D(0.0, 0.0, 0.0), planeNormal);
    width   = visSize;
    height  = visSize;
    depth   = planeThickness;
    makeMesh();
    TFfrag = zAxisOnto(planeNormal) * TFfrag;
}

void hcDPlane3D::dump() const{

    printf("Dumping hcDPlane3D:\n");
    hcPlane3D::dump();
}

































