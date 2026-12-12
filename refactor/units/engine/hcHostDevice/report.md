# Refactored: engine/hcHostDevice

## engine/hcHostDevice — before → after

| | before | after |
| --- | ---: | ---: |
| audit score | 5 | 0 |
| high / medium / low | 1 / 0 / 0 | 0 / 0 / 0 |
| public members documented | 0 / 0 | 0 / 0 |
| compiler warnings (target files) | 0 | 0 |
| compiler warnings (other headers) | 0 | 0 |
| clang-tidy diagnostics | 0 | 0 |
| doxygen warnings | 3 | 2 |
| tests referencing the unit | 0 | 1 |

before: 2026-10-12T16:27:32 @ 22d83d7
after: 2026-10-12T16:29:22 @ 8d28c52

### Audit findings by id

| id | before | after |
| --- | ---: | ---: |
| T01 | 1 | 0 |

### Compiler warnings in the target files: 0 fixed, 0 new, 0 unchanged

### doxygen by category

| category | before | after |
| --- | ---: | ---: |
| config | 2 | 2 |
| markup | 1 | 0 |

## What changed, by pass

A header of two macros, written during the math level's macro pass (they replaced a three-line `#ifdef __NVCC__`
block before 253 declarations in nine headers); never a unit of its own until now. Already documented and
warning-free; its one finding was that no test named it.

- **F** (`8d28c52`): tests/test_hcHostDevice.cpp - both macros expand to nothing under the host compiler
  (static_asserts on their expansion), a declaration marked as the math types mark theirs is an ordinary,
  constexpr-capable host function; the file refuses to build under nvcc. **E**: Doxygen read `\c #ifdef` as a link
  request - escaped.

## API changes and the call sites updated

None.

## Behaviour changes (each one deliberate)

None.

## Deliberately left, with reason

- The nvcc side (`__host__ __device__`, `__forceinline__`) is exercised by the CUDA objects that nvcc builds with
  these headers, not by a unit test: the tests are built by the host compiler.

## Verification

- `make bin/test_hcHostDevice`, 1 test passed; doxy_check 0 besides the Doxyfile's two notices; the header compiles
  alone with no warning (the snapshot).

## Commits

`8d28c52`.
