#ifndef HCVECCONSTANTS_H
#define HCVECCONSTANTS_H

#include "engine/math/hcVec.h"

/*!	\file
 * 	\brief the vector constants: the cartesian axes and the origins
 *
 * 	Once part of engine/hcConstants.h; apart, so that the scalar constants need no vector type.
 */

inline const Vec3D origin3D{};	/*!< \brief the origin in 3D: the cameras' and the spheres' default position	*/
inline const Vec4D origin4D{};	/*!< \brief the origin in 4D													*/

/*!	\brief cartesian unit vector along x
 *
 * 	e3x, e3y and e3z are defined \c constinit in engine/math/hcVecConstants.cpp: initialised at compile
 * 	time, so another global's initialiser can use them whatever the link order. Not in engine/math/hcVec.cpp,
 * 	which nvcc compiles as C++17 when the build has CUDA.
 */
extern const Vec3D e3x;

extern const Vec3D e3y;	/*!< \brief cartesian unit vector along y, see e3x													*/
extern const Vec3D e3z;	/*!< \brief cartesian unit vector along z, see e3x													*/

#endif
