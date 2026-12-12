# Refactored: src/delaunayTriangulationSpherical

## src/delaunayTriangulationSpherical — before → after

| | before | after |
| --- | ---: | ---: |
| audit score | 83 | 31 |
| high / medium / low | 3 / 18 / 32 | 0 / 6 / 19 |
| public members documented | 18 / 46 | 41 / 41 |
| compiler warnings (target files) | 48 | 0 |
| compiler warnings (other headers) | 0 | 0 |
| clang-tidy diagnostics | 374 | 150 |
| doxygen warnings | 38 | 2 |
| tests referencing the unit | 0 | 1 |

before: 2026-10-09T21:46:22 @ ac3843c
after: 2026-10-10T13:21:48 @ 7b8ec8f (dirty tree: 5 files)

### Audit findings by id

| id | before | after |
| --- | ---: | ---: |
| C01 | 2 | 1 |
| C03 | 2 | 0 |
| C04 | 1 | 0 |
| C05 | 1 | 1 |
| D01 | 4 | 0 |
| D04 | 1 | 0 |
| L04 | 1 | 1 |
| L05 | 6 | 6 |
| L06 | 5 | 0 |
| L07 | 6 | 3 |
| L09 | 3 | 4 |
| L10 | 2 | 2 |
| L13 | 1 | 0 |
| M01 | 1 | 0 |
| M02 | 1 | 1 |
| M03 | 2 | 0 |
| M04 | 1 | 0 |
| M05 | 1 | 0 |
| M08 | 1 | 2 |
| S01 | 2 | 1 |
| S02 | 1 | 0 |
| S05 | 1 | 0 |
| S07 | 2 | 1 |
| S08 | 2 | 0 |
| S09 | 2 | 2 |
| T01 | 1 | 0 |

### Compiler warnings in the target files: 27 fixed, 0 new, 0 unchanged

**fixed**
- `src/delaunayTriangulationSpherical.cpp:20` declaration of ‘classID’ shadows a member of ‘SphericalDelaunyTriangulation’ [-Wshadow]
- `src/delaunayTriangulationSpherical.cpp:112` unused parameter ‘maxTriangleFlatness’ [-Wunused-parameter]
- `src/delaunayTriangulationSpherical.cpp:1082` use of old-style cast to ‘class DelVert**’ [-Wold-style-cast]
- `src/delaunayTriangulationSpherical.cpp:1098` use of old-style cast to ‘class DelPoint**’ [-Wold-style-cast]
- `src/delaunayTriangulationSpherical.cpp:418` value computed is not used [-Wunused-value]
- `src/delaunayTriangulationSpherical.cpp:418` statement has no effect [-Wunused-value]
- `src/delaunayTriangulationSpherical.cpp:425` declaration of ‘j’ shadows a previous local [-Wshadow]
- `src/delaunayTriangulationSpherical.cpp:548` use of old-style cast to ‘int’ [-Wold-style-cast]
- `src/delaunayTriangulationSpherical.cpp:552` conversion to ‘uint’ {aka ‘unsigned int’} from ‘int’ may change the sign of the result [-Wsign-conversion]
- `src/delaunayTriangulationSpherical.cpp:214` variable ‘numVertOnDeletionListAbs’ set but not used [-Wunused-but-set-variable=]
- `src/delaunayTriangulationSpherical.cpp:1232` declaration of ‘drawScale’ shadows a global declaration [-Wshadow]
- `src/delaunayTriangulationSpherical.cpp:1243` use of old-style cast to ‘using uint = unsigned int*’ {aka ‘unsigned int*’} [-Wold-style-cast]
- `src/delaunayTriangulationSpherical.cpp:1307` use of old-style cast to ‘class Vec3D*’ [-Wold-style-cast]
- `src/delaunayTriangulationSpherical.cpp:824` no return statement in function returning non-void [-Wreturn-type]
- `src/delaunayTriangulationSpherical.cpp:1147` conversion from ‘double’ to ‘float’ may change value [-Wfloat-conversion]
- `src/delaunayTriangulationSpherical.cpp:968` unused variable ‘numTry’ [-Wunused-variable]
- `src/delaunayTriangulationSpherical.cpp:1013` use of old-style cast to ‘float’ [-Wold-style-cast]
- `src/delaunayTriangulationSpherical.cpp:1013` conversion from ‘uint’ {aka ‘unsigned int’} to ‘float’ may change value [-Wconversion]
- `src/delaunayTriangulationSpherical.cpp:929` unused variable ‘numLoop’ [-Wunused-variable]
- `src/delaunayTriangulationSpherical.cpp:1028` declaration of ‘area’ shadows a member of ‘SphericalDelaunyTriangulation’ [-Wshadow]
- `src/delaunayTriangulationSpherical.cpp:1075` unused variable ‘numMaxSlots’ [-Wunused-variable]
- `src/delaunayTriangulationSpherical.cpp:1235` unused variable ‘occupied’ [-Wunused-variable]
- `src/delaunayTriangulationSpherical.cpp:1236` unused variable ‘elements’ [-Wunused-variable]
- `src/delaunayTriangulationSpherical.cpp:1195` unused parameter ‘numMaxVerts’ [-Wunused-parameter]
- `src/delaunayTriangulationSpherical.cpp:1252` conversion from ‘double’ to ‘float’ changes value from ‘-1.0e+36’ to ‘-9.99999962e+35f’ [-Wfloat-conversion]
- `src/delaunayTriangulationSpherical.cpp:1253` conversion from ‘double’ to ‘float’ changes value from ‘1.0e+36’ to ‘9.99999962e+35f’ [-Wfloat-conversion]
- `src/delaunayTriangulationSpherical.cpp:1421` conversion from ‘float’ to ‘unsigned char’ may change value [-Wfloat-conversion]

### clang-tidy by check

| check | before | after |
| --- | ---: | ---: |
| cppcoreguidelines-avoid-magic-numbers | 75 | 73 |
| cppcoreguidelines-owning-memory | 76 | 16 |
| cert-err33-c | 36 | 29 |
| misc-const-correctness | 22 | 27 |
| cppcoreguidelines-no-malloc | 39 | 0 |
| modernize-use-nullptr | 35 | 0 |
| bugprone-multi-level-implicit-pointer-conversion | 21 | 0 |
| cppcoreguidelines-pro-type-cstyle-cast | 12 | 0 |
| modernize-use-auto | 12 | 0 |
| cppcoreguidelines-narrowing-conversions | 7 | 0 |
| performance-enum-size | 3 | 3 |
| cppcoreguidelines-init-variables | 5 | 0 |
| clang-analyzer-deadcode.DeadStores | 5 | 0 |
| clang-analyzer-core.NonNullParamChecker | 4 | 0 |
| bugprone-derived-method-shadowing-base-method | 3 | 0 |
| modernize-use-using | 3 | 0 |
| cppcoreguidelines-special-member-functions | 2 | 1 |
| bugprone-implicit-widening-of-multiplication-result | 3 | 0 |
| cppcoreguidelines-pro-type-member-init | 2 | 0 |
| readability-simplify-boolean-expr | 1 | 1 |
| readability-inconsistent-declaration-parameter-name | 2 | 0 |
| misc-unused-parameters | 2 | 0 |
| cppcoreguidelines-prefer-member-initializer | 1 | 0 |
| cppcoreguidelines-macro-usage | 1 | 0 |
| google-explicit-constructor | 1 | 0 |
| readability-convert-member-functions-to-static | 1 | 0 |

### doxygen by category

| category | before | after |
| --- | ---: | ---: |
| config | 2 | 2 |
| incomplete | 8 | 0 |
| undocumented | 28 | 0 |

## What changed, by pass

**SphericalDelaunyTriangulation, MaglineTriangulation** (delaunayTriangulationSpherical.h/.cpp): a Delaunay
triangulation of points on a sphere - by insertion (Bowyer-Watson with a convex-hull step) or by Triangle on a
stereographic projection - subdivided and exported as GL objects; for field lines, the flux through it and the solar
wind over it. Used by the Delaunay application (scene 3) and the parked field-line tubes (Fluxtube, reached only from
VisMagfield, which nothing uses). delaunayTriangulationSpherical.h 120 -> 259 lines, .cpp 1503 -> 1476.

- **Gate** (`ff697a8`'s plan): TS1-TS13 fixed, each its own commit; the parked code kept. **Found after it, asked:**
  TS14 (writing the docs) and TS15 (the after-snapshot's clang-tidy), fixed. **Completed after it:** TS5's debug-log
  part, which `c07204a` had missed - and which TS4 and TS7 had made worse.
- **Tests** (`ff697a8`), 0 -> 11 (21 at the end): an empty triangulation; insertion - every point, Euler's
  2n - 2 - h, no point in a circumcircle, counter-clockwise, linked both ways; too few points; an interior point;
  subdivision (TS2's stray log pinned); area, largest, radius, boundary, centre of mass (TS12 pinned); the export's
  three objects; the field-line characteristics and colours (TS6 pinned; under the sanitizers TS3 and TS13 skipped,
  naming them). The fixes added Triangle on the projection (TS1), the debug dump (TS11), the large cavity (TS4, TS5),
  the area-less triangulation (TS9), the empty centre of mass (TS12), the gap among the first three (TS14), the
  debug log closed (TS5) and missing (TS15).
- **TS1** (`363a5c8`): createTriangulation_proj fell off its end - a trap on the Delaunay application's first frame;
  it returns whether triangles were made, and test_application's `DelaunayStartsFromSixSeedPoints` runs and passes.
  **TS10** (`382c7b3`): the copies deleted - already implicit through WT4's wrapper, so the static_assert did not fail
  first. **TS2** (`91b7b22`), **TS11** (`36b32e2`): the stray "../delTriLog", the unchecked dump files. **TS3**
  (`af0aa48`): the subdivision's midpoints owned until inserted. **TS4, TS5** (`c07204a`): insertion's lists vectors,
  bounded before each write - 120 cocircular points are refused cleanly. **TS6** (`53d243d`), **TS13** (`a71c656`):
  each vertex its own value, on the range's scale. **TS9** (`468f878`), **TS12** (`b9c61af`): the empty cases. **TS7**
  (`38cfe18`): five exits removed - reading only, no failing test. **TS8** (`597c387`): the debug output behind
  debugTriang. **TS14** (`ea51c42`, after the gate): an empty slot among the first three inserted the third point
  twice. **TS5 completed** (`0f46595`): the insertion's debug log owned by a unique_ptr - two returns had left it open
  (one of them TS4's new refusal), and since TS7 the convex hull's refusal closed it twice. **TS15** (`0ed90fa`, after
  the gate): without its log file the trace was fprintf'd to NULL - now reported, on stdout.
- **A** (`ef54d6d`): default member initialisers, initNULL folded into a private clear(); MaglineTriangulation's own
  triad gone (its init ignored its size and emptied the base's storage); the destructor virtual; the field-line
  constructor explicit. **B** (`8979543`): the boundary lists and the exports' buffers std::vectors; make_unique for
  what the storages take over; nullptr. **C** (`4ed4ca0`): const getters, [[nodiscard]], numOfVerticesContainingLine
  static, const locals; a bare `verticesWithDeletedNeighbors[j];` (no effect) replaced by a comment. **D**
  (`224ac0f`): PRINTERR/PRINTMSG, named casts, the unused macro out, `using` for the enums' typedefs, the TODOs
  resolved, the parked groups marked, the Makefile's dependencies. **E** (`efd3f32`): the file, both classes (how it
  is built, what it owns), the enums value by value, every member - each line checked against the code. **Strict
  warnings** (`2655186`) 26 -> 0. **F** (`ac8c5e1`): not moved, the virtual destructor, the explicit constructor;
  built again from scratch; a field-line one freed through the base. **Remainder**: the exports const (`43f39e8`,
  the after-snapshot's C01 - pass C had missed them); the tidy remainder (`fa74ac7`): the constructor's initializer
  list, the definitions' parameter names, a std::array, size_t sizes, initialised locals, const pointees, two dead
  stores; the class doc's public-data decision (`7b8ec8f`).

## API changes and the call sites updated

- `boundaryVertices`, `boundaryPoints` are `std::vector`s, their counts kept - `src/fluxtube.cpp:419`'s memcpy takes
  `.data()`.
- The copies deleted (TS10); `clear()` private, `initNULL()` gone, MaglineTriangulation's `initNULL/clear/init` gone
  (nothing outside called them; the build compiles); `MaglineTriangulation(uint)` explicit; the destructor virtual.
- `getLargestTriangle`, `getLargestTriangleArea`, `getRadiusOfSphere`, `dumpVerticesAndPointsToFile` and both
  `exportTriangulation`s const; `numOfVerticesContainingLine` static; the getters [[nodiscard]].
- Parameter names only: the constructor's `classIDIn`, the exports' `scale` (they shadowed a member and the global
  `drawScale`).
- test_application's `DelaunayStartsFromSixSeedPoints` unskipped (TS1).

## Behaviour changes (each one deliberate)

- **TS1-TS15**, as listed in BUGS.md; TS14 and TS15 found after the gate. The Delaunay application's first frame runs.
- **The messages**: errors to stderr through PRINTERR, saying what is not done; progress through PRINTMSG at level 2.
  The subdivision's summary lost its too-flat ratio (numTooFlat / triangles - always 0, numTooFlat is never counted).
- **No exits** (TS7): the subdivision stops and reports; the debug paths return.
- **Under debugTriang**: the insertion's log is closed when the call returns, on every path; without the file, the
  trace goes to stdout.

## Deliberately left, with reason

- **Insertion's new triangles are raw** until the storage takes them or a failure deletes them (tidy's
  owning-memory, the audit's M02): the algorithm passes them between its lists; documented in the class.
- **The public data** (the audit's S09): the lists, counts and storages stay public - fluxtube reads the boundary,
  the centre of mass and the triangles' payloads; nothing outside writes them. Said in the class doc.
- **The counts beside the boundary vectors** (`numBoundaryVertices`, `numBoundaryPoints`): fluxtube reads them; the
  vectors are sized for the worst case.
- **The subdivision's step end** (`vertex = getLargestTriangle(); areaNormed = vertex->area`) does not ask for null.
  Null needs every triangle without an area after a step that inserted a point - not shown, not changed.
- **`projections`, insertDataPointsFromStorage() (called only in the application's commented-out block), the
  flatness test, numTooFlat**: parked (the gate), documented as such.
- **The debug trace's printf/fprintf** behind debugTriang (the audit's L04): a trace, not the error path.
- **No moves**: the Triangle wrapper is neither; the static_asserts say so (tidy's special-member-functions, the
  audit's S01).
- **init() public**: the builds' reset - createTriangulation and createTriangulation_proj call it, the storages
  keep their size (the audit's S07).
- **The two long functions** (insertDataPoint ~390 lines, the field-line export ~275; the audit's L09): their phases
  share a dozen locals and the debug trace; splitting them is a restructuring of its own, now that tests pin them.
- **createNewConvexHullTriangle's 11 parameters** (L10): the insertion's state, passed three times; goes with the
  split above.
- **detPointCharacteristics() non-const** (C01): it changes the points' payloads.
- **LogCloser's `FILE *`** (M08): unique_ptr's deleter protocol.
- **The enums unscoped** (L07): fluxtube uses the bare enumerators.
- **clang-tidy's remainder**: magic numbers (mostly the exports' colour channels, then the midpoints' 0.5, the
  wire's 6 indices a triangle, the wind-speed cap of 400); unchecked printf/fprintf returns (the debug trace);
  owning-memory (the insertion's raw triangles above); const-correctness (25 are PRINTERR's macro-internal `mess`,
  1 the parked counter); enum-size (3 - a smaller base type saves nothing: they are passed as three parameters,
  never stored in bulk); simplify-boolean-expr (the parked flatness test's `if(true)`).

## Verification

- full build (`fa74ac7`): `make -j` clean; `tu.py check --werror` on the source 0; `genmakedeps.py --check` up to date.
- tests: `make check` 89/89 binaries, 1868 tests; tests/test_delaunayTriangulationSpherical.cpp 21, all of them under
  the sanitizers too; test_application's Delaunay tests 3/3.
- sanitizers: `make check-asan` 89 binaries, 1835 tests, clean.
- doxy_check 0 besides the Doxyfile's two config notices (`7b8ec8f`, comments only, rebuilt and its tests rerun).
- scene 2's frame at 5 s byte-identical to level 11's reference; no hyperpac process left.

## Commits

`ff697a8` tests, `363a5c8` TS1, `382c7b3` TS10, `91b7b22` TS2, `36b32e2` TS11, `af0aa48` TS3, `c07204a` TS4+TS5,
`53d243d` TS6, `a71c656` TS13, `468f878` TS9, `b9c61af` TS12, `38cfe18` TS7, `597c387` TS8, `ef54d6d` A, `8979543` B,
`4ed4ca0` C, `224ac0f` D, `ea51c42` TS14, `efd3f32` E, `2655186` strict warnings, `ac8c5e1` F, `43f39e8` the exports
const, `0f46595` TS5 completed, `0ed90fa` TS15, `fa74ac7` the tidy remainder, `7b8ec8f` the class doc's public data.
