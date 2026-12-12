#ifndef HCLIGHTSOURCE_H
#define HCLIGHTSOURCE_H

#include "engine/math/hcVec.h"
#include "engine/hcCamera.h"

/*!	\file
 * 	\brief the lights of a lit scene: a position, and for the directional light its colour, intensities and the
 * 		   camera its shadow map is rendered from
 */

/*!	\brief a light at a position. A value type; not thread-safe. */
class hcLS{
public:
    Vec3D pos;								/*!< \brief the light's position, in world coordinates	*/

    /*!	\brief places the light — hidden in hcDirectionalLS by its own setPos(), which moves the shadow camera too
     * 	\param	x	the position's x
     * 	\param	y	its y
     * 	\param	z	its z
     */
    void setPos(float x, float y, float z);
};

/*!	\brief the light every lit scene points at (hcScene3D::setLight(), hcSceneND::lightsources): a colour from a
 * 		   position, and the camera the scene renders its shadow map from
 *
 * 	The shadow camera sees a 90° frustum from 0.1 to 50 and starts at the origin looking down -z; setPos() moves
 * 	it with the light, turning it is its owner's business (shadowCam.lookat()). A value type — copies are
 * 	whole; not thread-safe.
 */
class hcDirectionalLS : public hcLS{
public:
    Vec3D color;							/*!< \brief red, green, blue in 0 … 1; black by default		*/
    float ambientIntensity = 0;				/*!< \brief not read by anything yet						*/
    float diffuseIntensity = 0;				/*!< \brief not read by anything yet						*/
    hcCamera3D shadowCam;					/*!< \brief the camera the shadow map is rendered from		*/

    hcDirectionalLS();						/*!< \brief a black light at the origin, its shadow camera's frustum as above	*/

    /*!	\brief sets the colour
     * 	\param	r	red, 0 … 1
     * 	\param	g	green
     * 	\param	b	blue
     */
    void setColor(float r, float g, float b);

    /*!	\brief moves the light and its shadow camera; the camera's matrices follow at its next update()
     * 	\param	position	the new position, in world coordinates
     */
    void setPos(const Vec3D &position);
};

#endif // HCLIGHTSOURCE_H
