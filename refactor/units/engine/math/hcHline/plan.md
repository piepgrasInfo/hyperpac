# Refactoring plan: engine/math/hcHline

Files: `engine/math/hcHline.h`, `engine/math/hcHline.cpp`. Classes: hcHLineFlat.
Snapshot `before` taken 2026-09-27T00:55:57 @ c694ae5 (dirty tree: 1 files).

| | before |
| --- | ---: |
| audit score (high / medium / low) | 18 (0 / 5 / 8) |
| public members documented | 0 / 8 |
| compiler warnings in the target files | 7 |
| clang-tidy diagnostics | 26 |
| doxygen warnings | 11 |
| tests referencing the unit | tests/test_hcHline.cpp:17 |

Call sites: `engine/hcDFragment2D` (`hcDHypLineSeg2D` derives from it and draws it). 26 + 178 lines; no tests.

## What this unit is

`hcHLineFlat`: a geodesic of the Poincaré disc through two points — an arc of a circle orthogonal to the unit
circle (`pos`, `radius`, end angles `phi_i`/`phi_f` seen from the centre, the counterclockwise arc between them
the one inside), or a diameter, signalled by `radius == 0`, whose `phi_i`/`phi_f` are then *line parameters*.

## Defects (confirmed by the characterization tests)

| id | where | what |
| --- | --- | --- |
| **L1** | `cpp:51` | the straight-line test divides by `|a||b|`: with a point at the origin, 0/0, NaN, the test fails and the general construction runs with a null vector — an "arc" (1) of radius 0 at the origin, both ends at pi/2. The diameter branch written for this case is unreachable. |
| **L2** | `h:11-12` | `phi_i`/`phi_f` have no initialiser: a construction whose `init` fails early (a point outside the disc) leaves them indeterminate. Fixed by pass A's default member initialisers. |
| **L3** | `cpp:142-153` | the end angles are `acos(x / (radius + num_eps))`; the guard biases them near 0 and pi by up to ~7E-4 rad — an end at exactly 0 comes out 2 pi - 6.9E-4. |

## Decided, 2026-09-27

L1 and L3 fixed, each in its own commit. L1 keeps the old collinearity threshold exactly — it multiplies by
`|a||b|` instead of dividing, and sends a zero-length point to the diameter branch; a cross-product test would
change which nearly-collinear pairs are diameters. L3: `atan2`, mapped to [0, 2 pi) as the two acos branches
were.

## The plan

| # | change | pass |
| --- | --- | :-: |
| 1 | tests (done, `a849c43`) | tests |
| 2 | L1, L3 | fixes |
| 3 | rule of zero, `phi_i{}`/`phi_f{}` (L2), `explicit` if the build agrees | A |
| 4 | const, guard, C headers, the commented-out include, float narrowing explicit | C + D |
| 5 | `\file`, class doc (the two shapes of a geodesic and what `phi` means in each), members | E |
