# Refactoring plan: src/cuda_interface

Files: `src/cuda_interface.h`, `src/cuda_interface.cu`. Classes: none.
Snapshot `before` taken 2026-10-02T22:37:47 @ b2d68e4.

| | before |
| --- | ---: |
| audit score (high / medium / low) | 39 (1 / 16 / 2) |
| public members documented | 0 / 0 |
| compiler warnings in the target files | 6 |
| clang-tidy diagnostics | 0 |
| doxygen warnings | 2 |
| tests referencing the unit | none |

Call sites:
- `checkCUDAerror` is called from src/cuda_grids.cu (12, in this level) and src/cuda_laplaceSolver.cu (8, the PFSS
  level), by message or `__FILE__, __LINE__`;
- cuda_laplaceSolver.cu uses `MAX_TPB` and `MAX_NUM_BLOCK` for its launch sizes;
- main.cpp includes the header under `CUDA`, for nothing it names.

## Findings that decide the plan

- **CI1, a CUDA error ends the program:** both overloads print and call `exit(EXIT_FAILURE)`. Tests cannot see it,
  and main() cannot report it. The `(file, line)` overload prints the file and line run together, with no newline.
- **Unused:**
  - `isInside_elliptic()`, host and device, whose `r`, `theta`, `phi` parameters are never read;
  - `MAX_BPSM` and `NUM_BLOCKS_WITH_MAX_THREADS`;
  - the compute-capability variants: `CUDACC` is never defined (the Makefile's lines are commented out), so
    `MAX_TPB` is always 256. The variants are for compute capability 2.x and 3.x; the machine's MX550 is 8.6.
- **`MAX_NUM_BLOCK`** is defined twice, both times with a trailing semicolon. Its one use reads `= 10000;;`.
- **The rest:** `const int &line`, `"stdio.h"`, the duplicate define, no docs.

## Decided at the gate (2026-10-02)

- **CI1: a CUDA error throws** `std::runtime_error` naming where and what. main() reports it and exits 1.
- **Kept, refactored:** `isInside_elliptic()` and the old launch figures with their compute-capability branches.
  Nothing was selected to go.
- **Typed constants** for the launch sizes, cuda_laplaceSolver.cu's uses updated; the unused figures likewise,
  in the same branches.

**For the units that call it:** `SphericalGrid` and `LaplaceSolver` reach `clear_GPU()`, and so the check, from
their destructors. A throw there ends the program through `std::terminate`, as `exit()` ended it before. Their
destructor paths should report instead: the grids' unit (this level) and laplaceSolver's (PFSS).

## Plan

| # | Findings | Change | Behaviour | API / call sites | Pass |
| --- | --- | --- | --- | --- | --- |
| 1 | T | tests/test_cuda_interface.cpp: an error made on the device and seen; the ellipsoid on the host | — | — | tests |
| 2 | CI1, as decided | its own commit | as decided | — | fix |
| 3 | C04, as decided | typed constants for the launch sizes | preserved | cuda_laplaceSolver.cu | C |
| 4 | L* | the line by value, `<cstdio>`, the message's separator | — | — | D |
| 5 | D | `\file`, every function and constant | — | — | E |

## Questions for the user

- Asked and answered at the gate, above.
