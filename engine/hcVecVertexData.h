#ifndef HCVECVERTEXDATA_H
#define HCVECVERTEXDATA_H

#include "engine/math/hcVec.h"

#include <assimp/vector3.h>

/*!	\file
 * 	\brief the vertices of the 2D, 3D, 4D and 5D fragments: fixed layouts of floats, which the fragments upload
 *
 * 	A vertex is a vector of floats with a fixed meaning per slot; each class's setters write its slots. The
 * 	fragments (hcDFragmentND) keep their vertices as the base VecVertexData<dim, vboDim>, copy each vertex's floats
 * 	into one array and upload it, and their vertex-array setup names the slots the shaders read. A colour is
 * 	stored as its RGBA8 bits (char2RGBA8) in a float slot, not as a value: the 3D colour attribute reads that slot
 * 	as four unsigned bytes.
 *
 * 	Plain values: trivially copyable, no virtual functions.
 */

/*!	\brief a vertex of a dim-dimensional fragment: vboDim floats
 *
 * 	The type hcDFragmentND stores its vertices as. The setters are in the classes for each dimension below, which
 * 	add nothing but setters, so an array of them can be copied into one of this type.
 */
template<uint dim, uint vboDim>
class VecVertexData  : public Vec<vboDim, float>{};

/*!	\brief a vertex of a 2D fragment (menus, overlays, text):
 * 	0 x · 1 y · 2 u · 3 v · 4 colour
 *
 * 	The 2D vertex array binds position (slots 0–1) and texture coordinates (2–3); the colour slot is filled but
 * 	not read by the 2D shader.
 */
class VecVertexData2D : public VecVertexData<2, 5>{
public:

    VecVertexData2D() = default;                    /*!< \brief all slots 0 							*/

    /*!	\brief a positioned, textured vertex in opaque light grey, char2RGBA8(200, 200, 200, 255)
     * 	\param	x	position
     * 	\param	y	position
     * 	\param	u	texture coordinate
     * 	\param	v	texture coordinate
     */
    VecVertexData2D(float x, float y, float u, float v);

    /*!	\brief sets the position, slots 0–1
     * 	\param	x	the first coordinate
     * 	\param	y	the second
     */
    void setPos(float x, float y);

    /*!	\brief sets the position, slots 0–1
     * 	\param	pos	the position
     */
    void setPos(const Vec<2, float> &pos);

    /*!	\brief sets the texture coordinates, slots 2–3
     * 	\param	u	the first
     * 	\param	v	the second
     */
    void setTex(float u, float v);

    /*!	\brief sets the texture coordinates from a vector's first two components, slots 2–3
     * 	\param	vec	(u, v, ignored)
     */
    void setTex(const Vec3D &vec);

    /*!	\brief sets the texture coordinates from Assimp's first two components, slots 2–3
     * 	\param	vec	(u, v, ignored)
     */
    void setTex(const aiVector3D &vec);

    /*!	\brief sets the colour's bits, slot 4
     * 	\param	color	RGBA8, as char2RGBA8 packs it
     */
    void setColor(uint color);

    /*!	\brief sets the colour from its channels, slot 4
     * 	\param	r	red, 0–255 (taken modulo 256)
     * 	\param	g	green
     * 	\param	b	blue
     * 	\param	a	alpha
     */
    void setColor(uint r, uint g, uint b, uint a);
};

/*!	\brief a vertex of a 3D fragment:
 * 	0 x · 1 y · 2 z · 3 u · 4 v · 5 nx · 6 ny · 7 nz · 8 colour
 *
 * 	The 3D vertex array binds position (slots 0–2, attribute 0), texture coordinates (3–4, attribute 1), normal
 * 	(5–7, attribute 2) and colour (8, attribute 3: four unsigned bytes, which 3DShader.fs divides by 255).
 */
class VecVertexData3D : public VecVertexData<3, 9>{
public:

    /*!	\brief sets the position, slots 0–2
     * 	\param	x	the first coordinate
     * 	\param	y	the second
     * 	\param	z	the third
     */
    void setPos(float x, float y, float z);

    /*!	\brief sets the position, slots 0–2
     * 	\param	pos	the position
     */
    void setPos(const Vec<3, float> &pos);

    /*!	\brief sets the texture coordinates, slots 3–4
     * 	\param	u	the first
     * 	\param	v	the second
     */
    void setTex(float u, float v);

    /*!	\brief sets the texture coordinates from a vector's first two components, slots 3–4
     * 	\param	vec	(u, v, ignored)
     */
    void setTex(const Vec3D &vec);

    /*!	\brief sets the texture coordinates from Assimp's first two components, slots 3–4
     * 	\param	vec	(u, v, ignored)
     */
    void setTex(const aiVector3D &vec);

    /*!	\brief sets the normal, slots 5–7; not normalised here
     * 	\param	n1	its first component
     * 	\param	n2	its second
     * 	\param	n3	its third
     */
    void setNorm(float n1, float n2, float n3);

    /*!	\brief sets the normal, slots 5–7
     * 	\param	norm	the normal
     */
    void setNorm(const Vec3D &norm);

    /*!	\brief sets the normal from Assimp's, slots 5–7
     * 	\param	norm	the normal
     */
    void setNorm(const aiVector3D &norm);

    /*!	\brief sets the colour's bits, slot 8
     * 	\param	color	RGBA8, as char2RGBA8 packs it
     */
    void setColor(uint color);

    /*!	\brief sets the colour from its channels, slot 8
     * 	\param	r	red, 0–255 (taken modulo 256)
     * 	\param	g	green
     * 	\param	b	blue
     * 	\param	a	alpha
     */
    void setColor(uint r, uint g, uint b, uint a);

    void dump() const;  /*!< \brief prints position, texture coordinates, normal and colour to stdout		*/
};

/*!	\brief a vertex of a 4D fragment:
 * 	0 x · 1 y · 2 z · 3 w · 4 u · 5 v · 6 colour
 *
 * 	4D fragments are not uploaded as such: hcDProjected4DObject projects their vertices into 3D ones on the CPU.
 */
class VecVertexData4D : public VecVertexData<4, 7>{
public:

    /*!	\brief sets the position, slots 0–3
     * 	\param	x	the first coordinate
     * 	\param	y	the second
     * 	\param	z	the third
     * 	\param	w	the fourth
     */
    void setPos(float x, float y, float z, float w);

    /*!	\brief sets the position, slots 0–3
     * 	\param	pos	the position
     */
    void setPos(const Vec<4, float> &pos);

    /*!	\brief sets the texture coordinates, slots 4–5
     * 	\param	u	the first
     * 	\param	v	the second
     */
    void setTex(float u, float v);

    /*!	\brief sets the texture coordinates from a vector's first two components, slots 4–5
     * 	\param	vec	(u, v, ignored)
     */
    void setTex(const Vec3D &vec);

    /*!	\brief sets the texture coordinates from Assimp's first two components, slots 4–5
     * 	\param	vec	(u, v, ignored)
     */
    void setTex(const aiVector3D &vec);

    /*!	\brief sets the colour's bits, slot 6
     * 	\param	color	RGBA8, as char2RGBA8 packs it
     */
    void setColor(uint color);

    /*!	\brief sets the colour from its channels, slot 6
     * 	\param	r	red, 0–255 (taken modulo 256)
     * 	\param	g	green
     * 	\param	b	blue
     * 	\param	a	alpha
     */
    void setColor(uint r, uint g, uint b, uint a);
};

/*!	\brief a vertex of a 5D fragment:
 * 	0 x · 1 y · 2 z · 3 w · 4 q · 5 u · 6 v · 7 colour
 *
 * 	5D fragments are not uploaded either: hcDProjected5DObject projects their vertices into 4D ones on the CPU, which
 * 	hcDProjected4DObject projects into 3D ones in turn. q is the fifth coordinate.
 */
class VecVertexData5D : public VecVertexData<5, 8>{
public:

    /*!	\brief sets the position, slots 0–4
     * 	\param	x	the first coordinate
     * 	\param	y	the second
     * 	\param	z	the third
     * 	\param	w	the fourth
     * 	\param	q	the fifth
     */
    void setPos(float x, float y, float z, float w, float q);

    /*!	\brief sets the position, slots 0–4
     * 	\param	pos	the position
     */
    void setPos(const Vec<5, float> &pos);

    /*!	\brief sets the texture coordinates, slots 5–6
     * 	\param	u	the first
     * 	\param	v	the second
     */
    void setTex(float u, float v);

    /*!	\brief sets the colour's bits, slot 7
     * 	\param	color	RGBA8, as char2RGBA8 packs it
     */
    void setColor(uint color);

    /*!	\brief sets the colour from its channels, slot 7
     * 	\param	r	red, 0–255 (taken modulo 256)
     * 	\param	g	green
     * 	\param	b	blue
     * 	\param	a	alpha
     */
    void setColor(uint r, uint g, uint b, uint a);
};

#endif
