# Refactoring plan: src/cuda_laplaceSolver

Files: `src/cuda_laplaceSolver.cu`. Classes: none.
Snapshot `before` taken 2026-10-04T18:23:04 @ 7010063 (dirty tree: 10 files).

| | before |
| --- | ---: |
| audit score (high / medium / low) | 5 (0 / 1 / 3) |
| public members documented | 0 / 0 |
| compiler warnings in the target files | 0 |
| clang-tidy diagnostics | 0 |
| doxygen warnings | 3 |
| tests referencing the unit | tests/test_grids.cpp:1121 |

Part of the laplaceSolver unit: the GPU half of LaplaceSolver - its kernels and its device members. The plan, the
findings (LS2, LS4, LS5, the parked spheric kernel) and the decisions are in `refactor/units/src/laplaceSolver/plan.md`.

The snapshot's 20 errors are clang's (tu.py checks CUDA through clang): `HC_HOST_DEVICE` is keyed on `__NVCC__`, which
clang does not define, so the kernels' calls to the grid's accessors look like host calls. nvcc compiles the file
without one. Deferred: `engine/hcHostDevice.h` keyed on `__CUDACC__`.
