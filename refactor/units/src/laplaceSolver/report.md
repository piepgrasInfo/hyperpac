# Refactored: src/laplaceSolver

## src/laplaceSolver — before → after

| | before | after |
| --- | ---: | ---: |
| audit score | 52 | 15 |
| high / medium / low | 3 / 10 / 17 | 1 / 3 / 4 |
| public members documented | 19 / 36 | 24 / 24 |
| compiler warnings (target files) | 39 | 0 |
| compiler warnings (other headers) | 11 | 0 |
| clang-tidy diagnostics | 193 | 9 |
| doxygen warnings | 21 | 3 |
| tests referencing the unit | 1 | 2 |

before: 2026-10-04T18:22:53 @ 7010063 (dirty tree: 9 files)
after: 2026-10-05T00:02:13 @ 07e1891 (dirty tree: 8 files)

### Audit findings by id

| id | before | after |
| --- | ---: | ---: |
| C01 | 1 | 1 |
| C05 | 1 | 1 |
| D01 | 4 | 0 |
| D02 | 1 | 0 |
| D04 | 1 | 0 |
| D05 | 1 | 0 |
| L01 | 1 | 1 |
| L03 | 1 | 0 |
| L04 | 1 | 1 |
| L06 | 1 | 0 |
| L09 | 1 | 1 |
| L13 | 1 | 0 |
| M01 | 2 | 1 |
| M02 | 1 | 1 |
| M04 | 2 | 0 |
| M05 | 1 | 0 |
| M08 | 2 | 0 |
| S01 | 2 | 0 |
| S04 | 1 | 0 |
| S07 | 2 | 1 |
| S08 | 2 | 0 |
| S09 | 1 | 1 |

### Compiler warnings in the target files: 38 fixed, 0 new, 0 unchanged

**fixed**
- `src/laplaceSolver.h:27` declaration of ‘grid’ shadows a member of ‘threadParameterLaplace’ [-Wshadow]
- `src/laplaceSolver.h:27` declaration of ‘threadRunning’ shadows a member of ‘threadParameterLaplace’ [-Wshadow]
- `src/laplaceSolver.h:26` declaration of ‘runningMutex’ shadows a member of ‘threadParameterLaplace’ [-Wshadow]
- `src/laplaceSolver.h:26` declaration of ‘numRunningThreads’ shadows a member of ‘threadParameterLaplace’ [-Wshadow]
- `src/laplaceSolver.h:26` declaration of ‘threadID’ shadows a member of ‘threadParameterLaplace’ [-Wshadow]
- `src/laplaceSolver.h:38` declaration of ‘gppt’ shadows a member of ‘threadParameterLaplace’ [-Wshadow]
- `src/laplaceSolver.h:38` declaration of ‘idx’ shadows a member of ‘threadParameterLaplace’ [-Wshadow]
- `src/laplaceSolver.cpp:36` unused parameter ‘solver’ [-Wunused-parameter]
- `src/laplaceSolver.cpp:105` declaration of ‘numR’ shadows a member of ‘SphericalGrid’ [-Wshadow]
- `src/laplaceSolver.cpp:109` declaration of ‘psi’ shadows a member of ‘SphericalGrid’ [-Wshadow]
- `src/laplaceSolver.cpp:186` declaration of ‘s_ijk’ shadows a member of ‘SphericalGrid’ [-Wshadow]
- `src/laplaceSolver.cpp:187` declaration of ‘s_imjk’ shadows a member of ‘SphericalGrid’ [-Wshadow]
- `src/laplaceSolver.cpp:188` declaration of ‘s_ipjk’ shadows a member of ‘SphericalGrid’ [-Wshadow]
- `src/laplaceSolver.cpp:190` declaration of ‘s_ijmk’ shadows a member of ‘SphericalGrid’ [-Wshadow]
- `src/laplaceSolver.cpp:191` declaration of ‘s_ijpk’ shadows a member of ‘SphericalGrid’ [-Wshadow]
- `src/laplaceSolver.cpp:193` declaration of ‘s_ijkm’ shadows a member of ‘SphericalGrid’ [-Wshadow]
- `src/laplaceSolver.cpp:194` declaration of ‘s_ijkp’ shadows a member of ‘SphericalGrid’ [-Wshadow]
- `src/laplaceSolver.cpp:196` declaration of ‘s_imjmk’ shadows a member of ‘SphericalGrid’ [-Wshadow]
- `src/laplaceSolver.cpp:197` declaration of ‘s_imjpk’ shadows a member of ‘SphericalGrid’ [-Wshadow]
- `src/laplaceSolver.cpp:198` declaration of ‘s_ipjmk’ shadows a member of ‘SphericalGrid’ [-Wshadow]
- `src/laplaceSolver.cpp:199` declaration of ‘s_ipjpk’ shadows a member of ‘SphericalGrid’ [-Wshadow]
- `src/laplaceSolver.cpp:201` declaration of ‘s_imjkm’ shadows a member of ‘SphericalGrid’ [-Wshadow]
- `src/laplaceSolver.cpp:202` declaration of ‘s_imjkp’ shadows a member of ‘SphericalGrid’ [-Wshadow]
- `src/laplaceSolver.cpp:203` declaration of ‘s_ipjkm’ shadows a member of ‘SphericalGrid’ [-Wshadow]
- `src/laplaceSolver.cpp:204` declaration of ‘s_ipjkp’ shadows a member of ‘SphericalGrid’ [-Wshadow]
- `src/laplaceSolver.cpp:206` declaration of ‘s_ijmkm’ shadows a member of ‘SphericalGrid’ [-Wshadow]
- `src/laplaceSolver.cpp:207` declaration of ‘s_ijmkp’ shadows a member of ‘SphericalGrid’ [-Wshadow]
- `src/laplaceSolver.cpp:208` declaration of ‘s_ijpkm’ shadows a member of ‘SphericalGrid’ [-Wshadow]
- `src/laplaceSolver.cpp:209` declaration of ‘s_ijpkp’ shadows a member of ‘SphericalGrid’ [-Wshadow]
- `src/laplaceSolver.cpp:558` conversion from ‘double’ to ‘float’ may change value [-Wfloat-conversion]
- `src/laplaceSolver.cpp:238` use of old-style cast to ‘threadParamLaplace*’ {aka ‘struct threadParameterLaplace*’} [-Wold-style-cast]
- `src/laplaceSolver.cpp:270` ‘--’ expression of ‘volatile’-qualified type is deprecated [-Wvolatile]
- `src/laplaceSolver.cpp:326` ‘++’ expression of ‘volatile’-qualified type is deprecated [-Wvolatile]
- `src/laplaceSolver.cpp:331` use of old-style cast to ‘void*’ [-Wold-style-cast]
- `src/laplaceSolver.cpp:500` use of old-style cast to ‘class EllipticalGrid*’ [-Wold-style-cast]
- `src/laplaceSolver.cpp:563` conversion from ‘int128’ {aka ‘__int128’} to ‘uint’ {aka ‘unsigned int’} may change value [-Wconversion]
- `src/laplaceSolver.cpp:629` variable ‘pos’ set but not used [-Wunused-but-set-variable=]
- `src/laplaceSolver.cpp:635` conversion to ‘int’ from ‘uint’ {aka ‘unsigned int’} may change the sign of the result [-Wsign-conversion]

### clang-tidy by check

| check | before | after |
| --- | ---: | ---: |
| misc-const-correctness | 154 | 4 |
| readability-make-member-function-const | 5 | 4 |
| modernize-use-nullptr | 7 | 0 |
| cppcoreguidelines-avoid-magic-numbers | 4 | 0 |
| cppcoreguidelines-narrowing-conversions | 3 | 0 |
| cppcoreguidelines-pro-type-member-init | 3 | 0 |
| modernize-avoid-c-arrays | 3 | 0 |
| google-build-using-namespace | 1 | 1 |
| cppcoreguidelines-pro-type-cstyle-cast | 2 | 0 |
| modernize-deprecated-headers | 2 | 0 |
| cppcoreguidelines-owning-memory | 2 | 0 |
| modernize-use-using | 1 | 0 |
| cppcoreguidelines-init-variables | 1 | 0 |
| misc-unused-parameters | 1 | 0 |
| cert-err33-c | 1 | 0 |
| cppcoreguidelines-special-member-functions | 1 | 0 |
| readability-inconsistent-declaration-parameter-name | 1 | 0 |
| modernize-use-auto | 1 | 0 |

### doxygen by category

| category | before | after |
| --- | ---: | ---: |
| config | 2 | 2 |
| incomplete | 5 | 0 |
| stale-doc | 1 | 1 |
| undocumented | 13 | 0 |

## What changed, by pass

**LaplaceSolver** (laplaceSolver.h/.cpp) and its GPU half (cuda_laplaceSolver.cu, its own snapshot under
`units/src/cuda_laplaceSolver/`): the PFSS model's potential by Jacobi sweeps, live - PFSSsolution solves with it on
the GPU (`-DCUDA`); the CPU solver is the same scheme, reached in a build without CUDA. laplaceSolver.cpp 643 -> 531
lines.

- **Gate** (in `63a034f`'s plan): LS1 and LS4 fixed; LS2 and LS3 deferred, explained on two pages
  (`gpu-memory-and-downcast.pdf`); the GPU's sine in double (LS5); the CPU sweep on threads per sweep and a NaN that
  fails the solve; the parked parts kept.
- **Access** (`980a133`): the CPU solve public beside the GPU's - nothing could run it in a CUDA build, not even a test.
- **Tests** (`63a034f`), 0 -> 10: init's grids, the CPU solver's sums on three grids, the GPU's against them, the
  device copy outliving the solve (LS2), the copies' exit, the dump.
- **LS4** (`4fee6e9`): the destructor's check initialised CUDA for a solver that never used it and threw a pending
  error; each free reports its own status - the `leak:cuInit` suppression removed, check-asan clean without it.
  **LS1** (`7b0d52c`): copies deleted (and PFSSsolution's, which called them), moves. **LS6** (`48f9535`, found after
  the gate): a default solver's dump crashed. **LS5** (`36eb41a`): `sin` for `__sinf`; GPU = CPU to 1E-12, test_grids
  re-pinned. **Threads per sweep** (`aa0e65c`) and **a NaN fails the solve** (`c386936`), as decided.
- **A** (`4325423`): default member initialisers; initNULL and its halves out; the moves over the raw owner.
  **B** (`99a164f`): nullptr; the owner's `new` said why. **C** (`7ea819e`): getMaxIncrement const and used by both
  solvers; [[nodiscard]]; tidy's const locals, its const on the writing sweeps reverted. **D** (`1147f80`): the parked
  parts marked, their toggles plain comments; LS2/LS3 marked; casts; dead locals; headers (`d1ebec9`, the Makefile).
  **E** (`ee98b9e`): every class, member and kernel. **Strict warnings** (`9ab50ae`) 26 -> 0. **F** (`9659994`): the
  boundary's orientation, the same sweeps on CPU and GPU, the device state. The move constructor's own initialisers
  (`07e1891`, from the after-snapshot).

## API changes and the call sites updated

- `LaplaceSolver`: copies deleted, moves added (nothing copied one: the whole build compiles); `computeSolution_CPU`
  public; the iterations return whether the sweep was finite ([[nodiscard]]); `pushToDevice` and `getMaxIncrement`
  [[nodiscard]]; `initNULL_GPU`, `iterateElliptic_threadEntry` and `threadParameterLaplace` gone (nothing else used
  them).
- `PFSSsolution` (pfssSolution.h/.cpp): its copy constructor and assignment deleted - they called the solver's, which
  exited.
- `SphericalGrid::iterateElliptic_gridPoint` (declared in grids.h, defined here): returns false for a NaN.
- `tests/test_grids.cpp`: the GPU solver's pinned sums re-pinned for LS5.
- The grid stays `SphericalGrid *`: no call site changes (see below).

## Behaviour changes (each one deliberate)

- **LS1, LS4, LS5, LS6**, as listed in BUGS.md; LS6 found after the gate.
- **The GPU's solutions move by 3e-7** (LS5): they equal the CPU solver's now.
- **A NaN in a CPU sweep** fails the solve (-1, reported) instead of ending the program.
- **The CPU sweep** runs NUMTHREADS threads per sweep, joined, instead of a thread per 1000 points; the values are
  the same to the bit.

## Deliberately left, with reason

- **LS2, LS3**: deferred at the gate, `gpu-memory-and-downcast.pdf`; pinned or skipped by name, marked in the code.
- **The grid a raw owner** (the audit's M01, M02): the kernels read it from the solver's byte copy on the device,
  which a `unique_ptr` would not survive. Making it a `unique_ptr` is part of LS2's fix; it would then touch eleven
  lines in four files (`.get()`), not the three the gate's option said.
- **init/clear** (S07): init builds a new grid from parameters, PFSSsolution calls it after construction.
- **Public data** (S09): the callers read `grid` and `solutionComputed`; written into the class doc.
- **init without [[nodiscard]]**: `pfssSolution.cpp:199` drops it; **computeSolution** too: `pfssSolution_batches.cpp:468`.
- **The relative change in float** (`fabsf`, CPU and kernel): it only meets a threshold of 1E-2.
- **tidy's const on the sweeps and the CPU boundary**: they write the grid through its pointer.
- **The VERBOSE progress on cout**; **PRINTERR's `mess`** (hcTools' macro).
- **The .cu's 20 errors under tu.py**: clang's - `HC_HOST_DEVICE` is keyed on `__NVCC__`; nvcc compiles the file
  without a warning. `engine/hcHostDevice.h` keyed on `__CUDACC__` is its own step (NOTES.md).
- **The stale doc doxy_check reports**: `iterateElliptic_gridPoint` is documented in grids.h, outside the check's input
  (0 with grids.h added).

## Verification

- full build: `make -j` clean, nvcc's .cu without a warning; `tu.py check --werror` on laplaceSolver.cpp 0.
- tests: `make check` 83/83 binaries, 1758 tests; tests/test_laplaceSolver.cpp 18 (9 under the sanitizers: the CPU
  solver's skip for LS3, the device's for want of one there); test_grids 58.
- sanitizers: `make check-asan` 83, 1732 tests, clean - without the `leak:cuInit` suppression.
- doxy_check 0 on the pair with CUDA and GUI predefined (grids.h added for the one stale doc), 0 on the .cu;
  `genmakedeps.py --check` up to date.
- scene 2's frame at 5 s byte-identical to level 11's reference.

## Commits

`980a133` access, `63a034f` tests, `4fee6e9` LS4, `7b0d52c` LS1, `48f9535` LS6, `36eb41a` LS5, `aa0e65c` threads,
`c386936` NaN, `4325423` A, `99a164f` B, `7ea819e` C, `1147f80` D, `ee98b9e` E, `9ab50ae` strict warnings,
`9659994` F, `d1ebec9` Makefile, `07e1891` the move constructor.
