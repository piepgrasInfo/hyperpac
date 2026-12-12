# Refactored: engine/hcCamera

## engine/hcCamera — before → after

| | before | after |
| --- | ---: | ---: |
| audit score | 49 | 15 |
| high / medium / low | 1 / 10 / 24 | 0 / 3 / 9 |
| public members documented | 29 / 38 | 30 / 30 |
| compiler warnings (target files) | 26 | 0 |
| compiler warnings (other headers) | 3 | 3 |
| clang-tidy diagnostics | 44 | 6 |
| doxygen warnings | 33 | 2 |
| tests referencing the unit | 0 | 1 |

before: 2026-09-28T10:16:37 @ 8739816
after: 2026-09-28T10:53:32 @ 80a0cd1 (dirty tree: 5 files)

### Audit findings by id

| id | before | after |
| --- | ---: | ---: |
| C01 | 3 | 3 |
| C02 | 1 | 0 |
| D01 | 3 | 0 |
| D04 | 1 | 0 |
| L02 | 1 | 0 |
| L03 | 1 | 0 |
| L05 | 2 | 0 |
| L06 | 9 | 5 |
| L08 | 1 | 0 |
| M05 | 1 | 0 |
| M08 | 1 | 1 |
| S01 | 3 | 0 |
| S02 | 3 | 0 |
| S04 | 1 | 0 |
| S09 | 3 | 3 |
| T01 | 1 | 0 |

### Compiler warnings in the target files: 9 fixed, 0 new, 0 unchanged

**fixed**
- `engine/hcCamera.cpp:363` ‘/*’ within comment [-Wcomment]
- `engine/hcCamera.h:93` declaration of ‘pos’ shadows a member of ‘hcCameraND<dim>’ [-Wshadow]
- `engine/hcCamera.cpp:426` declaration of ‘pos’ shadows a member of ‘hcCamera4D’ [-Wshadow]
- `engine/hcCamera.cpp:29` base class ‘class hcCameraND<3>’ should be explicitly initialized in the copy constructor [-Wextra]
- `engine/hcCamera.cpp:411` conversion from ‘double’ to ‘float’ may change value [-Wfloat-conversion]
- `engine/hcCamera.cpp:423` use of old-style cast to ‘class Matrix<5, 5, float>*’ [-Wold-style-cast]
- `engine/hcCamera.cpp:100` use of old-style cast to ‘class Vec3D’ [-Wold-style-cast]
- `engine/hcCamera.cpp:223` unused parameter ‘scrollX’ [-Wunused-parameter]
- `engine/hcCamera.cpp:346` use of old-style cast to ‘class hcCameraND<4>*’ [-Wold-style-cast]

### clang-tidy by check

| check | before | after |
| --- | ---: | ---: |
| cppcoreguidelines-narrowing-conversions | 14 | 0 |
| misc-const-correctness | 5 | 0 |
| bugprone-derived-method-shadowing-base-method | 2 | 3 |
| readability-redundant-declaration | 3 | 1 |
| cppcoreguidelines-avoid-non-const-global-variables | 3 | 1 |
| cppcoreguidelines-avoid-magic-numbers | 3 | 1 |
| google-explicit-constructor | 3 | 0 |
| cppcoreguidelines-special-member-functions | 3 | 0 |
| cppcoreguidelines-init-variables | 2 | 0 |
| modernize-deprecated-headers | 1 | 0 |
| modernize-use-using | 1 | 0 |
| modernize-use-equals-default | 1 | 0 |
| bugprone-copy-constructor-init | 1 | 0 |
| cppcoreguidelines-slicing | 1 | 0 |
| misc-unused-parameters | 1 | 0 |

### doxygen by category

| category | before | after |
| --- | ---: | ---: |
| config | 2 | 2 |
| incomplete | 16 | 0 |
| other | 1 | 0 |
| undocumented | 14 | 0 |

## What changed, by pass

Three classes, base first: `hcCameraND<dim>` (the view matrix, the position, both orientation matrices);
`hcCamera3D` and `hcCamera4D` on it, each with its projection (engine/hcProjection) and its frame vectors.

- **tests** — 18 characterization tests, no GL: the view matrix of a position, `lookat` putting the target
  straight ahead for four placements (one along the default up direction), `translate` in the camera's frame,
  the signs of `yaw`/`pitch`/`roll`, `update()` straightening the frame, copies, the 4D camera before and after
  `update()`, and `control()` through the input seam — the test binary defines `glfwGetKey`,
  `glfwGetMouseButton` and `glfwGetCursorPos`. 16 green plain and with the pair instrumented, CA1 and CA3
  skipped (`6c89354`).
- **fixes** — CA1 and CA3, each with a test that fails without it (below).
- **A structure** — rule of zero for all three; `zoomSensitivity`, a const member that deleted the implicit
  assignment, is `static constexpr`; default member initializers for the frame vectors; the defaulted
  constructors `explicit`; as decided, the never-defined `hcCamera3D::copy` and the uncallable one-argument
  `hcCamera4D` constructor (CA2) removed (`f83d4fe`).
- **B memory** — nothing: the unit owns no memory.
- **C const** — `yaw`, `pitch` and `roll`, three copies of one computation, are one file-local `turn<Hom>()`,
  the precision its template parameter (pitch's vectors have always gone through float, yaw's and roll's
  through double) — bit-identical; `dump() const`; parameters that shadowed `pos` renamed; conversions spelled
  out; the C-style casts of `this` to its base matrix are the base's `operator=` (`1ebc538`). 24 warnings → 0.
- **D cleanup** — unused declarations out of the header (`uint` typedef, `origin4D`, `identityProjection4D`),
  includes where used, the commented-out `cout` debugging and old-API one-liners gone, the "are two
  normalizations necessary?" answered in place; the 4D leftovers kept, as decided; Makefile dependencies
  regenerated (`9ff654c`).
- **E docs** — `\file`, class blocks, every member; the 4D camera's two open questions as `\todo`; the guard
  `HCCAMERA_H` (`27faf93`). doxygen 33 → 0.
- **F tests** — `static_assert`s: trivially copyable and assignable, not convertible from a projection, the
  zoom step (`9f3cb59`). 18 tests.

## API changes and the call sites updated

- Removed, as decided: `hcCamera3D::copy` (declared, never defined) and `hcCamera4D(const
  hcPerspectiveProjection4D &)` (uncallable). No call site existed.
- `explicit` on both defaulted constructors — no call site converted implicitly (the full build compiles).
- `zoomSensitivity` is `static constexpr` (read only inside the class).
- `const` added: `hcCamera3D::dump()`. Parameter names only: `position`, `target`.
- The header no longer declares `origin4D` and `identityProjection4D`; negotiator.h does, and every user
  includes it.

## Behaviour changes (each one deliberate)

- CA3 (decided): the camera pans with the left or the right mouse button — in the star system, test3Dapp and
  visMagfield, which steer through `control()`. Nothing else uses the right button.
- CA1 (decided; no caller): the 4D `copy()` copies the whole camera.
- Copying a 3D camera no longer default-constructs a projection first — which printed the aspect-ratio
  warning on every copy while the ratio was 0.

## Deliberately left, with reason

- `update()` normalises `up` and `back` but not `right`: measured — after 20 000 mixed rotations `|right|` is
  1 ± 1e-4, float precision; documented.
- The 4D camera's constructor does not call `update()`, and its frame is not orthonormalised: the author's own
  open questions, kept as `\todo` with the commented-out attempts, as decided; `identityCamera4D` loads its
  identity itself.
- The public vectors and matrices stay public: 22 files read or set `pos`, `up`, `right`, `projection`.
- `control()` reads the globals `windowWidth`, `windowHeight`, `mouseSensitivity` (engine/negotiator.h) and
  GLFW's input: the engine's window state; documented, and reachable in tests through the input seam.
- The three warnings in `hcVec.h`/`hcMatrix.h` templates that pitch's float round trip instantiates: in those
  templates' conversions (units done at L2), not here.
- **clang-tidy 6**: `derived-method-shadowing` 3 (the cameras' `update()`/`dump()` over the base's, non-virtual
  by design: each camera builds its own matrices); `redundant-declaration` 1 and `non-const-global` 1
  (`origin3D`, declared again here for the default argument; negotiator's global); `avoid-magic-numbers` 1
  (the pan factor 1000, documented).
- **The audit's**: C01 on `yaw`/`pitch`/`roll` (they do change the camera — through the helper) and on the empty
  `hcCameraND::update`/4D `lookat` (placeholders): false positives; S09 ×3 (the public vectors and matrices,
  above); M08 (`control`'s `GLFWwindow *`, GLFW's own handle type); L06 ×5 (the TODOs inside the kept,
  commented-out 4D code, as decided).

## Verification

- full build: `make -j all test`, 0 errors; the pair at 0 warnings on `tu.py check --werror`;
  `tools/genmakedeps.py --check` up to date.
- tests: `make check` — 36 binaries, all passed; `test_hcCamera` 18/18.
- sanitizers: `make check-asan` — 36 binaries, clean; every pass also run with `hcCamera.cpp` itself built with
  `-fsanitize=address,undefined`: clean.
- bit-identical: a temporary hash over every numeric output — construction, `lookat` on 40 placement pairs
  with two up directions, 500 mixed rotations and moves, 64 steps of `control()` through the seam with keys,
  cursor, wheel and the left button, the 4D camera's updates and copies — matched after passes A, C, D and E
  (taken after the fixes); the file was never committed.
- doxygen: 0 for the pair (the two left are the Doxyfile's config notices).

## Commits

- plan `5cf0689` · tests `6c89354`
- fixes: CA1 `318a806` · CA3 `b3fa99e`
- passes: A `f83d4fe` (with CA2) · C `1ebc538` · D `9ff654c` · E `27faf93` · F `9f3cb59` · residue `80a0cd1`
