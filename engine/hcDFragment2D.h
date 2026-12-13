#ifndef HCDFRAGMENT2D_H
#define HCDFRAGMENT2D_H

#include "engine/math/hcRectangle.h"
#include "engine/math/hcHline.h"
#include "engine/hcDFragmentND.h"
#include "engine/hcVecVertexData.h"
#include "engine/math/hcCircle.h"
#include "engine/math/hcLine.h"
#include "engine/math/hcVec.h"

#include <vector>

/*!	\file
 * 	\brief the 2D fragments: a point, a line segment, a circle, a rectangle, a frame and a segment of a hyperbolic
 * 		   line, as meshes on the GPU
 *
 * 	Each shape derives from its geometry — Vec2D, hcLine, hcCircleFlat, hcRectangleFlat, hcHLineFlat — and from
 * 	hcDFragment2D, and its constructor makes the mesh from the geometry and uploads it: a GL context must be
 * 	current. The mesh is made once; changing the geometry afterwards does not remake it — assign a new shape
 * 	instead.
 *
 * 	hcScene2D draws a fragment through TextureShader.vs: <tt>(transformation * (x, y, 1)).xy</tt>, in normalized
 * 	device coordinates, -1 to 1 across the window, where the transformation is the object's times the
 * 	fragment's \c TFfrag. The point and the line segment put their geometry into their vertices; the circle, the
 * 	rectangle, the frame and the hyperbolic arc make a unit shape about the origin and put their size and place
 * 	into \c TFfrag. A circle or an arc is made of segments about two pixels long at the window height of the
 * 	moment (windowState()).
 */

/*!	\brief a fragment of a 2D object: 2D vertices (x, y, u, v, colour; hcVecVertexData.h)
 *
 * 	The base of the shapes below, which add their geometry and make their mesh; it adds only dump(). Its default
 * 	is an empty fragment, not on the GPU. The 2D shader reads position and texture coordinates, not the colour
 * 	slot. Copies and moves as hcDFragmentND: a copy on the GPU gets GL objects of its own.
 */
class hcDFragment2D : public hcDFragmentND<2, 5>{
public:

    virtual void dump() const;          /*!< \brief prints its name, then as hcDFragmentND::dump()					*/
};

/*!	\brief a point, drawn as a small cross: the diagonals of a square 0.02 wide about it
 *
 * 	Four vertices, two GL_LINES; lit, green. The point is the Vec2D base.
 */
class hcDPoint2D : public Vec2D, public hcDFragment2D{
public:

    /*!	\brief the point and its cross, uploaded
     * 	\param	point	where it is
     */
    explicit hcDPoint2D(const Vec2D &point = Vec2D(0.0, 0.0));

    void dump() const override;         /*!< \brief prints its name and the point								*/

private:

    void makeMesh();                    /*!< \brief the cross about the point, uploaded							*/
};

/*!	\brief a segment of a line: its points at two parameters, <tt>pos + lambda * dir</tt>
 *
 * 	Two vertices, one GL_LINES line, in light grey. The line is the hcLine base.
 */
class hcDLineSeg2D : public hcLine<2>, public hcDFragment2D{
public:

    /*!	\brief the segment of a line between two of its parameters, uploaded
     * 	\param	line		the line
     * 	\param	lambdaStart	the first end's parameter
     * 	\param	lambdaEnd	the second end's parameter
     */
    explicit hcDLineSeg2D(const hcLine<2> &line = hcLine<2>(), float lambdaStart = 0.0f, float lambdaEnd = 1.0f);

    void dump() const override;         /*!< \brief prints its name, the line's point and direction and the ends	*/

private:

    float lambda_i = 0.0f;              /*!< \brief the first end's parameter on the line							*/
    float lambda_f = 1.0f;              /*!< \brief the second end's parameter										*/

    void makeMesh();                    /*!< \brief the two ends, uploaded											*/
};

/*!	\brief a circle's outline
 *
 * 	The unit circle from the top, anticlockwise, in segments about two pixels long at the circle's size —
 * 	2 pi / asin(2 / (radius * windowHeight)) of them, 4 at least — as GL_LINES, closed, in light grey; \c TFfrag
 * 	scales it by the radius and moves it to the centre. Centre and radius are the hcCircleFlat base.
 */
class hcDCircle2D : public hcDFragment2D, public hcCircleFlat<2>{
public:

    /*!	\brief the circle and its outline, uploaded
     * 	\param	centre	its centre
     * 	\param	r		its radius
     */
    explicit hcDCircle2D(const Vec2D &centre = Vec2D(0.0, 0.0), float r = 1.0f);

    void dump() const override;         /*!< \brief prints its name, radius, centre and number of vertices		*/

private:

    void makeMesh();                    /*!< \brief the unit circle's outline, uploaded, and \c TFfrag			*/
};

/*!	\brief a filled rectangle about the origin
 *
 * 	The unit square about the origin as two GL_TRIANGLES, in light grey; \c TFfrag scales it to width by height.
 * 	The size is the hcRectangleFlat base.
 */
class hcDRectangle2D : public hcDFragment2D, public hcRectangleFlat{
public:

    /*!	\brief the rectangle, uploaded
     * 	\param	w	its width
     * 	\param	h	its height
     */
    explicit hcDRectangle2D(float w = 1.0f, float h = 1.0f);

    void dump() const override;         /*!< \brief prints its name and size										*/

private:

    void makeMesh();                    /*!< \brief the unit square, uploaded, and \c TFfrag						*/
};

/*!	\brief a mesh given as it is: 2D vertices and indices, lines or triangles, in one colour
 *
 * 	For what is computed elsewhere and drawn as it comes - the maze chase's layers (hcMazeChase::draw()), already in
 * 	normalized device coordinates. Neither depth-tested nor culled: drawn in order, over what was drawn before, both
 * 	faces. The colour is the draw options' - the object that takes the fragment over makes its texture of it.
 */
class hcDMesh2D : public hcDFragment2D{
public:

    /*!	\brief the mesh, uploaded
     * 	\param	xy			the vertices, x and y after each other
     * 	\param	indices		pairs for GL_LINES, triples for GL_TRIANGLES; each less than the vertices' number
     * 	\param	mode		GL_LINES or GL_TRIANGLES
     * 	\param	color		RGBA8 (char2RGBA8)
     */
    hcDMesh2D(const std::vector<float> &xy, const std::vector<uint> &indices, GLuint mode, uint color);

    void dump() const override;         /*!< \brief prints its name and the numbers of vertices and indices			*/
};

/*!	\brief a rectangle's outline as a band about its edges
 *
 * 	Four quads (eight GL_TRIANGLES), each \c borderWidth across one edge of the unit square about the origin, in
 * 	light grey; \c TFfrag scales them to width by height — the border with them, so it is borderWidth * width
 * 	wide at the left and right edges and borderWidth * height at the top and bottom. The size is the
 * 	hcRectangleFlat base.
 */
class hcDFrame2D : public hcDFragment2D, public hcRectangleFlat{
public:

    /*!	\brief the frame, uploaded
     * 	\param	w		its width
     * 	\param	h		its height
     * 	\param	border	the band's width, as a fraction of the size
     */
    explicit hcDFrame2D(float w = 1.0f, float h = 1.0f, float border = 0.01f);

    void dump() const override;         /*!< \brief prints its name and size										*/

private:

    float borderWidth = 0.01f;          /*!< \brief the band's width, as a fraction of the size					*/

    void makeMesh();                    /*!< \brief the four quads, uploaded, and \c TFfrag						*/
};

/*!	\brief the part between two points of the hyperbolic line through them, in the Poincaré disc
 *
 * 	The geodesic is the hcHLineFlat base: an arc of a circle orthogonal to the unit circle, or a diameter when the
 * 	points are in line with the origin (\c radius 0).
 * 	- **An arc** is drawn as the unit circle's arc between the ends' angles about the centre, the shorter way,
 * 	  in segments about two pixels long at its size, as GL_LINES; \c TFfrag scales it by the radius — every
 * 	  entry, the homogeneous one too — and moves it to the centre.
 * 	- **A diameter** is drawn as the segment between the two points, \c TFfrag the identity.
 * 	- Points outside the disc, or both at its centre, determine no line: a segment of length zero at the disc's
 * 	  centre, drawn as nothing.
 * 	In light grey.
 */
class hcDHypLineSeg2D : public hcHLineFlat, public hcDFragment2D{
public:

    /*!	\brief the geodesic through two points of the disc and the part between them, uploaded
     * 	\param	a	one end
     * 	\param	b	the other
     */
    explicit hcDHypLineSeg2D(const Vec2D &a = Vec2D(0.5, 0.0), const Vec2D &b = Vec2D(0.0, 0.5));

    void dump() const override;         /*!< \brief prints its name, its vertices and the geodesic				*/

private:

    float lambda_i = 0.0f;              /*!< \brief the first end: its angle about the arc's centre, radians, or its
                                         *          parameter t on a diameter <tt>pos + t pos</tt>				*/
    float lambda_f = 0.0f;              /*!< \brief the second end, likewise										*/

    /*!	\brief the geodesic through the two points, the ends on it, the mesh uploaded and \c TFfrag
     * 	\param	a	one end
     * 	\param	b	the other
     */
    void makeMesh(const Vec2D &a, const Vec2D &b);

    /*!	\brief the vertices and indices of the arc or the segment, from \c new[], for createFragmentByArrayTF()
     * 	\param	vboArrayIn	receives the vertices
     * 	\param	iboArrayIn	receives the indices
     * 	\param	vertexCount	receives their number: 2 for a segment, detNumberOfSegments() for an arc
     * 	\param	indexCount	receives theirs: 2, or 2 * vertexCount - 1
     */
    void getHypLine2DArrays(VecVertexData2D **vboArrayIn,
                uint **iboArrayIn, uint &vertexCount, uint &indexCount);

    void orderLambda();                 /*!< \brief swaps the ends if needed so that the arc from \c lambda_i to
                                         *          \c lambda_f anticlockwise is the shorter one				*/

    /*!	\brief the number of vertices of the arc: one per segment about two pixels long, plus one
     * 	\return	1 at least
     */
    [[nodiscard]] uint detNumberOfSegments() const;
};

#endif // HCDFRAGMENT2D_H
