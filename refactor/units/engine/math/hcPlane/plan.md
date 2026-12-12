# Refactoring plan: engine/math/hcPlane

Files: `engine/math/hcPlane.h`, `engine/math/hcPlane.cpp`. Classes: hcPlaneND, hcPlane3D.
Snapshot `before` taken 2026-09-26T21:34:44 @ b747c14.

| | before |
| --- | ---: |
| audit score (high / medium / low) | 29 (1 / 9 / 6) |
| public members documented | 5 / 12 |
| compiler warnings in the target files | 6 |
| clang-tidy diagnostics | 12 |
| doxygen warnings | 18 |
| tests referencing the unit | none |

Call sites: `engine/hcDFragment3D` (`hcDPlane3D` derives from it), `src/instrument.cpp` (near and far
planes from three points), `src/delaunayTriangulationUtils.cpp` (`DelPoint::isLeftOf`, planes through the
origin), `engine/math/hcLine` (`intersectsPlane3D`), `engine/testEnv.cpp`. 41 + 118 lines, no tests.

## What this unit is

`hcPlane3D`: a plane as a point and a unit normal, built from the two or from three points.
`hcPlaneND`: an empty class — no members, no users.

## Findings

- [x] **S01/S07** — hand-written copy constructor and assignment, and the `initNULL`/`clear`/`init`
      triad over two `Vec3D`s that own nothing: rule of zero, default member initialisers. `clear()` and
      `initNULL()` are public; built without them, **no caller** breaks.
- [x] **S02** — `hcPlane3D(const Vec3D &pos = …, const Vec3D &normal = …)` is callable with one argument,
      so a `Vec3D` converts to a plane silently. Built `explicit`: no caller relies on it.
- [x] **C01** — `operator==` is non-const.
- [x] **L** — guard `PLANES_H`, `printf` messages naming a function `set` that no longer exists, an
      unused `angle`, 13 lines of debug output after an `exit`.

## Defects found by reading

| id | where | what |
| --- | --- | --- |
| **P1** | `cpp:73-99` | `init(p0, p1, p2)` with **collinear points prints debug output and calls `exit(1)`**: a geometry helper ends the program. The error-and-`return false` path written after it is unreachable. `DelPoint::isLeftOf` builds planes through the origin and two points, so two points in line with the origin end the application. |
| **P2** | `cpp:64-108` | the collinearity test asks whether p2 lies on the line through p0 along p1 - p0 (`hcLine<3>::intersectsP`); when **p0 == p1** that line has no direction, the test answers "not collinear", the cross product is null, `normalize` prints an error — and `init` returns **true** with a null normal. |
| **P3** | `cpp:43-47` | `operator==` is a stub: it prints "not implemented" and returns `false` for every pair, itself included. No caller. |

In callers, for their units: `hcDPlane3D::operator=` (`engine/hcDFragment3D.cpp`) calls **itself** —
infinite recursion on any assignment; latent, since `hcDPlane3D` is only ever `new`ed. And
`engine/testEnv.cpp:1185`, `hcPlane3D plane0();`, declares a function, not a plane.

## The plan

| # | findings | change | behaviour | API | pass |
| --- | --- | --- | --- | --- | :-: |
| 1 | T01 | `tests/test_hcPlane.cpp`: point and normal (normalised), a null normal refused, three points (normal (p1-p0)x(p2-p0) normalised, pos p0), the copy; P1 pinned as a death test, P2 and P3 pinned | — | — | tests |
| 2 | P1, P2 | per question 1 | per answer | 0 | fix |
| 3 | P3 | per question 2 | per answer | 0 | fix |
| 4 | S01, S07, S02 | rule of zero, `Vec3D pos{}`, `normal{0, 0, 1}`; `clear`/`initNULL` go; `explicit` | preserved | 2 members removed, 0 callers | A |
| 5 | C01, C05 | const, `[[nodiscard]]` on `init` | preserved | additive | C |
| 6 | L | guard, messages through `PRINTERR`? — no: this header is below hcTools; `printf` stays, with correct names; the unused `angle` | output only | 0 | D |
| 7 | D | `\file`, class docs, members | — | — | E |
| 8 | — | `hcPlaneND` per question 3 | — | — | — |

## Questions

1. P1 and P2: return `false` with an error instead of `exit(1)`; and refuse coincident points the same way.
2. P3: implement `operator==` (same plane: parallel normals, the positions' difference in the plane), keep the
   documented stub, or remove it.
3. `hcPlaneND`, the empty class: keep as a documented placeholder, or remove.

## Decided, 2026-09-26

1. **P1 and P2 fixed**: collinear and coincident points are reported and `init` returns `false`, the plane
   left as it was.
2. **P3: `operator==` implemented**, const: equal when the normals are parallel (either sign) and the
   difference of the two points lies in the plane, within `num_eps`.
3. **`hcPlaneND` kept**, documented as an empty placeholder.
