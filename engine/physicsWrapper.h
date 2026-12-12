#ifndef PHYSICSWRAPPER_H
#define PHYSICSWRAPPER_H

/*!	\file
 * 	\brief rigid-body physics for hcScene3D, through Bullet: an object's physical properties and a scene's world
 *
 * 	Every hcDObject3D carries a PhysicalObject (\c physObj); an hcScene3D made with physics holds a PhysicalWorld,
 * 	which gives each instance appended the bodies of its object's shapes, steps them, and tells each draw where the
 * 	instance is. **Parked:** no live scene has physics; the commented-out bulletWorld app (engine/application.cpp)
 * 	was its user. What a body is — one per shape of an instance, the instance placed by the first — is an open
 * 	decision: refactor/units/engine/physicsWrapper/rigid-bodies.pdf. Units: SI, gravity 9.807 m/s² along -z.
 */

#include <map>
#include <memory>
#include <utility>
#include <vector>

#include "engine/math/hcMatrix.h"

#include "bullet/btBulletDynamicsCommon.h"

/*!	\brief a body's indices, its Bullet user pointer: which object slot, instance and shape it is
 *
 * 	A ray test (PhysicalWorld::dynamics()) hits a body; its user pointer says whose it is.
 */
class ThreeUints{
public:

    uint i = 0;                                     /*!< \brief the object's slot in the scene								*/
    uint j = 0;                                     /*!< \brief the instance										*/
    uint k = 0;                                     /*!< \brief the shape: the body's number in the instance				*/

    /*!	\brief the indices
     * 	\param	first	the object's slot
     * 	\param	second	the instance
     * 	\param	third	the shape
     */
    ThreeUints(uint first, uint second, uint third) : i(first), j(second), k(third) {}
};

/*!	\brief an object's physical properties: its collision shapes and its material
 *
 * 	Each shape becomes a body of each instance of the object in a world (PhysicalWorld). A default object has no
 * 	shapes and is not simulated; init() gives it empty ones (Bullet's btEmptyShape, which collides with nothing), the
 * 	setters make the first a sphere or a box. The material — mass, restitution, friction, damping — is every body's.
 * 	The bodies use the shapes by address: change them before the object is appended, not while it is in a world.
 * 	Not copyable (Bullet's shapes cannot be); movable. The public data are the object's owner's to set.
 */
class PhysicalObject{
public:

    std::vector<std::unique_ptr<btCollisionShape>> collisionShapes; /*!< \brief the shapes, owned; one body each		*/

    float mass = 0.0f;                              /*!< \brief kg; 0 makes the bodies static								*/
    float restitution = 0.0f;                       /*!< \brief the bounce: 0 none, 1 elastic								*/
    float friction = 0.0f;                          /*!< \brief Bullet's friction coefficient								*/
    float linDamping = 0.0f;                        /*!< \brief the linear velocity's damping, per second, 0 to 1			*/
    float angDamping = 0.0f;                        /*!< \brief the angular velocity's damping, per second, 0 to 1			*/

    PhysicalObject() = default;                     /*!< \brief no shapes, no material: not simulated						*/

    /*!	\brief empty shapes and no material, as init()
     * 	\param	numShapes	how many shapes
     */
    explicit PhysicalObject(uint numShapes);

    PhysicalObject(const PhysicalObject &other) = delete;

    /*!	\brief takes the shapes and the material
     * 	\param	other	the object moved from, left without shapes
     */
    PhysicalObject(PhysicalObject &&other) noexcept = default;

    ~PhysicalObject() = default;                    /*!< \brief deletes the shapes											*/

    PhysicalObject &operator=(const PhysicalObject &other) = delete;

    /*!	\brief takes the shapes and the material, deleting its own shapes
     * 	\param	other	the object moved from, left without shapes
     * 	\return	this object
     */
    PhysicalObject &operator=(PhysicalObject &&other) noexcept = default;

    /*!	\brief empty shapes in place of the shapes, and the material set to 0
     * 	\param	numShapes	how many shapes
     */
    void init(uint numShapes);

    void clear();                                   /*!< \brief deletes the shapes; the material kept						*/

    /*!	\brief makes the first shape a box, centred on the object's origin; an object without shapes gets one. The
     * 		   other shapes and the material are kept.
     * 	\param	width	its extent along x
     * 	\param	height	its extent along y
     * 	\param	depth	its extent along z
     */
    void setBoxShape(float width, float height, float depth);

    /*!	\brief makes the first shape a sphere, centred on the object's origin; an object without shapes gets one. The
     * 		   other shapes and the material are kept.
     * 	\param	radius	its radius
     */
    void setSphereShape(float radius);
};

/*!	\brief a Bullet world: the rigid bodies of a scene's instances, stepped through time
 *
 * 	The scene (hcScene3D) tells it what to simulate: appendRigidBodyInstance() for each instance placed, one body
 * 	per shape of the object; removeRigidBodies() when an object leaves. getWorldTransformation() writes where an
 * 	instance is now — its first body's position and turn — into the scene's transformation. The world owns the
 * 	bodies, kept by (object slot, instance), and Bullet's world; it holds nothing of the scene's, and uses the
 * 	objects' shapes by address (PhysicalObject). Without init() there is no world and nothing is simulated.
 * 	dynamics() and rigidBody() give Bullet's own objects, for ray tests and forces. Neither copied nor moved: Bullet
 * 	holds the bodies by address. Not synchronised.
 */
class PhysicalWorld{
public:

    PhysicalWorld() = default;                      /*!< \brief no world yet: init() makes one								*/
    PhysicalWorld(const PhysicalWorld &other) = delete;
    PhysicalWorld(PhysicalWorld &&other) = delete;
    ~PhysicalWorld();                               /*!< \brief takes the bodies out of the world, then deletes all			*/

    PhysicalWorld &operator=(const PhysicalWorld &other) = delete;
    PhysicalWorld &operator=(PhysicalWorld &&other) = delete;

    void init();                                    /*!< \brief a new, empty world, with gravity; the old one deleted		*/
    void clear();                                   /*!< \brief deletes the bodies and the world							*/

    /*!	\brief the bodies of a placed instance, one per shape of the object, at rest at its placement; an instance
     * 		   placed again starts afresh. Nothing without a world or without shapes.
     * 	\param	slotNumber		the object's slot in the scene
     * 	\param	instanceNumber	the instance
     * 	\param	object			the object's physical properties: its shapes, used by address, and its material
     * 	\param	placement		where the instance is: its rotation (each axis normalised: a body has no scale) and
     * 							its translation
     */
    void appendRigidBodyInstance(uint slotNumber, uint instanceNumber, const PhysicalObject &object,
                                 const MatrixNxN<4, float> &placement);

    /*!	\brief takes an object's bodies, every instance's, out of the world and deletes them
     * 	\param	slotNumber	the object's slot
     */
    void removeRigidBodies(uint slotNumber);

    /*!	\brief where an instance is now: its first body's turn and position; an instance without bodies is left as it is
     * 	\param	slotNumber		the object's slot
     * 	\param	instanceNumber	the instance
     * 	\param	placement		the instance's transformation, overwritten: rotation and translation, no scale
     */
    void getWorldTransformation(uint slotNumber, uint instanceNumber, MatrixNxN<4, float> &placement) const;

    /*!	\brief advances the bodies, in substeps of 1/60 s, at most 7: a step longer than 7/60 s advances 7/60 s, the
     * 		   rest is not simulated. Nothing without a world.
     * 	\param	timediff	the time to advance, s; a frame's
     */
    void stepSimulation(float timediff);

    /*!	\brief Bullet's world, for ray tests (a body's user pointer is its ThreeUints)
     * 	\return	the world; null before init()
     */
    [[nodiscard]] btDiscreteDynamicsWorld *dynamics() const;

    /*!	\brief one body, for forces and impulses
     * 	\param	slotNumber		the object's slot
     * 	\param	instanceNumber	the instance
     * 	\param	shapeNumber		the shape
     * 	\return	the body; null if there is none
     */
    [[nodiscard]] btRigidBody *rigidBody(uint slotNumber, uint instanceNumber, uint shapeNumber) const;

private:

    struct Body{                                    // a rigid body, its motion state and its user pointer's indices
        std::unique_ptr<btDefaultMotionState> motionState;
        std::unique_ptr<btRigidBody> rigidBody;
        std::unique_ptr<ThreeUints> indices;
    };

    std::unique_ptr<btBroadphaseInterface> broadphase;                  // Bullet's world and what it uses,
    std::unique_ptr<btDefaultCollisionConfiguration> collisionConfiguration;    // deleted world first
    std::unique_ptr<btCollisionDispatcher> dispatcher;
    std::unique_ptr<btSequentialImpulseConstraintSolver> solver;
    std::unique_ptr<btDiscreteDynamicsWorld> dynamicsWorld;

    std::map<std::pair<uint, uint>, std::vector<Body>> bodies;     // per (object slot, instance), one per shape
};

#endif // PHYSICSWRAPPER_H
