# Refactoring plan: engine/math/hcSphere

Files: `engine/math/hcSphere.h`, `engine/math/hcSphere.cpp`. Classes: hcSphere.
Snapshot `before` taken 2026-09-27T00:51:23 @ e492a0d.

| | before |
| --- | ---: |
| audit score (high / medium / low) | 11 (0 / 3 / 5) |
| public members documented | 5 / 7 |
| compiler warnings in the target files | 0 |
| clang-tidy diagnostics | 3 |
| doxygen warnings | 8 |
| tests referencing the unit | tests/test_hcLine.cpp:15 |

Call sites: `engine/math/hcLine` (sphere intersections), `engine/hcDFragment3D` (`hcDSphere3D` derives from it),
`src/magline.cpp`, `engine/testEnv.cpp`. 69 lines, all in the header; no tests.

## What this unit is

`hcSphere<dim>`: an `hcCircle<dim>` by another name — every member forwards to the base. The name is what
`hcLine3D`'s sphere intersections take.

## Findings

- **S01** — copy constructor, destructor and assignment written out to forward to the base: rule of zero.
- `init(pos, float radius)` takes a `float` where the base takes an `hcFloat` — the radius is a float
  either way (H4's family); the signature is kept.
- guard `SPHERES_H`; no class documentation beyond one line.

No defects; nothing changes behaviour, no call site changes. No questions.

## The plan

| # | change | pass |
| --- | --- | :-: |
| 1 | `tests/test_hcSphere.cpp`: construction, copy, `init`, `dump`, use as an `hcCircle` | tests |
| 2 | rule of zero; guard | A + D |
| 3 | docs | E |
