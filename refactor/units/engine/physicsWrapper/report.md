# Refactored: engine/physicsWrapper

## engine/physicsWrapper — before → after

| | before | after |
| --- | ---: | ---: |
| audit score | 69 | 10 |
| high / medium / low | 5 / 13 / 18 | 0 / 4 / 2 |
| public members documented | 0 / 41 | 24 / 27 |
| compiler warnings (target files) | 44 | 0 |
| compiler warnings (other headers) | 0 | 0 |
| clang-tidy diagnostics | 229 | 0 |
| doxygen warnings | 42 | 2 |
| tests referencing the unit | 0 | 1 |

before: 2026-10-01T17:51:05 @ 45742c3
after: 2026-10-01T18:49:04 @ fc7e3fb (dirty tree: 1 files)

### Audit findings by id

| id | before | after |
| --- | ---: | ---: |
| C01 | 1 | 0 |
| D01 | 6 | 2 |
| D02 | 0 | 1 |
| D04 | 1 | 0 |
| L02 | 1 | 0 |
| L04 | 1 | 0 |
| L06 | 4 | 0 |
| L08 | 1 | 0 |
| L10 | 2 | 0 |
| M01 | 2 | 0 |
| M02 | 1 | 0 |
| M03 | 2 | 0 |
| M04 | 1 | 0 |
| M05 | 1 | 0 |
| M08 | 1 | 0 |
| S01 | 2 | 0 |
| S02 | 1 | 0 |
| S07 | 2 | 2 |
| S08 | 3 | 0 |
| S09 | 2 | 1 |
| T01 | 1 | 0 |

### Compiler warnings in the target files: 26 fixed, 0 new, 0 unchanged

**fixed**
- `engine/physicsWrapper.h:18` declaration of ‘k’ shadows a member of ‘ThreeUints’ [-Wshadow]
- `engine/physicsWrapper.h:18` declaration of ‘j’ shadows a member of ‘ThreeUints’ [-Wshadow]
- `engine/physicsWrapper.h:18` declaration of ‘i’ shadows a member of ‘ThreeUints’ [-Wshadow]
- `engine/physicsWrapper.cpp:21` declaration of ‘numFrags’ shadows a member of ‘PhysicalObject’ [-Wshadow]
- `engine/physicsWrapper.cpp:240` use of old-style cast to ‘class btCollisionShape**’ [-Wold-style-cast]
- `engine/physicsWrapper.cpp:104` declaration of ‘instanceTransformation’ shadows a member of ‘PhysicalWorld’ [-Wshadow]
- `engine/physicsWrapper.cpp:104` declaration of ‘instanceOccupied’ shadows a member of ‘PhysicalWorld’ [-Wshadow]
- `engine/physicsWrapper.cpp:103` declaration of ‘numInstances’ shadows a member of ‘PhysicalWorld’ [-Wshadow]
- `engine/physicsWrapper.cpp:103` declaration of ‘occupied’ shadows a member of ‘PhysicalWorld’ [-Wshadow]
- `engine/physicsWrapper.cpp:103` declaration of ‘objects’ shadows a member of ‘PhysicalWorld’ [-Wshadow]
- `engine/physicsWrapper.cpp:103` declaration of ‘numSlots’ shadows a member of ‘PhysicalWorld’ [-Wshadow]
- `engine/physicsWrapper.cpp:115` conversion from ‘double’ to ‘btScalar’ {aka ‘float’} changes value from ‘-9.8070000000000004e+0’ to ‘-9.80700016e+0’ [-Wfloat-conversion]
- `engine/physicsWrapper.cpp:117` use of old-style cast to ‘class btCollisionShape****’ [-Wold-style-cast]
- `engine/physicsWrapper.cpp:118` use of old-style cast to ‘class btMotionState****’ [-Wold-style-cast]
- `engine/physicsWrapper.cpp:119` use of old-style cast to ‘class btRigidBody****’ [-Wold-style-cast]
- `engine/physicsWrapper.cpp:120` use of old-style cast to ‘using uint = unsigned int*’ {aka ‘unsigned int*’} [-Wold-style-cast]
- `engine/physicsWrapper.cpp:167` use of old-style cast to ‘class ThreeUints*’ [-Wold-style-cast]
- `engine/physicsWrapper.cpp:297` use of old-style cast to ‘class btCollisionShape***’ [-Wold-style-cast]
- `engine/physicsWrapper.cpp:298` use of old-style cast to ‘class btMotionState***’ [-Wold-style-cast]
- `engine/physicsWrapper.cpp:299` use of old-style cast to ‘class btRigidBody***’ [-Wold-style-cast]
- `engine/physicsWrapper.cpp:241` use of old-style cast to ‘class btMotionState**’ [-Wold-style-cast]
- `engine/physicsWrapper.cpp:242` use of old-style cast to ‘class btRigidBody**’ [-Wold-style-cast]
- `engine/physicsWrapper.cpp:252` conversion from ‘double’ to ‘btScalar’ {aka ‘float’} may change value [-Wfloat-conversion]
- `engine/physicsWrapper.cpp:263` conversion from ‘double’ to ‘float’ may change value [-Wfloat-conversion]
- `engine/physicsWrapper.cpp:282` use of old-style cast to ‘void*’ [-Wold-style-cast]
- `engine/physicsWrapper.cpp:293` unused variable ‘k’ [-Wunused-variable]

### clang-tidy by check

| check | before | after |
| --- | ---: | ---: |
| cppcoreguidelines-owning-memory | 47 | 0 |
| cppcoreguidelines-no-malloc | 32 | 0 |
| modernize-use-nullptr | 28 | 0 |
| misc-const-correctness | 28 | 0 |
| cppcoreguidelines-pro-type-cstyle-cast | 17 | 0 |
| cppcoreguidelines-prefer-member-initializer | 16 | 0 |
| bugprone-multi-level-implicit-pointer-conversion | 15 | 0 |
| cppcoreguidelines-narrowing-conversions | 13 | 0 |
| cppcoreguidelines-avoid-magic-numbers | 11 | 0 |
| cppcoreguidelines-init-variables | 8 | 0 |
| readability-make-member-function-const | 3 | 0 |
| cppcoreguidelines-pro-type-member-init | 3 | 0 |
| modernize-use-auto | 3 | 0 |
| cppcoreguidelines-special-member-functions | 2 | 0 |
| modernize-use-using | 1 | 0 |
| clang-analyzer-core.CallAndMessage | 1 | 0 |
| google-explicit-constructor | 1 | 0 |

### doxygen by category

| category | before | after |
| --- | ---: | ---: |
| config | 2 | 2 |
| incomplete | 2 | 0 |
| undocumented | 38 | 0 |

## What changed, by pass

Three classes: `PhysicalObject` (every hcDObject3D's `physObj`), `PhysicalWorld` (every hcScene3D's world when
the scene is made with physics) and `ThreeUints` (a body's user pointer). The unit is parked; the commented-out
bulletWorld app was its user. Physics had not worked in this tree: the first object appended stopped it (PW1,
PW2). 350 + 80 lines became 196 + 190, the header mostly documentation.

- **Gate** (`6534a51`):
  - PW1–PW3 and PW5–PW10 are refactored and fixed;
  - hcSceneND's instance arrays become vectors now;
  - what a body is (PW4's model, one per fragment against one per instance) is **deferred**, explained as asked
    in `rigid-bodies.pdf` (2 pages, source `.tex`).
- **Tests** (`0b04581`): 14 tests in the headless GL context. Where a scene draws an object is read back from
  `tf_ModelWorld`. Most tests skipped until their fixes.
- **Fixes**, each test shown failing first:
  - PW1 + PW8 (`cda5714`): every object as constructed has no shapes, and appending it loaded through null; a
    default `PhysicalObject` left its properties indeterminate. The setters freed and lost every shape but the
    first. Now an object without shapes is not simulated, the setters keep the other shapes, and the world makes
    a body per shape the object has (PW4's memory errors, the model kept).
  - PW2, PW3, PW5–PW7 (`134407b`), the world rebuilt. Before, it held raw pointers into hcSceneND's arrays and
    read the scene's float matrices as `Matrix4x4` doubles, a heap overflow at the first append (PW2). Now it
    keeps its bodies itself, in a map from (slot, instance) to the bodies, fed through the scene's calls:
    appendObject and appendInstance (PW5: a new instance had no body), removeObject (PW6: the bodies stayed
    simulated, leaking), and the draw. It no longer has a size taken once (PW7).
    - **PW3 was stated wrongly at the gate:** destroying a scene did not crash. Bullet's world destructor takes
      its bodies out, so `isInWorld()` was false afterwards. What held: `clear()` read the objects, possibly
      gone, to count their bodies. The test that showed it exited 0 plainly on the old code.
  - PW9 (`2cc3415`): a half turn gave NaN (division by `sqrt(1 + trace)`), and a scaled placement a wrong turn.
    Now each axis is normalised and Bullet's `getRotation()` makes the quaternion.
  - PW10 (`68dcc6d`): the implicit copy shared the shapes, freed twice (ASan use-after-free). Not copyable.
  - **My own, from PW1/PW8's fix** (`a2bb322`): a first shape set on an object without shapes went through
    `init(1)`, which also set the material back to 0.
- **A** (`2888dcd`): default member initializers, `explicit`, ThreeUints' members initialised, parameters no longer
  shadowing. 44 → 2 warnings.
- **B** (`62409c8`): the shapes in a `std::vector<std::unique_ptr<btCollisionShape>>`, with `numFrags` gone; no
  malloc/free, new/delete or `NULL`.
- **C** (`0a919cd`): gravity and the step's settings named; a `std::array` for the axes' lengths; PhysicalObject
  movable, and PhysicalWorld not. A defaulted move assignment would have destroyed the broadphase before the
  world using it.
- **D** (`557906f`): the include guard `PHYSICSWRAPPER_H`; hcTools' `uint` not typedef'd again. The Makefile's
  dependency lists are regenerated, including hcNode.o's, which had been stale since hcNode's pass D.
- **E** (`e6df94a`): the file and the classes, the units, the bodies' use of shapes by address, Bullet's step
  limit; hcScene3D's appendObject/removeObject say what they do with physics. doxygen 42 → 0.
- **F** (`195fe92`, residue `fc7e3fb`): the world on its own:
  - picking by a ray, a pushed body, the 7-substep limit;
  - removal by slot, an instance placed again, a world not made;
  - the deferred model pinned as it is, and a moved object;
  - static_asserts.

  24 tests.
- **hcSceneND's instances in vectors** (`578c5aa`), as decided: `instances[i]` per slot (transformation +
  occupied), `firstFreeInstance`/`numFreeInstances` and `lightsources` as vectors; hcScene2D/3D's loops and
  test_hcSceneND follow. Recorded in hcSceneND's report and BUGS.md.

## API changes and the call sites updated

- `PhysicalWorld`:
  - `init()` takes no arguments;
  - `appendRigidBodyInstance(slot, instance, PhysicalObject, placement)`, `removeRigidBodies(slot)`,
    `getWorldTransformation(slot, instance, placement)`, `stepSimulation`, `dynamics()`, `rigidBody()`;
  - gone: the public Bullet pointers, the pointer arrays, `appendCollisionShapes`,
    `createNewRigidBodyInstanceSlots`;
  - neither copied nor moved.
- `PhysicalObject`:
  - `collisionShapes` is a vector of `unique_ptr`, and `numFrags` is gone;
  - not copyable, movable; `PhysicalObject(uint)` explicit.
- `hcScene3D` (`hcScene3D.h/.cpp`):
  - `appendInstance` is its own member, and gives a new instance its bodies;
  - `removeObject` takes the bodies out;
  - the `createNewInstanceSlots` override is gone;
  - init, prepareDraw and stepPhysicalWorld call the new API.
- `hcSceneND`: the instance arrays are vectors (above); `hcScene2D.cpp`, `hcScene3D.cpp`, `test_hcSceneND.cpp`.
- `engine/application.cpp`'s commented-out bulletWorld used `scene3D->physicalWorld.dynamicsWorld` and
  `rigidBodies[i][j][k]`: `dynamics()` and `rigidBody(i, j, k)` now, through a scene that would have to hand out
  its world (it is private, as it was).

## Behaviour changes (each one deliberate)

- PW1–PW3, PW5–PW10 as decided. Physics works: a ball falls onto a floor and rests at z = 0.5.
- An object without shapes is not simulated, instead of crashing the scene.
- A physics instance is drawn without its placement's scale (a body has none), as before; its turn is now right.
- Model kept (rigid-bodies.pdf): one body per shape, the instance placed by the first.

## Deliberately left, with reason

- **PW4's model**: deferred by decision; `rigid-bodies.pdf`; BUGS.md open.
- **S07 `init()`/`clear()`**: a world is made only for a physics scene; an object's shapes are its owner's to give.
- **S09** public data: the material is the object owner's to set.
- **D01/D02 on `Body`**: a private nested struct, with `//` comments as the project's private members have.
- **The bodies use the objects' shapes by address**: documented; Bullet's shapes cannot be copied.
- **Next**: the scene could hand out its world for picking, as the app needs, when the app is revived.

## Verification

- full build: `make -j16`, 0 errors; the pair at 0 warnings with the strict set, clang-tidy 0; hcScene2D/3D.cpp 0;
  hcSceneND.h 0 through its test.
- tests: `make check` — 57 of 57 binaries; `test_physicsWrapper` 24, `test_hcSceneND` 11, `test_hcScene2D` 10, `test_hcScene3D` 10.
- sanitizers: `make check-asan` — 57 of 57 passed, no report.
- doxygen: 0 (the two left are the Doxyfile's config notices).
- frame time: at level 7's end (the instances' vectors are on the draw path).

## Commits

- plan and PDF `6534a51` · tests `0b04581`
- fixes: PW1+PW8 `cda5714` · PW2, PW3, PW5–PW7 `134407b` · PW9 `2cc3415` · PW10 `68dcc6d` · first shape `a2bb322`
- passes: A `2888dcd` · B `62409c8` · C `0a919cd` · D `557906f` · E `e6df94a` · F `195fe92` · residue `fc7e3fb`
- hcSceneND's instances `578c5aa`
