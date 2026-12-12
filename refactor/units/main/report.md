# Refactored: main

## main — before → after

| | before | after |
| --- | ---: | ---: |
| audit score | 27 | 10 |
| high / medium / low | 2 / 5 / 7 | 1 / 0 / 5 |
| public members documented | 0 / 18 | 18 / 18 |
| compiler warnings (target files) | 7 | 0 |
| compiler warnings (other headers) | 76 | 76 |
| clang-tidy diagnostics | 257 | 23 |
| doxygen warnings | 33 | 2 |
| tests referencing the unit | 0 | 0 |

before: 2026-10-12T01:31:32 @ 36fb77a
after: 2026-10-12T10:27:36 @ 592917b (dirty tree: 1 files)

### Audit findings by id

| id | before | after |
| --- | ---: | ---: |
| C01 | 1 | 0 |
| D01 | 2 | 0 |
| L01 | 1 | 1 |
| L03 | 1 | 0 |
| L04 | 1 | 1 |
| L05 | 3 | 3 |
| L13 | 2 | 0 |
| M02 | 1 | 0 |
| M05 | 1 | 0 |
| S09 | 1 | 1 |
| T01 | 1 | 1 |

### Compiler warnings in the target files: 6 fixed, 0 new, 0 unchanged

**fixed**
- `main.cpp:74` unused parameter ‘crlist_dir’ [-Wunused-parameter]
- `main.cpp:104` ISO C++ forbids variable length array ‘ss_arr’ [-Wvla]
- `main.cpp:105` ISO C++ forbids variable length array ‘ell_arr’ [-Wvla]
- `main.cpp:186` use of old-style cast to ‘double’ [-Wold-style-cast]
- `main.cpp:186` useless cast to type ‘double’ [-Wuseless-cast]
- `main.cpp:239` declaration of ‘i’ shadows a previous local [-Wshadow]

### clang-tidy by check

| check | before | after |
| --- | ---: | ---: |
| cppcoreguidelines-avoid-magic-numbers | 185 | 3 |
| misc-const-correctness | 22 | 9 |
| cppcoreguidelines-avoid-non-const-global-variables | 9 | 7 |
| cppcoreguidelines-owning-memory | 9 | 0 |
| modernize-avoid-c-arrays | 6 | 0 |
| cert-err33-c | 5 | 0 |
| cppcoreguidelines-init-variables | 4 | 0 |
| bugprone-throwing-static-initialization | 3 | 1 |
| modernize-use-auto | 3 | 0 |
| modernize-loop-convert | 2 | 0 |
| modernize-deprecated-headers | 2 | 0 |
| google-build-using-namespace | 1 | 1 |
| cppcoreguidelines-pro-bounds-array-to-pointer-decay | 1 | 1 |
| cppcoreguidelines-pro-type-member-init | 1 | 1 |
| misc-unused-parameters | 1 | 0 |
| readability-make-member-function-const | 1 | 0 |
| modernize-redundant-void-arg | 1 | 0 |
| bugprone-command-processor | 1 | 0 |

### doxygen by category

| category | before | after |
| --- | ---: | ---: |
| config | 2 | 2 |
| stale-doc | 12 | 0 |
| undocumented | 19 | 0 |

## What changed, by pass

**main.cpp** (level 15, the dependency map's last): the program's entry point. 653 -> 336 lines; the two parked
Xu-Borovsky gatherers moved out (XuBorovskyCompare.cpp 1306 -> 1475 lines with them).

- **Gate** (`1e86891`, the plan and the before-snapshot): the XB gatherers moved into XuBorovskyCompare, refactored
  and tested there; the commented-out programs kept commented; the other units' globals and statics defined in
  their own units. The move itself in the same commit, verbatim (the removed and added lines compared identical).
- **Tests** (`990e49b`): main.cpp cannot be linked into a test - it starts the engine when loaded - so main()'s
  behaviour is pinned by the smoke run (scene 2's frames byte-identical); the gatherers by 7 tests in
  tests/test_XuBorovskyCompare.cpp (`Results.*`), their expectations worked out by hand from the formats.
- **Fixes**: MA1 (`c254bed`) a leak; MA2 (`26a5b8f`) values carried over to a rotation a file lacked; MA3
  (`a2ae283`) a row from fractions never read; MA4 (`14ff5e2`) a shell's rm; exit(1) a reported failure
  (`716bdee`).
- **A-D on the gatherers** (`628f3cd`): constexpr tables and std::arrays for VLAs and the hand-made 5 x 18 x 21
  arrays, the regexes built once, one row reader, PRINTMSG for the prints. **Definitions** (`db2f291`): hcCheckbox's
  and hcMenuLabel's statics into hcMenu.cpp, the id counters into delaunayVertex.cpp and
  delaunayTriangulationUtils.cpp, dirData and dirConfig defined in filenames.cpp and declared in filenames.h;
  tests/support/globals.cpp keeps the window's values only. **C-E on main.cpp** (`4972884`): initStatics() without
  the path it ignored, startCuda(), includes trimmed, PRINTMSG for the banners, the parked blocks each under a
  one-line label, UlyssesTrajEl documented and initialised, the file documented. **E/F on the gatherers**
  (`592917b`): documented, createXBplotFile [[nodiscard]].

## API changes and the call sites updated

- createXBplotFile and createSingleRotXBanalysisFile live in src/XuBorovskyCompare.{h,cpp}; createXBplotFile returns
  bool, [[nodiscard]]. No callers (parked).
- initStatics() takes no path; it and clearStatics() are file-local. No callers outside main.cpp.
- dirData and dirConfig are declared in src/filenames.h; the extern lines in pfssSolution.cpp and
  pfssSolution_batches.cpp go (the tests' own extern lines are left, harmless).

## Behaviour changes (each one deliberate)

- **MA1-MA4** and the exit(1)s, as listed in BUGS.md.
- The console: main's banners ("--- Main: Started ---...") are PRINTMSG lines ("main: started"); the gatherers'
  debugging prints of every match and value are gone.

## Deliberately left, with reason

- **The engine as a global** started during static initialisation (tidy's throwing-static-initialization and the
  seven non-const globals): negotiator.h's references into it are the engine-state question deferred with negotiator
  (2026-09-25).
- **The commented-out programs** (L05 x3): kept, as decided at the gate; UlyssesTrajEl, which only they use, kept
  compiled (S09: a plain value type, said in its documentation; T01: nothing compiled makes one).
- **crInfoList::initStaticMembers()'s result** is not checked: it reports a missing rotation list itself, and the
  program runs without one as before.
- **clang-tidy's 23**: 9 PRINTMSG's 'mess', the 8 of the global engine above, 3 magic numbers (the window's 1024s,
  the font's 14), the using-directive (44 of 82 sources keep one), cudaDeviceProp filled by
  cudaGetDeviceProperties(), an array-to-pointer decay in the CUDA block.

## Verification

- full build (`592917b`): `make -j` clean; `tu.py check --werror` on main.cpp 0 (76 in other headers, as before) and
  on XuBorovskyCompare.cpp 0 (1 in another header, as before); `genmakedeps.py --check` up to date.
- tests: `make check` 99 binaries, 2022 tests; `make check-asan` 99 binaries, 1995 tests, clean (the leak check runs
  there).
- doxy_check 0 on main.cpp and on XuBorovskyCompare besides the Doxyfile's two config notices.
- scene 2 at 5 s and with key I at 20 s byte-identical to the references; no hyperpac process left.

## Commits

`1e86891` plan and the move, `990e49b` tests, `c254bed` MA1, `26a5b8f` MA2, `a2ae283` MA3, `14ff5e2` MA4, `716bdee`
exit(1), `628f3cd` A-D on the gatherers, `db2f291` the definitions, `4972884` C-E on main.cpp, `592917b` E/F on
the gatherers, `77c7146` the gatherers' spacecraft table documented (XuBorovskyCompare 40 -> 36, as before the move).
