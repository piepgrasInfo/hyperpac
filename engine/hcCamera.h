#ifndef HCCAMERA_H
#define HCCAMERA_H

#include "engine/math/hcMatrix.h"
#include "engine/math/hcVec.h"
#include "engine/math/hcVecConstants.h"
#include "engine/hcProjection.h"
#include "engine/hcConstants.h"

#include <cstdio>

/*!	\file
 * 	\brief the cameras: a position and a frame of direction vectors in 3D or 4D, the view matrix they make, a
 * 		   projection, and the 3D camera's steering by mouse and keyboard
 *
 * 	A camera is its own view matrix: it maps world coordinates into the camera's frame. What reaches the screen
 * 	is viewport · camera.projection · camera · model · point. The matrices act on column vectors and are
 * 	stored row by row (engine/math/hcMatrix.h).
 */

class GLFWwindow;

/*!	\brief a camera in dim dimensions: the matrix it is — the view matrix, the inverse of its orientation — its
 * 		   position and both orientation matrices
 *
 * 	\c orientation has the camera's frame vectors as its first dim columns and its position as the last: it
 * 	maps the camera's frame into the world. The derived cameras' update() build it from their vectors and set
 * 	the camera's own matrix to its inverse. Also used for shadow maps. A value type; not thread-safe.
 *
 * 	\tparam	dim	3 or 4
 */
template<uint dim>
class hcCameraND : public MatrixNxN<dim+1, float>{
public:

    Vec<dim, float> pos;                    	/*!< \brief the camera's position in world coordinates				*/
    MatrixNxN<dim+1, float> orientation;        /*!< \brief the camera's frame and position in the world			*/
    MatrixNxN<dim+1, float> inv_orientation;    /*!< \brief its inverse: the view matrix, which the camera also is	*/

    hcCameraND();								/*!< \brief at the origin, every matrix the identity	*/

    void update();								/*!< \brief nothing here: the derived cameras build their matrices	*/

    /*!	\brief moves the camera; the matrices follow at the next update()
     * 	\param	position	the new position, in world coordinates
     */
    void setPos(const Vec<dim, float> &position);

    void dump() const;							/*!< \brief prints the position and both orientation matrices to stdout	*/

};

//------------------------------------------------------------------------------------------------------------
//------------------------------------------------------------------------------------------------------------
//------------------------------------------------------------------------------------------------------------
//
//                          CameraND
//
//------------------------------------------------------------------------------------------------------------
//------------------------------------------------------------------------------------------------------------
//------------------------------------------------------------------------------------------------------------

template<uint dim>
hcCameraND<dim>::hcCameraND()
{
	orientation.loadIdentity();
	inv_orientation.loadIdentity();
	this->loadIdentity();
}

template<uint dim>
void hcCameraND<dim>::update(){}


template<uint dim>
void hcCameraND<dim>::setPos(const Vec<dim, float> &position)
{
    this->pos = position;
}

template<uint dim>
void hcCameraND<dim>::dump() const{

	printf("Dump CameraND of dimensionality %u ---------------------------------------------------------------------------\n", dim);
	printf("Position:---------------------------------------\n");
	pos.dump();
	printf("Orientation:------------------------------------\n");
	orientation.dump();
	printf("InvOrientation:------------------------------------\n");
	inv_orientation.dump();
}

/*!	\brief the camera of every 3D scene: its frame is right, up and back (right × up), and it looks along -back
 *
 * 	update() makes the frame orthonormal — up perpendicular to right, both normalised with back, right taken as
 * 	it is — and rebuilds the matrices from it and the position; the turning and moving members call it, a
 * 	caller who sets \c pos, \c up or \c right itself calls it after. The camera renders through its own
 * 	perspective. A value type; not thread-safe.
 */
class hcCamera3D : public hcCameraND<3>{
public:

    static constexpr float mouseSensitivity = 0.001f;	/*!< \brief the turn per pixel of the mouse's move from the window's middle, in radians	*/
    static constexpr double zoomSensitivity = -0.02;	/*!< \brief the field of view's change per mouse-wheel step, in radians: up zooms in	*/

    hcPerspectiveProjection3D projection;                             	/*!< \brief the camera's perspective						*/
    Vec3D up 	= Vec3D(0.0, 1.0, 0.0);                                	/*!< \brief the camera's up direction, in world coordinates	*/
    Vec3D right	= Vec3D(1.0, 0.0, 0.0);                                	/*!< \brief its right direction							*/

    /*!	\brief a camera looking down -z with up +y
     * 	\param	proj		its perspective; by default the engine's (hcPerspectiveProjection3D())
     * 	\param	position	its position; by default the origin
     */
    explicit hcCamera3D(
            const hcPerspectiveProjection3D &proj=hcPerspectiveProjection3D(),
    		const Vec3D &position=origin3D);

    void update();						/*!< \brief makes the frame orthonormal and rebuilds the matrices (class documentation)	*/

    /*!	\brief replaces the camera's perspective
     * 	\param	proj	the new one
     */
    void setProjection(const hcPerspectiveProjection3D &proj);

    /*!	\brief turns the camera to look at a point, its up direction as close to a given one as the view allows
     * 	\param	target	the point, in world coordinates; it lands on the camera's -z axis
     * 	\param	upDir	the wished-for up direction; when the view runs along it, up is taken perpendicular to
     * 					the view and world z (or world x)
     */
    void lookat(const Vec3D &target, const Vec3D &upDir=Vec3D(0.0, 0.0, 1.0));

    /*!	\brief turns the camera about its up direction
     * 	\param	angle	in radians; positive turns right
     */
    void yaw(float angle);

    /*!	\brief turns the camera about its right direction
     * 	\param	angle	in radians; positive looks down
     */
    void pitch(float angle);

    /*!	\brief turns the camera about its view direction
     * 	\param	angle	in radians; positive turns right towards -up
     */
    void roll(float angle);

    /*!	\brief moves the camera in its own frame, not the world's
     * 	\param	x	along right
     * 	\param	y	along up
     * 	\param	z	along back: negative moves forward
     */
    void translate(float x, float y, float z);

    /*!	\brief steers the camera from the user's input: called once a frame by the scenes that let the user fly
     * 	\param	delta	the step for the movement keys: W/S forward and back, A/D left and right, Space and Left
     * 					Ctrl up and down (with PRESENTATION defined, the arrow keys pitch and yaw by it)
     * 	\param	rollang	the roll for E and Q
     * 	\param	scrollX	ignored
     * 	\param	scrollY	the mouse wheel: up narrows the field of view by 0.02 rad (zoomSensitivity), down widens it
     * 	\param	window	the window whose keys, buttons and cursor are read
     *
     * 	The cursor's distance from the window's centre (the cursor is captured there), times the global
     * 	mouseSensitivity, turns the camera — yaw and pitch — or, while the left or the right
     * 	button is held, pans it by that distance times the view's height · 1000.
     */
    void control(float delta, float rollang, double scrollX, double scrollY, GLFWwindow *window);

    void dump() const;					/*!< \brief prints the camera, its perspective and its vectors to stdout	*/
};

/*!	\brief the camera for projecting 4D objects to 3D: its frame is right, up, back — fixed at (0, 0, 1, 0) — and
 * 		   over, the fourth direction
 *
 * 	update() builds the matrices from the frame and the position, as the 3D camera's does, but does not make
 * 	the frame orthonormal. The constructor does not call it: a new 4D camera's matrices are the identity until
 * 	someone does. identityCamera4D(), hcDFragment3D's default, is never updated: it loads the
 * 	identity itself. A value type; not thread-safe.
 *
 * 	\todo	the constructor's update() — "this should be active, though something nasty happens with the camera"
 * 			(the author); and the frame's orthonormalisation, commented out in update(): "here something has to
 * 			be thought of".
 */
class hcCamera4D : public hcCameraND<4>{
public:

    hcPerspectiveProjection4D projection;                             	/*!< \brief the camera's 4D perspective					*/
    Vec4D up	= Vec4D(0.0, 1.0, 0.0, 0.0);							/*!< \brief the camera's up direction						*/
    Vec4D right	= Vec4D(1.0, 0.0, 0.0, 0.0);							/*!< \brief its right direction							*/
    Vec4D over	= Vec4D(0.0, 0.0, 0.0, 1.0);							/*!< \brief its fourth direction, beyond right, up and back	*/

    /*!	\brief a camera with the identity for its matrices (class documentation)
     * 	\param	proj		its perspective; by default the engine's (hcPerspectiveProjection4D())
     * 	\param	position	its position, used from the first update()
     */
    explicit hcCamera4D(
            const hcPerspectiveProjection4D &proj = hcPerspectiveProjection4D(),
            const Vec<4, float> &position=Vec4D(0.0, 0.0, 0.0, 0.0));

    void update();						/*!< \brief rebuilds the matrices from the frame and the position	*/

    /*!	\brief becomes a copy of another camera, as the assignment
     * 	\param	cam	the camera copied
     */
    void copy(const hcCamera4D &cam);

    /*!	\brief replaces the camera's perspective
     * 	\param	proj	the new one
     */
    void setProjection(const hcPerspectiveProjection4D &proj);

    /*!	\brief not implemented: does nothing; the source keeps the author's unfinished attempt, as decided
     * 	\param	target	ignored
     * 	\todo	turn the 4D camera towards a point
     */
    void lookat(const Vec4D &target);

};

/*!	\brief the camera that leaves 4D points as they are: its matrices and its perspective's the identity, the
 * 	perspective's planes (-1, 1, -1, 1, -1, 1, 1, 2) - hcDProjected4DObject's default
 * 	\return	it
 */
[[nodiscard]] hcCamera4D identityCamera4D();

#endif // HCCAMERA_H
