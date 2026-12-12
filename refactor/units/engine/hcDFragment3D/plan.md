# Refactoring plan: engine/hcDFragment3D

Files: `engine/hcDFragment3D.h`, `engine/hcDFragment3D.cpp`. Classes: hcDFragment3D, hcDCubeSimple3D, hcDSphere3D, hcDCube3D, hcDCylinder3D, hcDVector3D, hcDLineSeg3D, hcDLineStrip3D, hcDPointCloud3D, hcDOrthotope3D, hcDPlane3D, hcDProjected4DObject.
Snapshot `before` taken 2026-09-29T15:51:59 @ 129fcee.

| | before |
| --- | ---: |
| audit score (high / medium / low) | 160 (0 / 57 / 46) |
| public members documented | 28 / 96 |
| compiler warnings in the target files | 120 |
| clang-tidy diagnostics | 741 |
| doxygen warnings | 90 |
| tests referencing the unit | tests/test_hcDFragment5D.cpp:13 |

Call sites: `hcDSphere3D` everywhere a sphere is drawn — the planets and spacecraft (`hcSSObjects.cpp`,
`hcSpacecraft.cpp`), the sun and source surface (`pfss.cpp`), the flares, the magnetic-field views
(`interpMagField.cpp`, `magMapping.cpp`, `pfssSolution.cpp`); `hcDLineStrip3D` for trajectories, orbits and field
lines (`hcTrajectory`, `hcSSObjects`, `DMagline`, `pfss`); `hcDVector3D` (`hcSSObjects`, `flares`); `hcDPointCloud3D`
(`DPFSSsolution`); the rest in scene 1 (`test3Dapp`) only, `hcDProjected4DObject` also in the 5D chain. The four
array makers (`getSphere3DArrays`, `getCube3Darrays`, `getCylinder3DArrays`, `getOrthotope3DArrays`) have no caller
outside the pair; `setTextureScale` only bulletWorld's (an app never started).

## Findings that decide the plan

- **T01** — only the 5D chain's tests reach `hcDProjected4DObject`; nothing else is tested. The makers upload:
  the headless GL context.
- **S01/S02/S07/S08/S09** for all twelve classes: forwarding copies, assignments and empty destructors (rule of
  zero, as in 2D); every maker's public `init()` called by its constructor (and by nobody outside — checked per
  class before it goes private); one-argument constructors not `explicit`; public, uninitialised size fields.
- **Duplicate data** — `getCube3Darrays` and `getOrthotope3DArrays` are the same 24 vertices and 36 indices, 150
  lines each; the four array makers file-local.
- **`hcDProjected4DObject::update`** re-creates its arrays and its GL objects every frame (`createFragmentByArrayTF`):
  29 µs an object at `-O0`, the bulk of scene 1's new wall. In place, with `glBufferSubData`: the same vertices.
- **L** — `using namespace std`, `<iostream>`; debug output to `cout` on every projected object; four commented-out
  physics blocks; stub dumps ("TODO!", "Dont wanna write this!", "Dont want to write this method..."); `printf` +
  `exit(1)` after `createFragmentByArrayTF`, which fails only without vertices; `%lX` for a pointer.
- **Warnings** — 46 `-Wfloat-conversion`, 23 `-Wshadow`, 9 `-Wreorder`, 4 `-Wconversion`, casts.

### Bugs found while reading

- **B3D1** `:70-85` — `hcDCubeSimple3D`'s copy constructor and assignment assign `sideLength` to itself
  (`this->sideLength = sideLength`): a copy's side length is indeterminate.
- **B3D2** `:1643-1652` — `hcDPlane3D`'s assignment calls itself (`hcDPlane3D::operator=(other)` where
  `hcPlane3D::operator=` was meant): infinite recursion, a stack overflow on the first plane assigned.
- **B3D3** `:1324-1350` — `hcDOrthotope3D::setTextureScale` writes new texture coordinates into the vertices but
  never uploads them: no effect on screen.
- **B3D4** `:1485-1524` — `hcDLineStrip3D::setColor` is a stub printing "TODO!", hiding hcDFragmentND's, which
  colours and uploads (FN1); and a strip of no positions leaks its two arrays (the failure branch commented out).
- **B3D5** `:467-468`, `:155-156` — `hcDSphere3D` and `hcDCubeSimple3D` scale through the homogeneous entry
  (`scaleHom`) and then translate: the centre lands at radius · pos, not pos. Latent: every caller passes the
  origin.
- **B3D6** `:203`, `:1633-1658` — `hcDPlane3D` ignores its normal ("TODO: initial rotation to normal vector
  missing"): always drawn in the xy plane. Scene 1's plane (normal (0.7, 1, 0.5)) lies flat.
- **B3D7** `:706-709` — `hcDCylinder3D` with fewer than 3 sides: `3 * (los - 2)` wraps round — billions of indices.
  No caller.
- **Not a bug, pinned** — a point cloud of no positions prints its error and stays the default fragment of one
  vertex and one index, never uploaded (drawn as nothing).
- **Declared, never defined** — `hcDCubeSimple3D::set`, `hcDPlane3D::set`,
  `hcDProjected4DObject::get3DprojArraysFrom4DFrag()` (the one without parameters): a link error for the first
  caller.

## Decided at the gate (2026-09-29)

- **Fixed, each its own commit and test:** B3D1 (the cube's copies), B3D2 (the plane's assignment), B3D3
  (setTextureScale uploads), B3D4 (the line strip's setColor stub gone, no leak without positions), B3D5 (the
  centre where it is asked, by the translation alone), B3D6 (the plane turned onto its normal), B3D7 (at least
  3 sides to a cylinder).
- **Parked, defined:** `hcDCubeSimple3D::set` and `hcDPlane3D::set` remake the shape; the parameterless
  `hcDProjected4DObject::get3DprojArraysFrom4DFrag()` projects again in place. `setTextureScale` kept.

## Added while working (2026-09-29)

- **B3D8**, found defining the in-place projection: an empty 4D fragment made the projection from unset
  out-parameters. Fixed without a gate — undefined behaviour, no caller (`46d7333`).
- Kept public, because callers outside remake the shape with them (found by making them private and compiling):
  `hcDSphere3D::init`, `hcDLineStrip3D::init`, `hcDPointCloud3D::init`.
- Found in pass E, left for a decision (BUGS.md): the cuboid's and the plane's vertices carry colour 0 and are
  drawn in it; the homogeneous scale against the scene's `instance * TFfrag * model` order.
- Frame time: pass B's in-place update saves 0.04 ms a frame in scene 1; the rest is the projection's math
  (NOTES.md).

## Plan

| # | Findings | Change | Behaviour | API / call sites | Pass |
| --- | --- | --- | --- | --- | --- |
| 1 | T01 | characterization tests: every maker's counts, index range, draw options, transformation; copies; the projection | — | — | tests |
| 2 | gate | as decided | as decided | — | fixes |
| 3 | S01, S02, S07, S08, S09 | rule of zero; constructors construct; `explicit`; defaults | preserved | per class | A |
| 4 | duplicate data, update | one cube table; the array makers file-local; the projection updated in place | preserved | — | B |
| 5 | warnings, C | literals, casts, const | preserved | — | C |
| 6 | L | output, exit, commented code, the stub dumps | quieter | — | D |
| 7 | D | docs | — | — | E |
| 8 | — | the contract | — | — | F |

Frame time: scenes 1 and 2, A/B against the state before the unit (on llvmpipe while the GPU is stalled).
