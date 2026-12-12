#ifndef HCQUATERNION_H
#define HCQUATERNION_H

/*!	\file
 * 	\brief rotations as quaternions: interpolation between two, and the rotation matrix
 */

#include "engine/hcHostDevice.h"
#include "engine/math/hcVec.h"

#ifdef GUI
#include "bullet/btBulletDynamicsCommon.h"
#endif

class Matrix4x4;

/*!	\brief a rotation as a quaternion (x, y, z, w): the vector part first, the scalar part w last
 *
 * 	The component order is Bullet's, so the physics engine's orientations copy across unchanged (Assimp
 * 	stores w first; the skeleton reads its rotation keys by name). A Vec4D with a rotation's operations:
 * 	the components are \c q[0] to \c q[3], and the Vec4D arithmetic applies. A value type: rule of zero, trivially copyable, the size
 * 	of a Vec4D; the members are device-callable except the conversion from Bullet.
 *
 * 	A rotation is a **unit** quaternion, but nothing here keeps one unit: the constructors store what they
 * 	are given (except the one from Bullet), and the arithmetic operators do what they say. interpolate()
 * 	and toMatrix() expect unit quaternions; normalize() makes one.
 */
class hcQuaternion : public Vec4D{
public:

    /*!	\brief the identity (0, 0, 0, 1): no rotation	*/
    HC_HOST_DEVICE hcQuaternion();

#ifdef GUI
    /*!	\brief converts a Bullet quaternion, normalised
     * 	\param	other	the quaternion, in the same component order
     */
    explicit hcQuaternion(const btQuaternion &other);
#endif

    /*!	\brief a quaternion from its components, stored as given
     * 	\param	x	the first component of the vector part
     * 	\param	y	the second
     * 	\param	z	the third
     * 	\param	w	the scalar part
     */
    HC_HOST_DEVICE hcQuaternion(hcFloat x, hcFloat y, hcFloat z, hcFloat w);

    /*!	\brief sets this quaternion to another; the same as assignment
     * 	\param	other	the quaternion to copy
     */
    HC_HOST_DEVICE void set(const hcQuaternion &other);

    /*!	\brief sets this quaternion to the spherical linear interpolation (slerp) between two rotations
     * 	\param	start	the rotation at \p factor 0, a unit quaternion
     * 	\param	end		the rotation at \p factor 1, a unit quaternion
     * 	\param	factor	how far from \p start towards \p end; 0 to 1 interpolates, outside extrapolates
     *
     * 	Along the shorter of the two arcs: \p end and its negation are the same rotation, and the one on
     * 	\p start's side is taken. Ends whose dot product exceeds 1 - 1E-4 in magnitude are interpolated linearly, and that
     * 	result is not normalised.
     */
    HC_HOST_DEVICE void interpolate(const hcQuaternion &start, const hcQuaternion &end, hcFloat factor);

    /*!	\brief writes the rotation into a matrix
     * 	\param	matrix	set to the identity, then its upper left 3x3 block to this rotation, row-major
     * 	Written in the form that holds for a unit quaternion only; any other scales the matrix by its norm
     * 	squared.
     */
    HC_HOST_DEVICE void toMatrix(Matrix4x4 &matrix) const;
};

/*!	\brief the componentwise sum
 * 	\param	lhs	the first quaternion
 * 	\param	rhs	the second
 * 	\return	lhs + rhs, as a quaternion
 */
[[nodiscard]] HC_HOST_DEVICE hcQuaternion operator+(hcQuaternion lhs, const hcQuaternion &rhs);

/*!	\brief the componentwise difference
 * 	\param	lhs	the quaternion to subtract from
 * 	\param	rhs	the quaternion to subtract
 * 	\return	lhs - rhs, as a quaternion
 */
[[nodiscard]] HC_HOST_DEVICE hcQuaternion operator-(hcQuaternion lhs, const hcQuaternion &rhs);

/*!	\brief every component multiplied by a factor
 * 	\param	lhs		the quaternion
 * 	\param	scale	the factor
 * 	\return	the scaled quaternion
 */
[[nodiscard]] HC_HOST_DEVICE hcQuaternion operator*(hcQuaternion lhs, hcFloat scale);

/*!	\brief every component multiplied by a factor
 * 	\param	scale	the factor
 * 	\param	lhs		the quaternion
 * 	\return	the scaled quaternion
 */
[[nodiscard]] HC_HOST_DEVICE hcQuaternion operator*(hcFloat scale, hcQuaternion lhs);

/*!	\brief every component divided by a divisor
 * 	\param	lhs		the quaternion
 * 	\param	scale	the divisor
 * 	\return	the scaled quaternion
 */
[[nodiscard]] HC_HOST_DEVICE hcQuaternion operator/(hcQuaternion lhs, hcFloat scale);

/*!	\brief the dot product of two quaternions — **not** the Hamilton product
 * 	\param	lhs	the first quaternion
 * 	\param	rhs	the second
 * 	\return	the sum of the componentwise products; for two unit rotations, plus or minus the cosine of
 * 			half the angle between them
 * 	What operator* of two vectors means throughout the project (see Vec::sp()); composing rotations is
 * 	not offered.
 */
[[nodiscard]] HC_HOST_DEVICE hcFloat operator*(const hcQuaternion &lhs, const hcQuaternion &rhs);

#endif
