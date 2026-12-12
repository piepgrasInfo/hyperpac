#ifndef HCSCENE3D_T_H
#define HCSCENE3D_T_H


#include "engine/hcSceneND.h"
#include "engine/hcDObject3D.h"
#include "engine/physicsWrapper.h"
#include "engine/hcCamera.h"
#include "engine/hcLightSource.h"
#include "engine/math/hcMatrix.h"
#include <GL/glew.h>


/*!	\file
 * 	\brief the 3D scene: the star system, the field views, scene 1
 */

/*!	\brief a 3D scene: 3D objects drawn with the 3D shader, from a camera, lit by one light
 *
 * 	hcSceneND for hcDObject3D, inherited privately. draw() draws every visible fragment of every visible object at
 * 	each occupied instance: model-world <tt>instance * TFmodel * TFfrag</tt> — the fragment's own transformation
 * 	first, the object's model after it, as bakeTF() —, seen by \c camera, lit by the light source
 * 	(its own, grey from (0, 0, 6), unless setLight() set another), coloured by its texture or its vertices as its draw
 * 	options say.
 * 	Skeletal animation is off: the bones are not wired to the shader.
 *
 * 	**Parked:** shadows (enableShadows(): a depth pass from the light, looked up with the same model-world) and
 * 	physics (the constructor's flag: a bullet world, PhysicalWorld, which gets the bodies of each instance appended
 * 	— one per shape of the object's \c physObj — and loses them with the object; stepPhysicalWorld() moves them, and
 * 	each draw places the instances where their first bodies are). Only commented-out apps use them. Not copyable.
 * 	hcStarSystem, PFSS_visualization and VisMagfield derive from it.
 */
class hcScene3D : hcSceneND<3, 9>{
public:

    hcCamera3D camera;                  /*!< \brief the camera it is drawn from; a default camera after init()		*/

    /*!	\brief an empty scene: 256 object slots, a default camera, lit by its own light
     * 	\param	physics	whether it simulates its objects' physics (parked)
     */
    explicit hcScene3D(bool physics = false);

    hcScene3D(const hcScene3D &other) 			= delete;
    ~hcScene3D() override;              /*!< \brief deletes the shadow map, if made, and the physics world			*/

    hcScene3D &operator=(const hcScene3D &other)= delete;

    /*!	\brief the object in a slot
     * 	\param	num	the slot
     * 	\return	the object; appendObject() takes 3D objects only
     */
    hcDObject3D &operator[](uint num) const;

    void init();                        /*!< \brief empties the scene: the camera and the light as the constructor sets them	*/

    /*!	\brief draws a shadow map from the light first, every draw (parked); reported and left off when its
     * 		   framebuffer cannot be made
     * 	\param	depthProgramID	the program of the depth pass, with a \c tf_DepthMVP uniform
     */
    void enableShadows(uint depthProgramID);

    /*!	\brief adds an object, drawn at a world transformation; with physics, its instance gets the bodies of the
     * 		   object's shapes (PhysicalWorld)
     * 	\param	object	the object; held by address, not owned
     * 	\param	worldTF	where it is drawn, and where its bodies start; the identity by default
     * 	\return	its slot; -1 (reported) when the set refused it
     */
    int appendObject(hcDObject3D &object, const MatrixNxN<4, float> &worldTF=identity());

    /*!	\brief takes an object out, with its bodies if the scene has physics; its slot's instances start afresh
     * 	\param	object	the object
     * 	\return	its slot; -1 when the scene does not hold it
     */
    int removeObject(hcDObject3D &object);

    /*!	\brief advances the physics by a time step; nothing without physics (parked)
     * 	\param	timediff	the step, in seconds
     */
    void stepPhysicalWorld(float timediff);

    /*!	\brief another instance of the object in a slot, as hcSceneND's; with physics, with its bodies
     * 	\param	slot	the object's slot
     * 	\param	worldTF	where it is drawn, and where its bodies start
     * 	\return	the instance's number
     */
    int appendInstance(uint slot, const MatrixNxN<4, float> &worldTF);

    /*!	\brief whether an object is in the scene
     * 	\param	object	the object, by address
     * 	\return	whether the scene holds it
     */
    bool isAppended(const hcDObject3D &object) const;

    /*!	\brief whether a slot holds an object
     * 	\param	num	the slot
     * 	\return	whether it is occupied
     */
    bool isOccupied(uint num) const;

    /*!	\brief the object in a slot, as operator[]
     * 	\param	num	the slot
     * 	\return	the object
     */
    hcDObject3D &objectAt(uint num) const;

    /*!	\brief the highest occupied slot
     * 	\return	the base's \c lastOccSlot
     */
    uint lastOccSlot() const;

    /*!	\brief the light the scene is lit by
     * 	\param	ls	the light; not owned, it must outlive its use
     */
    void setLight(hcDirectionalLS &ls);

    /*!	\brief draws the scene (class doc); the program must have the 3D shader's uniforms
     * 	\param	programID	the program
     */
    void draw(GLuint programID) override;

    void dump() const override;         /*!< \brief prints its name, then as hcSceneND::dump()						*/

private:

    bool physicsEnabled = false;        // the constructor's choice

    bool shadowsEnabled = false;        // enableShadows() made the shadow map
    uint shadowProgramID = 0;           // the depth pass's program
    uint FramebufferName = 0;           // the shadow map's framebuffer
    uint depthTexture = 0;              // and its depth texture

    PhysicalWorld physicalWorld;        // the bullet world, when physics is on
    hcDirectionalLS ownLight;           // the light init() sets: grey, from (0, 0, 6); lightsources[0] unless setLight()

    void clear();                       // deletes the shadow map and the physics world

    static MatrixNxN<4, float> identity()
    {
        MatrixNxN<4, float> tf;
        tf.loadIdentity();
        return tf;
    }

    void prepareDraw() override;        // the camera's matrices, the physics' transformations, the objects updated
    void drawShadowMap();               // the depth pass from the light into the shadow map
};

/*!	\brief a camera's view fitted to the window's shape now
 *
 * 	The projections are built for the shape the window was made with (its \c aspectRatio, windowState()); a
 * 	wider window widens the view: x is scaled by aspectRatio / viewAspectRatio, the vertical view kept, nothing
 * 	stretched. Unchanged while the shape is (and while \c viewAspectRatio is not set).
 * 	\param	viewProjection	the camera's projection times the camera
 * 	\return	the view to draw with
 */
[[nodiscard]] MatrixNxN<4, float> fittedToWindow(MatrixNxN<4, float> viewProjection);

#endif // HCSCENE3D_T_H
