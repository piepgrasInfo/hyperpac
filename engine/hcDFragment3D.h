#ifndef HCDFRAGMENT3D_H
#define HCDFRAGMENT3D_H

#include "engine/hcDFragmentND.h"
#include "engine/hcDFragment4D.h"
#include "engine/hcTools.h"
#include "engine/math/hcCylinder.h"
#include "engine/math/hcPlane.h"
#include "engine/math/hcSphere.h"
#include "engine/hcCamera.h"
#include "engine/hcVecVertexData.h"
#include "engine/math/hcLine.h"
#include "engine/math/hcVec.h"
#include "engine/math/hcVecConstants.h"
#include "engine/hcConstants.h"

/*!	\file
 * 	\brief the 3D fragments: a cube from the n-cube, a sphere, a cube of six faces, a cylinder, a vector, a line
 * 		   segment, a line strip, a point cloud, a cuboid, a plane, and a 4D fragment's projection into 3D
 *
 * 	Each shape makes its mesh in its constructor and uploads it: a GL context must be current. Most make a unit
 * 	shape about the origin and put their size and place into \c TFfrag; the line segment, the line strip, the point
 * 	cloud and the projection put their geometry into their vertices. Changing a public size afterwards does not
 * 	remake the mesh: the shapes that can be remade say how (set(), init()).
 *
 * 	hcScene3D draws a fragment through 3DShader.vs, the position transformed by the instance's transformation,
 * 	\c TFfrag and the object's model transformation. Its draw options choose the colour: with \c useTexColor, the
 * 	object's texture at the fragment's texture coordinates, lit if \c computeLighting; without, the vertices'
 * 	colours, unlit whatever \c computeLighting says.
 */

/*!	\brief a fragment of a 3D object: 3D vertices (x, y, z, u, v, normal, colour; hcVecVertexData.h)
 *
 * 	The base of the shapes below, which add their geometry and make their mesh; it adds only dump(). Its default
 * 	is an empty fragment, not on the GPU; a fragment of given sizes (hcDFragmentND's constructor) has arrays of
 * 	those sizes for the caller to fill and upload. Copies and moves as hcDFragmentND: a copy on the GPU gets GL
 * 	objects of its own. hcDObject3D hands its fragments out as hcDFragment3D: the class adds no data.
 */
class hcDFragment3D : public hcDFragmentND<3, 9>{
public:

    using hcDFragmentND<3, 9>::hcDFragmentND;

    virtual void dump() const;          /*!< \brief prints its name and address, then as hcDFragmentND::dump()		*/
};

/*!	\brief the unit cube of hcDObjectND.h's n-cube, scaled and placed: eight corners, twelve triangles
 *
 * 	The corners at +-0.5 as createSimpleNCube() numbers them, red (200, 0, 0), each with the normal of the last
 * 	triangle through it; drawn from both sides in the vertex colours, so unlit and untextured. \c TFfrag scales it
 * 	by the side through the homogeneous entry and puts its centre at the position. \c sideLength is public; set()
 * 	remakes the cube, assigning it does not.
 */
class hcDCubeSimple3D : public hcDFragment3D{
public:

    float sideLength = 1.0f;            /*!< \brief the side, as made												*/

    /*!	\brief the cube, uploaded
     * 	\param	pos		its centre
     * 	\param	side	its side length
     */
    explicit hcDCubeSimple3D(const Vec3D &pos = Vec3D(0.0, 0.0, 0.0), float side = 1.0f);

    /*!	\brief the cube made anew, as the constructor makes it
     * 	\param	pos		its centre
     * 	\param	side	its side length
     */
    void set(const Vec3D &pos, float side);

    void dump() const override;         /*!< \brief prints its name and side										*/

private:

    void makeMesh(const Vec3D &pos);    /*!< \brief the unit cube and its normals, uploaded, and \c TFfrag			*/
};

/*!	\brief a sphere: the unit sphere in rings of latitude, scaled and placed
 *
 * 	\c los + 1 rings from the north pole to the equator, \c los below it, the ring k from a pole of 4k vertices —
 * 	an octahedron's faces subdivided — and the two poles: 2 (los+1)(los+2) + 2 los (los+1) + 2 vertices. Texture
 * 	coordinates u = longitude / 2 pi, v = 1 - colatitude / pi; the normals are the positions. Lit and textured,
 * 	without the texture's seam; the one-texel texture's colour (100, 233, 233). \c TFfrag scales it by the radius
 * 	through the homogeneous entry and puts it at the centre. Centre and radius are the hcSphere base; init()
 * 	remakes it.
 */
class hcDSphere3D : public hcSphere<3>, public hcDFragment3D{
public:

    uint los = 10;                      /*!< \brief the rings of latitude a hemisphere has below its first			*/

    /*!	\brief the sphere, uploaded
     * 	\param	centre	its centre
     * 	\param	r		its radius
     */
    explicit hcDSphere3D(const Vec3D &centre=origin3D, float r=1.0f);

    /*!	\brief the sphere made anew
     * 	\param	centre	its centre
     * 	\param	r		its radius
     * 	\param	lines	its rings of latitude, \c los
     */
    void init(const Vec3D &centre, float r, uint lines=10);

    void dump() const override;         /*!< \brief prints its name, then as hcSphere and hcDFragment3D				*/

private:

    void makeMesh();                    /*!< \brief the unit sphere, uploaded, and \c TFfrag						*/
};

/*!	\brief a cube of six faces: each corner once for each face it bounds, with that face's normal
 *
 * 	24 vertices and 36 indices about the origin, the faces' texture coordinates a cross-shaped unfolding; lit and
 * 	textured. \c TFfrag scales it by the side through the homogeneous entry. hcDOrthotope3D is made of the same
 * 	table.
 */
class hcDCube3D : public hcDFragment3D{
public:

    float sideLength = 1.0f;            /*!< \brief the side, as made												*/

    /*!	\brief the cube, uploaded
     * 	\param	side	its side length
     */
    explicit hcDCube3D(float side = 1.0f);

    void dump() const override;         /*!< \brief prints its name and side, then as hcDFragment3D					*/

private:

    void makeMesh();                    /*!< \brief the table, uploaded, and \c TFfrag								*/
};

/*!	\brief a cylinder along z, from 0 to its height, with its caps
 *
 * 	Two rings of \c los vertices, of radius 1 at z = 0 and z = 1, their normals pointing outwards, joined by
 * 	2 los triangles, each cap a fan of los - 2; in one colour, drawn in it (unlit). \c TFfrag scales x and y by the
 * 	radius, z by the height. Radius and height are the hcCylinder base. Fewer than 3 sides are reported and made
 * 	as 3.
 */
class hcDCylinder3D : public hcCylinder, public hcDFragment3D{
public:

    uint los = 10;                      /*!< \brief its sides: the vertices of a ring								*/

    /*!	\brief the cylinder, uploaded
     * 	\param	r		its radius
     * 	\param	h		its height
     * 	\param	sides	its sides, 3 at least
     * 	\param	color	its colour, RGBA8
     */
    explicit hcDCylinder3D(	float r 		= 1.0f,
    						float h 		= 1.0f,
    						uint sides 		= 10,
    						uint color 		= char2RGBA8(200, 200, 200, 255));

    /*!	\brief another size: \c TFfrag becomes the scaling alone — whatever else it held is lost
     * 	\param	r	the radius
     * 	\param	h	the height
     */
    void scale(hcFloat r, hcFloat h);

    void dump() const override;         /*!< \brief prints its name, then as hcCylinder and hcDFragment3D			*/

protected:

    /*!	\brief the unit cylinder, uploaded, and \c TFfrag; the base's size and \c los set
     * 	\param	r		the radius
     * 	\param	h		the height
     * 	\param	sides	the sides; fewer than 3 are reported and made as 3
     * 	\param	color	the colour, RGBA8
     */
    void makeMesh(hcFloat r, hcFloat h, uint sides, uint color);
};

/*!	\brief a vector drawn as a thin cylinder from the origin to its tip
 *
 * 	A cylinder of ten sides and radius 0.02, as long as the vector, turned from z onto it (\c TFfrag). The vector
 * 	is the Vec3D base; by default -z.
 */
class hcDVector3D : public Vec3D, public hcDCylinder3D{
public:

    /*!	\brief the vector and its cylinder, uploaded
     * 	\param	vec		the vector
     * 	\param	color	its colour, RGBA8
     */
    explicit hcDVector3D(const Vec3D &vec = Vec3D(0.0, 0.0, -1.0), uint color = char2RGBA8(200, 200, 200, 255));

    /*!	\brief the vector scaled, its cylinder made anew
     * 	\param	factor	the scale
     */
    void scale(float factor);

    void dump() const override;         /*!< \brief prints its name, then as Vec3D and hcDCylinder3D				*/

private:

    /*!	\brief the cylinder along the vector, uploaded, and \c TFfrag
     * 	\param	color	its colour, RGBA8
     */
    void makeMesh(uint color);
};

/*!	\brief a segment of a line: its points at two parameters, <tt>pos + lambda * dir</tt>
 *
 * 	Two vertices, one GL_LINES line, texture coordinates u 0 and 1; lit and textured. The line is the hcLine base.
 */
class hcDLineSeg3D : public hcLine<3>, public hcDFragment3D{
public:

    /*!	\brief the segment of a line between two of its parameters, uploaded
     * 	\param	line		the line
     * 	\param	lambdaStart	the first end's parameter
     * 	\param	lambdaEnd	the second end's parameter
     */
    explicit hcDLineSeg3D(const hcLine<3> &line = hcLine<3>(), float lambdaStart = 0.0f, float lambdaEnd = 1.0f);

    void dump() const override;         /*!< \brief prints its name, then as hcLine									*/

private:

    float lambda_i = 0.0f;              /*!< \brief the first end's parameter on the line							*/
    float lambda_f = 1.0f;              /*!< \brief the second end's parameter										*/

    void makeMesh();                    /*!< \brief the two ends, uploaded											*/
};

/*!	\brief positions joined in order: a GL_LINE_STRIP
 *
 * 	One vertex a position, in one colour, drawn in it (unlit, untextured). Trajectories (hcDTrajectory) and field
 * 	lines (Magline3D, pfss.cpp) are made and remade with init(); without positions it is empty.
 */
class hcDLineStrip3D : public hcDFragment3D{
public:

    hcDLineStrip3D() = default;         /*!< \brief an empty strip, not on the GPU									*/

    /*!	\brief the strip, uploaded
     * 	\param	numPositions	the number of positions
     * 	\param	posData			the positions, in order
     * 	\param	color			its colour, RGBA8
     */
    hcDLineStrip3D(uint numPositions, const Vec3D *posData, uint color=char2RGBA8(200,20,230,255));

    /*!	\brief the strip made anew; without positions, empty
     * 	\param	numPositions	the number of positions
     * 	\param	posData			the positions, in order
     * 	\param	color			its colour, RGBA8
     */
    void init(uint numPositions, const Vec3D *posData, uint color=char2RGBA8(200,20,230,255));

    void dump() const override;         /*!< \brief prints its name and number of positions							*/
};

/*!	\brief positions drawn as GL_POINTS
 *
 * 	One vertex a position, yellow-green (200, 250, 10) — darker, (50, 70, 10), when built for PRESENTATION —
 * 	drawn in it (unlit, untextured).
 */
class hcDPointCloud3D : public hcDFragment3D{
public:

    hcDPointCloud3D() = default;        /*!< \brief an empty cloud, not on the GPU									*/

    /*!	\brief the cloud, uploaded; without positions, reported and empty
     * 	\param	numPositions	the number of positions
     * 	\param	posData			the positions
     */
    hcDPointCloud3D(uint numPositions, const Vec3D *posData);

    /*!	\brief the cloud made anew; without positions, reported and left as it was
     * 	\param	numPositions	the number of positions
     * 	\param	posData			the positions
     */
    void init(uint numPositions, const Vec3D *posData);

    void dump() const override;         /*!< \brief prints its name and number of points								*/
};

/*!	\brief a cuboid about the origin: hcDCube3D's table, scaled per axis
 *
 * 	\c TFfrag scales x by the width, y by the height, z by the depth. Drawn in its vertices' colours with
 * 	blending and without depth test — the table sets no colour, so they are 0, transparent black (BUGS.md).
 * 	The sizes are public; the constructor makes the mesh, assigning them does not.
 */
class hcDOrthotope3D : public hcDFragment3D{
public:

    float width     = 1.0f;             /*!< \brief its extent along x, as made									*/
    float height    = 1.0f;             /*!< \brief along y														*/
    float depth     = 1.0f;             /*!< \brief along z														*/

    /*!	\brief the cuboid, uploaded
     * 	\param	w	its width
     * 	\param	h	its height
     * 	\param	d	its depth
     */
    explicit hcDOrthotope3D(float w = 1.0f, float h = 1.0f, float d = 1.0f);

    /*!	\brief texture coordinates for a texture tiled at a size: the front face's corners run from 0 to
     * 		   width / texWidth and height / texHeight, on each face they bound; uploaded
     * 	\param	texWidth	the width one texture covers
     * 	\param	texHeight	the height one texture covers
     */
    void setTextureScale(float texWidth, float texHeight);

    void dump() const override;         /*!< \brief prints its name and sizes										*/

protected:

    void makeMesh();                    /*!< \brief the table, uploaded, and \c TFfrag from the sizes				*/
};

/*!	\brief a plane through the origin, drawn as a thin square across its normal
 *
 * 	A cuboid of the visible size by the visible size and 1e-4 thick, turned from z onto the normal (\c TFfrag).
 * 	The plane is the hcPlane3D base.
 */
class hcDPlane3D : public hcPlane3D, public hcDOrthotope3D{
public:

    /*!	\brief the plane and its square, uploaded
     * 	\param	planeNormal	its normal
     * 	\param	visSize		the square's side
     */
    explicit hcDPlane3D(const Vec3D &planeNormal = Vec3D(0.0, 0.0, 1.0), float visSize = 2.0f);

    /*!	\brief the plane made anew, as the constructor makes it
     * 	\param	planeNormal	its normal
     * 	\param	visSize		the square's side
     */
    void set(const Vec3D &planeNormal, float visSize);

    void dump() const override;         /*!< \brief prints its name, then as hcPlane3D								*/
};

/*!	\brief a 4D fragment projected into 3D, on the CPU
 *
 * 	Each vertex of \c original, transformed by its \c TFfrag, seen by \c camera and put through the camera's
 * 	perspective, divided by its fourth coordinate: the 3D position; the colour the original vertex's, the normal
 * 	its triangle's (the last one through it). The indices and the draw options are the original's. Scene 1 turns
 * 	the original (its \c TFfrag, or the whole fragment assigned from a hcDProjected5DObject) and calls update() each
 * 	frame.
 */
class hcDProjected4DObject : public hcDFragment3D{
public:

    hcDFragment4D original;             /*!< \brief the 4D fragment projected										*/
    hcCamera4D camera;                  /*!< \brief the 4D camera it is seen by									*/

    /*!	\brief the projection, uploaded; of an empty fragment, reported and empty
     * 	\param	frag	the 4D fragment, copied
     * 	\param	cam		the camera; by default identityCamera4D()
     */
    explicit hcDProjected4DObject(const hcDFragment4D &frag, const hcCamera4D &cam=identityCamera4D());

    /*!	\brief projects the original again: of the same sizes in place, its buffers rewritten; of other sizes made
     * 		   anew. An empty original, or an empty projection, is reported and nothing changes.
     */
    void update();

    /*!	\brief projects the original again into its own vertices, indices and float copy, uploading nothing; of
     * 		   other sizes, reported and nothing changes
     */
    void get3DprojArraysFrom4DFrag();

    void dump() const override;         /*!< \brief prints its name, the camera, then as hcDFragment3D				*/

private:

    void makeMesh();                    /*!< \brief the projection in new arrays, uploaded							*/

    /*!	\brief the original's vertices projected and its indices copied, into arrays of its sizes
     * 	\param	vertices	the projected vertices
     * 	\param	indices		the indices
     */
    void project(VecVertexData3D *vertices, uint *indices) const;
};


#endif
