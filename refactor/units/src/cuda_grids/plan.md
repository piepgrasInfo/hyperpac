# Refactoring plan: src/cuda_grids

Files: `src/cuda_grids.cu`. Classes: none.
Snapshot `before` taken 2026-10-02T23:06:31 @ 3af6b4f (dirty tree: 4 files).

| | before |
| --- | ---: |
| audit score (high / medium / low) | 16 (1 / 1 / 9) |
| public members documented | 0 / 0 |
| compiler warnings in the target files | 410 |
| clang-tidy diagnostics | 0 |
| doxygen warnings | 2 |
| tests referencing the unit | none |

Refactored with `src/grids` as one unit: the device members of SphericalGrid and EllipticalGrid belong to the grid hierarchy, whose ownership changes in all
three files at once. The findings, the plan and the gate's decisions are in `refactor/units/src/grids/plan.md`;
the before-numbers above are this file's share.
