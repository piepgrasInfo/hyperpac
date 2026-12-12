# Refactoring plan: engine/hcVecVertexData

Files: `engine/hcVecVertexData.h`, `engine/hcVecVertexData.cpp`. Classes: VecVertexData, VecVertexData2D, VecVertexData3D, VecVertexData4D.
Snapshot `before` taken 2026-09-28T22:50:43 @ 2a52bbd.

| | before |
| --- | ---: |
| audit score (high / medium / low) | 35 (1 / 10 / 10) |
| public members documented | 11 / 48 |
| compiler warnings in the target files | 21 |
| clang-tidy diagnostics | 81 |
| doxygen warnings | 50 |
| tests referencing the unit | none |

Call sites (`usages.py`): the scene graph only — the fragment makers fill arrays of `VecVertexData2D/3D/4D`
(`hcDFragment2D/3D/4D.cpp`, `hcDObject3D.cpp`, `src/delaunayTriangulationSpherical.cpp`, `src/sourceSurfShape.cpp`),
`hcDFragmentND` keeps them as the base `VecVertexData<dim, vboDim>` (`hcDFragmentND.h:168`) and uploads each
vertex's `content` into a flat float array (`:374`) — the objects themselves never reach the GPU. Level 6.

## Findings that decide the plan

- **VV1** — `VecVertexData2D::setTex(const Vec3D &)` writes slots 3 and 4; the 2D layout is x, y, u, v, colour and
  its other two `setTex` write 2 and 3: u lands in v, v overwrites the colour. No caller.
- **VV2** — `VecVertexData4D::setTex(const Vec3D &)` writes slots 3 and 4; the 4D layout is x, y, z, w, u, v,
  colour and its other two `setTex` write 4 and 5: u overwrites w, v lands in u. No caller.
- **S — the virtual interface.** The base template declares six virtual setters with empty bodies; nothing calls
  them through the base (the fragments' arrays of the base are only copied and uploaded). Every vertex carries a
  vtable pointer (a 3D vertex: 36 bytes of data, 48 with it), and none is trivially copyable.
- **S01/S04** — every copy constructor, assignment and destructor only forwards to the base: rule of zero.
- **Undefined** — six free operators of `VecVertexData2D` (`+ - * /`, dot product) declared (`h:65-70`), defined
  nowhere, called nowhere.
- **Parked** — the `(x, y, u, v)` constructor of `VecVertexData2D` and `VecVertexData3D::dump()` have no caller.
- **C** — the colour goes into its float slot through `*reinterpret_cast<float*>(&color)`: type punning, undefined;
  C++20's `std::bit_cast` gives the same bits. `dump()` reads it back the same way.
- **L** — the include guard is misspelt (`HCVECVERTAXDATA_H`); commented-out code; D01: 11 of 48 documented.
- **T01** — no tests.
- Found for another unit: `hcDFragment4D.cpp:158-…` `static_cast`s elements of an array of the base
  `VecVertexData<4, 7>` to `VecVertexData4D` — the downcast `make check-asan` found in `hcDObject3D`, again.

## Plan

| # | Findings | Change | Behaviour | API / call sites | Pass |
| --- | --- | --- | --- | --- | --- |
| 1 | T01 | characterization tests: each layout's slots, every setter, copies, the colour's bits; VV1/VV2 skipped | — | — | tests |
| 2 | VV1, VV2 | as decided | changed | none: no callers | fix |
| 3 | S | the virtual interface as decided | preserved | as decided | A |
| 4 | S01/S04 | rule of zero | preserved | none | A |
| 5 | undefined, parked | as decided | preserved | none | A/D |
| 6 | C | `std::bit_cast`; const | preserved | none | C |
| 7 | L | guard, commented-out code, includes | preserved | — | D |
| 8 | D01 | `\file`, the three layouts slot by slot, matching `hcDFragmentND`'s attribute pointers | — | — | E |
| 9 | — | contract: layouts, sizes, as decided | — | — | F |

Scene 2 before the unit: 160.3 fps (hcDrawOptions' after).

## Decisions (asked 2026-09-28, answered)

1. **VV1, VV2: fix both** — each its own commit with its test.
2. **The virtual interface: removed** — the base's six virtual no-op setters go; vertices become trivially
   copyable. hcDFragment4D's downcast of base vertices is recorded in BUGS.md for that unit (UBSan can no longer
   see it once the type has no vtable).
3. **The six undefined operators of `VecVertexData2D`: removed.**
4. **Parked: keep both, refactored** — the `(x, y, u, v)` constructor and `VecVertexData3D::dump()`.

## Risks

- The vertex arrays are built in the fragment makers and uploaded per fragment (not per frame); the scene's frame
  time is measured before and after as for every level-6 unit.
