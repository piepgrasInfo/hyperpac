#ifndef HCMATH_H
#define HCMATH_H

#include <cmath>

#include "engine/hcConstants.h"

/*!	\file
 * 	\brief small scalar maths the rest of the project shares
 *
 * 	Header-only: each function here is one expression, and inlining them keeps this a leaf that
 * 	costs nothing to include. It used to live in \c engine/hcTools.h, which the solar-physics split
 * 	emptied of everything that needed \c Vec3D or \c hcDate.
 */

/*!	\brief maps an angle into [0, 2*PI) with a cyclic boundary
 * 	\param	phi	the angle (rad), of any magnitude or sign
 * 	\return the equivalent angle in [0, 2*PI)
 */
[[nodiscard]] inline hcFloat cyclicPhi(hcFloat phi)
{
	const hcFloat wrapped = phi	+ (phi<0 ? (fabs(trunc(phi/(2*PI)))+1)*2*PI : (phi>=2*PI ?  -trunc(phi/(2*PI))*2*PI : 0.0));
	return wrapped < 2*PI ? wrapped : 0.0;		// -2 pi, -4 pi, or too small to move 2 pi: the circle's start (HM1)
}

#endif // HCMATH_H
