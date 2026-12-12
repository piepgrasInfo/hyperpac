# Refactoring plan: engine/hcDObjectND

Files: `engine/hcDObjectND.h`, `engine/hcDObjectND.cpp`. Classes: hcDObjectND.
Snapshot `before` taken 2026-09-29T10:05:19 @ 4ef7a6b.

| | before |
| --- | ---: |
| audit score (high / medium / low) | 32 (1 / 7 / 13) |
| public members documented | 16 / 23 |
| compiler warnings in the target files | 6 |
| clang-tidy diagnostics | 48 |
| doxygen warnings | 23 |
| tests referencing the unit | none |

Call sites: the three objects derive from it — `hcDObject2D`, `hcDObject3D` (and through it every 3D thing of
the program: planets, field lines, grids, spacecraft), `hcDObject4D`; the scenes (`hcSceneND.h`, `hcScene2D.cpp`,
`hcScene3D.cpp`) read and write `visible`, `actual`, `myIDInScene`, `containingScene`, `TFmodel` and the fragments;
`src/DPFSSsolution.cpp:45-58` saves and restores the scene membership and `visible` around `init()`. The n-cube
helpers: `createSimpleNCube<3>` in hcDFragment3D's cube, `createSimpleNCube_new` in hcDFragment4D's hypercube.

**Live at start-up (gdb, scene 2):** three copy constructions — `hcPlanet::operator=` → `hcDCompoundObject3D` →
`hcDCompoundFragment3D::operator=` (`hcDObject3D.cpp:647`) copies its object; no assignment. That copy is private
to the compound fragment and never in a scene: no renderer reads its `visible`.

**No caller** (parked): `appendFragment(vertices, indices, …)`, `appendFragmentWithoutTexture`, `removeFragment`,
`fragmentAt` (hcDObject3D hides it with its own), `isVisible` (hcDObject3D hides it; the scenes read `visible`).

## Findings that decide the plan

- **T01 high** — no tests. Objects make a texture and hold uploaded fragments: the headless GL context.
- **The explicit instantiation definitions** at the header's end (`template class hcDObjectND<2, 5>;` …), as in
  hcDFragmentND: every includer instantiates every member of all three, and definitions in many translation units
  break the one-definition rule. Removed; every member is in the header, used ones instantiate where used.
- **S01/S07** — `initNULL`/`clear`/`init` ×3; the copy constructor, the assignment and the destructor written out.
  Scene membership (`containingScene`, `myIDInScene`) must not be copied — a copy is in no scene — so the copy
  operations stay written; the destructor only repeats what hcSetStorage's does: removed. **No moves**: hcSetStorage's
  defaulted moves leave a moved-from set that crashes when destroyed (BUGS.md, hcSet, open); while the copy
  operations are declared, `std::move` copies — safe. Default member initializers for `initNULL()`.
- **The copies disagree on `visible`**: the copy constructor makes a copy invisible (`:191`), the assignment makes
  it visible (`clear()` → `initNULL()`, `:229`) — neither copies the original's flag. (Gate.)
- **Copies slice** — hcSetStorage copies each fragment as `new hcDFragmentND(*other)`: a copied object holds base
  fragments, whatever shapes the original's were. The mesh is in the base, so drawing is unaffected; hcDObject3D's
  `fragmentAt` downcasts them (BUGS.md, open, for hcDObject3D). Documented here.
- **S02** — `hcDObjectND(fragment &)`, which takes ownership, not `explicit`.
- **C01** — `fragmentAt` hands out a mutable fragment: not const; the three `appendFragment`s change the object:
  dismissed. **C05** `isVisible` `[[nodiscard]]`.
- **M02** — `createSimpleNCube_new`'s `new[]` for its caller (hcDFragment4D adopts them: the storage decision);
  `createSimpleNCubeVertices`' temporary `new[]`/`delete[]` for its recursion; the three fragment `new`s go into
  hcSetStorage, which owns them.
- **The n-cube helpers** — vertex i of the cube is the bits of i (coordinate k = bit k), built recursively through
  a `dim - (dim > 1 ? 1 : 0)` trick, a temporary array and `pow(2, …)` in every loop condition; the neighbours of i
  computed in `hcFloat` as `i ± 2^k` — which is `i ^ (1 << k)`. Direct and exact: the same vertices, the same
  indices. `numberOf1sEven` is `std::popcount(n) % 2 == 0`. `createSimpleNCube_new<1>`'s "Todo: correct?": 2 indices
  allocated, none written — the indices are triangles, which need dim ≥ 2; no caller asks for 1: a static_assert.
- **L** — `typedef uint` (defined elsewhere), `NULL`, messages through `printf` (one naming "MyObjectND"), a stray
  `fflush`, `update()`'s commented-out `cout`, `void virtual dump()`, `<stdlib.h>`, two TODO markers.
- **In the parked code**: `appendFragment(vertices, …)` in 2D and 4D appends an *empty* fragment and returns its
  slot (`createFragment` makes 3D only, reports it, and the result is not checked); `appendFragmentWithoutTexture`
  keeps the fragment's texture slot number, which then names a slot of *this* object's textures — another texture,
  or none. (Gate: parked code.)
- **D** — no `\file`, 7 of 23 public members undocumented.

## Decided at the gate (2026-09-29)

- **OB1** — copies keep the original's `visible`, by copy construction and by assignment; scene membership and
  `actual` stay reset (the copy is in no scene and needs its upload).
- **Parked code: kept, refactored.** **OB2** — `appendFragment(vertices, …)` returns -1 in 2D and 4D and appends
  nothing, instead of an empty fragment. `appendFragmentWithoutTexture`'s kept slot number is documented.

## Plan

| # | Findings | Change | Behaviour | API / call sites | Pass |
| --- | --- | --- | --- | --- | --- |
| 1 | T01 | characterization tests: construction, init, the appends, removal, copies, dump; the n-cubes | — | — | tests |
| 2 | gate | as decided | changed, as decided | — | fixes |
| 3 | S01, S07, S08, explicit instantiations | default member initializers; the destructor gone; the copy operations kept, written once; `explicit`; the instantiations out | preserved | `explicit`: the 3 derived constructors construct directly | A |
| 4 | M02, n-cube | the n-cube direct: bits, XOR neighbours, no temporary array, no `pow` | preserved, vertex for vertex | — | B |
| 5 | C05, warnings | `[[nodiscard]]`, casts | preserved | — | C |
| 6 | L | `PRINTERR`, `nullptr`, `using`, the stray output, the markers | messages on stderr | — | D |
| 7 | D | `\file`, class (ownership, scene membership, copies and slicing, no moves), members | — | — | E |
| 8 | — | the contract; copies' membership | — | — | F |

Frame time: scenes 2 and 0 (every object of both is one of these).
