#include "engine/hcVecVertexData.h"
#include "engine/hcTools.h"

#include <bit>
#include <cstdio>

namespace {

// a colour in its float slot: its RGBA8 bits, which the shaders read back as such - not its value
float colourSlot(uint color)
{
    return std::bit_cast<float>(color);
}

// each channel is taken modulo 256, as char2RGBA8's unsigned char parameters always took it
float colourSlot(uint r, uint g, uint b, uint a)
{
    return colourSlot(char2RGBA8(static_cast<unsigned char>(r), static_cast<unsigned char>(g),
                                 static_cast<unsigned char>(b), static_cast<unsigned char>(a)));
}

}	// namespace

//------------------------------------------------------------------------------------------------------------
//------------------------------------------------------------------------------------------------------------
//------------------------------------------------------------------------------------------------------------
//
//                          hcVecVertexData2D
//
//------------------------------------------------------------------------------------------------------------
//------------------------------------------------------------------------------------------------------------
//------------------------------------------------------------------------------------------------------------

VecVertexData2D::VecVertexData2D(float x, float y, float u, float v)
{
    content[0] = x;
    content[1] = y;
    content[2] = u;
    content[3] = v;
    setColor(200, 200, 200, 255);
}

void VecVertexData2D::setPos(float x, float y)
{
    content[0] = x;
    content[1] = y;
}

void VecVertexData2D::setPos(const Vec<2, float> &pos){

	content[0] = pos[0];
	content[1] = pos[1];
}

void VecVertexData2D::setTex(float u, float v){

    content[2] = u;
    content[3] = v;
}

void VecVertexData2D::setTex(const Vec3D &vec){

	content[2] = static_cast<float>(vec.content[0]);
	content[3] = static_cast<float>(vec.content[1]);
}

void VecVertexData2D::setTex(const aiVector3D &vec){

	content[2] = vec.x;
	content[3] = vec.y;
}

void VecVertexData2D::setColor(uint color){

    content[4] = colourSlot(color);
}

void VecVertexData2D::setColor(uint r, uint g, uint b, uint a){

    content[4] = colourSlot(r, g, b, a);
}

//------------------------------------------------------------------------------------------------------------
//------------------------------------------------------------------------------------------------------------
//------------------------------------------------------------------------------------------------------------
//
//                          hcVecVertexData3D
//
//------------------------------------------------------------------------------------------------------------
//------------------------------------------------------------------------------------------------------------
//------------------------------------------------------------------------------------------------------------


void VecVertexData3D::setPos(float x, float y, float z){

	content[0] = x;
	content[1] = y;
	content[2] = z;
}

void VecVertexData3D::setPos(const Vec<3, float> &pos){

	content[0] = pos[0];
	content[1] = pos[1];
	content[2] = pos[2];
}

void VecVertexData3D::setTex(float u, float v){

	content[3] = u;
	content[4] = v;
}

void VecVertexData3D::setTex(const Vec3D &vec){

	content[3] = static_cast<float>(vec.content[0]);
	content[4] = static_cast<float>(vec.content[1]);
}

void VecVertexData3D::setTex(const aiVector3D &vec){

	content[3] = vec.x;
	content[4] = vec.y;
}

void VecVertexData3D::setNorm(float n1, float n2, float n3){

	content[5] = n1;
	content[6] = n2;
	content[7] = n3;
}

void VecVertexData3D::setNorm(const Vec3D &norm){

	content[5] = static_cast<float>(norm.content[0]);
	content[6] = static_cast<float>(norm.content[1]);
	content[7] = static_cast<float>(norm.content[2]);
}

void VecVertexData3D::setNorm(const aiVector3D &norm){

	content[5] = norm.x;
	content[6] = norm.y;
	content[7] = norm.z;
}

void VecVertexData3D::setColor(uint color){

    content[8] = colourSlot(color);
}

void VecVertexData3D::setColor(uint r, uint g, uint b, uint a){

    content[8] = colourSlot(r, g, b, a);
}

void VecVertexData3D::dump() const{

    printf("Pos:\tx: %E, y: %E, z: %E\n", content[0], content[1], content[2]);
    printf("Tex:\tu: %E, v: %E\n", content[3], content[4]);
    printf("Norm:\tnx: %E, ny: %E, nz: %E\n", content[5], content[6], content[7]);
    printf("Color:\t");
    printHexCodedInt(std::bit_cast<uint>(content[8]));
}

//------------------------------------------------------------------------------------------------------------
//------------------------------------------------------------------------------------------------------------
//------------------------------------------------------------------------------------------------------------
//
//                          hcVecVertexData4D
//
//------------------------------------------------------------------------------------------------------------
//------------------------------------------------------------------------------------------------------------
//------------------------------------------------------------------------------------------------------------

void VecVertexData4D::setPos(float x, float y, float z, float w){

	content[0] = x;
	content[1] = y;
	content[2] = z;
	content[3] = w;
}

void VecVertexData4D::setPos(const Vec<4, float> &pos){

	content[0] = pos[0];
	content[1] = pos[1];
	content[2] = pos[2];
	content[3] = pos[3];
}

void VecVertexData4D::setTex(float u, float v){

	content[4] = u;
	content[5] = v;
}

void VecVertexData4D::setTex(const Vec3D &vec){

	content[4] = static_cast<float>(vec.content[0]);
	content[5] = static_cast<float>(vec.content[1]);
}

void VecVertexData4D::setTex(const aiVector3D &vec){

	content[4] = vec.x;
	content[5] = vec.y;
}

void VecVertexData4D::setColor(uint color){

    content[6] = colourSlot(color);
}

void VecVertexData4D::setColor(uint r, uint g, uint b, uint a){

    content[6] = colourSlot(r, g, b, a);
}

//------------------------------------------------------------------------------------------------------------
//------------------------------------------------------------------------------------------------------------
//------------------------------------------------------------------------------------------------------------
//
//                          hcVecVertexData5D
//
//------------------------------------------------------------------------------------------------------------
//------------------------------------------------------------------------------------------------------------
//------------------------------------------------------------------------------------------------------------

void VecVertexData5D::setPos(float x, float y, float z, float w, float q){

	content[0] = x;
	content[1] = y;
	content[2] = z;
	content[3] = w;
	content[4] = q;
}

void VecVertexData5D::setPos(const Vec<5, float> &pos){

	for(uint i=0; i<5; ++i)
		content[i] = pos[i];
}

void VecVertexData5D::setTex(float u, float v){

	content[5] = u;
	content[6] = v;
}

void VecVertexData5D::setColor(uint color){

    content[7] = colourSlot(color);
}

void VecVertexData5D::setColor(uint r, uint g, uint b, uint a){

    content[7] = colourSlot(r, g, b, a);
}
