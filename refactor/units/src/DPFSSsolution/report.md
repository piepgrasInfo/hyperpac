# Refactored: src/DPFSSsolution

## src/DPFSSsolution — before → after

| | before | after |
| --- | ---: | ---: |
| audit score | 53 | 15 |
| high / medium / low | 1 / 16 / 16 | 1 / 2 / 6 |
| public members documented | 24 / 37 | 29 / 29 |
| compiler warnings (target files) | 14 | 0 |
| compiler warnings (other headers) | 8 | 8 |
| clang-tidy diagnostics | 82 | 25 |
| doxygen warnings | 36 | 2 |
| tests referencing the unit | 1 | 2 |

before: 2026-10-09T14:03:09 @ c943064
after: 2026-10-09T16:29:50 @ 453d88c (dirty tree: 3 files)

### Audit findings by id

| id | before | after |
| --- | ---: | ---: |
| C01 | 2 | 0 |
| C04 | 3 | 0 |
| C05 | 2 | 1 |
| D01 | 4 | 0 |
| D02 | 1 | 0 |
| D04 | 1 | 0 |
| L01 | 1 | 1 |
| L04 | 1 | 1 |
| L05 | 2 | 2 |
| L06 | 3 | 0 |
| M01 | 1 | 1 |
| M02 | 1 | 1 |
| M04 | 1 | 0 |
| S01 | 3 | 1 |
| S02 | 2 | 0 |
| S07 | 2 | 0 |
| S08 | 2 | 0 |
| S09 | 2 | 2 |

### Compiler warnings in the target files: 6 fixed, 0 new, 0 unchanged

**fixed**
- `src/DPFSSsolution.cpp:123` declaration of ‘slice’ shadows a member of ‘DGrid’ [-Wshadow]
- `src/DPFSSsolution.cpp:123` declaration of ‘radial’ shadows a member of ‘DGrid’ [-Wshadow]
- `src/DPFSSsolution.cpp:391` conversion to ‘uint’ {aka ‘unsigned int’} from ‘int’ may change the sign of the result [-Wsign-conversion]
- `src/DPFSSsolution.cpp:347` declaration of ‘solver’ shadows a member of ‘DPFSSsolution’ [-Wshadow]
- `src/DPFSSsolution.cpp:359` conversion from ‘double’ to ‘float’ may change value [-Wfloat-conversion]
- `src/DPFSSsolution.cpp:227` conversion from ‘double’ to ‘float’ changes value from ‘9.3548387096774188e-1’ to ‘9.35483873e-1f’ [-Wfloat-conversion]

### clang-tidy by check

| check | before | after |
| --- | ---: | ---: |
| misc-const-correctness | 23 | 14 |
| cppcoreguidelines-owning-memory | 12 | 2 |
| cppcoreguidelines-avoid-magic-numbers | 4 | 3 |
| modernize-use-nullptr | 6 | 0 |
| modernize-use-auto | 5 | 0 |
| readability-make-member-function-const | 5 | 0 |
| cppcoreguidelines-special-member-functions | 2 | 2 |
| bugprone-derived-method-shadowing-base-method | 3 | 1 |
| cppcoreguidelines-pro-type-member-init | 3 | 0 |
| google-build-using-namespace | 1 | 1 |
| google-explicit-constructor | 2 | 0 |
| cppcoreguidelines-macro-usage | 2 | 0 |
| bugprone-exception-escape | 1 | 1 |
| cppcoreguidelines-explicit-virtual-functions,modernize-use-override | 2 | 0 |
| cert-err33-c | 2 | 0 |
| cppcoreguidelines-narrowing-conversions | 2 | 0 |
| readability-inconsistent-declaration-parameter-name | 2 | 0 |
| performance-inefficient-string-concatenation | 0 | 1 |
| clang-analyzer-core.NonNullParamChecker | 1 | 0 |
| clang-analyzer-deadcode.DeadStores | 1 | 0 |
| bugprone-macro-parentheses | 1 | 0 |
| modernize-use-equals-default | 1 | 0 |
| modernize-use-bool-literals | 1 | 0 |

### doxygen by category

| category | before | after |
| --- | ---: | ---: |
| config | 2 | 2 |
| incomplete | 19 | 0 |
| undocumented | 15 | 0 |

## What changed, by pass

**DGrid** and **DPFSSsolution** (DPFSSsolution.h/.cpp): a PFSS solution drawn around the sun - a slice of its grid and
two maps of 15 x 30 field lines hung on the sun as parts, the photosphere's magnetogram the sun's texture. Live:
scene 2's key I makes and loads one per configuration (HelioMagfield), the interplanetary field re-slices and shows
them. DPFSSsolution.h 133 -> 228 lines (the docs), DPFSSsolution.cpp 410 -> 375.

- **Gate** (`de1b80b`'s plan): DP1-DP6 fixed, each its own commit, its test failing first; the parked parts kept.
  **Found after it, asked:** DP7, fixed.
- **Tests** (`de1b80b`), 0 -> 17: DGrid's slices point by point, the visibility, set(); CR 2066 from `../data/` loaded
  with a GL context (HeadlessGL) - the grid, the maps, three parts on the sun, the texture; shown and hidden on a sun
  with its model; a missing configuration; a missing map made and saved beside the solution; the maps made for a
  small elliptical solution (magline.cpp:148 downcasts any other grid); DP3-DP5 and DP7 pinned.
- **DP1** (`ff145f5`): every construction handed the still-null grid and maps to the sun's removeCompoundFrag
  (UBSan stopped it) - removing and extracting skip a null part; the tests that make a solution run under the
  sanitizers since, and test_euv's EU3 skip names magline.cpp:148, its real stop. **DP6** (`63eb7a1`): a second load
  destroyed the parts and sliced through the null grid (exit 139) - initDrawables extracts them. **DP2** (`102df1b`):
  a map made before the scene leaked the one it replaced (1880 bytes per map) - deleted when the sun does not hold it.
  **DP3** (`102b60f`): an out-of-range spherical slice drew from the wrong shell - shell 0, as the radial one does.
  **DP5** (`990a6cb`): the dump's -1 through %u. **DP4** (`da4774b`): the copy, an empty solution - deleted.
  **DP7** (`032c9af`): a new slice was always visible - the flag read before the base's init() resets it.
- **A** (`1a28090`): the parts made in the initializer list, default member initializers; both classes' initNULL,
  DGrid's clear (they hid hcSet's and hcDObjectND's) and DPFSSsolution's init gone, its clear private; explicit,
  override. **B** (`1560a02`): the slices' positions in a vector of the slice's size, the point cloud and the texture
  by unique_ptr released to their takers; one getPos per point; nullptr. **C** (`fc482b1`): getters const and
  [[nodiscard]], DGrid's duplicate isVisible gone (hcDObjectND's), the macros constexpr, tidy's const locals.
  **D** (`b553f22`): PRINTERR/PRINTMSG, messages naming what is drawn rather than functions that are gone, the dead
  `-1` check after appendElement, the maps' shadowing solver, hcSSobject::modelSlot for the sun's surface, the TODOs
  resolved, the commented-out prints marked parked. **E** (`aa4377e`): the file, both classes (the parts' ownership
  passing between the solution and the sun), every member. **Strict warnings** (`5e730fa`) 14 -> 0. **F**
  (`16b4105`): static_asserts, the parts handed back and taken off, DP2's other branch, the sun left as it was.
  **The after-snapshot's tidy** (`453d88c`): the slices' sizes in size_t, `false` for the radial flag.

## API changes and the call sites updated

- `DPFSSsolution`: the copy constructor deleted (nothing copied one: the whole build compiles); `initNULL`, `init`
  gone and `clear` private (no callers outside); the constructor explicit (`helioMagfield.cpp:99` direct-initialises);
  `solutionComputed` const, it and `loadPrecomputed` [[nodiscard]] (HelioMagfield uses the result).
- `DGrid`: `initNULL`, `clear` and `isVisible` gone - getVisibility's and the tests' isVisible() calls reach hcDObjectND's,
  the same flag; `getRadial`, `getSlice` const and [[nodiscard]]; the constructor explicit; init's and
  set's parameters renamed (names only).
- `tests/test_euv.cpp`: EU3's sanitizer skip names magline.cpp:148 instead of DP1.

## Behaviour changes (each one deliberate)

- **DP1-DP7**, as listed in BUGS.md; DP7 found after the gate.
- **The slices' and the maps' errors** go to stderr through PRINTERR, the texture's slot through PRINTMSG(2); the load's
  messages name the map's file.

## Deliberately left, with reason

- **The parts as raw pointers** (M01, M02, tidy's owning-memory): the sun's compound object takes them over and
  destroys them, extract hands them back - a unique_ptr would have to give up and retake ownership at each step.
  Written into the class doc.
- **No move operations** (S01, tidy's special-member-functions): the sun holds the parts by address; the
  static_asserts pin it.
- **The parked parts** (the gate): dSurfaceShape, loadPhotBoundary (declared only - it hides PFSSsolution's),
  getVisibility, the commented-out prints and DGrid's own visible flag; marked and documented.
- **DPFSSsolution::dump hides PFSSsolution::dump**: it prints the texture slot only, as documented; making it print
  the solution too is a behaviour change nobody asked for.
- **createInvMapping's and createForwMapping's results** are not checked by loadPrecomputed: after a load the
  solution is computed, the only failure they report.
- **For other units:** DMagMapping's float createAtHeight (the maps 48 m under the source surface, 32 m above the
  photosphere; the casts written out); a load under the sanitizers stops in SynopticInfo's new/delete mismatch and
  textureContainer's sphericalPadding (their open rows), so the five loading tests skip there.
- **tidy's 14 const-correctness** are PRINTMSG/PRINTERR's own `mess`; its 9s the engine's vertex size.

## Verification

- full build (`453d88c`): `make -j` clean; `tu.py check --werror` on DPFSSsolution.cpp 0.
- tests: `make check` 85/85 binaries, 1797 tests; tests/test_DPFSSsolution.cpp 20 (15 under the sanitizers: the five
  loads skip for SynopticInfo's and textureContainer's open rows); test_euv 13.
- sanitizers: `make check-asan` 85, 1764 tests, clean.
- doxy_check 0 besides the Doxyfile's two config notices, with GUI and CUDA predefined; `genmakedeps.py --check` up to
  date.
- scene 2's frame at 5 s byte-identical to level 11's reference.

## Commits

`de1b80b` tests, `ff145f5` DP1, `63eb7a1` DP6, `102df1b` DP2, `102b60f` DP3, `990a6cb` DP5, `da4774b` DP4,
`032c9af` DP7, `1a28090` A, `1560a02` B, `fc482b1` C, `b553f22` D, `aa4377e` E, `5e730fa` strict warnings,
`16b4105` F, `453d88c` the after-snapshot's tidy.
