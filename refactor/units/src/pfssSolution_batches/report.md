# Refactored: src/pfssSolution_batches

## src/pfssSolution_batches — before → after

| | before | after |
| --- | ---: | ---: |
| audit score | 16 | 12 |
| high / medium / low | 0 / 2 / 12 | 0 / 1 / 10 |
| public members documented | 0 / 0 | 0 / 0 |
| compiler warnings (target files) | 11 | 0 |
| compiler warnings (other headers) | 7 | 7 |
| clang-tidy diagnostics | 205 | 133 |
| doxygen warnings | 14 | 14 |
| tests referencing the unit | 35 | 36 |

before: 2026-10-05T00:18:04 @ 07e1891 (dirty tree: 18 files)
after: 2026-10-09T13:44:53 @ 1c7ab6c (dirty tree: 17 files)

### Audit findings by id

| id | before | after |
| --- | ---: | ---: |
| L01 | 1 | 1 |
| L04 | 1 | 1 |
| L05 | 1 | 1 |
| L06 | 1 | 0 |
| L10 | 7 | 7 |
| L11 | 1 | 0 |
| L13 | 1 | 1 |
| M03 | 1 | 0 |
| M07 | 1 | 1 |

### Compiler warnings in the target files: 6 fixed, 0 new, 0 unchanged

**fixed**
- `src/pfssSolution_batches.cpp:164` declaration of ‘method’ shadows a member of ‘PFSSsolution’ [-Wshadow]
- `src/pfssSolution_batches.cpp:645` unused parameter ‘compThetaRes’ [-Wunused-parameter]
- `src/pfssSolution_batches.cpp:645` unused parameter ‘compPhiRes’ [-Wunused-parameter]
- `src/pfssSolution_batches.cpp:382` unused parameter ‘rDistribution’ [-Wunused-parameter]
- `src/pfssSolution_batches.cpp:382` unused parameter ‘geomIncFactor’ [-Wunused-parameter]
- `src/pfssSolution_batches.cpp:477` conversion from ‘double’ to ‘uint’ {aka ‘unsigned int’} may change value [-Wfloat-conversion]

### clang-tidy by check

| check | before | after |
| --- | ---: | ---: |
| misc-const-correctness | 66 | 63 |
| cppcoreguidelines-avoid-magic-numbers | 69 | 47 |
| cppcoreguidelines-pro-bounds-array-to-pointer-decay | 16 | 2 |
| cert-err33-c | 16 | 0 |
| bugprone-unused-local-non-trivial-variable | 7 | 7 |
| cppcoreguidelines-init-variables | 5 | 5 |
| bugprone-swapped-arguments | 5 | 5 |
| misc-unused-parameters | 9 | 0 |
| modernize-avoid-c-arrays | 4 | 1 |
| readability-inconsistent-declaration-parameter-name | 4 | 0 |
| cppcoreguidelines-avoid-non-const-global-variables | 1 | 1 |
| google-build-using-namespace | 1 | 1 |
| bugprone-inc-dec-in-conditions | 1 | 1 |
| cppcoreguidelines-narrowing-conversions | 1 | 0 |

### doxygen by category

| category | before | after |
| --- | ---: | ---: |
| config | 2 | 2 |
| stale-doc | 12 | 12 |

## What changed, by pass

Part of the pfssSolution unit: 15 of PFSSsolution's members - the batches over a folder of magnetograms, the parameter
studies and the comparisons - all parked (their callers are never called, or have none). The narrative, the API, the
findings and the verification are in `refactor/units/src/pfssSolution/report.md`; what touched this file:

- **B** (`26fd955`): the sprintf'd names - compareRdist's file name a string, the threshold study's id an ostringstream
  in printf's %E, the scale methods' ids a constexpr array.
- **C** (`ccd0f80`): tidy's const locals; `batchMap`'s parameter named `outDir`, as the header.
- **D** (`779bd53`): the banners of dashes and their "concluded" lines one PRINTMSG at each end, the parameters one
  line (45 banner lines in both sources); PS4 and PS5 marked at the studies' and comparisons' calls, naming
  `studies-and-comparisons.pdf`; the commented-out batchCoronagraphAnalysis kept, marked.
- **E** (`3252ac3`): the doc blocks, which doubled the header's, plain comments where they said something.
- **Strict warnings** (`623565f`) 11 -> 0: the unused resolutions [[maybe_unused]], the footpoint batch's method
  `solutionMethod` (it shadowed the parked member), the shells' count.
- **`1c7ab6c`:** the footpoint batch's two end iterators const, declared apart - tidy's fix does not split them.

## Behaviour changes (each one deliberate)

- The messages, as above. The studies still compute nothing (PS4), the two comparisons still cannot run (PS5): deferred.

## Deliberately left, with reason

- **PS4, PS5** (`studies-and-comparisons.pdf`): the calls in the older argument order, compareRdist's uninitialised
  `char idString[1000]`, compareAnaInter's `exit(1)` - pinned by `TheSourceSurfaceStudyComputesNothing` and
  `TheAnalyticComparisonEndsTheProgram`.
- **doxygen's 12 stale docs**: doxygen run on this file alone, without pfssSolution.h, which declares and documents the
  members; 0 with the header (the unit's check).
- **tidy's 63 const-correctness on `mess`**: PRINTERR/PRINTMSG's own variable (hcTools' macro); its 5
  bugprone-swapped-arguments are PS4's calls.

## Verification

See the pfssSolution report; `tu.py check --werror` on this file 0.

## Commits

`26fd955` B, `ccd0f80` C, `779bd53` D, `3252ac3` E, `623565f` strict warnings, `1c7ab6c` the end iterators.
