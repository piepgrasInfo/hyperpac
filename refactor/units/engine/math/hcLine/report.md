# Refactored: engine/math/hcLine

## engine/math/hcLine — before → after

| | before | after |
| --- | ---: | ---: |
| audit score | 40 | 8 |
| high / medium / low | 1 / 10 / 15 | 0 / 0 / 8 |
| public members documented | 17 / 28 | 19 / 19 |
| compiler warnings (target files) | 14 | 0 |
| compiler warnings (other headers) | 11 | 11 |
| clang-tidy diagnostics | 56 | 4 |
| doxygen warnings | 53 | 2 |
| tests referencing the unit | 0 | 1 |

before: 2026-09-26T23:26:02 @ c754efa
after: 2026-09-26T23:51:40 @ bc6dd8c (dirty tree: 4 files)

### Audit findings by id

| id | before | after |
| --- | ---: | ---: |
| C01 | 1 | 0 |
| C05 | 1 | 2 |
| D01 | 5 | 0 |
| D04 | 1 | 0 |
| L02 | 1 | 0 |
| L03 | 1 | 0 |
| L04 | 2 | 2 |
| L06 | 2 | 3 |
| S01 | 5 | 0 |
| S02 | 2 | 0 |
| S04 | 1 | 0 |
| S05 | 1 | 0 |
| S07 | 1 | 0 |
| S09 | 1 | 1 |
| T01 | 1 | 0 |

### Compiler warnings in the target files: 5 fixed, 0 new, 0 unchanged

**fixed**
- `engine/math/hcLine.cpp:192` conversion from ‘double’ to ‘float’ changes value from ‘9.9999999999999995e-7’ to ‘9.99999997e-7f’ [-Wfloat-conversion]
- `engine/math/hcLine.cpp:121` conversion from ‘double’ to ‘float’ may change value [-Wfloat-conversion]
- `engine/math/hcLine.cpp:97` unused parameter ‘getInsidePos’ [-Wunused-parameter]
- `engine/math/hcLine.cpp:156` suggest explicit braces to avoid ambiguous ‘else’ [-Wdangling-else]
- `engine/math/hcLine.cpp:124` control reaches end of non-void function [-Wreturn-type]

### clang-tidy by check

| check | before | after |
| --- | ---: | ---: |
| misc-const-correctness | 22 | 0 |
| cppcoreguidelines-narrowing-conversions | 9 | 0 |
| cppcoreguidelines-avoid-magic-numbers | 4 | 3 |
| cppcoreguidelines-special-member-functions | 3 | 0 |
| modernize-use-equals-default | 3 | 0 |
| modernize-use-nodiscard | 2 | 0 |
| google-explicit-constructor | 2 | 0 |
| cppcoreguidelines-prefer-member-initializer | 2 | 0 |
| modernize-return-braced-init-list | 1 | 1 |
| cppcoreguidelines-init-variables | 2 | 0 |
| clang-diagnostic-error | 2 | 0 |
| readability-inconsistent-declaration-parameter-name | 2 | 0 |
| misc-unused-parameters | 1 | 0 |
| performance-type-promotion-in-math-fn | 1 | 0 |

### doxygen by category

| category | before | after |
| --- | ---: | ---: |
| config | 2 | 2 |
| incomplete | 23 | 0 |
| other | 1 | 0 |
| undocumented | 27 | 0 |

## What changed, by pass

- **Tests first** (`e6d1cdd`) — the unit had none. 16 characterization tests; H1, H2, H4, H5, H6 pinned.
- **Fixes, as decided** — H6 (`087d07b`): the in-plane test without `fabs`; H5 (`ebd75d5`): sphere points
  moved onto the sphere about the origin; H1 (`3d3a494`): every 2D line printed that its constructor should
  not be used; H2 (`8fc0029`): `intersectsL` in 3D and up — the closest points of the two lines, the 2D path
  untouched.
- **A structure** (`e405436`) — rule of zero on three classes, `explicit`, and H3: `createLineThroughPoints`
  called a `Vec::minus` that does not exist, so it could not be instantiated.
- **C + D** (`77c64f2`) — H7: unqualified `isnan` kept the file from compiling without CUDA. `std::isnan`
  and `std::sqrt`, the float overload nvcc had used: **32 sphere intersections bit-identical** before and
  after. `getIntersectionsWithSphere` host only (nvcc 6 → 0 in this file); const; the dangling else.
- **E docs** (`6a9f534`) — the two ways the derived classes are built, every return code (the old comments
  had the tangent and two-point cases the wrong way round).
- **F** (`5494e8d`) — `init`, and the tangent point that is not nudged. `bc6dd8c`: parameter names.

## API changes

| change | call sites |
| --- | --- |
| rule of zero on `hcLine`, `hcLine2D`, `hcLine3D` | 0 |
| `explicit` on the two defaulted constructors | 0 — built with it |
| const `intersectsSphere3D`, `intersectsPlane3D`, `getIntersectionsWithSphere` | 0 |
| `HC_HOST_DEVICE` off `getIntersectionsWithSphere` | 0 — nvcc builds every kernel |
| constructor parameters renamed | 0 — names only |

## Behaviour changes (each asked)

| id | what changed | commit | test |
| --- | --- | --- | --- |
| H6 | a line parallel below a plane misses it (0) instead of lying in it (2) | `087d07b` | `ParallelBelowAPlaneMissesIt` |
| H5 | sphere points are nudged about the sphere's centre; bit-identical for a sphere at the origin | `ebd75d5` | `SpherePointsAreTakenAboutTheSphere` |
| H1 | 2D lines are built silently | `3d3a494` | `TheDefaultConstructorIsSilent` |
| H2 | 3D (and higher) `intersectsL` answers crossing, skew, parallel and identical correctly | `8fc0029` | `TwoLinesIn3D`, `TwoLinesIn4D` |

## Left open, by decision

- **H4** — `intersectsSphere3D` computes in float; from 1 AU it loses ~0.3% of the discriminant, which decides
  hit or miss near the solar limb in `pfssSolution` and `magMapping`. Its narrowing is explicit, a `\warning`
  and a `TODO` mark it, `TheSphereIntersectionComputesInFloat` shows the error, `BUGS.md` records it.

## Deliberately left

- **No `[[nodiscard]]` on `intersectsP`/`intersectsL`** — `hcHline` ignores their status; the change is its unit's.
- **tidy, 4** — 3 magic numbers (the documented tolerances 1E-6, 1E-7), 1 `return-braced-init-list` (style).
- **audit, 8 low** — public data of a value type (documented), status returns without `[[nodiscard]]` (above).

## Verification

- full clean build: 0 errors; **900** host warnings (902; hcPlane.cpp's two gone), **10 nvcc** (16 before this
  unit, 67 before hcPlane, 350 before hcVec) — `refactor/build/2026-09-26T235143.log`.
- `tu.py check` 0 on the pair; compiles without `-DCUDA`; `doxy_check.py` 0; 15 suites green, plain and under
  the sanitizers; project audit 5389 → 5357.
