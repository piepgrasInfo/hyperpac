# Refactored: src/delaunayStereographic

## src/delaunayStereographic — before → after

| | before | after |
| --- | ---: | ---: |
| audit score | 6 | 0 |
| high / medium / low | 1 / 0 / 1 | 0 / 0 / 0 |
| public members documented | 0 / 0 | 0 / 0 |
| compiler warnings (target files) | 0 | 0 |
| compiler warnings (other headers) | 0 | 0 |
| clang-tidy diagnostics | 19 | 19 |
| doxygen warnings | 2 | 2 |
| tests referencing the unit | 0 | 1 |

before: 2026-10-10T13:26:49 @ ae5ad39
after: 2026-10-10T13:32:31 @ 9b15dc8

### Audit findings by id

| id | before | after |
| --- | ---: | ---: |
| D04 | 1 | 0 |
| T01 | 1 | 0 |

### Compiler warnings in the target files: 0 fixed, 0 new, 0 unchanged

### clang-tidy by check

| check | before | after |
| --- | ---: | ---: |
| clang-diagnostic-error | 19 | 19 |

### doxygen by category

| category | before | after |
| --- | ---: | ---: |
| config | 2 | 2 |

## What changed, by pass

**delaunayStereographic.h/.cpp**: an umbrella header for the spherical Delaunay triangulation - its three units in one
include, nothing of its own. Parked: nothing includes it, and its one-line .cpp is not in the build
(refactor/README.md, "Known problems"). delaunayStereographic.h 11 -> 16 lines; the .cpp unchanged.

- **Gate** (`21502e3`'s plan): refactor, not go - a compile test and the `\file` doc; no code changes.
- **Tests** (`21502e3`), 0 -> 1: tests/test_delaunayStereographic.cpp includes the header first and alone - it is
  self-contained - static_asserts the three units' types through it, and builds one triangle from three points. It
  is where the header compiles in the build.
- **E** (`9b15dc8`): the plain comment a `\file` block - what it gives, that it is parked, what keeps it compiling.
- **A-D, F**: nothing to do - no declarations, no code.

## API changes and the call sites updated

- none (0 call sites).

## Behaviour changes (each one deliberate)

- none.

## Deliberately left, with reason

- **The .cpp unbuilt**: an empty translation unit; wiring it into `OBJECTS` is the deferred Makefile step
  (HANDOFF item 10).
- **The snapshots' 19 clang-tidy errors and 1 compile error**: the tools find no build rule for the .cpp and fall
  back to flags without `-DhcFloat=double` and Bullet's include path - `hcFloat` unknown, `LinearMath/btVector3.h`
  not found. With the build's flags the header compiles without warnings in its test.

## Verification

- full build (`9b15dc8`): `make -j` clean; `genmakedeps.py --check` up to date. `tu.py check` has no build rule for
  the .cpp (see above); the header compiles without warnings in its test.
- tests: `make check` 90/90 binaries, 1869 tests; tests/test_delaunayStereographic.cpp 1, under the sanitizers too.
- sanitizers: `make check-asan` 90 binaries, 1836 tests, clean.
- doxy_check 0 besides the Doxyfile's two config notices.
- scene 2's frame at 5 s byte-identical to level 11's reference; no hyperpac process left.

## Commits

`21502e3` tests, `9b15dc8` E.
