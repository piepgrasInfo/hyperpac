#include "engine/physicsWrapper.h"

#include <array>
#include <cmath>

namespace {

constexpr btScalar gravity          = 9.807f;      // m/s², along -z
constexpr int maxSubSteps           = 7;            // Bullet's substeps per step at most
constexpr btScalar fixedTimeStep    = 1.0f/60;      // s, each substep's

// a placement as a body's transformation: its translation, and its rotation - each axis divided by its length, so a
// scaled placement keeps its turn (a body has no scale); Bullet's getRotation() holds for every turn, a half one too
btTransform rigidTransformation(const MatrixNxN<4, float> &placement)
{
    std::array<btScalar, 3> length{};
    for(uint c=0;c<3;++c)
    {
        length[c] = std::sqrt(placement(0, c)*placement(0, c) + placement(1, c)*placement(1, c)
                              + placement(2, c)*placement(2, c));
        if(length[c] == 0.0f)                       // no axis: none to divide
            length[c] = 1.0f;
    }
    const btMatrix3x3 rotation(placement(0, 0)/length[0], placement(0, 1)/length[1], placement(0, 2)/length[2],
                               placement(1, 0)/length[0], placement(1, 1)/length[1], placement(1, 2)/length[2],
                               placement(2, 0)/length[0], placement(2, 1)/length[1], placement(2, 2)/length[2]);
    btQuaternion turn;
    rotation.getRotation(turn);
    return btTransform(turn, btVector3(placement(0, 3), placement(1, 3), placement(2, 3)));
}

}   // namespace


PhysicalObject::PhysicalObject(uint numShapes){

    init(numShapes);
}

void PhysicalObject::init(uint numShapes){

    clear();

    mass        = 0.0f;
    restitution = 0.0f;
    friction    = 0.0f;
    linDamping  = 0.0f;
    angDamping  = 0.0f;

    for(uint i=0;i<numShapes;++i)
        collisionShapes.push_back(std::make_unique<btEmptyShape>());
}


void PhysicalObject::clear(){

    collisionShapes.clear();
}

void PhysicalObject::setBoxShape(float width, float height, float depth){

    if(collisionShapes.empty())                     // a first shape to set; the properties kept
        collisionShapes.emplace_back();
    collisionShapes[0] = std::make_unique<btBoxShape>(btVector3(width/2, height/2, depth/2));     // the others kept
}


void PhysicalObject::setSphereShape(float radius){

    if(collisionShapes.empty())                     // a first shape to set; the properties kept
        collisionShapes.emplace_back();
    collisionShapes[0] = std::make_unique<btSphereShape>(radius);                                // the others kept
}


/************************************************************************************************************
 *  PhysicalWorld
 ************************************************************************************************************/


PhysicalWorld::~PhysicalWorld(){

    clear();
}

void PhysicalWorld::init(){

    clear();

    broadphase              = std::make_unique<btDbvtBroadphase>();
    collisionConfiguration  = std::make_unique<btDefaultCollisionConfiguration>();
    dispatcher              = std::make_unique<btCollisionDispatcher>(collisionConfiguration.get());
    solver                  = std::make_unique<btSequentialImpulseConstraintSolver>();
    dynamicsWorld           = std::make_unique<btDiscreteDynamicsWorld>(dispatcher.get(), broadphase.get(), solver.get(),
                                                                        collisionConfiguration.get());
    dynamicsWorld->setGravity(btVector3(0, 0, -gravity));
}

void PhysicalWorld::clear(){

    for(const auto &slot : bodies)                  // out of the world before the world goes
        for(const Body &body : slot.second)
            dynamicsWorld->removeRigidBody(body.rigidBody.get());
    bodies.clear();

    dynamicsWorld.reset();                          // the world before what it uses
    solver.reset();
    dispatcher.reset();
    collisionConfiguration.reset();
    broadphase.reset();
}

void PhysicalWorld::appendRigidBodyInstance(uint slotNumber, uint instanceNumber, const PhysicalObject &object,
                                            const MatrixNxN<4, float> &placement){

    if(dynamicsWorld == nullptr || object.collisionShapes.empty())
        return;                                     // no world, or no shapes: not simulated

    std::vector<Body> &instanceBodies = bodies[{slotNumber, instanceNumber}];
    for(const Body &body : instanceBodies)          // an instance placed again starts afresh
        dynamicsWorld->removeRigidBody(body.rigidBody.get());
    instanceBodies.clear();

    const btTransform start = rigidTransformation(placement);

    for(uint k=0;k<object.collisionShapes.size();++k)   // a body per shape the object has
    {
        Body body;
        body.motionState = std::make_unique<btDefaultMotionState>(start);
        btVector3 inertia(0,0,0);
        object.collisionShapes[k]->calculateLocalInertia(object.mass, inertia);

        const btRigidBody::btRigidBodyConstructionInfo rbci(object.mass, body.motionState.get(), object.collisionShapes[k].get(),
                                                            inertia);
        body.rigidBody = std::make_unique<btRigidBody>(rbci);
        body.rigidBody->setRestitution(object.restitution);
        body.rigidBody->setFriction(object.friction);
        body.rigidBody->setDamping(object.linDamping, object.angDamping);

        body.indices = std::make_unique<ThreeUints>(slotNumber, instanceNumber, k);
        body.rigidBody->setUserPointer(body.indices.get());
        body.rigidBody->activate(true);
        dynamicsWorld->addRigidBody(body.rigidBody.get());
        instanceBodies.push_back(std::move(body));
    }
}

void PhysicalWorld::removeRigidBodies(uint slotNumber){

    auto it = bodies.lower_bound({slotNumber, 0});
    while(it != bodies.end() && it->first.first == slotNumber)
    {
        for(const Body &body : it->second)
            dynamicsWorld->removeRigidBody(body.rigidBody.get());
        it = bodies.erase(it);
    }
}

void PhysicalWorld::getWorldTransformation(uint slotNumber, uint instanceNumber, MatrixNxN<4, float> &placement) const{

    const auto it = bodies.find({slotNumber, instanceNumber});
    if(it == bodies.end() || it->second.empty())    // not simulated: where it was put
        return;

    btTransform trans;
    it->second[0].motionState->getWorldTransform(trans);     // the first body places the instance (rigid-bodies.pdf)

    const btMatrix3x3 &rotation = trans.getBasis();
    for(uint r=0;r<3;++r)
    {
        for(uint c=0;c<3;++c)
            placement(r, c) = static_cast<float>(rotation[static_cast<int>(r)][static_cast<int>(c)]);
        placement(r, 3) = static_cast<float>(trans.getOrigin()[static_cast<int>(r)]);
        placement(3, r) = 0.0f;
    }
    placement(3, 3) = 1.0f;
}

void PhysicalWorld::stepSimulation(float timediff){

    if(dynamicsWorld != nullptr)
        dynamicsWorld->stepSimulation(timediff, maxSubSteps, fixedTimeStep);
}

btDiscreteDynamicsWorld *PhysicalWorld::dynamics() const{

    return dynamicsWorld.get();
}

btRigidBody *PhysicalWorld::rigidBody(uint slotNumber, uint instanceNumber, uint shapeNumber) const{

    const auto it = bodies.find({slotNumber, instanceNumber});
    if(it == bodies.end() || shapeNumber >= it->second.size())
        return nullptr;
    return it->second[shapeNumber].rigidBody.get();
}
