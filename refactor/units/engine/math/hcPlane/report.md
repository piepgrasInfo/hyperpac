# Refactored: engine/math/hcPlane

## engine/math/hcPlane — before → after

| | before | after |
| --- | ---: | ---: |
| audit score | 29 | 4 |
| high / medium / low | 1 / 9 / 6 | 0 / 1 / 2 |
| public members documented | 5 / 12 | 8 / 8 |
| compiler warnings (target files) | 6 | 0 |
| compiler warnings (other headers) | 2 | 2 |
| clang-tidy diagnostics | 12 | 3 |
| doxygen warnings | 18 | 2 |
| tests referencing the unit | 0 | 1 |

before: 2026-09-26T21:34:44 @ b747c14
after: 2026-09-26T23:23:39 @ 607ff44 (dirty tree: 1 files)

### Audit findings by id

| id | before | after |
| --- | ---: | ---: |
| C01 | 1 | 0 |
| C05 | 1 | 1 |
| D01 | 3 | 0 |
| D04 | 1 | 0 |
| L02 | 1 | 0 |
| L04 | 1 | 0 |
| L13 | 1 | 0 |
| S01 | 1 | 0 |
| S02 | 1 | 0 |
| S03 | 1 | 0 |
| S04 | 1 | 0 |
| S07 | 1 | 1 |
| S09 | 1 | 1 |
| T01 | 1 | 0 |

### Compiler warnings in the target files: 4 fixed, 0 new, 0 unchanged

**fixed**
- `engine/math/hcPlane.cpp:49` declaration of ‘normal’ shadows a member of ‘hcPlane3D’ [-Wshadow]
- `engine/math/hcPlane.cpp:49` declaration of ‘pos’ shadows a member of ‘hcPlane3D’ [-Wshadow]
- `engine/math/hcPlane.cpp:43` unused parameter ‘other’ [-Wunused-parameter]
- `engine/math/hcPlane.cpp:105` unused variable ‘angle’ [-Wunused-variable]

### clang-tidy by check

| check | before | after |
| --- | ---: | ---: |
| misc-const-correctness | 8 | 3 |
| cppcoreguidelines-special-member-functions | 1 | 0 |
| google-explicit-constructor | 1 | 0 |
| misc-unused-parameters | 1 | 0 |
| cppcoreguidelines-init-variables | 1 | 0 |

### doxygen by category

| category | before | after |
| --- | ---: | ---: |
| config | 2 | 2 |
| incomplete | 8 | 0 |
| undocumented | 8 | 0 |

## What changed, by pass

- **Tests first** (`a2d4b0c`) — nine characterization tests; P1 pinned as a gtest death test.
- **Fixes, as decided** — P1 (`50b808a`): collinear points no longer `exit(1)`, they are reported and
  `init` returns `false`; P2 (`1879c5f`): coincident points no longer give a null normal reported as
  success, refused at `normalize()`'s own threshold so no plane that formed before stops forming; P3
  (`10a4fea`): `operator==` implemented — parallel normals of either sign, the other's point in the plane.
- **A structure** (`d0df675`) — rule of zero, default member initialisers, `clear`/`initNULL` gone,
  `explicit`; a failed three-point construction still leaves a null normal, pinned.
- **C + D** (`680c388`) — const locals, errors through `PRINTERR`, the unused angle, guard. 6 → 0 warnings.
- **E docs** (`12475c5`) — `\file`, both classes, every member. **F** — the null-normal edge of
  equality.

## API changes

| change | call sites |
| --- | --- |
| `clear()`, `initNULL()` removed | 0 — built without them |
| `explicit hcPlane3D(point = …, normal = …)` | 0 — built with it |
| `operator==` const, `[[nodiscard]]`, implemented | 0 callers |
| constructor parameters renamed `point`, `normalVector` | 0 — names only |

## Behaviour changes (each one deliberate, each asked)

| id | what changed | commit | test |
| --- | --- | --- | --- |
| P1 | collinear points: error and `false`, not `exit(1)` | `50b808a` | `CollinearPointsAreRefused` |
| P2 | coincident points: error and `false`, not a null normal and `true` | `1879c5f` | `CoincidentPointsAreRefused` |
| P3 | `operator==` compares planes | `10a4fea` | `EqualityIsTheSamePlane` |

Output only: the null-normal message goes to stderr through `PRINTERR`.

## Deliberately left, with reason

- **`hcPlaneND`**, empty, kept by decision and documented as a placeholder.
- **The collinearity test through `hcLine<3>::intersectsP`** — kept: replacing it with a cross-product
  test would change which nearly-collinear triples count as collinear. P2 closes the case it missed.
- **`init()` without `[[nodiscard]]`** — both constructors and `hcDPlane3D` ignore it by design; the
  plane carries the failure in its normal.
- **audit: S07 medium** — `init()` stays public: it is the re-initialiser `hcDPlane3D::init` uses, and
  the constructors are built on it. **S09 low**, the public data of a value type (documented); **C05 low**,
  `init()` without `[[nodiscard]]` (above). tidy's 3 are `const` on the local inside the `PRINTERR` macro.

## Found in callers, for their units (BUGS.md)

- `hcDPlane3D::operator=` (`engine/hcDFragment3D.cpp`) calls itself: infinite recursion on assignment.
  Latent — `hcDPlane3D` is only ever `new`ed (`engine/application.cpp:138`).
- `engine/testEnv.cpp:1185`, `hcPlane3D plane0();`, declares a function.

## Verification

- full build clean; `tu.py check` 0 on the pair; `doxy_check.py` 0; 14 suites green, plain and under the
  sanitizers; `genmakedeps.py --check` clean.
