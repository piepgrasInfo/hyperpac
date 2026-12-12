# Refactored: src/euv

## src/euv — before → after

| | before | after |
| --- | ---: | ---: |
| audit score | 104 | 34 |
| high / medium / low | 2 / 31 / 32 | 0 / 7 / 20 |
| public members documented | 56 / 74 | 58 / 58 |
| compiler warnings (target files) | 27 | 0 |
| compiler warnings (other headers) | 21 | 21 |
| clang-tidy diagnostics | 124 | 18 |
| doxygen warnings | 9 | 2 |
| tests referencing the unit | 0 | 1 |

before: 2026-10-03T18:24:51 @ 0c89ac3
after: 2026-10-03T19:17:17 @ 8752688 (dirty tree: 6 files)

### Audit findings by id

| id | before | after |
| --- | ---: | ---: |
| C01 | 4 | 2 |
| C03 | 1 | 1 |
| C05 | 4 | 4 |
| D01 | 6 | 0 |
| D04 | 1 | 0 |
| D05 | 2 | 0 |
| L01 | 1 | 1 |
| L04 | 1 | 0 |
| L06 | 4 | 5 |
| L08 | 1 | 0 |
| L13 | 1 | 0 |
| M01 | 1 | 0 |
| M02 | 1 | 0 |
| M03 | 1 | 0 |
| M04 | 2 | 0 |
| M07 | 1 | 0 |
| M08 | 3 | 3 |
| S01 | 5 | 1 |
| S02 | 3 | 0 |
| S03 | 6 | 1 |
| S04 | 1 | 0 |
| S06 | 1 | 0 |
| S07 | 5 | 5 |
| S08 | 4 | 0 |
| S09 | 5 | 5 |
| T01 | 1 | 0 |

### Compiler warnings in the target files: 15 fixed, 0 new, 0 unchanged

**fixed**
- `src/euv.cpp:452` unused parameter ‘other’ [-Wunused-parameter]
- `src/euv.cpp:78` format ‘%s’ expects argument of type ‘char*’, but argument 2 has type ‘const std::string’ {aka ‘const std::__cxx11::basic_string<char>’} [-Wformat=]
- `src/euv.cpp:91` conversion to ‘uint’ {aka ‘unsigned int’} from ‘int’ may change the sign of the result [-Wsign-conversion]
- `src/euv.cpp:159` declaration of ‘euv’ shadows a member of ‘EUVmapSolution’ [-Wshadow]
- `src/euv.cpp:159` declaration of ‘solution’ shadows a member of ‘EUVmapSolution’ [-Wshadow]
- `src/euv.cpp:180` conversion from ‘double’ to ‘float’ may change value [-Wfloat-conversion]
- `src/euv.cpp:180` conversion from ‘double’ to ‘float’ changes value from ‘9.6666666666666667e-1’ to ‘9.66666639e-1f’ [-Wfloat-conversion]
- `src/euv.cpp:204` base class ‘class hcPlanet’ should be explicitly initialized in the copy constructor [-Wextra]
- `src/euv.cpp:382` declaration of ‘starSystem’ shadows a member of ‘EITobservation’ [-Wshadow]
- `src/euv.cpp:425` unused parameter ‘numTheta’ [-Wunused-parameter]
- `src/euv.cpp:425` unused parameter ‘numPhi’ [-Wunused-parameter]
- `src/euv.cpp:452` base class ‘class hcSortedListStorage<EITobservation>’ should be explicitly initialized in the copy constructor [-Wextra]
- `src/euv.cpp:485` declaration of ‘starSystem’ shadows a member of ‘EITcontainer’ [-Wshadow]
- `src/euv.cpp:508` conversion to ‘int’ from ‘uint’ {aka ‘unsigned int’} may change the sign of the result [-Wsign-conversion]
- `src/euv.cpp:391` ‘CR’ directive writing 2 bytes into a region of size between 1 and 1000 [-Wformat-overflow=]

### clang-tidy by check

| check | before | after |
| --- | ---: | ---: |
| modernize-use-nullptr | 18 | 0 |
| cppcoreguidelines-avoid-magic-numbers | 14 | 3 |
| cppcoreguidelines-pro-bounds-array-to-pointer-decay | 13 | 0 |
| cppcoreguidelines-pro-type-member-init | 12 | 0 |
| misc-const-correctness | 9 | 3 |
| bugprone-derived-method-shadowing-base-method | 4 | 5 |
| cppcoreguidelines-owning-memory | 9 | 0 |
| readability-make-member-function-const | 7 | 1 |
| misc-unused-parameters | 7 | 0 |
| cert-err33-c | 5 | 0 |
| cppcoreguidelines-explicit-virtual-functions,modernize-use-override | 4 | 1 |
| cppcoreguidelines-special-member-functions | 5 | 0 |
| google-explicit-constructor | 3 | 0 |
| modernize-use-auto | 3 | 0 |
| bugprone-copy-constructor-init | 2 | 0 |
| readability-inconsistent-declaration-parameter-name | 1 | 1 |
| readability-convert-member-functions-to-static | 1 | 1 |
| cppcoreguidelines-narrowing-conversions | 2 | 0 |
| google-build-using-namespace | 1 | 1 |
| bugprone-exception-escape | 1 | 1 |
| clang-diagnostic-non-pod-varargs | 1 | 0 |
| clang-analyzer-core.CallAndMessage | 0 | 1 |
| modernize-avoid-c-arrays | 1 | 0 |
| modernize-use-using | 1 | 0 |

### doxygen by category

| category | before | after |
| --- | ---: | ---: |
| config | 2 | 2 |
| incomplete | 6 | 0 |
| stale-doc | 1 | 0 |

## What changed, by pass

**EUVdata** - a synoptic EUV map, read by pfssSolution's footpoint analysis - and, GUI and parked, **EUVmapSolution,
DEUVdata, EITobservation, EITcontainer**: EIT's maps as spheres in the star system with a solution's field lines.

- **Gate** (in `4a6661e`'s plan): the GUI part refactored; EU1, the copies, EU4, EU3, EU5 fixed.
- **Tests** (`4a6661e`), 0 -> 7: a map's rotation and wavelength from its name, negative pixels, a name or file that
  is no map; pinned: a copy that exits, an assignment that copies nothing.
- **EU1** (`1775265`): a failed map's report named the file through `%s` with a `std::string` - garbage.
- **Copies** (`f70da43`): EUVdata by the rule of zero.
- **EU4** (`2c7acb7`): an observation's spheres appended to the star system, which owns them; one per map that
  loads; the maps' directory a parameter. They were never added, and leaked.
- **EU3** (`f9b26f5`): the mapping at the EUV height carries the solution's info, not an empty one. Its test needs
  a DPFSSsolution, whose constructor binds a null DGrid (DP1, recorded): it skips under the sanitizers (`0dc3363`).
- **EU5** (`9064637`): an analysis of a rotation not observed reports so.
- **A** (`f65aa15`): the GUI classes' printing and exiting constructors and assignments deleted.
- **B** (`4feb17f`): boost's lexical_cast out; a MagMapping made only to be named a local; `make_unique` into
  owners; the regex once; `nullptr`.
- **LSV1** (`1228366`): LeakSanitizer reported the CUDA driver's initialisation, run by a never-used solver's
  destructor; suppressed by name, recorded for laplaceSolver.
- **C** (`11b5be5`), **D** (`447adb3`), **E** (`b85ac8f`), **F** (`45cfdc5`): const; PRINTERR, shadowing,
  float casts, commented code; every class documented; the contract. 13 tests. And `8752688`: EUVdata's
  file constructor explicit, the GUI classes' moves deleted with their copies.

## API changes and the call sites updated

- **EITobservation's constructor and init** take the maps' directory, defaulting to ../data/photMaps/eit/.
- **DEUVdata** takes its map's name as a `std::string` (explicit).
- **Deleted:** the GUI classes' default constructors, copies and assignments; EUVdata's copies are generated.
- No caller outside the unit changes: pfssSolution's `new EUVdata(fn)` compiles as before.

## Behaviour changes (each one deliberate)

- **EU1:** a failed map's report names the file.
- **EUVdata copies** instead of exiting; assigns instead of printing.
- **EU4:** an observation's spheres are in the star system, drawn, owned by it, taken out with it; a sphere only
  for a map that loads.
- **EU3:** the mapping's info is the solution's.
- **EU5:** footpointAnalysis gives false, reported, for a rotation not observed.
- **The reports** go through PRINTERR/PRINTMSG.

## Deliberately left, with reason

- **Two-phase init** (S07) and **public data** (S09): the classes' public API; the GUI part has no live caller to
  change, and EUVdata's fields are read by pfssSolution.
- **The fixed EUV height (1300 km) and maximum sine latitude (14.5/15)**: TODOs, physics to decide.
- **`[[nodiscard]]`** on init/loadEUV/appendObservation (C05): their callers drop the results today.
- **EITobservation::footpointAnalysis** ignores the resolution it is given (documented, `[[maybe_unused]]`).
- **21 warnings in headers the pair includes:** theirs.
- **DP1 and LSV1:** DPFSSsolution's and laplaceSolver's units.

## Verification

- full build: `make -j16`, 0 errors; the pair 0 warnings with the strict set (27 before); doxygen 0 but config.
- tests: test_euv 13 plain; 12 and 1 skipped (DP1) under ASan/UBSan.
- `make check`: 74 of 74 binaries, 1522 tests; `make check-asan`: 74 of 74, 1511, no report (the whole log grepped) -
  at `45cfdc5`; `8752688` is compile-time only: the build and test_euv, plain and under ASan, again.
- `tools/genmakedeps.py --check`: up to date.

## Commits

`4a6661e` tests, `1775265` EU1, `f70da43` copies, `2c7acb7` EU4, `f9b26f5` EU3, `9064637` EU5, `0dc3363` DP1 skip,
`f65aa15` A, `4feb17f` B, `1228366` LSV1, `11b5be5` C, `447adb3` D, `b85ac8f` E, `45cfdc5` F, `8752688`, and the
record.
