# Refactored: src/ellipticalGrid

## src/ellipticalGrid — before → after

| | before | after |
| --- | ---: | ---: |
| audit score | 41 | 7 |
| high / medium / low | 2 / 6 / 19 | 0 / 1 / 5 |
| public members documented | 16 / 28 | 14 / 14 |
| compiler warnings (target files) | 32 | 0 |
| compiler warnings (other headers) | 164 | 18 |
| clang-tidy diagnostics | 255 | 27 |
| doxygen warnings | 42 | 2 |
| tests referencing the unit | 0 | 1 |

before: 2026-10-02T23:06:12 @ 3af6b4f (dirty tree: 2 files)
after: 2026-10-03T00:49:06 @ 8a07ea4 (dirty tree: 9 files)

### Audit findings by id

| id | before | after |
| --- | ---: | ---: |
| C01 | 1 | 0 |
| C02 | 1 | 0 |
| C05 | 1 | 1 |
| D01 | 1 | 0 |
| D04 | 1 | 0 |
| L01 | 1 | 1 |
| L04 | 1 | 0 |
| L06 | 2 | 0 |
| L09 | 1 | 1 |
| L10 | 2 | 2 |
| L11 | 2 | 0 |
| L13 | 1 | 0 |
| M01 | 1 | 0 |
| M02 | 1 | 0 |
| M03 | 1 | 0 |
| M04 | 1 | 0 |
| M05 | 1 | 0 |
| S01 | 1 | 0 |
| S04 | 2 | 0 |
| S06 | 1 | 0 |
| S07 | 1 | 1 |
| S08 | 1 | 0 |
| S09 | 1 | 1 |
| T01 | 1 | 0 |

### Compiler warnings in the target files: 4 fixed, 0 new, 0 unchanged

**fixed**
- `src/ellipticalGrid.cpp:558` use of old-style cast [-Wold-style-cast]
- `src/ellipticalGrid.cpp:708` declaration shadows a field of 'EllipticalGrid' [-Wshadow]
- `src/ellipticalGrid.cpp:602` declaration shadows a field of 'SphericalGrid' [-Wshadow]
- `src/ellipticalGrid.cpp:873` unused variable 'magS2' [-Wunused-variable]

### clang-tidy by check

| check | before | after |
| --- | ---: | ---: |
| misc-const-correctness | 167 | 7 |
| cppcoreguidelines-avoid-magic-numbers | 14 | 11 |
| cppcoreguidelines-explicit-virtual-functions,modernize-use-override | 17 | 0 |
| cppcoreguidelines-owning-memory | 13 | 0 |
| clang-analyzer-optin.cplusplus.VirtualCall | 9 | 0 |
| cppcoreguidelines-init-variables | 4 | 4 |
| modernize-use-nodiscard | 6 | 0 |
| readability-inconsistent-declaration-parameter-name | 4 | 1 |
| modernize-return-braced-init-list | 2 | 2 |
| cppcoreguidelines-pro-type-cstyle-cast | 4 | 0 |
| readability-make-member-function-const | 4 | 0 |
| bugprone-inc-dec-in-conditions | 1 | 1 |
| google-build-using-namespace | 1 | 1 |
| modernize-use-nullptr | 2 | 0 |
| cppcoreguidelines-pro-type-member-init | 2 | 0 |
| clang-analyzer-security.ArrayBound | 1 | 0 |
| cert-err33-c | 1 | 0 |
| bugprone-copy-constructor-init | 1 | 0 |
| clang-analyzer-deadcode.DeadStores | 1 | 0 |
| cppcoreguidelines-special-member-functions | 1 | 0 |

### doxygen by category

| category | before | after |
| --- | ---: | ---: |
| config | 2 | 2 |
| incomplete | 15 | 0 |
| param-mismatch | 2 | 0 |
| stale-doc | 12 | 0 |
| undocumented | 11 | 0 |

## What changed, by pass

Refactored with src/grids and src/cuda_grids as one unit, as decided at the gate: what changed by pass, the API
changes, the behaviour changes and the verification are in `refactor/units/src/grids/report.md`. This file's share:

- **Fixes:**
  - GR8 (`c69dc36`): an ellipticity not above zero, or one that makes an invalid grid, is refused, reported, the
    grid empty; no `exit(1)`, no spherical grid left behind;
  - GR1 (pass A): EllipticalGrid's copy constructor and both assignments, one of them from a SphericalGrid, deleted;
  - GR11 (pass A, found by the sanitizers): the parameter array no longer leaks.
- **A:** default member initializers, `override` on thirteen, the triad's overrides one `release()`.
- **B:** the parameters a `std::vector`; the five device overrides gone, since the device copy is the spherical part.
- **C:** const references, `[[nodiscard]]`, const locals; `convertMagMapping` const.
- **D:**
  - the eight elliptical conversions free functions here (from Vec3D members declared in engine/math/hcVec.h);
  - the six device-callable annotations dropped; built by g++;
  - PRINTERR; shadowing; the unused comparison; the markers notes; MagMapping forward-declared.
- **E:**
  - the file, the class - the coordinates, the parameter's growth, what is stored in which basis - every member
    and conversion;
  - SphericalGrid's derivatives and `getBFromPsi` moved to grids.cpp.

## Deliberately left, with reason

- **S07 `init()`, S09 `prolate`:** as SphericalGrid's, in the grids report.
- **C05:** `getGradientVectors` and `getTangentVectors` always return true: `[[nodiscard]]` would ask callers to
  check a constant.
- **L09:** `init()` is 114 lines: the metric of each point from both bases, one loop.
- **`solveSLE()`'s status** in `convVecCart2Ell` (BUGS.md).

## Commits

See `refactor/units/src/grids/report.md`.
