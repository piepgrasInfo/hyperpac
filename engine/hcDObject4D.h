#ifndef HCDOBJECT4D_T_H
#define HCDOBJECT4D_T_H

#include "engine/hcDObjectND.h"
#include "engine/hcDFragment4D.h"

/*!	\file
 * 	\brief the drawable 4D object: hcDObjectND for the 4D fragments of hcDFragment4D.h
 */

/*!	\brief a 4D object: 4D fragments, the textures that colour them, a 5 x 5 model transformation
 *
 * 	Everything is hcDObjectND<4, 7>'s — ownership (its fragments must come from \c new), the one-texel texture made
 * 	from a fragment's colour (a GL context must be current), copies with fragments of their own, no moves (a move
 * 	is a copy). It adds no data. Parked: nothing uses it — scene 1 draws its tesseracts and
 * 	penteracts as 3D projections (hcDProjected4DObject) in hcDObject3D (refactor/NOTES.md).
 */
class hcDObject4D : public hcDObjectND<4, 7>{
public:

  using hcDObjectND<4, 7>::hcDObjectND;

  void dump() const override;           /*!< \brief prints its name, then as hcDObjectND::dump()					*/
};

#endif // HCDOBJECT4D_T_H
