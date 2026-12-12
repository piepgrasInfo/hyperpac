# Refactored: src/delaunayTriangulationUtils

## src/delaunayTriangulationUtils — before → after

| | before | after |
| --- | ---: | ---: |
| audit score | 64 | 12 |
| high / medium / low | 2 / 16 / 22 | 0 / 0 / 12 |
| public members documented | 15 / 45 | 33 / 33 |
| compiler warnings (target files) | 26 | 0 |
| compiler warnings (other headers) | 0 | 0 |
| clang-tidy diagnostics | 84 | 17 |
| doxygen warnings | 37 | 2 |
| tests referencing the unit | 1 | 2 |

before: 2026-10-09T17:25:55 @ 06500d6
after: 2026-10-09T18:07:12 @ f9ea238

### Audit findings by id

| id | before | after |
| --- | ---: | ---: |
| C01 | 2 | 0 |
| C05 | 1 | 0 |
| D01 | 5 | 0 |
| D04 | 1 | 0 |
| L02 | 1 | 0 |
| L04 | 1 | 1 |
| L05 | 3 | 4 |
| L06 | 2 | 1 |
| M01 | 1 | 0 |
| M02 | 2 | 0 |
| M04 | 1 | 0 |
| M05 | 1 | 0 |
| M08 | 1 | 1 |
| S01 | 4 | 0 |
| S02 | 2 | 0 |
| S05 | 1 | 0 |
| S06 | 1 | 0 |
| S07 | 1 | 0 |
| S08 | 4 | 0 |
| S09 | 4 | 4 |
| S10 | 1 | 1 |

### Compiler warnings in the target files: 14 fixed, 0 new, 0 unchanged

**fixed**
- `src/delaunayTriangulationUtils.h:82` ‘class DelPointPayload’ has virtual functions and accessible non-virtual destructor [-Wnon-virtual-dtor]
- `src/delaunayTriangulationUtils.h:95` base class ‘class DelPointPayload’ has accessible non-virtual destructor [-Wnon-virtual-dtor]
- `src/delaunayTriangulationUtils.h:95` ‘class DelPointPayloadMag’ has virtual functions and accessible non-virtual destructor [-Wnon-virtual-dtor]
- `src/delaunayTriangulationUtils.cpp:70` deleting object of polymorphic class type ‘DelPointPayload’ which has non-virtual destructor might cause undefined behavior [-Wdelete-non-virtual-dtor]
- `src/delaunayTriangulationUtils.cpp:80` declaration of ‘payload’ shadows a member of ‘DelPoint’ [-Wshadow]
- `src/delaunayTriangulationUtils.cpp:84` use of old-style cast to ‘double’ [-Wold-style-cast]
- `src/delaunayTriangulationUtils.cpp:84` useless cast to type ‘double’ [-Wuseless-cast]
- `src/delaunayTriangulationUtils.cpp:336` conversion from ‘double’ to ‘float’ may change value [-Wfloat-conversion]
- `src/delaunayTriangulationUtils.cpp:255` unused parameter ‘other’ [-Wunused-parameter]
- `src/delaunayTriangulationUtils.cpp:260` declaration of ‘projection’ shadows a member of ‘DelPointPr’ [-Wshadow]
- `src/delaunayTriangulationUtils.cpp:260` declaration of ‘parent’ shadows a member of ‘DelPointPr’ [-Wshadow]
- `src/delaunayTriangulationUtils.cpp:296` declaration of ‘parent’ shadows a member of ‘DelPointPayload’ [-Wshadow]
- `src/delaunayTriangulationUtils.cpp:306` declaration of ‘magVec’ shadows a member of ‘DelPointPayloadMag’ [-Wshadow]
- `src/delaunayTriangulationUtils.cpp:306` declaration of ‘parent’ shadows a member of ‘DelPointPayloadMag’ [-Wshadow]

### clang-tidy by check

| check | before | after |
| --- | ---: | ---: |
| cppcoreguidelines-prefer-member-initializer | 13 | 0 |
| misc-const-correctness | 11 | 1 |
| cppcoreguidelines-narrowing-conversions | 12 | 0 |
| cppcoreguidelines-avoid-magic-numbers | 7 | 4 |
| cppcoreguidelines-pro-type-member-init | 9 | 0 |
| cppcoreguidelines-special-member-functions | 4 | 4 |
| modernize-use-nullptr | 7 | 0 |
| modernize-use-auto | 1 | 6 |
| cppcoreguidelines-owning-memory | 5 | 0 |
| performance-type-promotion-in-math-fn | 2 | 1 |
| cert-err33-c | 1 | 1 |
| google-explicit-constructor | 2 | 0 |
| modernize-use-nodiscard | 2 | 0 |
| cppcoreguidelines-virtual-class-destructor | 2 | 0 |
| clang-analyzer-core.CallAndMessage | 1 | 0 |
| cppcoreguidelines-init-variables | 1 | 0 |
| cppcoreguidelines-explicit-virtual-functions,modernize-use-override | 1 | 0 |
| misc-unused-parameters | 1 | 0 |
| readability-inconsistent-declaration-parameter-name | 1 | 0 |
| clang-analyzer-optin.cplusplus.UninitializedObject | 1 | 0 |

### doxygen by category

| category | before | after |
| --- | ---: | ---: |
| config | 2 | 2 |
| incomplete | 6 | 0 |
| other | 1 | 0 |
| undocumented | 28 | 0 |

## What changed, by pass

**DelPoint, DelPointPr, DelPointPayload, DelPointPayloadMag** (delaunayTriangulationUtils.h/.cpp): the points of a
spherical Delaunay triangulation, their stereographic projection, and what a point carries - for field lines, the
expansion factor and the solar wind speed. Reached today only through the Delaunay application (scene 3, which traps
on its first frame - the triangulation's unit) and the field-line tubes (parked). delaunayTriangulationUtils.h 112 ->
210 lines (the docs), delaunayTriangulationUtils.cpp 353 -> 278. The first unit of level 13.

- **Gate** (`17e8196`'s plan): DU1-DU7 fixed; the payload a unique_ptr; the position by reference; the parked parts
  kept.
- **Tests** (`17e8196`), 0 -> 16: the points' positions, ids, payloads, identity, distance, side of an arc (the
  triple product), list, sort (south, east, north, west around a point on the equator), dumps; the projection; the
  characteristics with and without a line, by their formulas; DU3, DU5 and DU7 pinned.
- **DU1** (`5fb8ee5`): a field-line payload was deleted through a base without a virtual destructor (ASan
  new-delete-type-mismatch) - virtual; the field-line tests run under the sanitizers since. **DU6** (`d8f3628`): its
  characteristics started indeterminate - 0. **DU2** (`dd62198`): another class left the payload uninitialised and
  the destructor freed it - none, reported. **DU4** (`21867cc`): sorting around no points read past the list -
  fewer than two are left. **DU3** (`179db39`): a copy's payload stayed the original's, an assignment freed it twice -
  deleted (and copy(), which only the copy called). **DU5** (`f09d944`): DelPointPr's "not implemented" default,
  copy and assignment - deleted. **DU7** (`f91d9a3`): a line ending below the point left the field vector as it was -
  no characteristics, as without a line.
- **A** (`a517d55`): the id, radius and payload by default member initialisers, the triad gone, setPosition(); the
  payloads' constructors explicit, their copies defaulted (the field-line one copies its characteristics too, for
  clone()); override. **B** (`8c4c943`): the payload a unique_ptr - 19 casts in three files take `.get()`; clone()
  a unique_ptr; `explicit DelPoint(const Vec3D &)`, the application's three calls; nullptr. **C** (`79f010c`):
  isOnList, the sort, the dumps const; [[nodiscard]]; tidy's const locals. **D** (`8bac2aa`): the header guard named
  for the file, the unused hcSet include out, the Makefile's dependencies; the sort's unused rotation matrix gone; the
  parked code marked, the debug toggle plain comments. **E** (`1e96364`): every class and member. **Strict warnings**
  (`a30fb6d`) 20 -> 0: the float narrowings named, the shadowing parameters `...In`. **F** (`f9ea238`): the
  static_asserts (not copied, not moved, explicit, the virtual destructor), clone().

## API changes and the call sites updated

- `DelPoint::payload`: a `std::unique_ptr<DelPointPayload>` - `src/fluxtube.cpp` 11 lines,
  `src/delaunayTriangulationSpherical.cpp` 5, `src/delaunayVertex.cpp` 3 take `.get()` (gate).
- `explicit DelPoint(const Vec3D &pos)` for `DelPoint(Vec3D *pos)` - `engine/application.cpp:586`, `:606`, `:667`
  (gate).
- `DelPoint`'s copy constructor, assignment and `copy()`, `DelPointPr`'s default constructor, copy and assignment
  deleted (DU3, DU5; the whole build compiles); `init`, `clear`, `initNULL` gone (no callers outside).
- `clone()` returns `std::unique_ptr<DelPointPayload>`, const (no callers); const and [[nodiscard]] members.
- The payloads' constructors explicit; their parameters renamed (names only).

## Behaviour changes (each one deliberate)

- **DU1-DU7**, as listed in BUGS.md.
- **A cloned field-line payload** keeps its characteristics (nothing clones).

## Deliberately left, with reason

- **The lists as (pointer, count)** in isOnList and sortPointsAround: the triangulation's arrays; a span is that
  unit's change.
- **`DelPoint::idCounter`** defined in main.cpp and the tests' globals: the project-wide row on static members.
- **isLeftOf's debug trace** behind the global `debugTriang` (printf): the triangulation's trace.
- **The parked parts** (the gate), marked.
- **tidy's remainder** (17): `auto` for the casts (the project spells types), the special-member warnings (copies
  deleted, payloads copied by clone() only), the wind speed's constants (267.5, 410, 2/5 - the empirical relation,
  documented on `swspeed`), one fabs on a float (the same value), dumpToFile's unchecked fprintf (documented), the
  macro's `mess`.

## Verification

- full build (`f9ea238`): `make -j` clean; `tu.py check --werror` on delaunayTriangulationUtils.cpp 0.
- tests: `make check` 86/86 binaries, 1815 tests; tests/test_delaunayTriangulationUtils.cpp 18, all of them under the
  sanitizers too; test_application's Delaunay test still skipped for the triangulation's trap.
- sanitizers: `make check-asan` 86, 1782 tests, clean.
- doxy_check 0 besides the Doxyfile's two config notices, with GUI and CUDA predefined; `genmakedeps.py --check` up to
  date.
- scene 2's frame at 5 s byte-identical to level 11's reference.

## Commits

`17e8196` tests, `5fb8ee5` DU1, `d8f3628` DU6, `dd62198` DU2, `21867cc` DU4, `179db39` DU3, `f09d944` DU5,
`f91d9a3` DU7, `a517d55` A, `8c4c943` B, `79f010c` C, `8bac2aa` D, `1e96364` E, `a30fb6d` strict warnings,
`f9ea238` F.
