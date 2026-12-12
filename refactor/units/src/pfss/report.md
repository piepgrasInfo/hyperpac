# Refactored: src/pfss

## src/pfss — before → after

| | before | after |
| --- | ---: | ---: |
| audit score | 131 | 12 |
| high / medium / low | 7 / 33 / 30 | 0 / 1 / 10 |
| public members documented | 46 / 80 | 55 / 55 |
| compiler warnings (target files) | 96 | 0 |
| compiler warnings (other headers) | 0 | 0 |
| clang-tidy diagnostics | 696 | 78 |
| doxygen warnings | 40 | 2 |
| tests referencing the unit | 0 | 1 |

before: 2026-10-04T16:51:39 @ a012209
after: 2026-10-04T18:17:17 @ 7010063 (dirty tree: 5 files)

### Audit findings by id

| id | before | after |
| --- | ---: | ---: |
| C01 | 4 | 0 |
| C02 | 1 | 1 |
| C04 | 3 | 0 |
| C05 | 2 | 1 |
| D01 | 7 | 0 |
| D04 | 1 | 0 |
| L01 | 2 | 1 |
| L03 | 1 | 0 |
| L04 | 1 | 1 |
| L05 | 2 | 3 |
| L06 | 6 | 0 |
| L09 | 3 | 1 |
| L13 | 1 | 0 |
| M01 | 3 | 0 |
| M02 | 1 | 0 |
| M03 | 5 | 0 |
| M04 | 1 | 0 |
| M05 | 1 | 0 |
| M07 | 1 | 0 |
| S01 | 5 | 0 |
| S02 | 2 | 0 |
| S04 | 3 | 0 |
| S05 | 2 | 0 |
| S06 | 2 | 0 |
| S07 | 5 | 1 |
| S08 | 3 | 0 |
| S09 | 3 | 3 |
| T01 | 1 | 0 |

### Compiler warnings in the target files: 23 fixed, 0 new, 0 unchanged

**fixed**
- `src/pfss.cpp:884` use of old-style cast to ‘double’ [-Wold-style-cast]
- `src/pfss.cpp:49` unused variable ‘fac’ [-Wunused-variable]
- `src/pfss.cpp:592` unused parameter ‘other’ [-Wunused-parameter]
- `src/pfss.cpp:1417` use of old-style cast to ‘uint’ {aka ‘unsigned int’} [-Wold-style-cast]
- `src/pfss.cpp:471` base class ‘class PFSSsolution_SHC’ should be explicitly initialized in the copy constructor [-Wextra]
- `src/pfss.cpp:565` use of old-style cast to ‘int’ [-Wold-style-cast]
- `src/pfss.cpp:791` declaration of ‘order’ shadows a member of ‘CSSS_magfield’ [-Wshadow]
- `src/pfss.cpp:1501` conversion to ‘uint’ {aka ‘unsigned int’} from ‘int’ may change the sign of the result [-Wsign-conversion]
- `src/pfss.cpp:958` conversion from ‘double’ to ‘float’ may change value [-Wfloat-conversion]
- `src/pfss.cpp:962` unused parameter ‘maxSinLat’ [-Wunused-parameter]
- `src/pfss.cpp:962` unused parameter ‘minSinLat’ [-Wunused-parameter]
- `src/pfss.cpp:1095` conversion to ‘long unsigned int’ from ‘int’ may change the sign of the result [-Wsign-conversion]
- `src/pfss.cpp:1095` use of old-style cast to ‘double**’ [-Wold-style-cast]
- `src/pfss.cpp:1274` comparison of integer expressions of different signedness: ‘uint’ {aka ‘unsigned int’} and ‘int’ [-Wsign-compare]
- `src/pfss.cpp:1101` use of old-style cast to ‘double*’ [-Wold-style-cast]
- `src/pfss.cpp:1265` use of old-style cast to ‘long double’ [-Wold-style-cast]
- `src/pfss.cpp:1413` conversion from ‘double’ to ‘uint’ {aka ‘unsigned int’} may change value [-Wfloat-conversion]
- `src/pfss.cpp:1496` conversion from ‘double’ to ‘float’ changes value from ‘1.2e+0’ to ‘1.20000005e+0f’ [-Wfloat-conversion]
- `src/pfss.cpp:1496` conversion from ‘double’ to ‘float’ changes value from ‘2.9999999999999999e-1’ to ‘3.00000012e-1f’ [-Wfloat-conversion]
- `src/pfss.cpp:1458` conversion from ‘float’ to ‘uint’ {aka ‘unsigned int’} may change value [-Wfloat-conversion]
- `src/pfss.cpp:1474` use of old-style cast to ‘float’ [-Wold-style-cast]
- `src/pfss.cpp:1483` conversion from ‘uint’ {aka ‘unsigned int’} to ‘float’ may change value [-Wconversion]
- `src/pfss.cpp:1546` unused variable ‘distance’ [-Wunused-variable]

### clang-tidy by check

| check | before | after |
| --- | ---: | ---: |
| cppcoreguidelines-avoid-magic-numbers | 118 | 44 |
| cppcoreguidelines-pro-bounds-array-to-pointer-decay | 124 | 0 |
| misc-const-correctness | 78 | 16 |
| cppcoreguidelines-owning-memory | 56 | 0 |
| cert-err33-c | 37 | 0 |
| bugprone-unchecked-string-to-number-conversion | 23 | 12 |
| cppcoreguidelines-init-variables | 29 | 0 |
| bugprone-pointer-arithmetic-on-polymorphic-object | 25 | 0 |
| modernize-use-nullptr | 21 | 0 |
| modernize-avoid-c-arrays | 17 | 3 |
| cppcoreguidelines-no-malloc | 16 | 0 |
| clang-analyzer-security.insecureAPI.strcpy | 14 | 0 |
| cppcoreguidelines-prefer-member-initializer | 14 | 0 |
| clang-analyzer-deadcode.DeadStores | 12 | 0 |
| cppcoreguidelines-narrowing-conversions | 10 | 0 |
| cppcoreguidelines-pro-type-cstyle-cast | 8 | 0 |
| cppcoreguidelines-explicit-virtual-functions,modernize-use-override | 8 | 0 |
| cppcoreguidelines-pro-type-member-init | 7 | 0 |
| clang-analyzer-security.ArrayBound | 6 | 0 |
| bugprone-inc-dec-in-conditions | 6 | 0 |
| clang-analyzer-core.NonNullParamChecker | 6 | 0 |
| cppcoreguidelines-special-member-functions | 5 | 0 |
| clang-analyzer-optin.cplusplus.VirtualCall | 5 | 0 |
| clang-analyzer-optin.taint.TaintedAlloc | 4 | 0 |
| modernize-use-auto | 4 | 0 |
| bugprone-suspicious-string-compare | 4 | 0 |
| clang-analyzer-unix.MallocSizeof | 4 | 0 |
| bugprone-derived-method-shadowing-base-method | 2 | 2 |
| misc-unused-parameters | 4 | 0 |
| bugprone-multi-level-implicit-pointer-conversion | 4 | 0 |
| readability-make-member-function-const | 4 | 0 |
| cppcoreguidelines-macro-usage | 3 | 0 |
| clang-analyzer-optin.core.EnumCastOutOfRange | 3 | 0 |
| google-build-using-namespace | 2 | 1 |
| clang-analyzer-unix.Stream | 2 | 0 |
| modernize-deprecated-headers | 2 | 0 |
| clang-analyzer-optin.cplusplus.UninitializedObject | 2 | 0 |
| google-explicit-constructor | 2 | 0 |
| bugprone-copy-constructor-init | 2 | 0 |
| readability-convert-member-functions-to-static | 1 | 0 |
| readability-simplify-boolean-expr | 1 | 0 |
| clang-analyzer-core.UndefinedBinaryOperatorResult | 1 | 0 |

### doxygen by category

| category | before | after |
| --- | ---: | ---: |
| config | 2 | 2 |
| incomplete | 21 | 0 |
| undocumented | 17 | 0 |

## What changed, by pass

**PFSSsolution_SHC** (the base), **PFSSsolution_SHC_sun** (Xudong Sun's equations, what PFSSsolution computes),
**PFSSsolution_SHC_hoek** (parked), **CSSS_magfield** (SphericalGrid::evaluateCSSS), **PFSS_visualization** (GUI,
parked), and the two dipole fields (parked). pfss.cpp 1576 -> 1047 lines.

- **Gate** (in `7d6cea8`'s plan): refactored, all of it, the parked parts too; PF1-PF6 fixed; the commented-out code
  kept, each piece marked parked.
- **Tests** (`7d6cea8`), 0 -> 19: a dipole's coefficient against getDipoleField, a uniform magnetogram, the export's
  text, the reader, the differences, the copies, CSSS's file and dump, the visualization's field lines in a GL context
  without a display; the findings pinned for their fixes.
- **PF1, PF5** (`8e7370a`), **PF2** (`3de25b0`), **PF3, PF4** (`3bc5cb5`), **PF6** (`5a92e96`): as decided.
  **PF7** (`ab46d5c`): found by the characterization tests under ASan, after the gate - one stack strip appended
  for every field line.
- **A** (`361f416`): the coefficients and polynomials vectors, rule of zero; initNULL, clear and the hand-written
  special members out; one init in the base; the base's file constructor, which called a pure virtual, gone (no
  caller); explicit file constructors; the field lines' objects a unique_ptr to an array.
- **B** (`18fc44f`, test `68e24fe` first): one block writer for both exports instead of sprintf into 10000 bytes; CSSS's
  reader on std::string; the WSO row a std::array; loadAnimation's buffers strings; compareCoeffFiles reads through
  importCoefficients - its four copies of PF2's reader gone.
- **C** (`90e5d5b`, `c754f84`): eval, the exports, the differences, the dumps, the image exports const;
  compareCoeffFiles static; CSSS's load [[nodiscard]]; clang-tidy's const locals; the three #defines constexpr.
- **PF9** (`701fb33`), **PF10** (`2e1592f`): found in pass D, after the gate - the WSO reader's exit(1) and its
  74th row, a magnetogram that does not load.
- **D** (`723439e`): std::regex compiled once (boost's regex and lexical_cast out of the pair; the same order read from
  14 probe lines); the errors through PRINTERR; initFromSynopticFITSsineLat's unread latitude bounds out; dead locals;
  the parked code marked; the TODOs resolved.
- **E** (`0bc487b`): `\file`, every class and public member; doxygen 40 -> 0, with GUI defined too.
  **PF11** (`1d9d5f7`): found writing the docs, after the gate - every init appended another sun and source surface.
- **Strict warnings** (`8df9962`) 63 -> 0; the locals set where declared (`7010063`, from the after-snapshot's tidy).
- **F** (`e122dd9`): the contract - static_asserts on the special members, moves, CSSS's order line and its
  failures, CSSS's export in the old format, the static comparison, the exported image's orientation. 32 tests.

## API changes and the call sites updated

No call site outside the pair changed: grids.cpp, pfssSolution.cpp and pfssSolution_batches.cpp compile as they were.

- `PFSSsolution_SHC`: `initNULL`, `clear` and the file constructor gone; `init(order, r_ss)` the base's, not virtual;
  `eval` const; `exportCoefficients` const; the special members generated.
- `PFSSsolution_SHC_sun`, `_hoek`: `operator-` and `eval` const; their own `init` gone.
- `CSSS_magfield`: `explicit` file constructor; `eval`, `exportCoefficients`, `dump` const; `load` [[nodiscard]];
  `init(uint highestOrder)`; initNULL, clear and the hand-written copies gone.
- `PFSS_visualization`: `explicit` file constructor; `initFromSynopticFITSsineLat(order, filename)` without the
  latitude bounds it never read; `compareCoeffFiles` static; the image exports const; `draw` override; `magLines` a
  `std::unique_ptr<hcDObject3D[]>`.

## Behaviour changes (each one deliberate)

- **PF1-PF7, PF9-PF11**, as listed in BUGS.md; PF7, PF9, PF10 and PF11 found after the gate, each its own commit.
- **compareCoeffFiles** reads both files as importCoefficients does (doubles, not floats; the files closed on every
  path); a missing second file's message names that file. Its output for the pinned files is the old code's.
- **The errors go to stderr through PRINTERR**: the differences' mismatch, CSSS's file, the comparison, the
  animation's labels. The dipoles' debug lines and CSSS's dump stay on stdout.
- **initFromSynopticWSO** no longer ends the program on a misaligned file (PF9).

## Deliberately left, with reason

- **PF8, PF12** - open in BUGS.md: PF8 is hcFunction's F1, open by its decision; PF12 needs an animation the
  repository does not have.
- **Public data** (the audit's S09): PFSSsolution reads the coefficients and order directly; the decision is in the
  class docs. **init/clear** of the visualization (S07, tidy's shadowing): hcScene3D's re-initialisation, not a
  two-phase construction, and its init/clear are not virtual.
- **importCoefficients without [[nodiscard]]**: `pfssSolution.cpp:1103` drops its result - pfssSolution's unit.
- **determineCoefficientsFromPhotMagfield's non-const magnetogram**: hcImage has no const pixel access.
- **atof/atoi** (tidy's unchecked conversions): they are the files' formats - a malformed value reads as 0, as
  before. **`using namespace std`** in the source: the project's convention. **PRINTERR's `mess`** (16 of tidy's
  const findings): hcTools' macro, its next candidate (NOTES.md). **The magic numbers**: the models' constants,
  the scene's sizes and colours, each named in the docs.
- **`unique_ptr<hcDObject3D[]>`** (tidy's C array): the scene keeps pointers to the objects, sized once.
- **The commented-out code** (L05): kept at the gate, each piece marked parked.
- **The filename parameters stay `const char *`**: the project's convention for file names (the engine's loaders).

## Verification

- full build: `make -j` clean; pfss's files 0 warnings, 0 under `tu.py check --werror`.
- tests: `make check` 82/82 binaries, 1740 tests; tests/test_pfss.cpp 32, plain and under ASan/UBSan/LSan.
- sanitizers: `make check-asan` 82, 1723 tests, clean.
- doxy_check 0 (2 notices from the project's Doxyfile), also with GUI predefined; `genmakedeps.py --check` up to date.
- scene 2's frame at 5 s byte-identical to level 11's reference.

## Commits

`7d6cea8` tests, `8e7370a` PF1 PF5, `3de25b0` PF2, `3bc5cb5` PF3 PF4, `5a92e96` PF6, `ab46d5c` PF7, `361f416` A,
`68e24fe` test, `18fc44f` B, `90e5d5b` C, `701fb33` PF9, `2e1592f` PF10, `723439e` D, `c754f84` C, `0bc487b` E,
`1d9d5f7` PF11, `8df9962` strict warnings, `e122dd9` F, `7010063` the locals.
