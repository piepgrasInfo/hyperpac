#include "engine/hcCamera.h"
#include <GL/glew.h>
#include <GLFW/glfw3.h>
#include "engine/hcWindowState.h"
#include "engine/hcProjection.h"
#include "engine/math/hcMatrix.h"
#include "engine/math/hcVec.h"
#include "engine/math/hcVecConstants.h"

#include <cstdio>


//------------------------------------------------------------------------------------------------------------
//------------------------------------------------------------------------------------------------------------
//------------------------------------------------------------------------------------------------------------
//
//                          Camera3D
//
//------------------------------------------------------------------------------------------------------------
//------------------------------------------------------------------------------------------------------------
//------------------------------------------------------------------------------------------------------------

hcCamera3D::hcCamera3D(const hcPerspectiveProjection3D &proj, const Vec3D &position) :
	projection(proj)
{
	this->pos	= position;
    update();
}


/*! takes the up, right and pos vectors manipulated by some user input / other function
 *  and determines the appropriate orientation matrix and its inverse
 */
void hcCamera3D::update()
{
    Vec3D back 	= right.cp(up);
    up      	= back.cp(right);
    back.normalize();		// both: cross products of vectors that need not be unit (right is not normalised here)
    up.normalize();

	for(uint i=0; i<4-1; ++i)
	{
		orientation(i, 0) = static_cast<float>(right[i]);
		orientation(i, 1) = static_cast<float>(up[i]);
		orientation(i, 2) = static_cast<float>(back[i]);
		orientation(i, 3) = pos[i];
	}
	orientation(3, 0) = 0.0;
	orientation(3, 1) = 0.0;
	orientation(3, 2) = 0.0;
	orientation(3, 3) = 1.0;

	inv_orientation = orientation;
	inv_orientation.invert();
	MatrixNxN<4, float>::operator=(inv_orientation);
}

void hcCamera3D::setProjection(const hcPerspectiveProjection3D &proj)
{
	this->projection = proj;
}

void hcCamera3D::lookat(const Vec3D &target, const Vec3D &upDir)
{
	Vec3D dir   = target - Vec3D(this->pos);
	dir.normalize();

	if(dir.cp(upDir).isNullVector())
		up = dir.cp(e3z).isNullVector() ? dir.cp(e3x) : dir.cp(e3z);
	else
		up = dir.cp(upDir).cp(dir);

    up.normalize();
    right 		= dir.cp(up);
    right.normalize();
    update();
}

namespace {

// turns the camera's right and up vectors by a rotation about one of its own axes: the rotation, built in the
// camera's frame, conjugated into the world's. Hom is the precision the vectors go through — pitch has always
// computed in float, yaw and roll in double.
template<class Hom, class Rotate>
void turn(hcCamera3D &cam, Rotate rotate)
{
    Hom right_hom;
    Hom up_hom;
    Hom temp;
    Matrix4x4 rotmat;

    rotmat = cam.inv_orientation;
    rotate(rotmat);
    rotmat = cam.orientation * rotmat;

    right_hom.loadHom(cam.right);
    up_hom.loadHom(cam.up);
    right_hom(3)= 0.0;
    up_hom(3) 	= 0.0;

    temp        = rotmat * right_hom;
    cam.right(0) = temp[0];
    cam.right(1) = temp[1];
    cam.right(2) = temp[2];

    temp        = rotmat * up_hom;
    cam.up(0) 	= temp[0];
    cam.up(1) 	= temp[1];
    cam.up(2) 	= temp[2];

    cam.update();
}

}	// namespace

void hcCamera3D::yaw(float angle)
{
    turn<Vec4D>(*this, [angle](Matrix4x4 &rotmat) { rotmat.rotatey(-angle); });
}

void hcCamera3D::pitch(float angle)
{
    turn<Vec<4, float>>(*this, [angle](Matrix4x4 &rotmat) { rotmat.rotatex(-angle); });
}

void hcCamera3D::roll(float angle)
{
    turn<Vec4D>(*this, [angle](Matrix4x4 &rotmat) { rotmat.rotatez(-angle); });
}

void hcCamera3D::translate(float x, float y, float z){

    Vec4D trans_e;
    Vec3D trans_w;
    Vec4D temp;
    trans_e(0)  = x;
    trans_e(1)  = y;
    trans_e(2)  = z;
    trans_e(3)  = 1.0;

    temp        = orientation * trans_e;
    trans_w(0)  = temp[0];
    trans_w(1)  = temp[1];
    trans_w(2)  = temp[2];

    pos         = trans_w;
    update();
}


void hcCamera3D::control(float delta, float rollang, double /*scrollX*/, double scrollY, GLFWwindow *window)
{
    double mouseX = 0, mouseY = 0;
    if (glfwGetKey (window, GLFW_KEY_W) == GLFW_PRESS)				translate(0.0, 0.0, -delta);
    if (glfwGetKey (window, GLFW_KEY_S) == GLFW_PRESS)				translate(0.0, 0.0, delta);
    if (glfwGetKey (window, GLFW_KEY_A) == GLFW_PRESS)  			translate(-delta, 0.0, 0.0);
    if (glfwGetKey (window, GLFW_KEY_D) == GLFW_PRESS)  			translate(delta, 0.0, 0.0);
    if (glfwGetKey (window, GLFW_KEY_SPACE) == GLFW_PRESS)			translate(0.0, delta, 0.0);
    if (glfwGetKey (window, GLFW_KEY_LEFT_CONTROL) == GLFW_PRESS)	translate(0.0, -delta, 0.0);
    if (glfwGetKey (window, GLFW_KEY_E) == GLFW_PRESS)		        roll(rollang);
    if (glfwGetKey (window, GLFW_KEY_Q) == GLFW_PRESS)		        roll(-rollang);

#ifdef PRESENTATION
    if (glfwGetKey (window, GLFW_KEY_UP   ) == GLFW_PRESS)	pitch( 1.0 * delta);
    if (glfwGetKey (window, GLFW_KEY_DOWN ) == GLFW_PRESS)	pitch(-1.0 * delta);
    if (glfwGetKey (window, GLFW_KEY_RIGHT) == GLFW_PRESS)	yaw(   1.0 * delta);
    if (glfwGetKey (window, GLFW_KEY_LEFT ) == GLFW_PRESS)	yaw(  -1.0 * delta);
#endif

    glfwGetCursorPos(window, &mouseX, &mouseY);    
    const double deltaX = (mouseX - windowState().width / 2.0 ) * mouseSensitivity;
    const double deltaY = (mouseY - windowState().height/ 2.0 ) * mouseSensitivity;

    if(scrollY > 0)        projection.changeFOV(static_cast<float>(projection.fov + zoomSensitivity));
    if(scrollY < 0)        projection.changeFOV(static_cast<float>(projection.fov - zoomSensitivity));

    if(glfwGetMouseButton(window, GLFW_MOUSE_BUTTON_LEFT) == GLFW_PRESS || glfwGetMouseButton(window, GLFW_MOUSE_BUTTON_RIGHT) == GLFW_PRESS)
    {
        const double panFactor = (projection.top - projection.bottom) * 1000;
        translate(static_cast<float>(-deltaX * panFactor), 0.0, 0.0);
        translate(0.0, static_cast<float>(deltaY * panFactor), 0.0);
    }
    else
    {
        yaw  (static_cast<float>(deltaX));
        pitch(static_cast<float>(deltaY));
    }
}

void hcCamera3D::dump() const{

	printf("Dump Camera3D:");
    hcCameraND::dump();

	printf("Projection:------------------------------\n");
	projection.dump();
	printf("Up:--------------------------------------\n");
	up.dump();
	printf("Right------------------------------------\n");
	right.dump();
}

//------------------------------------------------------------------------------------------------------------
//------------------------------------------------------------------------------------------------------------
//------------------------------------------------------------------------------------------------------------
//
//                          Camera4D
//
//------------------------------------------------------------------------------------------------------------
//------------------------------------------------------------------------------------------------------------
//------------------------------------------------------------------------------------------------------------

hcCamera4D::hcCamera4D(const hcPerspectiveProjection4D &proj, const Vec<4, float> &position) :
    projection(proj)
{
    this->pos = position;				// the matrices stay the identity: no update(), see the class documentation
}

void hcCamera4D::copy(const hcCamera4D &cam){

	*this = cam;
}

void hcCamera4D::setProjection(const hcPerspectiveProjection4D &proj){

	this->projection = proj;
}

/*
void hcCamera4D::update(){

	Vec4D back;
	Vec4D temp;
	//temp.plus(pos);
	temp += pos;

	TODO: here something has to be thought of
	up.normalize();
	right.normalize();
	right.cp(up, back);
	back.cp(right, up);
	up.normalize();         // TODO: are two normalizations necesary?
	//
	back.set(0.0, 0.0, 1.0, 0.0);

	for(uint i=0;i<n-1;++i)
	{
		orientation[i*n+0] = right[i];
		orientation[i*n+1] = up[i];
		orientation[i*n+2] = back[i];
		orientation[i*n+3] = over[i];
		orientation[i*n+4] = temp[i];
	}
	orientation[3*4 + 0] = 0.0;
	orientation[3*4 + 1] = 0.0;
	orientation[3*4 + 2] = 0.0;
	orientation[3*4 + 3] = 0.0;
	orientation[3*4 + 4] = 1.0;

	inv_orientation.copy(orientation);
	inv_orientation.invert();
	((Matrix*)this)->copy(inv_orientation);
}//*/

void hcCamera4D::update(){

	const Vec4D back = Vec4D(0.0, 0.0, 1.0, 0.0);
	const Vec4D temp = pos;

	/* TODO: here something has to be thought of
	up.normalize();
	right.normalize();
	right.cp(up, back);
	back.cp(right, up);
	up.normalize();         // TODO: are two normalizations necesary?
	*/

	for(uint i=0;i<4;++i)
	{
		orientation(i, 0) = static_cast<float>(right[i]);
		orientation(i, 1) = static_cast<float>(up[i]);
		orientation(i, 2) = static_cast<float>(back[i]);
		orientation(i, 3) = static_cast<float>(over[i]);
		orientation(i, 4) = static_cast<float>(temp[i]);
	}
	orientation(4, 0) = 0.0;
	orientation(4, 1) = 0.0;
	orientation(4, 2) = 0.0;
	orientation(4, 3) = 0.0;
	orientation(4, 4) = 1.0;

	inv_orientation = orientation;
	inv_orientation.invert();
	MatrixNxN<5, float>::operator=(inv_orientation);
}//*/

void hcCamera4D::lookat(const Vec4D & /*target*/){
    //TODO
    /*
    Vec3D temp, temp2;
    temp.copy(pos);
    temp.minus(this->pos);

    e3x.cp(temp, temp2);
    if (temp2.isNullVector())
    {
        temp.cp(e3y, up);
        temp.cp(up, right);
    }
    else
    {
        temp.cp(e3z, right);
        right.cp(temp, up);
    }
    update();*/
}

hcCamera4D identityCamera4D()
{
    hcPerspectiveProjection4D projection(-1, 1, -1, 1, -1, 1, 1, 2);
    projection.loadIdentity();
    hcCamera4D camera;
    camera.loadIdentity();
    camera.projection = projection;
    return camera;
}
