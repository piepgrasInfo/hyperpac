# Refactoring plan: engine/physicsWrapper

Files: `engine/physicsWrapper.h`, `engine/physicsWrapper.cpp`. Classes: ThreeUints, PhysicalObject, PhysicalWorld.
Snapshot `before` taken 2026-10-01T17:51:05 @ 45742c3.

| | before |
| --- | ---: |
| audit score (high / medium / low) | 69 (5 / 13 / 18) |
| public members documented | 0 / 41 |
| compiler warnings in the target files | 44 |
| clang-tidy diagnostics | 229 |
| doxygen warnings | 42 |
| tests referencing the unit | none |

Call sites (`usages.py`):
- Every `hcDObject3D` carries a `PhysicalObject physObj`, default-constructed and never set up anywhere. Every
  `hcScene3D` holds a `PhysicalWorld`, which works only when the scene is constructed with `physics = true`; no
  live code does that.
- `hcScene3D` hands the world raw pointers into hcSceneND's instance arrays (`hcScene3D.cpp:42-46`). It calls the
  world when it appends an object, makes instance room and prepares a draw.
- The one user is the commented-out bulletWorld app (`application.cpp:405-562`). It sets the physical properties,
  steps the world, and picks a body by a ray test through `ThreeUints` user pointers to push it. **The unit is
  parked**, and it is the reason hcSceneND's instance arrays were kept raw (BUGS.md, "the instance storage, open
  by decision").

## Findings that decide the plan

Confirmed by a probe (a scene with physics, an object appended) under ASan/UBSan where it can reach. Physics has
not worked in this tree: PW1 or PW2 stops it at the first object appended.

- **PW1** `physicsWrapper.cpp:247`: an object as constructed has no collision shapes (`physObj.collisionShapes`
  is null). Appending it to a physics scene loads through null (UBSan, a segmentation fault plainly).
  `PhysicalObject()` also leaves `numFrags`, `mass`, `restitution`, `friction` and the dampings indeterminate.
- **PW2** `hcScene3D.cpp:45`: the scene's instance transformations are `MatrixNxN<4, float>`, and the world reads
  and writes them through `reinterpret_cast<Matrix4x4**>`, as doubles of twice the size and stride. The first
  append overflows the heap (ASan); `getWorldTransformation` would write 128 bytes into 64 every frame. This has
  been so since the initial commit.
- **PW3** `clear()` deletes the dynamics world first, then removes the bodies. **Corrected while fixing:** I
  said this crashes through the null world pointer, and asked the gate so. It does not: Bullet's world destructor
  takes its bodies out of the broadphase, so `isInWorld()` is false afterwards (the test exited 0 plainly on the
  old code). What does hold: `clear()` counts each object's bodies by reading the objects, which may be destroyed
  by then, and it deletes bodies for the occupied fragment slots up to `lastOccSlot()` only, though one was made for
  every slot below `numMaxSlots`.
- **PW4** One body per fragment slot below the object's `numMaxSlots`, each from `physObj.collisionShapes[k]`. The
  shapes number `numFrags`, and `setBoxShape`/`setSphereShape` set only the first, so the read goes past or into
  garbage. The draw then follows fragment 0's body only, while the other fragments' bodies fall on their own.
- **PW5** An instance added to a physics scene (appendInstance) gets no body, but `prepareDraw` reads its motion
  state every frame. `createNewRigidBodyInstanceSlots` leaves the new rows uninitialised.
- **PW6** `removeObject` leaves the object's bodies in the world, still simulated and leaking; the next object in
  the slot overwrites their rows.
- **PW7** The world captures the scene's arrays once, sized for 256 objects. Past that (SN3's growth) its pointers
  are stale and its own per-slot arrays too small.
- **PW8** `setBoxShape`/`setSphereShape` free the old shapes except the first, which leak, using `numFrags`, which
  a default-constructed `PhysicalObject` leaves indeterminate.
- **PW9** The rotation's quaternion is computed from `w = sqrt(1 + trace) / 2` alone: it divides by nearly 0 near a
  half turn (trace close to -1), and a scaled placement gives a wrong rotation.
- **PW10** `PhysicalObject`'s implicit copy is shallow: a copied shaped object double-frees. Latent, because
  hcDObject3D does not copy `physObj`.
- The rest (`before/audit.md`, 44 warnings): 16 malloc/free, 11 new/delete, 17 C casts, two-phase init, docs
  0/41, commented-out code, `typedef unsigned int uint` repeated from hcTools.

## Plan (if refactored)

| # | Findings | Change | Behaviour | API / call sites | Pass |
| --- | --- | --- | --- | --- | --- |
| 1 | T01 | tests with a real Bullet world, in the headless GL context (the objects make textures); the bugs skipped | — | — | tests |
| 2 | PW1–PW10 | the world rebuilt as decided: bodies of its own per object instance, in containers it owns, fed through the scene's calls instead of pointers into its arrays; each bug's test shown failing first | as decided | hcScene3D (init, appendObject, appendInstance, removeObject, prepareDraw) | fixes / A |
| 3 | S, M | RAII throughout (unique_ptr for Bullet's objects, vectors), rule of zero or five | preserved | — | A, B |
| 4 | C, L, D | const, casts, docs | — | — | C–E |
| 5 | — | contract | — | — | F |

## Decided at the gate (2026-10-01)

- **Refactored and fixed**: PW1–PW3 and PW5–PW10, each its own item with its test shown failing first. The world
  gets bodies of its own, fed through the scene's calls instead of pointers into its arrays.
- **hcSceneND's instance arrays become vectors now**, once the world no longer points into them. hcScene2D and
  hcScene3D, their draw loops and their tests follow. Frame time is measured at level 7's end.
- **What a body is (PW4's model): deferred**, explained as asked in a 2-page PDF (`rigid-bodies.pdf`, source
  `.tex`, in this directory). Until then the model stays: one body per shape the object has, one shape per fragment
  as `PhysicalObject::init(n)` makes them, with the instance placed by the first body. PW4's memory errors are fixed
  with PW8: bodies only for the shapes there are, and the setters replace the first shape and keep the others.
