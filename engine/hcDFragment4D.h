#ifndef HCDFRAGMENT4D_H
#define HCDFRAGMENT4D_H

#include "engine/hcDFragmentND.h"
#include "engine/math/hcMatrix.h"

/*!	\file
 * 	\brief 4D fragments, projected into 3D ones to be drawn, and the tesseract
 */

/*!	\brief a fragment of four-dimensional vertices (x, y, z, w, u, v, colour; hcVecVertexData.h)
 *
 * 	Not drawn as such: hcDProjected4DObject keeps one and projects its vertices, transformed by \c TFfrag (the
 * 	base's, the identity by default), through a hcCamera4D into a 3D fragment — on the CPU; a 4D fragment makes no
 * 	GL objects. Copies and moves as hcDFragmentND; the default is an empty fragment.
 */
class hcDFragment4D : public hcDFragmentND<4, 7>{
public:

    void dump() const;                  /*!< \brief prints its name, then as hcDFragmentND::dump()					*/
};

/*!	\brief the tesseract: the unit hypercube about the origin, scaled to a side length
 *
 * 	The 16 corners and 144 indices of createSimpleNCube_new() (hcDObjectND.h), each corner its own colour, mostly
 * 	transparent (alpha 30); drawn from both sides, without depth test, by the vertex colours (no texture). \c TFfrag
 * 	scales it by the side length — every entry, the homogeneous one too. Scene 1 turns it by setting \c TFfrag each
 * 	frame.
 */
class CubeSimple4D : public hcDFragment4D{
public:

    /*!	\brief the tesseract, its transformation scaled to the side
     * 	\param	length	the side length
     */
    explicit CubeSimple4D(hcFloat length = 1.0);

    void dump() const;                  /*!< \brief prints its side, then as hcDFragment4D::dump()					*/

private:

    float sideLength = 1.0f;            /*!< \brief the side length the transformation was scaled to				*/

    void makeMesh();                    /*!< \brief the hypercube's vertices, colours and indices, and \c TFfrag	*/
};

#endif // HCDFRAGMENT4D_H
