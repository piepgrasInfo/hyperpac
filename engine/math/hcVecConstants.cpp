#include "engine/math/hcVecConstants.h"

/*!	\file
 * 	\brief definitions of the cartesian unit vectors declared in engine/math/hcVecConstants.h
 *
 * 	The origins there are \c inline and need no definition here.
 */

// constinit: Vec3D's constructors are constexpr, so the axes are initialised at compile time and
// no other global's initialiser can observe them unset, whatever the link order
constinit const Vec3D e3x{1.0, 0.0, 0.0};
constinit const Vec3D e3y{0.0, 1.0, 0.0};
constinit const Vec3D e3z{0.0, 0.0, 1.0};
