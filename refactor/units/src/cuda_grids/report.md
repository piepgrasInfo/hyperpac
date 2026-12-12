# Refactored: src/cuda_grids

## src/cuda_grids — before → after

| | before | after |
| --- | ---: | ---: |
| audit score | 16 | 2 |
| high / medium / low | 1 / 1 / 9 | 0 / 0 / 2 |
| public members documented | 0 / 0 | 3 / 3 |
| compiler warnings (target files) | 410 | 0 |
| compiler warnings (other headers) | 164 | 0 |
| clang-tidy diagnostics | 0 | 0 |
| doxygen warnings | 2 | 2 |
| tests referencing the unit | 0 | 1 |

before: 2026-10-02T23:06:31 @ 3af6b4f (dirty tree: 4 files)
after: 2026-10-03T00:51:30 @ 5e51ddc (dirty tree: 9 files)

### Audit findings by id

| id | before | after |
| --- | ---: | ---: |
| L04 | 1 | 1 |
| L06 | 3 | 0 |
| L09 | 4 | 0 |
| M02 | 1 | 0 |
| M04 | 1 | 0 |
| M09 | 0 | 1 |
| T01 | 1 | 0 |

### Compiler warnings in the target files: 1 fixed, 0 new, 0 unchanged

**fixed**
- `src/cuda_grids.cu:675` use of old-style cast [-Wold-style-cast]

### doxygen by category

| category | before | after |
| --- | ---: | ---: |
| config | 2 | 2 |

## What changed, by pass

Refactored with src/grids and src/ellipticalGrid as one unit, as decided at the gate: what changed by pass, the API
changes, the behaviour changes and the verification are in `refactor/units/src/grids/report.md`. This file's share:

- **Fixes:**
  - GR9 (`79676ac`): no CUDA in a grid's construction, `cudaFree`'s own status reported in its destruction;
  - GR10 (`50c5e6a`): a pull copies the arrays back into the grid as it is.
- **B** (`435de24`): the device copy rewritten on the grid's three blocks.
  - The object, its views bound to the device's blocks, then the blocks, in the layout the old code built array by
    array.
  - 31 copies and two 127-line pointer-patching functions became four copies; EllipticalGrid's five overrides went,
    its copy being the spherical part.
  - `new SphericalGrid` read over from the device no longer happens.
  - 730 lines → 128.
- **D:** PRINTERR; `hcTools.h` included for it.
- **E:** the file, `DeviceBlocks`, `kernel_print` (kept as decided).
- **F:** the layout read back from the device; the GPU solver end to end, identical to the code before the unit.

## Deliberately left, with reason

- **T01:** the file's code is tested through SphericalGrid's members and `DeviceBlocks`' layout (test_grids,
  `gridsOnTheDevice`); the audit looks for its name.
- **L04:** `kernel_print`'s `printf` is device output, the kernel's purpose.
- **M09:** the byte reinterpretation is the device copy's address arithmetic, documented and tested.

## Commits

See `refactor/units/src/grids/report.md`.
