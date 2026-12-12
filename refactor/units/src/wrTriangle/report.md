# Refactored: src/wrTriangle

## src/wrTriangle — before → after

| | before | after |
| --- | ---: | ---: |
| audit score | 35 | 12 |
| high / medium / low | 3 / 7 / 6 | 0 / 5 / 2 |
| public members documented | 0 / 13 | 11 / 11 |
| compiler warnings (target files) | 10 | 0 |
| compiler warnings (other headers) | 0 | 0 |
| clang-tidy diagnostics | 92 | 42 |
| doxygen warnings | 15 | 2 |
| tests referencing the unit | 0 | 1 |

before: 2026-10-09T20:51:33 @ 20b5e04 (dirty tree: 2 files)
after: 2026-10-09T21:29:59 @ e9b4f6c

### Audit findings by id

| id | before | after |
| --- | ---: | ---: |
| C01 | 1 | 1 |
| C03 | 1 | 0 |
| D01 | 2 | 0 |
| D04 | 1 | 0 |
| L04 | 1 | 0 |
| L05 | 0 | 1 |
| M01 | 1 | 0 |
| M02 | 1 | 0 |
| M03 | 2 | 2 |
| M04 | 1 | 0 |
| S01 | 1 | 1 |
| S07 | 1 | 1 |
| S08 | 1 | 0 |
| S09 | 1 | 1 |
| T01 | 1 | 0 |

### Compiler warnings in the target files: 7 fixed, 0 new, 0 unchanged

**fixed**
- `src/wrTriangle.cpp:110` conversion to ‘int’ from ‘uint’ {aka ‘unsigned int’} may change the sign of the result [-Wsign-conversion]
- `src/wrTriangle.cpp:145` conversion to ‘long unsigned int’ from ‘int’ may change the sign of the result [-Wsign-conversion]
- `src/wrTriangle.cpp:111` use of old-style cast to ‘double*’ [-Wold-style-cast]
- `src/wrTriangle.cpp:113` use of old-style cast to ‘class DelPoint**’ [-Wold-style-cast]
- `src/wrTriangle.cpp:143` conversion to ‘uint’ {aka ‘unsigned int’} from ‘int’ may change the sign of the result [-Wsign-conversion]
- `src/wrTriangle.cpp:145` use of old-style cast to ‘class DelVert**’ [-Wold-style-cast]
- `src/wrTriangle.cpp:166` comparison of integer expressions of different signedness: ‘uint’ {aka ‘unsigned int’} and ‘int’ [-Wsign-compare]

### clang-tidy by check

| check | before | after |
| --- | ---: | ---: |
| cppcoreguidelines-owning-memory | 20 | 15 |
| cppcoreguidelines-no-malloc | 19 | 15 |
| modernize-use-nullptr | 30 | 0 |
| misc-const-correctness | 6 | 4 |
| cppcoreguidelines-pro-bounds-array-to-pointer-decay | 1 | 3 |
| modernize-avoid-c-arrays | 1 | 2 |
| cppcoreguidelines-pro-type-cstyle-cast | 3 | 0 |
| modernize-use-auto | 2 | 0 |
| bugprone-multi-level-implicit-pointer-conversion | 2 | 0 |
| readability-make-member-function-const | 2 | 0 |
| readability-convert-member-functions-to-static | 2 | 0 |
| cppcoreguidelines-pro-type-member-init | 1 | 1 |
| bugprone-implicit-widening-of-multiplication-result | 1 | 1 |
| cppcoreguidelines-narrowing-conversions | 1 | 0 |
| cert-err33-c | 1 | 0 |
| cppcoreguidelines-special-member-functions | 0 | 1 |

### doxygen by category

| category | before | after |
| --- | ---: | ---: |
| config | 2 | 2 |
| undocumented | 13 | 0 |

## What changed, by pass

**hcWrapTriangle** (wrTriangle.h/.cpp): Triangle wrapped for the spherical triangulation - the points' stereographic
projections in, Triangle's planar Delaunay triangulation and neighbours out, made into DelVert triangles. Run by the
triangulation's createTriangulation_proj, on the Delaunay application's first frame just before its trap.
wrTriangle.h 45 -> 85 lines, wrTriangle.cpp 209 -> 219.

- **Gate** (`c89de1e`'s plan): WT1-WT4 fixed, the parked prints kept. **Found after it, asked:** WT5, fixed first -
  WT1's destructor exposed it.
- **Tests** (`c89de1e`), 0 -> 6: a new wrapper empty, the points in, Triangle's six triangles (2n - 2 - h) and their
  neighbours, the DelVerts made from them and linked, nothing without triangles, the dump.
- **WT5** (`2cdbf90`): clear() freed the point array three times (once per struct) - a second init() was a double
  free. **WT1** (`01d18d7`): no destructor - Triangle's lists and the wrapper's leaked on every triangulation (960
  bytes for six points). **WT4** (`61b820f`): the compiler's shallow copies - deleted. **WT2** (`282b3ea`): the
  switches `{'z','n'}` had no NUL, and Triangle read on into the stack - a named, terminated constant, checked by a
  static_assert (the overread cannot be shown on demand: Triangle is built without the sanitizers). **WT3**
  (`c3c4aa7`): every triangle got a field-line payload - the triangulation's class is passed.
- **A** (`4d9e138`): the helpers private, the per-struct ones static. **B** (`d5fdafc`): the point array a vector,
  the triangles held by unique_ptr until the storage takes them; Triangle's lists stay malloc/free. **C**
  (`9556ea3`): dump static, const indices. **D** (`4de3a8c`): REAL and VOID only around Triangle's header,
  PRINTMSG/PRINTERR, the parked prints marked, the Makefile's dependencies. **E** (`f3d6d72`): the file, the class,
  the structs' ownership, every member. **Strict warnings** (`955d622`) 10 -> 0, createDelVertices const. **F**
  (`e9b4f6c`): not moved, a wrapper used twice frees its first triangulation.

## API changes and the call sites updated

- `createDelVertices(hcSetStorage<DelVert> &, uint triangulationID)` - `src/delaunayTriangulationSpherical.cpp:819`
  passes the triangulation's classID (WT3, gate); const.
- `delPointArray` a `std::vector<DelPoint *>` (read only inside the unit and its tests).
- The copies deleted (WT4; the build compiles); `initNULL` and `clear` private (no callers outside); `dump` static.
- `REAL` and `VOID` no longer defined for the includers of wrTriangle.h (nothing else used them; the build compiles).

## Behaviour changes (each one deliberate)

- **WT1-WT5**, as listed in BUGS.md; WT5 found after the gate.
- **The progress lines** go through PRINTMSG, the empty triangulation's error to stderr; Triangle's own progress is
  unchanged (no Q switch - Triangle's).

## Deliberately left, with reason

- **malloc/free for the triangulateio lists** (tidy's owning-memory, no-malloc, the audit's M03): Triangle's C
  interface - it allocates the output lists with malloc and the structs are its.
- **The switches copied into a char buffer** (tidy's C array): Triangle takes them non-const.
- **The structs set up in the constructor's body** (tidy's member-init): initNULL fills their 23 fields, as clear()
  needs it again.
- **No moves**: the lists have one owner; the static_assert says so.
- **The parked prints** (the gate), marked.

## Verification

- full build (`e9b4f6c`): `make -j` clean; `tu.py check --werror` on wrTriangle.cpp 0.
- tests: `make check` 88/88 binaries, 1846 tests; tests/test_wrTriangle.cpp 9, all of them under the sanitizers too.
- sanitizers: `make check-asan` 88, 1813 tests, clean.
- doxy_check 0 besides the Doxyfile's two config notices; `genmakedeps.py --check` up to date.
- scene 2's frame at 5 s byte-identical to level 11's reference.

## Commits

`c89de1e` tests, `2cdbf90` WT5, `01d18d7` WT1, `61b820f` WT4, `282b3ea` WT2, `c3c4aa7` WT3, `4d9e138` A, `d5fdafc` B,
`9556ea3` C, `4de3a8c` D, `f3d6d72` E, `955d622` strict warnings, `e9b4f6c` F.
