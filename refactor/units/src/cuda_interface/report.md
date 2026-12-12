# Refactored: src/cuda_interface

## src/cuda_interface — before → after

| | before | after |
| --- | ---: | ---: |
| audit score | 39 | 0 |
| high / medium / low | 1 / 16 / 2 | 0 / 0 / 0 |
| public members documented | 0 / 0 | 0 / 0 |
| compiler warnings (target files) | 6 | 0 |
| compiler warnings (other headers) | 0 | 0 |
| clang-tidy diagnostics | 0 | 0 |
| doxygen warnings | 2 | 2 |
| tests referencing the unit | 0 | 1 |

before: 2026-10-02T22:37:47 @ b2d68e4
after: 2026-10-02T22:52:59 @ f40f41d

### Audit findings by id

| id | before | after |
| --- | ---: | ---: |
| C04 | 14 | 0 |
| D04 | 1 | 0 |
| L01 | 1 | 1 |
| L03 | 1 | 0 |
| L04 | 1 | 0 |
| L13 | 1 | 0 |
| T01 | 1 | 0 |

### Compiler warnings in the target files: 3 fixed, 0 new, 0 unchanged

**fixed**
- `src/cuda_interface.cu:34` unused parameter 'd_r' [-Wunused-parameter]
- `src/cuda_interface.cu:34` unused parameter 'd_theta' [-Wunused-parameter]
- `src/cuda_interface.cu:34` unused parameter 'd_phi' [-Wunused-parameter]

### doxygen by category

| category | before | after |
| --- | ---: | ---: |
| config | 2 | 2 |

## What changed, by pass

The free functions and constants the CUDA code shares: the CUDA error check, the launch sizes and an ellipsoid test
for host and device. No class, nothing owned: passes A and B had nothing to do. 45 + 43 lines became 75 + 32, and the
header is documented.

- **Gate** (`3377447`):
  - CI1, a CUDA error throws;
  - nothing selected to go: `isInside_elliptic()` and the compute-capability branches stay, refactored;
  - the launch sizes typed constants.
- **Tests** (`05d5eec`), 5:
  - the check silent without an error;
  - an error made on the device (a copy from no memory) and seen, by message and by file and line;
  - the launch sizes;
  - the ellipsoid, inside, on and outside its surface.
  The device tests skip under the sanitizers: NVIDIA's driver keeps allocations from its initialisation that
  LeakSanitizer reports, as in tests/test_testEnv.cpp.
- **Fixes**, with their tests failing first: CI1 (`fd77c4c`). Both checks printed and called `exit(EXIT_FAILURE)`;
  they throw `std::runtime_error` naming where and what. The file and the line no longer run together.
- **C** (`1aedc46`):
  - `MAX_TPB`, `MAX_BPSM`, `NUM_BLOCKS_WITH_MAX_THREADS` and `MAX_NUM_BLOCK` became `inline constexpr unsigned`
    `maxThreadsPerBlock`, `maxBlocksPerSM`, `blocksWithMaxThreads` and `maxBlocks`, in the same branches with the
    same values;
  - `isInside_elliptic()`'s arrays const, the three it does not read unnamed in its definition;
  - the line by value.
- **D** (`94118fd`): the source's second, semicolon-ended `MAX_NUM_BLOCK` gone with its macro; `"stdio.h"` and
  `<iostream>` out, `<stdexcept>` and `<string>` in.
- **E** (`c414236`): the file, the launch sizes and why their last branch applies, both checks, the ellipsoid.
- **F** (`f40f41d`): the constants' values as a `static_assert`; after a throw, the next check is silent.

## API changes and the call sites updated

- **Renamed, typed:** the four launch macros, as above. Their one user, src/cuda_laplaceSolver.cu, launches with
  `maxThreadsPerBlock` and `maxBlocks` (2 lines).
- **Changed:**
  - `checkCUDAerror(const string&, const int&)` takes the line by value: its 12 + 6 callers pass `__LINE__` and are
    unchanged;
  - `isInside_elliptic()` takes `const double*`; nothing calls it.

## Behaviour changes (each one deliberate)

- **CI1:** a CUDA error throws `std::runtime_error`, "CUDA error: <where>: <what>" or "<file>:<line>: CUDA error:
  <what>", instead of printing and ending the process. In the draw loop, main() reports it and returns 1, as it does
  for a GL error. The pending error is taken, as `cudaGetLastError()` did before.
- **Not a change:** the launch sizes; CUDACC is still never defined, so 256 threads and 10000 blocks.

## Deliberately left, with reason

- **The destructors that reach the check:** `~SphericalGrid` and `~LaplaceSolver` call `clear_GPU()`, which checks.
  A pending error there ends the program through `std::terminate`, as `exit()` ended it before; neither unit is this
  one. The grids unit (this level) and laplaceSolver's (PFSS) make those paths report instead.
- **The compute-capability branches and `isInside_elliptic()`**, as decided: kept, documented as what applies and
  what nothing uses.
- **L01, `using namespace std` in the source:** the project's habit in its sources, as in the units before.
- **clang-tidy:** does not tidy CUDA sources (tu.py), and the header is checked through the .cu.

## Verification

- full build: `make -j16`, 0 errors. The pair has 0 warnings with the strict set (6 before), under nvcc and clang's
  CUDA mode: tu.py's `--werror` now shows clang's driver errors, which it hid (the skill, mirrored, `cc22fad` in the
  skills repository). doxygen reports 0 but the two config notices.
- tests: `make check` — 65 of 65 binaries, 1309 tests; test_cuda_interface 6, test_testEnv 27.
- sanitizers: `make check-asan` — 65 of 65, 1309 passed and 4 skipped (the device tests), no report.
- `tools/genmakedeps.py --check`: up to date.
- frame time and the pictures: at level 10's end. Scene 1 and 2 launch no CUDA code; the launch sizes are unchanged.

## Commits

- plan and gate `3377447` · tests `05d5eec` · CI1 `fd77c4c`
- passes: C `1aedc46` · D `94118fd` · E `c414236` · F `f40f41d`
