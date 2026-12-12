#ifndef hcDObject2D_T_T_H
#define hcDObject2D_T_T_H

#include "engine/hcDObjectND.h"
#include "engine/hcDFragment2D.h"
#include "engine/math/hcMatrix.h"

/*!	\file
 * 	\brief the drawable 2D object: hcDObjectND for the 2D fragments of hcDFragment2D.h
 */

/*!	\brief a drawable 2D object: 2D fragments, the textures that colour them, a 3 x 3 model transformation
 *
 * 	Everything is hcDObjectND<2, 5>'s — ownership (its fragments must come from \c new), the one-texel texture made
 * 	from a fragment's colour, copies with fragments and GL objects of their own, no moves (a move is a copy). It
 * 	adds no data: hcScene2D hands out its base elements as hcDObject2D. Scene 0 (\c test2Dapp) keeps its
 * 	objects as members and fills them with init(fragment); the overlays make one per rectangle or frame.
 */
class hcDObject2D : public hcDObjectND<2, 5>{
public:

    using hcDObjectND<2, 5>::hcDObjectND;

    void dump() const override;         /*!< \brief prints its name, then as hcDObjectND::dump()					*/
};
#endif // hcDObject2D_T_T_H
