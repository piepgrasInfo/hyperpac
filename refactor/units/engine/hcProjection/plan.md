# Refactoring plan: engine/hcProjection

Files: `engine/hcProjection.h`, `engine/hcProjection.cpp`. Classes, base first: `hcProjection<dim>` (a
(dim+1)² matrix and its clipping planes); `hcOrthographicProjection3D`, `hcPerspectiveProjection3D`,
`hcPerspectiveProjection4D` on it; `hcProjectionStereo` (the sphere's stereographic projection, a 4×4 matrix of
its own). Plus the free function `stereoProj`, declared and never defined.
Snapshot `before` taken 2026-09-28 @ cd5cbde. Level 5 (Rendering / GL) of the dependency map, its base unit:
`engine/hcCamera` holds these projections, `engine/hcLightSource` builds on the camera.

| | before |
| --- | ---: |
| audit score (high / medium / low) | 75 (1 / 21 / 28) |
| public members documented | 18 / 60 |
| compiler warnings in the target files | 59 |
| clang-tidy diagnostics | 130 |
| doxygen warnings | 67 |
| tests referencing the unit | none |

Call sites (`usages.py`): `hcPerspectiveProjection3D` in 9 files — every camera (`engine/hcCamera`), the
applications' perspectives (`engine/application.h`, 7 members), `hcLightSource`, `instrument`, `magMapping`,
`pfssSolution`; `hcPerspectiveProjection4D` in 4 — `hcCamera4D`, `negotiator.cpp:29`
(`identityProjection4D`); `hcProjectionStereo` in 5 — the spherical Delaunay triangulation, `testEnv`.
**`hcOrthographicProjection3D` and `stereoProj`: none** (parked). Read from outside: `fov`, `top`, `bottom`
(`hcCamera.cpp:246-251`), `near`, `top`, `bottom` (`hcSSObjects.cpp:115-119`); `changeFOV` —
`hcCamera::scroll` (the mouse-wheel zoom, `hcCamera.cpp:246`) and `InterplanetaryMagField::screenshotCompilation`
/ `coverImageAndExit` (`interpMagField.cpp:991-1121`, `:1417`). `hcProjection.cpp` includes
`engine/negotiator.h` for the global `aspectRatio` (`float &`, bound in `main.cpp:47` and
`tests/support/globals.cpp:33`); `negotiator.h` includes this header for `identityProjection4D`.

## Findings that decide the plan

- **S01 medium** ×4 — confirmed: every class writes a copy constructor, assignment and destructor, none owns
  anything. Rule of zero — which is also what makes a copy a copy (PR2 below): the hand-written copy
  constructors recompute the matrix from the planes, the 3D assignment leaves `fov` behind, the 4D one
  recomputes.
- **S07 medium** — `hcProjectionStereo::init()`: confirmed as two-phase; the value constructor delegates to it
  and the Delaunay triangulation default-constructs one and calls `init()` later
  (`src/delaunayTriangulationSpherical.h:39`). `init()` stays public (its caller outside); the default
  constructor as the gate decides.
- **C01 medium** — `project`, both `dump`s: confirmed.
- **M05 medium** — the four `(float)4/3` casts: confirmed.
- **L13 medium** — `hcOrthographicProjection3D()` calls `exit(1)`: confirmed; no caller.
- **D01/D04 medium** — confirmed: no `\file`, no class blocks, 42 of 60 public members undocumented.
- **T01 high** — no tests: the matrices are pure arithmetic, testable without GL.
- **Read, not audited:** the named plane members (`left` … `far`, `ana`, `kata`) mirror `planes` and are
  rewritten from it by every `update()` — two copies of one state; `minFOV`/`maxFOV` are file-scope `const
  float`s; `stereoProj` is declared and its definition commented out (it uses a `projMat` that exists nowhere);
  the 4D value constructor's `msg` parameter is unused; the include guard is `PROJECTIONS_H`.

### Bugs found while reading (each its own item, test first — the gate decides)

| id | where | what |
| --- | --- | --- |
| PR1 | `cpp:343-359` | `hcPerspectiveProjection3D::changeFOV` computes the width change for the horizontal field of view, then applies it multiplied by the global `aspectRatio` horizontally and unscaled vertically. With a square window it is exact; otherwise it overshoots, and a large change turns the frustum inside out. From the default frustum at 16:9, `changeFOV(0.001)` (clamped to 5°) ends at **-105°** — width and height negative, the image rotated by 180° — and `changeFOV(0.23)` from there does not reach 13.2°; at 4:3 one mouse-wheel step changes the view by 1.33× the intended 0.02 rad, at 16:9 by 1.76×. `screenshotCompilation` sets `camera.right = -x`, `camera.up = -y` right after its `changeFOV` calls — a 180° roll that undoes the flip. |
| PR2 | `cpp:208-212`, `:294-319`, `:422-447` | a copy is not a copy: the copy constructors (all three) and the 4D assignment recompute the matrix from the planes, the 3D assignment copies the matrix but leaves `fov` stale (the next `changeFOV` starts from the wrong angle). A projection whose matrix was set directly is lost on copying: `negotiator.cpp:316-319` loads the identity into `identityProjection4D` and assigns it to `identityCamera4D.projection` — which gets the frustum, not the identity; `identityCamera4D` is hcDFragment3D's default 4D camera (`hcDFragment3D.h:255`). |
| PR3 | `cpp:473-494` | `hcPerspectiveProjection4D::changeFOV` changes the named members and then calls `update()`, which overwrites them from `planes`: it has no effect. No caller. |
| PR4 | `h:114-116`, `cpp:195-206` | `hcOrthographicProjection3D`'s value constructor is declared `(near, far, left, right, bottom, top)`, like the perspective ones, and defined `(left, right, bottom, top, near, far)`: a caller following the header gets a different box. No caller. |
| PR5 | `cpp:82-83` (`init`) | found documenting the class (pass E): the projection's centre is centre − tangent point, the antipode only for a sphere at the origin; for any other centre the tangent point does not land at (0, 0) and every radius is wrong. The only caller passes the origin. |
| — | `h:80`, `cpp:69-80` | found documenting the class: the public `tangentPoint` is never set — `init()` keeps the computed point in a local. |

## Plan

| # | Findings | Change | Behaviour | API / call sites | Pass |
| --- | --- | --- | --- | --- | --- |
| 1 | T01 | characterization tests: the matrices against the OpenGL formulas, `fov`, `changeFOV` (current behaviour; PR1 pinned), copies, the stereographic projection of known points; `aspectRatio` set by the test | — | — | tests |
| 2 | PR1–PR4 | as the gate decides, each its own commit with its test | changed (decided) | none | fix |
| 3 | S01, S07, L13 | rule of zero everywhere; default member initializers; the default constructors as decided; `override` n/a | preserved (after PR2) | per gate | A |
| 4 | M05 | the casts; `std::array`/`Vec` unchanged | preserved | none | B |
| 5 | C01 | `const` `project`, `dump`s; `[[nodiscard]]`; conversions spelled out; tidy's const pass | preserved | const added only | C |
| 6 | cleanup | `minFOV`/`maxFOV` `constexpr` in an anonymous namespace; `printf` errors → `PRINTERR`; C headers → C++; commented-out code; the parked `stereoProj` and `msg` as decided; the guard `HCPROJECTION_H` | preserved | per gate | D |
| 7 | D01, D04 | `\file`, class blocks (row-major, OpenGL clip conventions, `planes` as the state and the named members as its mirror, the global `aspectRatio`, units), every public member | — | — | E |
| 8 | — | contract tests: `static_assert`s (trivially copyable where it holds, nothrow moves), copies equal | — | — | F |

## Behaviour changes proposed

- PR1: `changeFOV` sets the requested (clamped) horizontal field of view exactly, by scaling the frustum about
  its centre — its own aspect kept, the global `aspectRatio` no longer read. With a square window nothing
  changes. The zoom per wheel step becomes 0.02 rad at every aspect; `screenshotCompilation` and
  `coverImageAndExit` get the fields of view they ask for — and their `right`/`up` negations, which undo the
  flip, then roll their images by 180°: recorded in BUGS.md for src/interpMagField's unit.
- PR2: copies are exact (rule of zero): `identityCamera4D.projection` becomes the identity.
- PR3, PR4 (no caller): 4D `changeFOV` changes the planes; the orthographic constructor follows its declaration.

## Deferred, with reason

- The named plane members stay public — `hcCamera` and `hcSSObjects` read them; documented as `planes`' mirror.
- The global `aspectRatio` in the default constructors — the engine's window state; documented.
- The interpMagField screenshot routines' camera setups (after PR1) — src/interpMagField's unit.

## Questions for the user

1. Which of PR1–PR4 to fix.
2. The two default constructors: `hcOrthographicProjection3D()` exits, `hcProjectionStereo()` prints "not
   implemented" and leaves a zero matrix.
3. The parked `stereoProj` declaration with its commented-out definition, and the 4D constructor's unused `msg`.

## Decisions (asked 2026-09-28, answered)

1. Fix all of PR1–PR4, each its own commit with its own test.
2. `hcOrthographicProjection3D()` is deleted (a box needs its planes); `hcProjectionStereo()` is defaulted — a
   zero matrix, documented as "call `init()` first", without the message.
3. The parked `stereoProj` declaration (with its commented-out definition) and the 4D constructor's unused
   `msg` are **kept**, documented: the declaration as not defined, `msg` as ignored.

4. PR5 (asked on its own, 2026-09-28): fix — the centre is the antipode, 2 centre − tangent point.
5. `tangentPoint` (asked with PR5): `init()` sets it.

## Risks

- Every camera renders through these matrices: the tests compare each one with the textbook formula, and the
  full suite (hcCamera, hcStarSystem, the applications) must stay green.
- PR1 changes what the user sees when zooming at a non-square window, and the two screenshot routines' output.
