# Refactored: src/delaunayVertex

## src/delaunayVertex — before → after

| | before | after |
| --- | ---: | ---: |
| audit score | 58 | 11 |
| high / medium / low | 1 / 17 / 19 | 0 / 0 / 11 |
| public members documented | 29 / 59 | 51 / 51 |
| compiler warnings (target files) | 35 | 0 |
| compiler warnings (other headers) | 0 | 0 |
| clang-tidy diagnostics | 121 | 32 |
| doxygen warnings | 57 | 2 |
| tests referencing the unit | 1 | 2 |

before: 2026-10-09T18:21:00 @ a1050e4
after: 2026-10-09T20:36:25 @ 167809a

### Audit findings by id

| id | before | after |
| --- | ---: | ---: |
| C01 | 1 | 0 |
| C05 | 1 | 1 |
| D01 | 5 | 0 |
| D04 | 1 | 0 |
| L04 | 1 | 1 |
| L05 | 4 | 4 |
| L06 | 1 | 0 |
| L13 | 1 | 0 |
| M01 | 1 | 0 |
| M02 | 2 | 0 |
| M04 | 1 | 0 |
| M05 | 1 | 0 |
| M08 | 1 | 1 |
| S01 | 3 | 0 |
| S02 | 2 | 0 |
| S04 | 1 | 0 |
| S05 | 1 | 0 |
| S06 | 1 | 0 |
| S07 | 1 | 0 |
| S08 | 3 | 0 |
| S09 | 3 | 3 |
| S10 | 1 | 1 |

### Compiler warnings in the target files: 14 fixed, 0 new, 0 unchanged

**fixed**
- `src/delaunayVertex.h:122` ‘class DelVertPayload’ has virtual functions and accessible non-virtual destructor [-Wnon-virtual-dtor]
- `src/delaunayVertex.h:133` base class ‘class DelVertPayload’ has accessible non-virtual destructor [-Wnon-virtual-dtor]
- `src/delaunayVertex.h:133` ‘class DelVertPayloadMag’ has virtual functions and accessible non-virtual destructor [-Wnon-virtual-dtor]
- `src/delaunayVertex.cpp:20` base class ‘class Vec3D’ should be explicitly initialized in the copy constructor [-Wextra]
- `src/delaunayVertex.cpp:20` unused parameter ‘other’ [-Wunused-parameter]
- `src/delaunayVertex.cpp:311` declaration of ‘point1’ shadows a member of ‘DelVert’ [-Wshadow]
- `src/delaunayVertex.cpp:653` conversion from ‘double’ to ‘float’ may change value [-Wfloat-conversion]
- `src/delaunayVertex.cpp:638` use of old-style cast to ‘class Vec3D*’ [-Wold-style-cast]
- `src/delaunayVertex.cpp:104` deleting object of polymorphic class type ‘DelVertPayload’ which has non-virtual destructor might cause undefined behavior [-Wdelete-non-virtual-dtor]
- `src/delaunayVertex.cpp:587` unsigned conversion from ‘int’ to ‘unsigned int’ changes value from ‘-1’ to ‘4294967295’ [-Wsign-conversion]
- `src/delaunayVertex.cpp:601` declaration of ‘parent’ shadows a member of ‘DelVertPayload’ [-Wshadow]
- `src/delaunayVertex.cpp:611` declaration of ‘parent’ shadows a member of ‘DelVertPayloadMag’ [-Wshadow]
- `src/delaunayVertex.cpp:246` control reaches end of non-void function [-Wreturn-type]
- `src/delaunayVertex.cpp:618` ‘*this.DelVertPayloadMag::DelVertPayload.DelVertPayload::parent’ is used uninitialized [-Wuninitialized]

### clang-tidy by check

| check | before | after |
| --- | ---: | ---: |
| misc-const-correctness | 28 | 8 |
| modernize-use-nullptr | 25 | 0 |
| cppcoreguidelines-avoid-magic-numbers | 11 | 6 |
| readability-make-member-function-const | 11 | 0 |
| cppcoreguidelines-prefer-member-initializer | 9 | 1 |
| cppcoreguidelines-narrowing-conversions | 10 | 0 |
| cert-err33-c | 4 | 4 |
| readability-simplify-boolean-expr | 3 | 3 |
| cppcoreguidelines-special-member-functions | 3 | 3 |
| modernize-use-auto | 0 | 5 |
| cppcoreguidelines-pro-type-member-init | 4 | 0 |
| cppcoreguidelines-owning-memory | 3 | 0 |
| cppcoreguidelines-virtual-class-destructor | 2 | 0 |
| clang-analyzer-deadcode.DeadStores | 1 | 1 |
| google-explicit-constructor | 2 | 0 |
| bugprone-copy-constructor-init | 1 | 0 |
| clang-analyzer-optin.cplusplus.UninitializedObject | 1 | 0 |
| cppcoreguidelines-explicit-virtual-functions,modernize-use-override | 1 | 0 |
| modernize-use-nodiscard | 1 | 0 |
| bugprone-derived-method-shadowing-base-method | 0 | 1 |
| misc-unused-parameters | 1 | 0 |

### doxygen by category

| category | before | after |
| --- | ---: | ---: |
| config | 2 | 2 |
| incomplete | 26 | 0 |
| undocumented | 29 | 0 |

## What changed, by pass

**DelVert, DelVertPayload, DelVertPayloadMag** (delaunayVertex.h/.cpp): the triangles of the spherical Delaunay
triangulation - each the direction of its circumcentre - their neighbours, and for field lines the mean field and the
flux through them. Reached today only through the Delaunay application (which traps on its first frame) and the parked
field-line tubes. delaunayVertex.h 150 -> 270 lines (the docs), delaunayVertex.cpp 660 -> 612.

- **Gate** (`cfa32ae`'s plan): DV1-DV7 fixed (DV7 found writing the characterization, before the gate); the payload
  a unique_ptr; the parked parts kept.
- **Tests** (`cfa32ae`), 0 -> 16, every expectation computed apart from the code: the points' order by the triple
  product, the circumcentre as the plane's normal, the area by L'Huilier, the Delaunay test, shared sides, the
  neighbours' slots, the side test, the cavity, the barycentre, the sides, the dumps, the mean field and the flux.
- **DV1** (`3776465`): a field-line payload deleted through a base without a virtual destructor - virtual. **DV5**
  (`8e7d98f`): its flux started indeterminate - 0. **DV2** (`a1c4308`): the "not implemented" default, copy and
  assignment - deleted (a default triangle aborted on destruction). **DV4** (`211d828`): the payload's copy named its
  own uninitialised parent - defaulted. **DV3** (`a5e3eea`): isNeighborOf fell off its end and trapped (SIGILL) for
  triangles that are not neighbours - the triangulation asks it of such (a second trap on the Delaunay
  application's path) - false. **DV6** (`1c1af05`): setNeighbor's and isNeighborOf's exit(1) - reported, false.
  **DV7** (`598d14e`): the mean field converted at unit-sphere directions, which the RSCALE gradient basis takes for
  the origin: B_r came out as B_z / cos theta (4.74 for 3.93) - converted at the real positions.
- **A** (`23ff920`): every member initialised where declared, the initNULL/clear pair gone, explicit payload
  constructors, override. **B** (`af93a2e`): the payload a unique_ptr - six casts take `.get()`; clone() a
  unique_ptr; nullptr. **C** (`2e695a5`): fifteen reading members const, [[nodiscard]], tidy's const locals. **D**
  (`6e7d162`): PRINTERR for the errors (stderr, saying what happened by the triangles' ids), named casts to the
  Vec3D base, the parked code marked, the includes, the Makefile's dependencies. **E** (`2543c1e`): every class and
  member. **Strict warnings** (`0163a18`) 23 -> 0: the float narrowings named, the dumps' -1 an int, the shadowing
  parameters renamed. **F** (`167809a`): the static_asserts, the flatness of a sliver.

## API changes and the call sites updated

- `DelVert::payload`: a `std::unique_ptr<DelVertPayload>` - `src/fluxtube.cpp` 4 lines,
  `src/delaunayTriangulationSpherical.cpp` 2 take `.get()` (gate).
- `DelVert`'s default constructor, copy constructor and assignment deleted (DV2; the whole build compiles); `clear`
  and `initNULL` gone (no callers outside).
- `isNeighborOf` takes its other triangle by const reference; fifteen members const and [[nodiscard]] where they
  answer; `clone()` a unique_ptr, const.
- The constructors' and getPointsToTriangulate's parameters renamed (names only); the payloads' constructors explicit.

## Behaviour changes (each one deliberate)

- **DV1-DV7**, as listed in BUGS.md; DV7 found writing the characterization.
- **The errors** go to stderr through PRINTERR, in other words; the tests read them there.

## Deliberately left, with reason

- **The lists as (pointer, count) and the `DelPoint **` out-parameters**: the triangulation's arrays - its unit's.
- **`DelVert::idCounter`** defined in main.cpp and the tests' globals: the project-wide row on static members.
- **The parked parts** (the gate): the float computeArea, the retriangulated flags (set and read nowhere),
  `sortPoints` and `DelVertPayloadMag::clear` (declared, never defined), the commented-out calls and prints.
- **The debug trace and the dumps keep printf**: behind debugTriang, and the dumps' output is the product.
- **tidy's remainder** (32): the macro's `mess`, `auto` for the casts, the barycentre's 0.333 (the scale cancels: the
  sum is made spherical and its radius replaced) and L'Huilier's halves, the dump's unchecked fprintf (documented),
  the special-member warnings (copies deleted on purpose).

## Verification

- full build (`167809a`): `make -j` clean; `tu.py check --werror` on delaunayVertex.cpp 0.
- tests: `make check` 87/87 binaries, 1837 tests; tests/test_delaunayVertex.cpp 22, all of them under the sanitizers too.
- sanitizers: `make check-asan` 87, 1804 tests, clean.
- doxy_check 0 besides the Doxyfile's two config notices, with GUI and CUDA predefined; `genmakedeps.py --check` up to
  date.
- scene 2's frame at 5 s byte-identical to level 11's reference.

## Commits

`cfa32ae` tests, `3776465` DV1, `8e7d98f` DV5, `a1c4308` DV2, `211d828` DV4, `a5e3eea` DV3, `1c1af05` DV6,
`598d14e` DV7, `23ff920` A, `af93a2e` B, `2e695a5` C, `6e7d162` D, `2543c1e` E, `0163a18` strict warnings, `167809a` F.
