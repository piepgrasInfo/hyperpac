#ifndef HCDFRAGMENT5D_H
#define HCDFRAGMENT5D_H

#include "engine/hcDFragmentND.h"
#include "engine/hcDFragment4D.h"
#include "engine/hcProjection.h"

/*!	\file
 * 	\brief 5D fragments, projected into 4D ones — which hcDProjected4DObject projects into 3D in turn — and the
 * 		   penteract, the five-dimensional hypercube
 */

/*!	\brief turns 5D space in two planes at once, fixing one axis — the rotation axis of 5D, where every rotation
 * 		   fixes one: the other four axes, in order, pair into the two planes, each turned by the angle
 * 	\param	tf		a homogeneous transformation of 5D space; the rotations are premultiplied (rotatePlane)
 * 	\param	axis	the axis fixed, 0–4 (x, y, z, w, q); another is reported and nothing changes
 * 	\param	angle	in radians, for both planes
 *
 * 	Fixing x turns y towards z and w towards q; fixing w turns x towards y and z towards q. Scene 1's penteract
 * 	turns so, like the tesseract in two planes at once, the fixed axis the next every 10 seconds.
 */
void rotateFixingAxis(MatrixNxN<6, hcFloat> &tf, uint axis, hcFloat angle);

/*!	\brief a fragment of five-dimensional vertices (x, y, z, w, q, u, v, colour; hcVecVertexData.h)
 *
 * 	Not drawn as such: hcDProjected5DObject keeps one and projects its vertices, transformed by \c TFfrag (the
 * 	identity by default), through a hcPerspectiveProjection5D into a 4D fragment — on the CPU; a 5D fragment makes
 * 	no GL objects. Copies and moves as hcDFragmentND; the default is an empty fragment.
 */
class hcDFragment5D : public hcDFragmentND<5, 8>{
public:

    void dump() const;                  /*!< \brief prints its name, then as hcDFragmentND::dump()					*/
};

/*!	\brief the penteract: the unit five-dimensional hypercube about the origin, scaled to a side length
 *
 * 	The 32 corners and 480 indices of createSimpleNCube_new() (hcDObjectND.h): from each corner with an even number
 * 	of 1 bits in its number, a triangle to each pair of its neighbours. Each corner's colour tells where it is: red,
 * 	green and blue for the first three coordinates' upper end, darkened by a third for each of the fourth's and the
 * 	fifth's; mostly transparent (alpha 30), drawn from both sides, without depth test, by the vertex colours — as
 * 	CubeSimple4D, the tesseract. \c TFfrag scales it by the side length — every entry, the homogeneous one too.
 * 	Scene 1 turns it by setting \c TFfrag each frame.
 */
class CubeSimple5D : public hcDFragment5D{
public:

    /*!	\brief the penteract, its transformation scaled to the side
     * 	\param	length	the side length
     */
    explicit CubeSimple5D(hcFloat length = 1.0);

    void dump() const;                  /*!< \brief prints its side, then as hcDFragment5D::dump()					*/

private:

    float sideLength = 1.0f;            /*!< \brief the side length the transformation was scaled to				*/

    void makeMesh();                    /*!< \brief the hypercube's vertices, colours and indices, and \c TFfrag	*/
};

/*!	\brief a 5D fragment's projection into 4D: a 4D fragment whose vertices are the original's, transformed by its
 * 		   \c TFfrag and projected along the fifth axis
 *
 * 	Vertex by vertex: (x, y, z, w, q, 1) times \c original.TFfrag, times \c projection, divided by the product's
 * 	fifth entry — the depth, as hcDProjected4DObject divides by the fourth — gives the 4D position; the texture
 * 	coordinates and the colour are the original's, the indices and draw options too. The result is a 4D fragment
 * 	like any: hcDProjected4DObject projects it into 3D. Change \c original (its \c TFfrag, say) and update(). A
 * 	value type as its base: copies and moves carry the original and the projection along.
 */
class hcDProjected5DObject : public hcDFragment4D{
public:

    hcDFragment5D original;                 /*!< \brief the 5D fragment projected									*/
    hcPerspectiveProjection5D projection;   /*!< \brief the projection along the fifth axis						*/

    /*!	\brief the projection of a 5D fragment, made at once
     * 	\param	frag	the 5D fragment, taken: pass a copy, or move one in
     * 	\param	proj	the projection
     */
    hcDProjected5DObject(hcDFragment5D frag, const hcPerspectiveProjection5D &proj);

    /*!	\brief projects the original again: in place while it has as many vertices and indices as before, anew
     * 		   otherwise
     */
    void update();

    void dump() const;                  /*!< \brief prints its name, the projection, then as hcDFragment4D::dump()	*/

private:

    /*!	\brief the 4D vertex a 5D one projects to
     * 	\param	vertex	the original's vertex
     * 	\return	its projection
     */
    [[nodiscard]] VecVertexData4D project(const VecVertexData5D &vertex) const;

    void makeMesh();                    /*!< \brief the projected vertices, the original's indices, as a 4D fragment	*/
};

#endif // HCDFRAGMENT5D_H
