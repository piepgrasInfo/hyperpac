# Refactored: src/XuBorovskyCompare

## src/XuBorovskyCompare — before → after

| | before | after |
| --- | ---: | ---: |
| audit score | 140 | 37 |
| high / medium / low | 5 / 32 / 51 | 1 / 3 / 26 |
| public members documented | 51 / 113 | 83 / 83 |
| compiler warnings (target files) | 133 | 0 |
| compiler warnings (other headers) | 15 | 15 |
| clang-tidy diagnostics | 607 | 94 |
| doxygen warnings | 68 | 2 |
| tests referencing the unit | 0 | 1 |

before: 2026-10-04T02:29:36 @ fa3504c
after: 2026-10-04T12:32:44 @ 0b31ced (dirty tree: 4 files)

### Audit findings by id

| id | before | after |
| --- | ---: | ---: |
| C01 | 2 | 0 |
| C02 | 4 | 0 |
| C05 | 1 | 0 |
| D01 | 10 | 0 |
| D03 | 0 | 2 |
| D04 | 1 | 0 |
| D05 | 0 | 1 |
| L01 | 1 | 1 |
| L04 | 1 | 1 |
| L05 | 6 | 2 |
| L06 | 4 | 3 |
| L09 | 1 | 1 |
| L10 | 10 | 10 |
| L13 | 2 | 0 |
| M01 | 3 | 1 |
| M02 | 1 | 1 |
| M04 | 2 | 0 |
| M05 | 1 | 0 |
| M08 | 3 | 0 |
| S01 | 7 | 2 |
| S02 | 4 | 0 |
| S03 | 6 | 0 |
| S04 | 6 | 2 |
| S06 | 1 | 0 |
| S07 | 2 | 0 |
| S08 | 5 | 0 |
| S09 | 4 | 4 |
| T01 | 1 | 0 |

### Compiler warnings in the target files: 72 fixed, 0 new, 0 unchanged

**fixed**
- `src/XuBorovskyCompare.cpp:37` declaration of ‘speed’ shadows a member of ‘MagfieldInsituCompareSample’ [-Wshadow]
- `src/XuBorovskyCompare.cpp:37` declaration of ‘magInsitu’ shadows a member of ‘MagfieldInsituCompareSample’ [-Wshadow]
- `src/XuBorovskyCompare.cpp:37` declaration of ‘date’ shadows a member of ‘MagfieldInsituCompareSample’ [-Wshadow]
- `src/XuBorovskyCompare.cpp:116` declaration of ‘CRnum’ shadows a member of ‘XuBorovskySample’ [-Wshadow]
- `src/XuBorovskyCompare.cpp:116` declaration of ‘density’ shadows a member of ‘XuBorovskySample’ [-Wshadow]
- `src/XuBorovskyCompare.cpp:116` declaration of ‘speed’ shadows a member of ‘XuBorovskySample’ [-Wshadow]
- `src/XuBorovskyCompare.cpp:116` declaration of ‘magInsitu’ shadows a member of ‘XuBorovskySample’ [-Wshadow]
- `src/XuBorovskyCompare.cpp:116` declaration of ‘date’ shadows a member of ‘XuBorovskySample’ [-Wshadow]
- `src/XuBorovskyCompare.cpp:272` declaration of ‘compResPhi’ shadows a member of ‘MagfieldInsituCompare’ [-Wshadow]
- `src/XuBorovskyCompare.cpp:272` declaration of ‘compResTheta’ shadows a member of ‘MagfieldInsituCompare’ [-Wshadow]
- `src/XuBorovskyCompare.cpp:272` declaration of ‘compResR’ shadows a member of ‘MagfieldInsituCompare’ [-Wshadow]
- `src/XuBorovskyCompare.cpp:272` declaration of ‘shcOrder’ shadows a member of ‘MagfieldInsituCompare’ [-Wshadow]
- `src/XuBorovskyCompare.cpp:272` declaration of ‘sourceSurfaceRadius’ shadows a member of ‘MagfieldInsituCompare’ [-Wshadow]
- `src/XuBorovskyCompare.cpp:271` declaration of ‘ellipticity’ shadows a member of ‘MagfieldInsituCompare’ [-Wshadow]
- `src/XuBorovskyCompare.cpp:271` declaration of ‘method’ shadows a member of ‘MagfieldInsituCompare’ [-Wshadow]
- `src/XuBorovskyCompare.cpp:271` declaration of ‘samplePeriod’ shadows a member of ‘MagfieldInsituCompare’ [-Wshadow]
- `src/XuBorovskyCompare.cpp:271` declaration of ‘end’ shadows a member of ‘MagfieldInsituCompare’ [-Wshadow]
- `src/XuBorovskyCompare.cpp:271` declaration of ‘start’ shadows a member of ‘MagfieldInsituCompare’ [-Wshadow]
- `src/XuBorovskyCompare.cpp:270` declaration of ‘binUpperBounds’ shadows a member of ‘MagfieldInsituCompare’ [-Wshadow]
- `src/XuBorovskyCompare.cpp:270` declaration of ‘numBins’ shadows a member of ‘MagfieldInsituCompare’ [-Wshadow]
- `src/XuBorovskyCompare.cpp:270` declaration of ‘instSpeed’ shadows a member of ‘MagfieldInsituCompare’ [-Wshadow]
- `src/XuBorovskyCompare.cpp:270` declaration of ‘instMag’ shadows a member of ‘MagfieldInsituCompare’ [-Wshadow]
- `src/XuBorovskyCompare.cpp:934` use of old-style cast to ‘double’ [-Wold-style-cast]
- `src/XuBorovskyCompare.cpp:821` declaration of ‘numThreads’ shadows a member of ‘XuBorovskyCompare’ [-Wshadow]
- `src/XuBorovskyCompare.cpp:506` declaration of ‘CRnumbers’ shadows a member of ‘XuBorovskyCompare’ [-Wshadow]
- `src/XuBorovskyCompare.cpp:506` declaration of ‘numCR’ shadows a member of ‘XuBorovskyCompare’ [-Wshadow]
- `src/XuBorovskyCompare.cpp:505` declaration of ‘icmeFN’ shadows a member of ‘XuBorovskyCompare’ [-Wshadow]
- `src/XuBorovskyCompare.cpp:505` declaration of ‘compResPhi’ shadows a member of ‘XuBorovskyCompare’ [-Wshadow]
- `src/XuBorovskyCompare.cpp:505` declaration of ‘compResTheta’ shadows a member of ‘XuBorovskyCompare’ [-Wshadow]
- `src/XuBorovskyCompare.cpp:505` declaration of ‘compResR’ shadows a member of ‘XuBorovskyCompare’ [-Wshadow]
- `src/XuBorovskyCompare.cpp:505` declaration of ‘shcOrder’ shadows a member of ‘XuBorovskyCompare’ [-Wshadow]
- `src/XuBorovskyCompare.cpp:505` declaration of ‘sourceSurfaceRadius’ shadows a member of ‘XuBorovskyCompare’ [-Wshadow]
- `src/XuBorovskyCompare.cpp:504` declaration of ‘ellipticity’ shadows a member of ‘XuBorovskyCompare’ [-Wshadow]
- `src/XuBorovskyCompare.cpp:504` declaration of ‘method’ shadows a member of ‘XuBorovskyCompare’ [-Wshadow]
- `src/XuBorovskyCompare.cpp:504` declaration of ‘excludedRot’ shadows a member of ‘XuBorovskyCompare’ [-Wshadow]
- `src/XuBorovskyCompare.cpp:504` declaration of ‘end’ shadows a member of ‘XuBorovskyCompare’ [-Wshadow]
- `src/XuBorovskyCompare.cpp:504` declaration of ‘start’ shadows a member of ‘XuBorovskyCompare’ [-Wshadow]
- `src/XuBorovskyCompare.cpp:503` declaration of ‘instXB’ shadows a member of ‘XuBorovskyCompare’ [-Wshadow]
- `src/XuBorovskyCompare.cpp:503` declaration of ‘instMag’ shadows a member of ‘XuBorovskyCompare’ [-Wshadow]
- `src/XuBorovskyCompare.cpp:1150` declaration of ‘compResPhi’ shadows a member of ‘threadParameterXB’ [-Wshadow]
- … +32 more

### clang-tidy by check

| check | before | after |
| --- | ---: | ---: |
| cppcoreguidelines-avoid-magic-numbers | 178 | 50 |
| misc-const-correctness | 165 | 10 |
| cppcoreguidelines-owning-memory | 74 | 5 |
| modernize-use-nullptr | 48 | 0 |
| cert-err33-c | 19 | 14 |
| bugprone-pointer-arithmetic-on-polymorphic-object | 25 | 6 |
| modernize-use-auto | 18 | 1 |
| cppcoreguidelines-narrowing-conversions | 8 | 0 |
| readability-make-member-function-const | 8 | 0 |
| cppcoreguidelines-prefer-member-initializer | 7 | 0 |
| cppcoreguidelines-pro-type-member-init | 7 | 0 |
| clang-analyzer-deadcode.DeadStores | 6 | 0 |
| cppcoreguidelines-special-member-functions | 4 | 2 |
| performance-unnecessary-value-param | 6 | 0 |
| cppcoreguidelines-init-variables | 4 | 1 |
| modernize-avoid-c-arrays | 5 | 0 |
| google-explicit-constructor | 4 | 0 |
| readability-non-const-parameter | 4 | 0 |
| modernize-use-equals-default | 3 | 0 |
| cppcoreguidelines-pro-bounds-array-to-pointer-decay | 1 | 1 |
| cppcoreguidelines-explicit-virtual-functions,modernize-use-override | 2 | 0 |
| google-build-using-namespace | 1 | 1 |
| readability-inconsistent-declaration-parameter-name | 1 | 1 |
| bugprone-integer-division | 1 | 1 |
| bugprone-unused-local-non-trivial-variable | 2 | 0 |
| readability-simplify-boolean-expr | 2 | 0 |
| performance-inefficient-vector-operation | 0 | 1 |
| cppcoreguidelines-avoid-non-const-global-variables | 1 | 0 |
| clang-analyzer-optin.performance.Padding | 1 | 0 |
| cppcoreguidelines-pro-type-cstyle-cast | 1 | 0 |
| modernize-use-using | 1 | 0 |

### doxygen by category

| category | before | after |
| --- | ---: | ---: |
| config | 2 | 2 |
| incomplete | 1 | 0 |
| other | 1 | 0 |
| stale-doc | 1 | 0 |
| undocumented | 63 | 0 |

## What changed, by pass

**MagfieldInsituCompareSample** and **XuBorovskySample** (a sample: the model's field at the back-mapped footpoint, the
field in situ, the plasma), **MagfieldInsituCompare** (binned by speed), **XuBorovskyCompare** (by rotation and by Xu and
Borovsky's kind of solar wind), and the analysis that fills them - parked, all of it: the batch's one caller, in
interpMagField, runs after an `exit(1)`; MagfieldInsituCompare is never made; histogramSWstreams' call is commented out.

- **Gate** (in `4de49d0`'s plan): refactored, all of it; the thread pool fixed; XB1-XB8 and XB10-XB12 deferred - kept
  as they are, each pinned by a test; the commented copy of getType, the debug blocks and the per-sample prints gone,
  the footpoint file, the batch's single runs and the histogram's other output kept, marked.
- **Tests** (`4de49d0`), 0 -> 34: the samples and the four kinds (inputs computed by hand from the scheme's formulas),
  both compares and their dumps, and analyzeXuBorovsky as far as it runs without a PFSS solution - empty configuration
  files get it past the check, the solution's other files are missing, so its first sample cannot load one. The
  deferred findings pinned; their leaks (XB4, XB11) suppressed by finding, as TC2's.
- **The pool** (`4be4363`): NUMTHREADS std::threads take the blocks from an atomic counter and are joined, each block
  with a solution of its own; the same driver without NUMTHREADS, on one thread - that build had failed.
- **A** (`32a78d2`): the samples are values (explicit, defaulted copies and moves, one const `<=>` by date);
  XuBorovskyCompare's counts and bins vectors and arrays, built by its constructor, the rotations as spans;
  MagfieldInsituCompare built by its constructors around the buffers it keeps (XB3, XB4).
- **B** (`ec3541d`): addSample by const reference, the bin's copy (XB9); the dump's 22 arrays vectors, the rotations
  a vector, the batch's parameters std::arrays (two VLAs); nullptr.
- **C** (`49c6754`): const members and [[nodiscard]]; dates, strings and scalars by const reference or by value,
  read-only instruments through pointers to const; 136 of tidy's 138 locals const, west of the type.
- **D** (`43445c0`): the file's functions in an anonymous namespace (the free `loadObservations` is `loadAndAverage`);
  the dump's 340 lines as a cross-validation helper and a sort between NaNs - byte for byte the same dumps; the dead
  "old approach" and its `exit(1)` out of getPosBM_HGC_s, the grid cast only when elliptical; the gate's cleanup;
  PRINTERR for errors.
- **E** (`08f72c0`, `0b31ced`), the strict warnings (`0e8fbe0`), **F** (`8b3c5fa`): a `\file` block and every class and member
  documented - frames and units (the density is 1/m^3, not kg/m^3), the scheme's criteria, the deferred findings where
  they live; the constructors' parameters renamed from the members, the implicit conversions cast; the contract, 39
  tests, a dump of the old code as the expected text.

## API changes and the call sites updated

- **The samples' constructors** are explicit and take `const &`; the comparisons are `==` and `<=>`, const.
- **XuBorovskyCompare** takes its rotations and excluded rotations as spans (no counts), the number of threads is the
  pool's (the parameter went); its counts are vectors; initNULL, init and clear went; `addSample` takes a const
  reference; `dump` is const.
- **MagfieldInsituCompare**'s bounds are a `const hcFloat *`; initNULL, init and clear went (allocate and copyCounts
  are private); `addSample` takes a const reference.
- **analyzeXuBorovsky** and **batchXuBorovsky** take `const uint *` excluded rotations, the batch const dates:
  interpMagField's `uint *` and dates convert - no call site changed.

## Behaviour changes (each one deliberate)

- **The pool**, as listed in BUGS.md: no spin, no polling, no races on the counters, no exit; the same blocks.
- **addSample** keeps a copy; the caller keeps its sample (XB9).
- **The gate's cleanup:** each sample's date and each "exclude" are no longer printed; errors come through PRINTERR
  (time and place first, the text as it was).
- **getPosBM_HGC_s** no longer computes the old approach - its only effect was an `exit(1)` on a negative
  discriminant, which a line through the Sun's centre, inside the surface, cannot give.

## Deliberately left, with reason

- **XB1-XB8, XB10-XB12:** deferred at the gate, pinned by tests, named where they act. Because of them
  MagfieldInsituCompare keeps its raw buffers and no destructor (M01 high, S01, S04 in the audit), XuBorovskyCompare
  its copy that copies nothing (S01, S04), and `loadAndAverage` its raw `new` per record (M02).
- **The commented-out parked parts** - the footpoint file, the batch's single runs, the histogram's other output -
  kept as decided (L05).
- **The analysis' report on cout** (L04): it is the analysis' progress, as the old code printed it.
- **The long parameter lists** (L10): an options struct would be an API of its own; the one caller is parked.
- **clang-tidy's 94:** 50 magic numbers (the report's column widths, the scheme's coefficients), the rest the deferred
  raw buffers and the parked code's.
- **The audit's D03 and D05** on the samples' defaulted members and XuBorovskyCompare's constructor are misreads:
  doxygen reports nothing for them.
- **The analysis loop past loading a solution, getPosBM_HGC_s and histogramSWstreams** are untested: the first two
  need a PFSS solution's grid, the last is file-local and never called.

## Verification

- full build: `make -j16`, 0 errors; the pair 0 warnings with the strict set (133 before); doxygen 0 but the
  Doxyfile's 2 config notices (68 before).
- tests: test_XuBorovskyCompare 39, plain and under ASan/UBSan, the whole log grepped; the leaks of XB4 and XB11
  suppressed by finding and counted (`print_suppressions`).
- the dumps of fifteen compares and a MagfieldInsituCompare byte for byte the same before and after pass D and the
  strict warnings (a scratch test, deleted); one of them is now F's expected text.
- the source compiles without NUMTHREADS (`-UNUMTHREADS -fsyntax-only`): it failed before the pool.
- `make check`: 79 of 79 binaries, 1677 tests; `make check-asan`: 79 of 79, 1666, no report (the whole log grepped) -
  at `8b3c5fa`; `0b31ced` (comments, the Makefile's header list) rebuilt and the unit's tests rerun, both builds.
- `tools/genmakedeps.py --check`: up to date.
- No smoke run of its own: nothing in the program reaches the unit; level 11's end screenshots scenes 1 and 2.

## Commits

`4de49d0` tests and the plan, `4be4363` the pool, `32a78d2` A, `ec3541d` B, `49c6754` C, `43445c0` D, `08f72c0` E,
`0e8fbe0` strict warnings, `8b3c5fa` F, `0b31ced` comments and the Makefile, and the record.
