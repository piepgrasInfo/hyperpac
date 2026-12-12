# Refactored: src/fluxtube

## src/fluxtube — before → after

| | before | after |
| --- | ---: | ---: |
| audit score | 64 | 7 |
| high / medium / low | 3 / 11 / 27 | 0 / 0 / 7 |
| public members documented | 17 / 43 | 26 / 26 |
| compiler warnings (target files) | 62 | 0 |
| compiler warnings (other headers) | 0 | 0 |
| clang-tidy diagnostics | 237 | 37 |
| doxygen warnings | 36 | 2 |
| tests referencing the unit | 0 | 1 |

before: 2026-10-11T16:10:25 @ 26e97b3
after: 2026-10-11T17:13:41 @ b383eaf (dirty tree: 2 files)

### Audit findings by id

| id | before | after |
| --- | ---: | ---: |
| C01 | 1 | 0 |
| C04 | 1 | 0 |
| C05 | 1 | 1 |
| D01 | 3 | 0 |
| D04 | 1 | 0 |
| L04 | 1 | 0 |
| L05 | 7 | 0 |
| L06 | 2 | 0 |
| L09 | 1 | 1 |
| L10 | 4 | 2 |
| L11 | 2 | 2 |
| L13 | 2 | 0 |
| M01 | 1 | 0 |
| M02 | 1 | 0 |
| M03 | 3 | 0 |
| M04 | 1 | 0 |
| M08 | 2 | 0 |
| S01 | 1 | 0 |
| S02 | 1 | 0 |
| S07 | 1 | 0 |
| S08 | 2 | 0 |
| S09 | 1 | 1 |
| T01 | 1 | 0 |

### Compiler warnings in the target files: 27 fixed, 0 new, 0 unchanged

**fixed**
- `src/fluxtube.h:25` declaration of ‘fluxtube’ shadows a member of ‘threadParameter’ [-Wshadow]
- `src/fluxtube.h:25` declaration of ‘threadRunning’ shadows a member of ‘threadParameter’ [-Wshadow]
- `src/fluxtube.h:33` declaration of ‘workID’ shadows a member of ‘threadParameter’ [-Wshadow]
- `src/fluxtube.h:25` declaration of ‘threadID’ shadows a member of ‘threadParameter’ [-Wshadow]
- `src/fluxtube.cpp:30` declaration of ‘grid’ shadows a member of ‘Fluxtube’ [-Wshadow]
- `src/fluxtube.h:48` ‘Fluxtube::grid’ will be initialized after [-Wreorder]
- `src/fluxtube.h:47`   ‘uint& Fluxtube::numMaglines’ [-Wreorder]
- `src/fluxtube.cpp:30`   when initialized here [-Wreorder]
- `src/fluxtube.h:47` ‘Fluxtube::numMaglines’ will be initialized after [-Wreorder]
- `src/fluxtube.h:46`   ‘uint& Fluxtube::numMaxMaglines’ [-Wreorder]
- `src/fluxtube.h:46` ‘Fluxtube::numMaxMaglines’ will be initialized after [-Wreorder]
- `src/fluxtube.h:45`   ‘uint& Fluxtube::numHeightLevels’ [-Wreorder]
- `src/fluxtube.cpp:127` declaration of ‘numMaglines’ shadows a member of ‘Fluxtube’ [-Wshadow]
- `src/fluxtube.cpp:153` use of old-style cast to ‘float*’ [-Wold-style-cast]
- `src/fluxtube.cpp:177` use of old-style cast to ‘class MaglineTriangulation**’ [-Wold-style-cast]
- `src/fluxtube.cpp:791` use of old-style cast to ‘bool*’ [-Wold-style-cast]
- `src/fluxtube.cpp:151` use of old-style cast to ‘class Vec3D**’ [-Wold-style-cast]
- `src/fluxtube.cpp:156` use of old-style cast to ‘class Magline3D**’ [-Wold-style-cast]
- `src/fluxtube.cpp:364` conversion from ‘double’ to ‘float’ may change value [-Wfloat-conversion]
- `src/fluxtube.cpp:860` conversion from ‘double’ to ‘float’ changes value from ‘9.585430146177809e-10’ to ‘9.58543023e-10f’ [-Wfloat-conversion]
- `src/fluxtube.cpp:418` use of old-style cast to ‘class DelVert**’ [-Wold-style-cast]
- `src/fluxtube.cpp:553` unused parameter ‘edge2inFT’ [-Wunused-parameter]
- `src/fluxtube.cpp:634` use of old-style cast to ‘threadParam*’ {aka ‘struct threadParameter*’} [-Wold-style-cast]
- `src/fluxtube.cpp:780` ISO C++ forbids variable length array ‘threads’ [-Wvla]
- `src/fluxtube.cpp:781` ISO C++ forbids variable length array ‘threadRunning’ [-Wvla]
- `src/fluxtube.cpp:782` ISO C++ forbids variable length array ‘tParams’ [-Wvla]
- `src/fluxtube.cpp:821` use of old-style cast to ‘void*’ [-Wold-style-cast]

### clang-tidy by check

| check | before | after |
| --- | ---: | ---: |
| cppcoreguidelines-owning-memory | 49 | 0 |
| misc-const-correctness | 23 | 21 |
| cppcoreguidelines-avoid-magic-numbers | 20 | 14 |
| modernize-use-nullptr | 31 | 0 |
| cppcoreguidelines-no-malloc | 25 | 0 |
| cppcoreguidelines-pro-type-cstyle-cast | 16 | 0 |
| modernize-use-auto | 12 | 0 |
| cppcoreguidelines-narrowing-conversions | 11 | 0 |
| bugprone-multi-level-implicit-pointer-conversion | 7 | 0 |
| bugprone-pointer-arithmetic-on-polymorphic-object | 6 | 0 |
| cert-err33-c | 6 | 0 |
| modernize-avoid-c-arrays | 3 | 2 |
| misc-unused-parameters | 3 | 0 |
| cppcoreguidelines-init-variables | 3 | 0 |
| bugprone-derived-method-shadowing-base-method | 3 | 0 |
| cppcoreguidelines-pro-type-member-init | 3 | 0 |
| readability-simplify-boolean-expr | 2 | 0 |
| clang-analyzer-security.ArrayBound | 1 | 0 |
| cppcoreguidelines-explicit-virtual-functions,modernize-use-override | 1 | 0 |
| cppcoreguidelines-macro-usage | 1 | 0 |
| modernize-use-equals-default | 1 | 0 |
| clang-analyzer-core.CallAndMessage | 1 | 0 |
| cppcoreguidelines-special-member-functions | 1 | 0 |
| clang-analyzer-unix.MallocSizeof | 1 | 0 |
| bugprone-bitwise-pointer-cast | 1 | 0 |
| clang-analyzer-unix.Malloc | 1 | 0 |
| clang-analyzer-core.uninitialized.Assign | 1 | 0 |
| google-explicit-constructor | 1 | 0 |
| clang-analyzer-core.NonNullParamChecker | 1 | 0 |
| readability-make-member-function-const | 1 | 0 |
| modernize-use-using | 1 | 0 |

### doxygen by category

| category | before | after |
| --- | ---: | ---: |
| config | 2 | 2 |
| incomplete | 10 | 0 |
| undocumented | 24 | 0 |

## What changed, by pass

**Fluxtube** (fluxtube.h/.cpp): a tube of magnetic field lines - triangulated where it crosses each shell of a grid,
the triangles inside the tube found, its area and flux summed; grown at its top, refined at a shell; drawn as wires
or surfaces and lines. Parked: made only by VisMagfield's tube view, which nothing makes - refactored at the gate.
fluxtube.h 114 -> 178 lines (documentation), fluxtube.cpp 887 -> 599.

- **Gate** (`884e4e7`'s plan): refactor; the threaded check std::thread, as MM6. Asked after: FT9 and its cause in
  magline (ML10) fixed; FT6 as corrected and FT10 fixed.
- **Tests** (`884e4e7`), 0 -> 4 (15 at the end), in a headless GL context on six lines of a radial field: an empty
  tube; a tube triangulated at each shell; drawn as a wire a shell and its lines; its flux the same at each shell
  (6%) and its area growing as r^2 (1%).
- **Fixes**, each with its test failing first (the sanitizers' runs where only they show it): FT3 (`8868679`)
  the shells reallocated and leaked; FT2 (`50ddb56`) shells past the grid's written past the arrays; FT9
  (`5dfc0e9`) lines without a crossing as points at the origin - with ML10 (`5291b65`, magline) the top shell
  triangulated; FT1 (`b2bc4fb`) a redraw freed the lines - the drawing gets copies; FT4 (`aa8259a`) DM1's rotted
  arguments; FT5 (`84481cf`) a one-line tube read null; FT6 (`9a57456`) refinement's leaks and its points in shell
  0; FT10 (`9778f68`) the expansion read triangles its insertions freed; FT8 (`7500eb3`) an edge test's leak, the
  log's fopen; FT7 (`0ca36d7`) the pthread check on std::threads - 1.04 s -> 0.5 s.
- **A, B** (`fb50ea8`): the lines in an owning hcSetStorage, the shells' storages a unique_ptr array, the
  triangulations unique_ptrs, flags, areas and fluxes vectors; initNULL/init/clear/clearShells gone for
  constructors that construct and resetShells(); the shell count a value; copies deleted. **C, D** (`90eb480`):
  the checks const, the heights hcFloat; PRINTERR and PRINTMSG; the define, the unused members and a dead
  getInterpolatedB gone; the older APIs' commented lines merged, the parked comments refactored; the boundary
  check's out-parameters set. **E** (`4b31fa7`): \file, the class (lines owned, inside tests, units, drawing,
  public data, copies, threads), every member. **Strict warnings** (`a346ece`) 62 -> 0 (the rest went with
  the passes). **F** (`55218ed`): the contract. **Remainder** (`b383eaf`): make_unique released into the
  sets, the log an ofstream.

## API changes and the call sites updated

- Copies and moves deleted; the empty constructor explicit; `init()`, `init(arrays)`, `initNULL()`, `clear()`,
  `clearShells()` gone (no caller outside); `threadParameter`, `threadEntryPoint`, `runningMutex`,
  `numRunningThreads`, `numMaxVisVertices`, `numMaxVisIndices`, `maglineStepSize` gone (no caller);
  `checkLevel(uint level)` for `checkLevel(threadParam *)`.
- The arrays are containers with the same indexing (`triangulations[i]->`, `triangulationsValid[i]`,
  `delPointStorage[i]`, `area[i]`); `numHeightLevels` a const value. VisMagfield compiles unchanged.
- magline (done unit): `getValuesAtHeight` within 1% above the last sample (ML10).

## Behaviour changes (each one deliberate)

- **FT1-FT10, ML10**, as listed in BUGS.md.
- The diagnostics print through PRINTERR/PRINTMSG; checkBoundaryVertex sets its out-parameters.

## Deliberately left, with reason

- **expandFluxtube cannot grow the tube** with today's triangulation (points outside the hull) and its second loop
  meets NaN directions - BUGS.md, open (parked).
- **edgeInsideFT is a stub** - it decides nothing; documented.
- **clang-tidy's 37**: 21 const-correctness are PRINTERR's 'mess'; the C array is hcSetStorage's owning array
  (no safe moves for a vector); the magic numbers are starting sizes, midpoints and the 1% tolerance.

## Verification

- full build (`b383eaf`): `make -j` clean; `tu.py check --werror` on fluxtube.cpp 0; `genmakedeps.py --check` up
  to date.
- tests: `make check` 97/97 binaries, 1989 tests; tests/test_fluxtube.cpp 15 and the contract.
- sanitizers: `make check-asan` 97 binaries, 1962 tests, clean.
- doxy_check 0 besides the Doxyfile's two config notices.
- scene 2's frame at 5 s byte-identical to level 11's reference; with key I to level 13's; no hyperpac process left.

## Commits

`884e4e7` tests, `5291b65` ML10, `8868679` FT3, `50ddb56` FT2, `5dfc0e9` FT9, `b2bc4fb` FT1, `aa8259a` FT4,
`84481cf` FT5, `9a57456` FT6, `9778f68` FT10, `7500eb3` FT8, `0ca36d7` FT7, `fb50ea8` A/B, `90eb480` C/D,
`4b31fa7` E, `a346ece` strict warnings, `55218ed` F, `b383eaf` the tidy remainder.
