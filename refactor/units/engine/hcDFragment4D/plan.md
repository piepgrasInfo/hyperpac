# Refactoring plan: engine/hcDFragment4D

Files: `engine/hcDFragment4D.h`, `engine/hcDFragment4D.cpp`. Classes: hcDFragment4D, CubeSimple4D.
Snapshot `before` taken 2026-09-29T12:21:24 @ 72108c6.

| | before |
| --- | ---: |
| audit score (high / medium / low) | 35 (1 / 10 / 10) |
| public members documented | 4 / 14 |
| compiler warnings in the target files | 6 |
| clang-tidy diagnostics | 82 |
| doxygen warnings | 16 |
| tests referencing the unit | none |

Call sites: `CubeSimple4D` in scene 1 (`test3Dapp::init`, `engine/application.cpp:128`: the tesseract, projected by
`hcDProjected4DObject` into a 3D fragment); `hcDFragment4D` as `hcDProjected4DObject::original`
(`engine/hcDFragment3D.h:250`, projected at `hcDFragment3D.cpp:1015-1026`) and in `hcDObject4D::init`.

## Findings that decide the plan

- **T01 high** — no tests. A 4D fragment is not uploaded (hcDFragmentND's 4D `initGL` reports it), but
  `createFragmentByArrayTF` calls into GL: the headless context.
- **Two transformations.** `hcDFragment4D` declares `Matrix5x5 TFfrag` (hcFloat), hiding hcDFragmentND's
  `MatrixNxN<5, float> TFfrag`. The projection uses the derived one (`original.TFfrag * pos`, `hcDFragment3D.cpp:1019`);
  the base's stays the identity, is what `dump()` prints and what `clear()` resets. The default constructor leaves the
  derived one the zero matrix and prints "TFfrag not loaded" to stdout on every construction — each
  `hcDProjected4DObject` makes one for its `original`. (Gate.)
- **S01/S02/S07** — forwarding copy constructor and assignment, empty destructors (rule of zero, as hcDFragment2D);
  `init(n, m)` and `CubeSimple4D::init(length)` called only by the constructors; `CubeSimple4D(hcFloat)` not
  `explicit`; `sideLength` public, set only by `init`.
- **Bug: `CubeSimple4D` leaks** the vertex array `createSimpleNCube_new` makes for it (`:93`, `:96`) — 16
  `Vec<4, hcFloat>` per cube; the index array is adopted by the fragment, the vertex array copied into
  `VecVertexData4D`s and forgotten. (Gate.)
- **`CubeSimple4D::init`** also allocates the fragment's arrays with `hcDFragment4D::init` for
  `createFragmentByArrayTF` to free at once (as hcDFragment2D's makers did), and prints "create_new" and "create
  fragment" to stdout. `TFfrag.scale(sideLength)` scales the homogeneous entry too (the projection divides by
  component 3 afterwards: for the tesseract, side 1, it makes no difference; left as it is).
- **The commented-out `Cube4D::set`** (`:143-541`, 400 lines, "DEPRECATED! Cube4D: Do not use this class!",
  "some faces seem to be missing. Only use these numbers here for debugging purposes"). The downcast BUGS.md records
  at `hcDFragment4D.cpp:158` is inside it; its live twin, `hcDFragment3D.cpp:1018`, casts `VecVertexData4D` to
  `VecVertexData4D` since FN2 — no downcast left. (Gate.)
- **L** — `using namespace std` and `<iostream>` for the debug output; `printf` + `exit(1)` when
  `createFragmentByArrayTF` fails, which it does only without vertices (a hypercube has 16).
- **D** — no `\file`, 10 of 14 public members undocumented.

## Decided at the gate (2026-09-29)

- **F4D1** — one transformation, the base's: hcDFragment4D's own `Matrix5x5 TFfrag` removed; the projection's line
  compiles unchanged; the default the identity; the "TFfrag not loaded" line gone.
  **Revised the same day**, when the build found `application.cpp:214-215`: scene 1 turns the tesseract every frame
  by multiplying into that double matrix. Asked again, decided: the base's float matrix, with the turning kept in a
  double `Matrix5x5` of test3Dapp's own, set into the fragment each frame — no rounding accumulated in float.
- **F4D2** — `CubeSimple4D` frees the vertex array it copied; a test LeakSanitizer fails without the fix.
- **The commented-out `Cube4D::set`** deleted in pass D (git keeps it); the BUGS.md row closed with the finding.

## Plan

| # | Findings | Change | Behaviour | API / call sites | Pass |
| --- | --- | --- | --- | --- | --- |
| 1 | T01 | characterization tests: the default fragment, the tesseract's vertices, colours, indices, draw options, transformation; copies | — | — | tests |
| 2 | gate | as decided | as decided | — | fixes |
| 3 | S01, S02, S07 | rule of zero; constructors construct; `explicit`; `sideLength` private with a default | preserved | none outside | A |
| 4 | — | no allocation before `createFragmentByArrayTF` | preserved | — | B |
| 5 | warnings | casts, literals | preserved | — | C |
| 6 | L | the debug output, `using namespace std`, the unreachable `exit(1)` | stdout quieter | — | D |
| 7 | D | `\file`, classes, members | — | — | E |
| 8 | — | the contract | — | — | F |

Frame time: scene 1 (the tesseract, projected when updated) and scene 2, by A/B against the state before the unit.
