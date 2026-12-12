# Audit: engine/physicsWrapper.h + engine/physicsWrapper.cpp

Score **69** (high 5 · medium 13 · low 18 · info 0) · classes: ThreeUints, PhysicalObject, PhysicalWorld · public API documented 0% (0/41) · tests: none

Project conventions: build `make` (+CUDA) · C++20 · docs `qt` · guards `ifndef` · null `mixed` · indent `mixed` · float alias `hcFloat` · errors `mixed (24 throw, 616 error returns)`

## Structure (10)
- **S01 high** `engine/physicsWrapper.h:21` PhysicalObject — rule of five incomplete: user-defined dtor; missing copy_assign/copy_ctor/move_assign/move_ctor (no move operations: every return/insert copies the owned buffers) — prefer the rule of zero (std::vector/unique_ptr members, then `= default` or nothing); otherwise declare all five.
- **S01 high** `engine/physicsWrapper.h:45` PhysicalWorld — rule of five incomplete: user-defined dtor; missing copy_assign/copy_ctor/move_assign/move_ctor (no move operations: every return/insert copies the owned buffers) — prefer the rule of zero (std::vector/unique_ptr members, then `= default` or nothing); otherwise declare all five.
- **S02 medium** `engine/physicsWrapper.h:34` PhysicalObject — constructor `PhysicalObject(uint numFrags)` is callable with one argument and not `explicit`: `PhysicalObject x = numFrags;` compiles silently.
- **S07 medium** `engine/physicsWrapper.h:37` PhysicalObject — two-phase initialisation (init(), clear()): objects exist in a not-yet-initialised state and every path must remember to call clear(). Initialise in the constructor's initializer list / default member initializers, free in the destructor (RAII), and drop the public init/clear pair or make it private.
- **S07 medium** `engine/physicsWrapper.h:69` PhysicalWorld — two-phase initialisation (init(), clear()): objects exist in a not-yet-initialised state and every path must remember to call clear(). Initialise in the constructor's initializer list / default member initializers, free in the destructor (RAII), and drop the public init/clear pair or make it private.
- **S08 low** `engine/physicsWrapper.h:17` ThreeUints — 3 fundamental/pointer member(s) without default member initializer (i, j, k): `T x{};` / `T* p = nullptr;` makes every constructor safe by construction.
- **S08 low** `engine/physicsWrapper.h:24` PhysicalObject — 7 fundamental/pointer member(s) without default member initializer (numFrags, collisionShapes, mass, restitution, friction, linDamping, angDamping): `T x{};` / `T* p = nullptr;` makes every constructor safe by construction.
- **S09 low** `engine/physicsWrapper.h:24` PhysicalObject — 7 public data member(s) (numFrags, collisionShapes, mass, restitution, friction, linDamping …) next to 4 member functions that maintain them: invariants cannot hold. Make them private with accessors — or, if this is a plain value type, say so in the class doc and keep it a struct. *(verify)*
- **S08 low** `engine/physicsWrapper.h:48` PhysicalWorld — 14 fundamental/pointer member(s) without default member initializer (broadphase, collisionConfiguration, dispatcher, solver, dynamicsWorld, collisionShapes, motionStates, rigidBodies …): `T x{};` / `T* p = nullptr;` makes every constructor safe by construction.
- **S09 low** `engine/physicsWrapper.h:48` PhysicalWorld — 14 public data member(s) (broadphase, collisionConfiguration, dispatcher, solver, dynamicsWorld, collisionShapes …) next to 6 member functions that maintain them: invariants cannot hold. Make them private with accessors — or, if this is a plain value type, say so in the class doc and keep it a struct. *(verify)*

## Memory (8)
- **M01 high** `engine/physicsWrapper.h:25` PhysicalObject — owning raw pointer member(s): collisionShapes (btCollisionShape **). Replace with std::vector / std::array / std::unique_ptr so copy, move and destruction are generated correctly.
- **M01 high** `engine/physicsWrapper.h:48` PhysicalWorld — owning raw pointer member(s): broadphase (btBroadphaseInterface*), collisionConfiguration (btDefaultCollisionConfiguration*), dispatcher (btCollisionDispatcher*), solver (btSequentialImpulseConstraintSolver*), dynamicsWorld (btDiscreteDynamicsWorld*), collisionShapes (btCollisionShape ****), motionStates (btMotionState ****), rigidBodies (btRigidBody ****), numRigidBodyInstances (uint *). Replace with std::vector / std::array / std::unique_ptr so copy, move and destruction are generated correctly.
- **M03 medium** `engine/physicsWrapper.cpp:32` physicsWrapper.cpp — 16 call(s) to malloc (L32, L58, L70, L117 … (+12)): std::vector / std::make_unique.
- **M02 medium** `engine/physicsWrapper.cpp:34` physicsWrapper.cpp — 11 `new` and 11 `delete` expression(s) (L34, L59, L71, L109, L111, L112 … (+16)): each is an ownership decision made by hand — std::vector / std::make_unique / std::array.
- **M03 medium** `engine/physicsWrapper.cpp:46` physicsWrapper.cpp — 16 call(s) to free (L46, L56, L68, L171 … (+12)): RAII owner instead.
- **M04 low** `engine/physicsWrapper.cpp:7` physicsWrapper.cpp — 28 use(s) of NULL: `nullptr` (L7, L12, L42, L47 … (+24)).
- **M05 low** `engine/physicsWrapper.cpp:167` physicsWrapper.cpp — 1 C-style cast(s) (L167): static_cast / narrowing made visible; a cast in numeric code often hides a type choice. *(verify)*
- **M08 low** `engine/physicsWrapper.h:69` PhysicalWorld — 6 raw pointer parameter(s) in the public API (init(uint *numSlots), init(hcDObject3D **objects), init(const std::vector<bool> *occupied), init(\ uint *numInstances), init(bool **instanceOccupied) …): document ownership and nullability, or use references / std::span / std::vector&.

## Const-correctness (1)
- **C01 medium** `engine/physicsWrapper.h:76` PhysicalWorld — 1 member function(s) look const-correct but are not declared const (verify each): getWorldTransformation (L76, body reads only).

## Cleanup (9)
- **L06 low** `engine/physicsWrapper.cpp:34` physicsWrapper.cpp — marker: TODO: delete this later
- **L06 low** `engine/physicsWrapper.cpp:67` physicsWrapper.cpp — marker: TODO: wech
- **L10 low** `engine/physicsWrapper.cpp:103` PhysicalWorld::init — 6 parameters: group them in a struct (options object).
- **L04 low** `engine/physicsWrapper.cpp:205` physicsWrapper.cpp — 1 write(s) to std streams outside dump/print functions (L205): route errors through one logging function or return/throw them; library code should not decide where messages go.
- **L06 low** `engine/physicsWrapper.cpp:295` physicsWrapper.cpp — marker: TODO: weg
- **L06 low** `engine/physicsWrapper.cpp:318` physicsWrapper.cpp — marker: TODO: conversion from bt to hc quaternion propably very inefficient. Try using bt classes!!
- **L02 low** `engine/physicsWrapper.h:1` physicsWrapper.h — include guard `PHYSICALOBJECT_H` does not contain the file name `physicsWrapper`: collisions are silent.
- **L08 low** `engine/physicsWrapper.h:10` physicsWrapper.h — 1 typedef(s): `using X = ...;` (L10).
- **L10 low** `engine/physicsWrapper.h:69` PhysicalWorld::init — 6 parameters: group them in a struct (options object).

## Documentation (7)
- **D01 medium** `engine/physicsWrapper.h:14` ThreeUints — class ThreeUints has no Doxygen block: say what it models, its invariants, ownership and thread-safety.
- **D01 medium** `engine/physicsWrapper.h:17` ThreeUints — 4/4 public members undocumented: i (L17), j (L17), k (L17), ThreeUints (L18).
- **D01 medium** `engine/physicsWrapper.h:21` PhysicalObject — class PhysicalObject has no Doxygen block: say what it models, its invariants, ownership and thread-safety.
- **D01 medium** `engine/physicsWrapper.h:24` PhysicalObject — 14/14 public members undocumented: numFrags (L24), collisionShapes (L25), mass (L27), restitution (L28), friction (L29), linDamping (L30), angDamping (L31), PhysicalObject (L33), PhysicalObject (L34), ~PhysicalObject (L35), init (L37), clear (L38) ….
- **D01 medium** `engine/physicsWrapper.h:45` PhysicalWorld — class PhysicalWorld has no Doxygen block: say what it models, its invariants, ownership and thread-safety.
- **D01 medium** `engine/physicsWrapper.h:48` PhysicalWorld — 23/23 public members undocumented: broadphase (L48), collisionConfiguration (L49), dispatcher (L50), solver (L51), dynamicsWorld (L52), collisionShapes (L54), motionStates (L55), rigidBodies (L56), numRigidBodyInstances (L57), objects (L59), numSlots (L60), occupied (L61) ….
- **D04 low** `engine/physicsWrapper.h:1` physicsWrapper.h — no `\file` block: without it Doxygen documents none of the file's free functions.

## Tests (1)
- **T01 high** `engine/physicsWrapper.h:1` ThreeUints, PhysicalObject, PhysicalWorld — no test file references ThreeUints, PhysicalObject, PhysicalWorld (project test framework: gtest; installed: gtest, gtest_main, boost).

Next: `tu.py check` (compiler warnings), `tu.py tidy` (misc-const-correctness for locals, modernize-*), `doxy_check.py` (the real Doxygen warnings), `usages.py` before any signature change.
