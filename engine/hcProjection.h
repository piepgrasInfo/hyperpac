#ifndef HCPROJECTION_H
#define HCPROJECTION_H

#include "engine/math/hcMatrix.h"
#include "engine/math/hcVec.h"

#include <cstdio>

/*!	\file
 * 	\brief the projection matrices the cameras render through: perspective frusta in 3D, 4D and 5D, the
 * 		   orthographic box, and a sphere's stereographic projection
 *
 * 	The matrices act on column vectors in homogeneous coordinates and are stored row by row
 * 	(engine/math/hcMatrix.h): entry (i, j) is content[i * (dim + 1) + j]. The 3D ones are OpenGL's
 * 	(glFrustum, glOrtho): the camera looks along -z, and the view volume maps onto the cube -1 … 1.
 */

/*!	\brief declared, never defined: parked, as decided — its definition, commented out in the source, uses a
 * 		   projMat that exists nowhere. hcProjectionStereo is the working stereographic projection.
 * 	\param	tangent			the tangent point's (theta, phi)
 * 	\param	sphereCenter	the sphere's centre
 * 	\param	pos				the point to project
 * 	\param	sphereRadius	the sphere's radius
 */
void stereoProj(const Vec2D &tangent, const Vec3D &sphereCenter, const Vec3D &pos, double sphereRadius);

//------------------------------------------------------------------------------------------------------------
//------------------------------------------------------------------------------------------------------------
//------------------------------------------------------------------------------------------------------------
//
//                          hcProjection
//
//------------------------------------------------------------------------------------------------------------
//------------------------------------------------------------------------------------------------------------
//------------------------------------------------------------------------------------------------------------

/*!	\brief a projection of dim-dimensional space: a (dim + 1)² matrix in homogeneous coordinates, and the
 * 		   planes that bound its view volume
 *
 * 	\c planes is the state the derived classes build their matrix from, in this order: left, right, bottom,
 * 	top, near, far, in 4D ana and kata, in 5D those and qNear, qFar. A value type of floats; a copy is exact. Not
 * 	thread-safe.
 *
 * 	\tparam	dim	the dimension projected from: 3, 4 or 5
 */
template<uint dim>
class hcProjection : public MatrixNxN<dim+1, float>{
public:

    Vec<2*dim, float> planes;		/*!< \brief the view volume's bounding planes, in the order above; zero by default	*/

    void dump() const;				/*!< \brief prints the matrix and the planes to stdout	*/
};


template<uint dim>
void hcProjection<dim>::dump() const{

    printf("Dumping hcProjection:\n");
    MatrixNxN<dim+1, float>::dump();
    planes.dump();
}


//------------------------------------------------------------------------------------------------------------
//------------------------------------------------------------------------------------------------------------
//------------------------------------------------------------------------------------------------------------
//
//                          hcProjectionStereo
//
//------------------------------------------------------------------------------------------------------------
//------------------------------------------------------------------------------------------------------------
//------------------------------------------------------------------------------------------------------------

/*!	\brief a sphere's stereographic projection: a point on the sphere seen from the tangent point's antipode,
 * 		   onto the plane touching the sphere there
 *
 * 	The image is two coordinates in the tangent plane, along two perpendicular unit directions in it: the
 * 	tangent point lands at (0, 0), a point at angle theta from it at radius 2 · radius · tan(theta / 2). The
 * 	spherical Delaunay triangulation (src/delaunayTriangulationSpherical.h) triangulates in this plane. A
 * 	value type; not thread-safe.
 */
class hcProjectionStereo : public MatrixNxN<4, float>{
public:

    Vec3D tangentPoint;					/*!< \brief where the plane touches the sphere, cartesian					*/
    Vec3D sphereCenter;					/*!< \brief the sphere's centre												*/
    double sphereRadius = 0.0;			/*!< \brief the sphere's radius												*/

    hcProjectionStereo() = default;		/*!< \brief a zero matrix: init() it before projecting (project() would divide by zero)	*/

    /*!	\brief the projection for a sphere, as init()
     * 	\param	tangent	the tangent point's polar and azimuthal angle (theta, phi), in radians
     * 	\param	centre	the sphere's centre
     * 	\param	radius	the sphere's radius
     */
    hcProjectionStereo(	const Vec2D &tangent,
    					const Vec3D &centre,
    					double radius);

    /*!	\brief sets the projection up for a sphere and a tangent point on it
     * 	\param	tangent	the tangent point's polar and azimuthal angle (theta, phi), in radians
     * 	\param	centre	the sphere's centre
     * 	\param	radius	the sphere's radius
     */
    void init(const Vec2D &tangent, const Vec3D &centre, double radius);

    /*!	\brief projects a point
     * 	\param	in		the point, on the sphere (elsewhere: its projection from the antipode all the same)
     * 	\param	out		receives its coordinates in the tangent plane
     */
    void project(const Vec3D &in, Vec2D &out) const;
};

//------------------------------------------------------------------------------------------------------------
//------------------------------------------------------------------------------------------------------------
//------------------------------------------------------------------------------------------------------------
//
//                          hcOrthographicProjection3D
//
//------------------------------------------------------------------------------------------------------------
//------------------------------------------------------------------------------------------------------------
//------------------------------------------------------------------------------------------------------------

/*!	\brief an orthographic projection, OpenGL's glOrtho: the box left … right, bottom … top, -near … -far onto
 * 		   the cube -1 … 1
 *
 * 	The named members mirror \c planes; update() rebuilds both the matrix and them from \c planes. No
 * 	caller yet.
 */
class hcOrthographicProjection3D : public hcProjection<3>{
public:

    float left  = 0;					/*!< \brief planes[0]: the left edge	*/
    float right = 0;					/*!< \brief planes[1]: the right edge	*/
    float bottom = 0;					/*!< \brief planes[2]: the bottom edge	*/
    float top   = 0;					/*!< \brief planes[3]: the top edge	*/
    float near  = 0;					/*!< \brief planes[4]: the near plane's distance	*/
    float far   = 0;					/*!< \brief planes[5]: the far plane's distance	*/

    hcOrthographicProjection3D() = delete;	/*!< \brief a box needs its planes	*/

    /*!	\brief the projection of a box
     * 	\param	nearPlane	the near plane's distance in front of the camera
     * 	\param	farPlane	the far plane's distance
     * 	\param	leftPlane	the box's left side
     * 	\param	rightPlane	its right side
     * 	\param	bottomPlane	its bottom
     * 	\param	topPlane	its top
     */
    hcOrthographicProjection3D(	float nearPlane, float farPlane,
    							float leftPlane, float rightPlane,
    							float bottomPlane, float topPlane);

    void update();						/*!< \brief rebuilds the matrix and the named members from \c planes	*/

};

//------------------------------------------------------------------------------------------------------------
//------------------------------------------------------------------------------------------------------------
//------------------------------------------------------------------------------------------------------------
//
//                          hcPerspectiveProjection3D
//
//------------------------------------------------------------------------------------------------------------
//------------------------------------------------------------------------------------------------------------
//------------------------------------------------------------------------------------------------------------

/*!	\brief a perspective projection, OpenGL's glFrustum: the camera looks along -z; left … right and bottom …
 * 		   top bound the view on the near plane
 *
 * 	The named members mirror \c planes and \c fov is the horizontal field of view, 2 atan((right - left) /
 * 	(2 near)); update() rebuilds all of them and the matrix from \c planes. Every camera (engine/hcCamera.h)
 * 	and application holds one. A value type; not thread-safe.
 */
class hcPerspectiveProjection3D : public hcProjection<3>{
public:

    float near  = 0;					/*!< \brief planes[4]: the near plane's distance	*/
    float far   = 0;					/*!< \brief planes[5]: the far plane's distance	*/
    float left  = 0;					/*!< \brief planes[0]: the left edge on the near plane	*/
    float right = 0;					/*!< \brief planes[1]: the right edge on the near plane	*/
    float top   = 0;					/*!< \brief planes[3]: the top edge on the near plane	*/
    float bottom = 0;					/*!< \brief planes[2]: the bottom edge on the near plane	*/
    float fov   = 0;					/*!< \brief the horizontal field of view, in radians			*/

    /*!	\brief the engine's default view: near 0.1, far 100000, 0.2 high and the window's aspectRatio (windowState())
     * 		   times as wide — 4/3 when the aspect ratio is not set yet (reported)
     */
    hcPerspectiveProjection3D();

    /*!	\brief the projection of a frustum
     * 	\param	nearPlane	the near plane's distance in front of the camera
     * 	\param	farPlane	the far plane's distance
     * 	\param	leftPlane	the view's left edge on the near plane
     * 	\param	rightPlane	its right edge
     * 	\param	bottomPlane	its bottom edge
     * 	\param	topPlane	its top edge
     */
    hcPerspectiveProjection3D(	float nearPlane, float farPlane,
    							float leftPlane, float rightPlane,
    							float bottomPlane, float topPlane);

    void update();						/*!< \brief rebuilds the matrix, the named members and \c fov from \c planes	*/

    /*!	\brief sets the horizontal field of view, scaling the view about its centre: its shape stays
     * 	\param	angle	the new field of view in radians, kept within 5° … 160°
     */
    void changeFOV(float angle);

    void dump() const;					/*!< \brief prints the planes, the matrix and \c planes to stdout	*/
};

//------------------------------------------------------------------------------------------------------------
//------------------------------------------------------------------------------------------------------------
//------------------------------------------------------------------------------------------------------------
//
//                          hcPerspectiveProjection4D
//
//------------------------------------------------------------------------------------------------------------
//------------------------------------------------------------------------------------------------------------
//------------------------------------------------------------------------------------------------------------

/*!	\brief a perspective projection of 4D space onto 3D: the frustum's depth is the fourth axis, from ana to
 * 		   kata; x, y and z are bounded like a 3D frustum's x and y (z by near … far)
 *
 * 	The 5×5 analogue of glFrustum, the fourth coordinate playing -z's part. The named members mirror
 * 	\c planes and \c fov is 2 atan((right - left) / (2 ana)); update() rebuilds them and the matrix. The 4D
 * 	camera (engine/hcCamera.h) holds one; identityCamera4D() (engine/hcCamera.h) loads the identity into
 * 	one. A value type; not thread-safe.
 */
class hcPerspectiveProjection4D : public hcProjection<4>{
public:

    float near  = 0;					/*!< \brief planes[4]: the z range's lower end	*/
    float far   = 0;					/*!< \brief planes[5]: the z range's upper end	*/
    float left  = 0;					/*!< \brief planes[0]: the x range's lower end	*/
    float right = 0;					/*!< \brief planes[1]: the x range's upper end	*/
    float top   = 0;					/*!< \brief planes[3]: the y range's upper end	*/
    float bottom = 0;					/*!< \brief planes[2]: the y range's lower end	*/
    float ana   = 0;					/*!< \brief planes[6]: the depth range's near end, along the fourth axis	*/
    float kata  = 0;					/*!< \brief planes[7]: its far end	*/
    float fov = 0;						/*!< \brief the field of view in x, in radians					*/

    /*!	\brief the engine's default: x within ±0.1 · aspectRatio (4/3 when unset, reported), y within ±0.1,
     * 		   z from 0.1 to 11000, the fourth axis from -0.1 to 0.1
     * 	\todo	ana is negative here, the author asked "really like this?" — a frustum's depth range usually
     * 			starts in front of the eye
     */
    hcPerspectiveProjection4D();

    /*!	\brief the projection of a 4D frustum
     * 	\param	nearPlane	the z range's lower end
     * 	\param	farPlane	its upper end
     * 	\param	leftPlane	the x range's lower end
     * 	\param	rightPlane	its upper end
     * 	\param	bottomPlane	the y range's lower end
     * 	\param	topPlane	its upper end
     * 	\param	anaPlane	the depth range's near end, along the fourth axis
     * 	\param	kataPlane	its far end
     * 	\param	msg			ignored — kept, as decided
     */
    hcPerspectiveProjection4D(	float nearPlane, float farPlane,
    							float leftPlane, float rightPlane,
    							float bottomPlane, float topPlane,
    							float anaPlane, float kataPlane, const char *msg="default");

    void update();						/*!< \brief rebuilds the matrix, the named members and \c fov from \c planes	*/

    /*!	\brief sets the field of view, widening the x, y and z ranges alike by the change in width at ana
     * 	\param	angle	the new field of view in radians, kept within 5° … 160°
     */
    void changeFOV(float angle);

    void dump() const;					/*!< \brief prints the planes, the matrix and \c planes to stdout	*/
};

//------------------------------------------------------------------------------------------------------------
//------------------------------------------------------------------------------------------------------------
//------------------------------------------------------------------------------------------------------------
//
//                          hcPerspectiveProjection5D
//
//------------------------------------------------------------------------------------------------------------
//------------------------------------------------------------------------------------------------------------
//------------------------------------------------------------------------------------------------------------

/*!	\brief a perspective projection of 5D space onto 4D: the frustum's depth is the fifth axis, q, from qNear to
 * 		   qFar; x, y, z and w are bounded like a 4D frustum's x, y and z
 *
 * 	The 6×6 analogue of hcPerspectiveProjection4D, one axis up: rows 0–3 scale x, y, z, w by 2 qNear / (their
 * 	range) and shift them by their range's centre times q, row 4 maps the depth range, row 5 is -q.
 * 	hcDProjected5DObject divides the product by its fifth entry, as hcDProjected4DObject divides by the fourth:
 * 	a perspective along q. \c fov is 2 atan((right - left) / (2 qNear)). No default: a frustum needs its planes. A
 * 	value type; not thread-safe.
 */
class hcPerspectiveProjection5D : public hcProjection<5>{
public:

    float left  = 0;					/*!< \brief planes[0]: the x range's lower end	*/
    float right = 0;					/*!< \brief planes[1]: the x range's upper end	*/
    float bottom = 0;					/*!< \brief planes[2]: the y range's lower end	*/
    float top   = 0;					/*!< \brief planes[3]: the y range's upper end	*/
    float near  = 0;					/*!< \brief planes[4]: the z range's lower end	*/
    float far   = 0;					/*!< \brief planes[5]: the z range's upper end	*/
    float ana   = 0;					/*!< \brief planes[6]: the w range's lower end	*/
    float kata  = 0;					/*!< \brief planes[7]: the w range's upper end	*/
    float qNear = 0;					/*!< \brief planes[8]: the depth range's near end, along the fifth axis	*/
    float qFar  = 0;					/*!< \brief planes[9]: its far end	*/
    float fov   = 0;					/*!< \brief the field of view in x, in radians					*/

    /*!	\brief the projection of a 5D frustum, the parameters in hcPerspectiveProjection4D's order, one range more
     * 	\param	nearPlane	the z range's lower end
     * 	\param	farPlane	its upper end
     * 	\param	leftPlane	the x range's lower end
     * 	\param	rightPlane	its upper end
     * 	\param	bottomPlane	the y range's lower end
     * 	\param	topPlane	its upper end
     * 	\param	anaPlane	the w range's lower end
     * 	\param	kataPlane	its upper end
     * 	\param	qNearPlane	the depth range's near end, along the fifth axis
     * 	\param	qFarPlane	its far end
     */
    hcPerspectiveProjection5D(	float nearPlane, float farPlane,
    							float leftPlane, float rightPlane,
    							float bottomPlane, float topPlane,
    							float anaPlane, float kataPlane,
    							float qNearPlane, float qFarPlane);

    void update();						/*!< \brief rebuilds the matrix, the named members and \c fov from \c planes	*/
    void dump() const;					/*!< \brief prints the planes and the matrix to stdout	*/
};

#endif // HCPROJECTION_H
