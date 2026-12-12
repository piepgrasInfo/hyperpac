# Refactored: engine/hcProjection

## engine/hcProjection — before → after

| | before | after |
| --- | ---: | ---: |
| audit score | 75 | 13 |
| high / medium / low | 1 / 21 / 28 | 0 / 1 / 11 |
| public members documented | 18 / 60 | 42 / 42 |
| compiler warnings (target files) | 59 | 0 |
| compiler warnings (other headers) | 1 | 1 |
| clang-tidy diagnostics | 130 | 65 |
| doxygen warnings | 67 | 2 |
| tests referencing the unit | 0 | 1 |

before: 2026-09-28T00:07:10 @ cd5cbde
after: 2026-09-28T10:06:50 @ fe04169 (dirty tree: 6 files)

### Audit findings by id

| id | before | after |
| --- | ---: | ---: |
| C01 | 3 | 0 |
| D01 | 10 | 0 |
| D04 | 1 | 0 |
| L02 | 1 | 0 |
| L03 | 1 | 0 |
| L04 | 1 | 0 |
| L05 | 2 | 0 |
| L06 | 1 | 0 |
| L10 | 6 | 6 |
| L13 | 1 | 0 |
| M05 | 1 | 0 |
| S01 | 10 | 0 |
| S05 | 1 | 0 |
| S07 | 1 | 1 |
| S08 | 4 | 0 |
| S09 | 5 | 5 |
| T01 | 1 | 0 |

### Compiler warnings in the target files: 22 fixed, 0 new, 0 unchanged

**fixed**
- `engine/hcProjection.cpp:69` declaration of ‘sphereRadius’ shadows a member of ‘hcProjectionStereo’ [-Wshadow]
- `engine/hcProjection.cpp:69` declaration of ‘sphereCenter’ shadows a member of ‘hcProjectionStereo’ [-Wshadow]
- `engine/hcProjection.cpp:394` conversion from ‘double’ to ‘float’ may change value [-Wfloat-conversion]
- `engine/hcProjection.cpp:197` declaration of ‘far’ shadows a member of ‘hcOrthographicProjection3D’ [-Wshadow]
- `engine/hcProjection.cpp:197` declaration of ‘near’ shadows a member of ‘hcOrthographicProjection3D’ [-Wshadow]
- `engine/hcProjection.cpp:196` declaration of ‘top’ shadows a member of ‘hcOrthographicProjection3D’ [-Wshadow]
- `engine/hcProjection.cpp:196` declaration of ‘bottom’ shadows a member of ‘hcOrthographicProjection3D’ [-Wshadow]
- `engine/hcProjection.cpp:195` declaration of ‘right’ shadows a member of ‘hcOrthographicProjection3D’ [-Wshadow]
- `engine/hcProjection.cpp:195` declaration of ‘left’ shadows a member of ‘hcOrthographicProjection3D’ [-Wshadow]
- `engine/hcProjection.cpp:389` use of old-style cast to ‘float’ [-Wold-style-cast]
- `engine/hcProjection.cpp:401` conversion from ‘double’ to ‘float’ changes value from ‘-1.0000000000000001e-1’ to ‘-1.00000001e-1f’ [-Wfloat-conversion]
- `engine/hcProjection.cpp:402` conversion from ‘double’ to ‘float’ changes value from ‘1.0000000000000001e-1’ to ‘1.00000001e-1f’ [-Wfloat-conversion]
- `engine/hcProjection.cpp:408` declaration of ‘top’ shadows a member of ‘hcPerspectiveProjection4D’ [-Wshadow]
- `engine/hcProjection.cpp:408` declaration of ‘bottom’ shadows a member of ‘hcPerspectiveProjection4D’ [-Wshadow]
- `engine/hcProjection.cpp:407` declaration of ‘right’ shadows a member of ‘hcPerspectiveProjection4D’ [-Wshadow]
- `engine/hcProjection.cpp:407` declaration of ‘left’ shadows a member of ‘hcPerspectiveProjection4D’ [-Wshadow]
- `engine/hcProjection.cpp:406` declaration of ‘far’ shadows a member of ‘hcPerspectiveProjection4D’ [-Wshadow]
- `engine/hcProjection.cpp:406` declaration of ‘near’ shadows a member of ‘hcPerspectiveProjection4D’ [-Wshadow]
- `engine/hcProjection.cpp:341` conversion from ‘double’ to ‘float’ changes value from ‘2.7925268031909272e+0’ to ‘2.79252672e+0f’ [-Wfloat-conversion]
- `engine/hcProjection.cpp:409` declaration of ‘kata’ shadows a member of ‘hcPerspectiveProjection4D’ [-Wshadow]
- `engine/hcProjection.cpp:409` declaration of ‘ana’ shadows a member of ‘hcPerspectiveProjection4D’ [-Wshadow]
- `engine/hcProjection.cpp:409` unused parameter ‘msg’ [-Wunused-parameter]

### clang-tidy by check

| check | before | after |
| --- | ---: | ---: |
| cppcoreguidelines-avoid-magic-numbers | 61 | 61 |
| misc-const-correctness | 19 | 2 |
| cppcoreguidelines-narrowing-conversions | 16 | 0 |
| cppcoreguidelines-pro-type-member-init | 9 | 0 |
| cppcoreguidelines-prefer-member-initializer | 8 | 0 |
| modernize-use-equals-default | 6 | 0 |
| cppcoreguidelines-special-member-functions | 5 | 0 |
| cppcoreguidelines-init-variables | 2 | 0 |
| modernize-deprecated-headers | 2 | 0 |
| bugprone-derived-method-shadowing-base-method | 0 | 2 |
| readability-inconsistent-declaration-parameter-name | 1 | 0 |
| misc-unused-parameters | 1 | 0 |

### doxygen by category

| category | before | after |
| --- | ---: | ---: |
| config | 2 | 2 |
| incomplete | 13 | 0 |
| undocumented | 52 | 0 |

## What changed, by pass

Five classes, base first: `hcProjection<dim>`; `hcOrthographicProjection3D`, `hcPerspectiveProjection3D`,
`hcPerspectiveProjection4D` on it; `hcProjectionStereo`. The public-member count fell because the
hand-written copies, assignments and destructors are gone; the mirrored plane members are now declared one per
line, each documented.

- **tests** — 16 characterization tests, no GL: the matrices entry by entry against glFrustum and glOrtho,
  the near plane's corners on the clip cube's, the default frusta and the global aspect ratio (a fixture sets
  and restores it), `changeFOV`, copies, the stereographic projection against 2 r tan(θ/2); 11 green plain and
  with the pair instrumented, PR1–PR4 skipped (`0c0b68e`).
- **fixes** — PR1–PR5 and the tangent point, six commits, each with a test that fails without it (below).
- **A structure** — rule of zero for all five classes; default member initializers; as decided,
  `hcOrthographicProjection3D()` deleted (it printed and called `exit(1)`), `hcProjectionStereo()` the compiler's
  — a zero matrix, without the "not implemented" message every Delaunay triangulation printed (`c31ba4f`).
- **B memory** — nothing: the unit owns no memory.
- **C const** — `project()` and both `dump()`s const; constructor and `init()` parameters no longer shadow the
  members; every double-to-float conversion spelled out; the field-of-view limits `constexpr`; the const
  sweep (`501959d`). 59 warnings → 0.
- **D cleanup** — the "aspect ratio not set" warning through `PRINTERR`; file-local limits; the one-line
  commented-out calls of an older vector API gone, the parked `stereoProj` definition kept with a note;
  `<cmath>`, `<cstdio>`; the guard `HCPROJECTION_H`; Makefile dependencies regenerated (`e8e4ff0`). The hash
  caught that `<cmath>` alone turned the unqualified `tan`/`atan` from the float overloads (which
  libstdc++'s `math.h` wrapper exports globally) into the C double ones; the calls are `std::tan`/`std::atan`.
- **E docs** — `\file`, class blocks, every member; the author's "TODO: really like this?" on the default
  4D frustum's negative ana as a `\todo` (`974b137`). doxygen 67 → 0.
- **F tests** — `static_assert`s: every projection trivially copyable, the box not default-constructible, the
  stereographic projection default-constructible; a default stereographic projection is zero until `init()`
  (`c8e9baa`). 19 tests.

## API changes and the call sites updated

- `hcOrthographicProjection3D()` deleted (no caller). The copy constructors, assignments and destructors are
  the compiler's (same signatures).
- Parameter names only: the value constructors' `near` … `kata` are `nearPlane` … `kataPlane`,
  `hcProjectionStereo`'s `sphereCenter`/`sphereRadius` parameters `centre`/`radius`.
- `const` added: `project()`, `dump()`.
- No call site outside the pair changed.

## Behaviour changes (each one deliberate)

- PR1 (decided): `changeFOV` sets exactly the requested (clamped) field of view and keeps the frustum's
  shape; with a square window nothing changes. The mouse-wheel zoom moves 0.02 rad per step at every aspect;
  `screenshotCompilation` and `coverImageAndExit` get the fields of view they ask for, and their `right`/`up`
  negations, tuned to undo the old flip, now roll their images by 180° — open in BUGS.md for
  src/interpMagField.
- PR2 (decided): copies are exact — `identityCamera4D.projection` is the identity it was assigned.
- PR3, PR4 (decided; no caller): the 4D `changeFOV` works; the orthographic box takes its planes as declared.
- PR5, the tangent point (decided): an off-centre sphere projects correctly (unchanged for the origin, the
  only caller's case); `tangentPoint` holds the tangent point.
- `hcProjectionStereo()` no longer prints; `hcOrthographicProjection3D()` cannot be called.
- The default frusta's warning goes to `PRINTERR` (stderr, with file and line) instead of `printf`.

## Deliberately left, with reason

- The named plane members stay public, mirrors of `planes`: `hcCamera` (`fov`, `top`, `bottom`) and
  `hcSSObjects` (`near`, `top`, `bottom`) read them.
- The default constructors read the global `aspectRatio` (engine/negotiator.h): the engine's window state;
  documented. `changeFOV` no longer does.
- `stereoProj` (declared, never defined) and the 4D constructor's unused `msg`: kept, as decided; documented.
- The default 4D frustum's negative ana: the author's own doubt, now a `\todo`; no caller builds one by
  default in a way the tests can see.
- **clang-tidy 65**: `avoid-magic-numbers` 61 (the matrix formulas' 2, the default frusta's 0.1 and 11000, the
  field of view's 5° and 160° — the textbook's numbers, named in the documentation); `misc-const-correctness` 2
  (inside `PRINTERR`); `derived-method-shadowing` 2 (the frusta's `dump()` prints the planes, then calls the
  base's).
- **The audit's 12**: S07 (`hcProjectionStereo::init()` stays public: the Delaunay triangulation default-
  constructs one and calls it); S09 ×5 (the public planes and their named mirrors, above); L10 ×6 (the value
  constructors take the view volume's six or eight planes, as glFrustum and glOrtho do — a struct would change
  every camera's and application's construction).

## Verification

- full build: `make -j all test`, 0 errors (the header reaches nvcc through negotiator.h); the pair at 0
  warnings on `tu.py check --werror` (one in another header: `engine/hcCamera.h:93`, the next unit's);
  `tools/genmakedeps.py --check` up to date.
- tests: `make check` — 35 binaries, all passed; `test_hcProjection` 19/19.
- sanitizers: `make check-asan` — 35 binaries, clean; every pass also run with `hcProjection.cpp` itself built with
  `-fsanitize=address,undefined` (`make check-asan` instruments only the test code): clean.
- bit-identical: a temporary hash over every numeric output (the default frusta at five aspects with 44
  `changeFOV` steps each, 32 value constructions with their copies, 24 stereographic projections of 12 points,
  on and off the origin) matched after passes A, C, D and E (re-based after PR5, which changes the off-centre
  cases only); the file was never committed.
- doxygen: 0 for the pair (the two left are the Doxyfile's config notices).

## Commits

- plan `9b41d80` · tests `0c0b68e`
- fixes: PR1 `1986ce3` · PR2 `cf61436` · PR3 `59832f3` · PR4 `6317413` · PR5 `64f7533` · tangent point `63feed0`
- passes: A `c31ba4f` · C `501959d` · D `e8e4ff0` · E `974b137` · F `c8e9baa` · residue `fe04169`
