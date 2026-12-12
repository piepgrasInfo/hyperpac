# Refactoring plan: engine/hcCamera

Files: `engine/hcCamera.h`, `engine/hcCamera.cpp`. Classes, base first: `hcCameraND<dim>` (the view matrix — the
inverse of the camera's orientation — with the position and both orientation matrices); `hcCamera3D` and
`hcCamera4D` on it, each with its projection (engine/hcProjection, done) and its direction vectors.
Snapshot `before` taken 2026-09-28 @ 8739816. Level 5 (Rendering / GL); `engine/hcLightSource` builds on it.

| | before |
| --- | ---: |
| audit score (high / medium / low) | 49 (1 / 10 / 24) |
| public members documented | 29 / 38 |
| compiler warnings in the target files | 26 |
| clang-tidy diagnostics | 44 |
| doxygen warnings | 33 |
| tests referencing the unit | none |

Call sites (`usages.py`): `hcCamera3D` in 22 files — every 3D scene (`hcScene3D.h`), the star system, the
applications, spacecraft, instruments, the magnetic-field and EUV code; `hcCamera4D` in 5 —
`hcDFragment3D` (a 4D→3D projection's camera, `identityCamera4D` its default), `negotiator`, `application`.
Used from outside: `lookat` (28), `translate`, `roll` (3: `application.cpp:783,842`, `visMagfield.cpp:103`),
`control` (3: `hcStarSystem.cpp:190`, `application.cpp:233`, `visMagfield.cpp:668` — the mouse and keyboard
steering), `update`, `setPos`, `projection`, `up`, `right`, `pos`. **No caller:** `hcCamera3D::copy` (declared,
never defined), `setProjection` (both), `yaw`/`pitch` (only through `control`), `hcCamera4D::copy`,
`hcCamera4D::lookat` (empty), the one-argument `hcCamera4D` constructor (see CA2).

## Findings that decide the plan

- **S01 medium** ×3 — confirmed: all three write copies and assignments owning nothing; `hcCamera3D`'s copy
  constructor default-constructs everything and then assigns — its default projection reads the global aspect
  ratio and prints a warning when it is 0, on every copy. And `const double zoomSensitivity` is a const
  member, which deletes the implicit assignment: it becomes `static constexpr` (it is not per camera; it
  shadows an unused global of the same name, `negotiator.cpp:34`). Rule of zero.
- **S02 medium** ×3 — confirmed: the defaulted constructors convert a projection to a camera implicitly;
  `explicit`.
- **C01 medium** — `hcCamera3D::dump`: confirmed. `hcCameraND::update` (empty, hidden by the derived ones) and
  `hcCamera4D::lookat` (empty): dismissed — they are placeholders, not readers.
- **D01 medium** — confirmed: 9 of 38 public members undocumented; no `\file`.
- **T01 high** — no tests: the camera is matrix arithmetic, and `control()` reads GLFW's input, which a test
  binary can supply (the input seam of `tests/test_drawfunc.cpp`).
- **Read, not audited:** `update()` normalises `up` and `back` but never `right` — measured, not a defect: after
  20 000 mixed rotations `|right|` is 1 ± 1e-4, float precision (the rotations preserve length); the 4D
  constructors do not call `update()` ("TODO: this should be active, though something nasty happens"), so a 4D
  camera's matrix is the identity until someone does — documented; `control()` tests the left mouse button
  twice (see the questions); commented-out debugging and an old 4D `update()` in the source.

### Defects found while reading (each its own item, test first — the gate decides)

| id | where | what |
| --- | --- | --- |
| CA1 | `cpp:342-347` | `hcCamera4D::copy(cam)` copies the projection and the base part, not `up`, `right`, `over`: the next `update()` builds the other camera's position with this camera's directions. No caller. |
| CA3 | `cpp:249` | `control()` pans while `left button || left button` is pressed: the second test was meant for another button. |
| CA2 | `h:173-177` | `hcCamera4D(const hcPerspectiveProjection4D &)` can never be called: `hcCamera4D(proj)` is ambiguous with `hcCamera4D(proj, pos = …)`. No caller (it would not compile). |

## Plan

| # | Findings | Change | Behaviour | API / call sites | Pass |
| --- | --- | --- | --- | --- | --- |
| 1 | T01 | characterization tests: the view matrix of positions and orientations, `lookat` (the target on the camera's −z axis), `translate` in the camera's frame, `yaw`/`pitch`/`roll` (signs pinned), `update` keeping the frame orthonormal, `control` through the input seam (keys, cursor, wheel, the pan button), copies, the 4D camera's matrix | — | — | tests |
| 2 | CA1, CA2 | as the gate decides | changed (decided) | none | fix |
| 3 | S01, S02 | rule of zero; `zoomSensitivity` `static constexpr`; `explicit` | preserved (no warning on copy) | none expected | A |
| 4 | — | the rotations' three copies of one computation → one helper | preserved | none | B/C |
| 5 | C01 | `dump() const`; `lookat`'s parameter no longer shadows `pos`; casts; tidy's const pass | preserved | const added | C |
| 6 | cleanup | `printf` stays in `dump()`; commented-out code as decided; `typedef` → `using`/gone; `"stdio.h"` → `<cstdio>`; the pan condition as decided | preserved | none | D |
| 7 | D01 | `\file`, class blocks (the view matrix convention, the frame vectors, the global input), every member | — | — | E |
| 8 | — | contract tests: trivially copyable, `explicit` | — | — | F |

## Questions for the user

1. CA1 (4D `copy` copies a part): fix or not.
2. The parked leftovers: `hcCamera3D::copy` (declared, never defined), the uncallable one-argument `hcCamera4D`
   constructor (CA2), the empty `hcCamera4D::lookat` and the old commented-out 4D `update()`.
3. `control()` tests the left mouse button twice for panning — the second was probably meant to be another
   button: which?

## Decisions (asked 2026-09-28, answered)

1. CA1: fix — `copy()` copies everything, as the assignment does.
2. Parked: `hcCamera3D::copy` (declared, never defined) and the uncallable one-argument `hcCamera4D` constructor
   (CA2) are removed; the empty `hcCamera4D::lookat`, its commented-out attempt and the old commented-out 4D
   `update()` are kept, documented.
3. CA3: the camera pans with the left **or the right** button — a behaviour change, its own commit and test.

## Risks

- Every 3D view goes through `update()` and the rotations: the tests pin the matrices and signs before any edit,
  the full suite (the star system, the applications) must stay green, and a hash over every numeric output
  checks each pass.
