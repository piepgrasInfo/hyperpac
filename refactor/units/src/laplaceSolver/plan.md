# Refactoring plan: src/laplaceSolver

Files: `src/laplaceSolver.h`, `src/laplaceSolver.cpp`. Classes: threadParameterLaplace, LaplaceSolver.
Snapshot `before` taken 2026-10-04T18:22:53 @ 7010063 (dirty tree: 9 files).

| | before |
| --- | ---: |
| audit score (high / medium / low) | 52 (3 / 10 / 17) |
| public members documented | 19 / 36 |
| compiler warnings in the target files | 39 |
| clang-tidy diagnostics | 193 |
| doxygen warnings | 21 |
| tests referencing the unit | tests/test_grids.cpp:20 |

Call sites (`usages.py`): **live.** PFSSsolution owns a solver and computes with it (`pfssSolution.cpp:315`, the batches
`:468`); MagMapping, DMagMapping, DPFSSsolution and pfssSolution read its `grid` and `solutionComputed` (about 40 lines in
6 files). The GPU solver is what runs: `-DCUDA` is set, so `computeSolution` calls `computeSolution_GPU`; the CPU solver
is compiled but reached only in a build without CUDA. `src/cuda_laplaceSolver.cu` is part of the unit (its own snapshot
under `units/src/cuda_laplaceSolver/`). The GPU solver is pinned end to end by `test_grids`'
`TheSolversKernelsReadTheDeviceCopyAsBefore`.

## Findings that decide the plan

From reading, and a scratch probe (`tests/test_probeLS.cpp`, deleted) before the gate.

- **LS1, the copies end the program** (`laplaceSolver.cpp:36-58`): the copy constructor and the assignment print and
  `exit(1)` (probe: exit code 1). PFSSsolution's assignment calls the solver's (`pfssSolution.cpp:53`), so copying a
  PFSSsolution ends the program too. The grid it owns is neither copied nor moved (grids' gate).
- **LS2, the GPU solve's memory** (`cuda_laplaceSolver.cu:451-479`):
  - the boundary's host copy, `new hcFloat[]`, is never freed: 6400 bytes per solve on the probe's 20 x 40 grid
    (LeakSanitizer: CUDA does start under ASan with `protect_shadow_gap=0`) - 8 bytes per boundary pixel, every solve;
  - the solver's own device copy (`d_solver`) is never freed (compute-sanitizer, BUGS.md);
  - `cudaMemcpy(&d_solver->d_solver, &null, sizeof(uint *))` copies 8 bytes from a 4-byte `uint`, reading past it on
    the stack (by reading: libcudart is not instrumented).
- **LS3, the CPU solver's lower boundary downcasts every spherical grid to EllipticalGrid** (`laplaceSolver.cpp:500`,
  a C-style cast): undefined behaviour - UBSan stops the CPU solver on its first step. It only reads base members.
- **LS4, the destructor** (`clear()` -> `clear_GPU()`): a solver that never used CUDA initialises the driver on its way
  out (LSV1 in BUGS.md, `leak:cuInit`), and a pending CUDA error throws out of the destructor - `std::terminate`.
- **LS5, the GPU's lower boundary uses `__sinf`**, a float intrinsic, on a double colatitude
  (`cuda_laplaceSolver.cu:53`): the GPU's solution differs from the CPU's by 3e-7 in the probe's sums and up to
  3.7e-5 in the boundary's potential. With `sin` the two agree to 1e-15 on all three grids (probe, the line changed
  and restored). Fixing it changes the GPU's results at the 1e-7 level: test_grids' pinned sums move.
- **The CPU solver's thread pool** (`laplaceSolver.cpp:236-370`): a pthread created and detached per 1000 grid points
  on every sweep, the main thread spinning on `usleep(100)` and reading the counters outside their mutex (a data
  race), `exit(1)` on a failed create, and an error message a portfolio cannot show. `iterateElliptic_gridPoint`
  calls `exit(1)` on a NaN.
- **Parked, read:** the `SPHERICUNITVEC` solvers (`iterateSpheric`, `kernel_iterate_spheric`; the define is commented
  out in the Makefile; the CPU one divides by zero at the outer shell and lacks the GPU's `RSCALE`), the device
  members nothing uses (`d_grid` never set, `d_surfaceShapeLookup` never allocated, `onDevice` only written),
  `getMaxIncrement` (unused; the two solvers repeat its loop).
- **Not findings:** the audit's S01/M01 on `threadParameterLaplace::grid` - a view, not an owner.

**Structure:** initNULL/init/clear and their CPU/GPU halves; an owning `SphericalGrid *`; the whole object `cudaMemcpy`'d
to the device though it has a destructor; kernels taking a reference to device memory; a `volatile _Atomic_word`
(libstdc++'s internal type) for the pool's counters. 39 warnings, 21 doxygen.

## Decided at the gate (2026-10-04)

- **Fixed**, each its own commit with its test failing first: the copies (LS1 - the solver non-copyable and movable,
  PFSSsolution's copy, which calls it, deleted) and the destructor (LS4).
- **Deferred, explained on two pages:** the GPU solve's memory (LS2) and the CPU solver's downcast (LS3), each with
  its solution, in one PDF; pinned by tests where a test can see them, marked where they act.
- **The GPU's sine in double** (LS5): `sin` in the lower boundary's kernel; test_grids' pinned sums re-pinned.
- **The CPU solver:** threads per sweep on a static split instead of the pool; a NaN fails the solve, reported,
  instead of `exit(1)`.
- **Parked parts kept, all of them, refactored;** `getMaxIncrement` used by both solvers.
- **Consequence, not asked:** with LS2 deferred the device copy stays a byte copy of the whole solver, from which the
  kernels read `grid`. A `std::unique_ptr` there cannot be read by device code, so the solver's moves are written by
  hand over the raw owner (rule of five) and the `unique_ptr` belongs to LS2's solution, in the PDF. No call site
  changes for `grid`.

## Plan

| # | Findings | Change | Behaviour | API / call sites | Pass |
| --- | --- | --- | --- | --- | --- |
| 1 | T01 | characterization: init's grids, the CPU solver (skipped under the sanitizers until LS3), the GPU solver against the CPU's, the destructor, the copies (death test) | - | - | tests |
| 2 | asked | the fixes chosen at the gate, each its own commit, test first | changed | per the gate | fix |
| 3 | S01, S07, M01 | the grid a `std::unique_ptr`, rule of zero, initNULL/clear out; the device state a trivially copyable view passed to the kernels by value, its allocations owned on the host | preserved | `grid` - 3 lines in magMapping.cpp take `.get()` | A |
| 4 | M02, M04 | no new/delete, the boundary's copy a vector, `nullptr` | preserved | - | B |
| 5 | C01, C05 | const, [[nodiscard]] on init and the solve | preserved | - | C |
| 6 | L13, L04, L03 | errors through PRINTERR, exit() out per the gate, the pool per the gate, C++ headers | per the gate | - | D |
| 7 | D01, D04, D05 | the solver, its device view, the iteration's scheme, units | - | - | E |
| 8 | T | the contract | - | - | F |

**Deferred:** `engine/hcHostDevice.h` keys `HC_HOST_DEVICE` on `__NVCC__`, so clang's CUDA check (tu.py) sees the
kernels' calls to the grid as host calls - 20 errors in the .cu's snapshot that nvcc does not have. `__CUDACC__` is
defined by both; a one-line change in engine, every file recompiles - for its own step.

## Questions for the user

Which fixes; the GPU's float sine; the CPU solver's pool and its exits; the parked parts. Asked at the gate.
