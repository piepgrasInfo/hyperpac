# Refactoring plan: engine/math/hcLine

Files: `engine/math/hcLine.h`, `engine/math/hcLine.cpp`. Classes: hcLine, hcLine2D, hcLine3D.
Snapshot `before` taken 2026-09-26T23:26:02 @ c754efa.

| | before |
| --- | ---: |
| audit score (high / medium / low) | 40 (1 / 10 / 15) |
| public members documented | 17 / 28 |
| compiler warnings in the target files | 14 |
| clang-tidy diagnostics | 56 |
| doxygen warnings | 53 |
| tests referencing the unit | none |

Call sites: `engine/math/hcHline` (2D intersections), `engine/math/hcPlane` (`intersectsP`), `engine/hcDFragment2D`,
`src/instrument.cpp` (`intersectsPlane3D`, near and far view planes), `src/pfssSolution.cpp` and `src/magMapping.cpp`
(`intersectsSphere3D`, pixels onto the sun), `src/magline.cpp` (`getIntersectionsWithSphere`), `engine/testEnv.cpp`.
362 + 281 lines, no tests.

## What this unit is

`hcLine<dim>`: a line `pos + lambda * dir`, with point and line intersection and projection. `hcLine2D` builds it
from a point and a direction; `hcLine3D` from **two points** (dir = p1 - p0) and adds plane and sphere intersections.

## Defects found by reading

| id | where | what | reach |
| --- | --- | --- | --- |
| **H1** | `h:68-72` | the default constructor prints "should not be used!" — and `hcLine2D`'s own constructors call it, as does `hcDLineSeg2D`'s | every 2D line built prints it |
| **H2** | `h:159-188` | `intersectsL` sets up `pos + l dir = l.pos + m l.dir` as a `dim` x 3 matrix for `solveSLE`, which needs an augmented system (`cols == rows + 1`): right in 2D, wrong in 3D — two lines crossing at the origin come back "identical" (2), skew lines "intersecting" (1) at `pos` | latent: the callers (`hcHline`) are 2D |
| **H3** | `h:206-207` | `createLineThroughPoints` calls `direction.minus(point1)`; `Vec` has no `minus`, so the member template **cannot be instantiated** | none can call it |
| **H4** | `cpp:97-144` | `intersectsSphere3D` does its arithmetic in `float`: seen from 1 AU the discriminant is a difference of terms five orders of magnitude apart, and float's seven digits lose ~0.3% of it — which decides hit or miss near the limb | live: pixel-to-sun mapping in `pfssSolution`, `magMapping` |
| **H5** | `cpp:209-224` | `getIntersectionsWithSphere` pushes its points just inside or outside the sphere by setting their radius in spherical coordinates **about the origin**, not about `sphere.pos` | wrong for a sphere off the origin; `magline.cpp` |
| **H7** | `cpp:126-128` | unqualified `isnan`, which only nvcc's CUDA headers put in the global namespace: **the file does not compile without `-DCUDA`** — the shape V1 had in hcVec | build only |
| **H6** | `cpp:157` | `intersectsPlane3D` decides "the line lies in the plane" by `normal * (pos - plane.pos) < 1E-6` — **no `fabs`**: a line parallel to the plane on its negative side is reported as lying in it | live: `instrument.cpp`'s near/far planes |

Also: rule of zero on three classes (hand-written copy/assign/destructors, `hcLine2D`'s copy constructor assigning a
second time), `getIntersectionsWithSphere` annotated device-callable and host only (6 nvcc warnings), non-const
`intersectsSphere3D`/`intersectsPlane3D`/`getIntersectionsWithSphere`, unused `getInsidePos` in `intersectsSphere3D`,
commented-out code, guard `lines_h`.

## The plan

| # | findings | change | behaviour | pass |
| --- | --- | --- | --- | :-: |
| 1 | T | `tests/test_hcLine.cpp`: construction of all three, `getPos`, `pointProjection`, `intersectsP`, 2D `intersectsL` (one point, parallel, identical), plane and sphere intersections; H1, H2 (3D), H4, H5, H6 pinned | — | tests |
| 2 | H1, H4, H5, H6 | per question 1 | per answer | fixes |
| 3 | H2 | per question 2 | per answer | fix |
| 4 | S01, H3 | rule of zero ×3; `createLineThroughPoints` made instantiable (`-=`) — it cannot have callers today | — | A |
| 5 | C | const members, `[[nodiscard]]` on the pure ones | — | C |
| 6 | D | `HC_HOST_DEVICE` off `getIntersectionsWithSphere` (nvcc verifies), guard, commented-out code, messages | — | D |
| 7 | E | `\file`, the three classes (the two constructions: point+direction vs two points), members | — | E |

## Decided, 2026-09-26

1. **Fixed**: H6 (plane test without `fabs`), H5 (sphere intersection about the origin), H1 (the constructor
   message) — each in its own commit, with a test that pins the old behaviour first.
2. **H4 left open**: `intersectsSphere3D` keeps its float arithmetic. A test documents the precision it loses;
   `BUGS.md` records it.
3. **H2: `intersectsL` implemented for dim > 2** — the closest points of the two lines from the 2x2 normal
   equations; the 2D path stays exactly as it is.
4. H3 (uninstantiable `createLineThroughPoints`) and H7 (`isnan` without `-DCUDA`) are fixed within the passes:
   one cannot be called today, the other is build-only.
