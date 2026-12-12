# Refactored: engine/cuda_testEnv

## engine/cuda_testEnv — before → after

| | before | after |
| --- | ---: | ---: |
| audit score | 2 | 1 |
| high / medium / low | 0 / 0 / 2 | 0 / 0 / 1 |
| public members documented | 0 / 0 | 0 / 0 |
| compiler warnings (target files) | 2 | 0 |
| compiler warnings (other headers) | 0 | 0 |
| clang-tidy diagnostics | 0 | 0 |
| doxygen warnings | 2 | 2 |
| tests referencing the unit | 1 | 1 |

before: 2026-10-12T16:38:51 @ db4af5e (dirty tree: 14 files)
after: 2026-10-12T16:39:47 @ 4f4c80f (dirty tree: 13 files)

### Audit findings by id

| id | before | after |
| --- | ---: | ---: |
| L03 | 1 | 0 |
| L04 | 1 | 1 |

### Compiler warnings in the target files: 2 fixed, 0 new, 0 unchanged

**fixed**
- `engine/cuda_testEnv.cu:14` implicit conversion changes signedness: 'unsigned int' to 'const int' [-Wsign-conversion]
- `engine/cuda_testEnv.cu:22` implicit conversion from 'uint' (aka 'unsigned int') to 'float' may lose precision [-Wimplicit-int-float-conversion]

### doxygen by category

| category | before | after |
| --- | ---: | ---: |
| config | 2 | 2 |

## What changed, by pass

The CUDA prototype of testEnv (ComplexCudaClass's device side and its example kernel) - parked with testEnv and
refactored with it at level 7, never a unit of its own. Read in full.

- **A-D** (`a6eefcb`): the kernel's thread index a uint and its fills' counters converted explicitly (the two strict
  warnings, clang's -Wsign-conversion and -Wimplicit-int-float-conversion); `<cstdio>` for `<stdio.h>`; the host side
  reports through PRINTERR and PRINTMSG (the kernel keeps its device printf). The commit first lacked the Makefile's
  regenerated dependencies (the file now includes hcTools.h) - amended before anything built on it.

## API changes and the call sites updated

None.

## Behaviour changes (each one deliberate)

- The host side's error messages go through PRINTERR (file and line prefixed), its progress line through PRINTMSG
  level 2.

## Deliberately left, with reason

- **clang's one error** (`cuda_testEnv.cu:29`, the kernel's `view->array[2][0]`): tu.py checks CUDA sources with clang,
  which does not define `__NVCC__`, so HC_HOST_DEVICE is empty there and Vec3D's operator[] is host-only. nvcc, the
  project's compiler, builds it. Testing `__CUDACC__` instead in engine/hcHostDevice.h would change what nvcc's
  host-only passes over the `-x cu` sources see - its own decision, not this unit's.
- The device test (`ComplexCudaClass.ItsMemoryIsFreedWithIt`) skips without a CUDA device, as before.

## Verification

- `make -j16` (nvcc) exit 0; test_testEnv 27 passed, 1 skipped (no device); `genmakedeps.py --check` up to date after
  the amend.

## Commits

`a6eefcb`.
