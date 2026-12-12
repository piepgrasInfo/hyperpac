# Refactored: src/cuda_laplaceSolver

## src/cuda_laplaceSolver — before → after

| | before | after |
| --- | ---: | ---: |
| audit score | 5 | 3 |
| high / medium / low | 0 / 1 / 3 | 0 / 1 / 1 |
| public members documented | 0 / 0 | 0 / 0 |
| compiler warnings (target files) | 0 | 0 |
| compiler warnings (other headers) | 8 | 1 |
| clang-tidy diagnostics | 0 | 0 |
| doxygen warnings | 3 | 2 |
| tests referencing the unit | 1 | 2 |

before: 2026-10-04T18:23:04 @ 7010063 (dirty tree: 10 files)
after: 2026-10-05T00:04:44 @ 07e1891 (dirty tree: 8 files)

### Audit findings by id

| id | before | after |
| --- | ---: | ---: |
| L04 | 1 | 1 |
| L06 | 1 | 0 |
| M02 | 1 | 1 |
| M04 | 1 | 0 |

### Compiler warnings in the target files: 0 fixed, 0 new, 0 unchanged

### doxygen by category

| category | before | after |
| --- | ---: | ---: |
| config | 2 | 2 |
| other | 1 | 0 |

## What changed

Part of the laplaceSolver unit; the passes, the fixes (LS4, LS5 here), the deferred LS2 and the verification are in
`refactor/units/src/laplaceSolver/report.md`. In this file: the destructor's free reporting its own status (LS4), the
lower boundary's sine in double (LS5), the parked spheric kernel and the kernel's old schemes marked, their `/*/`
toggles plain comments; LS2 marked; the casts; the kernels documented; `getMaxIncrement` for the error check.

The snapshot's 20 errors are clang's, not the file's: `HC_HOST_DEVICE` is keyed on `__NVCC__` (plan.md). nvcc compiles
it without a warning.
