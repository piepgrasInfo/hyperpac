# Refactored: engine/hcDFragment4D

## engine/hcDFragment4D — before → after

| | before | after |
| --- | ---: | ---: |
| audit score | 35 | 2 |
| high / medium / low | 1 / 10 / 10 | 0 / 1 / 0 |
| public members documented | 4 / 14 | 3 / 3 |
| compiler warnings (target files) | 6 | 0 |
| compiler warnings (other headers) | 0 | 0 |
| clang-tidy diagnostics | 82 | 10 |
| doxygen warnings | 16 | 2 |
| tests referencing the unit | 0 | 1 |

before: 2026-09-29T12:21:24 @ 72108c6
after: 2026-09-29T13:26:43 @ 3492da5 (dirty tree: 2 files)

### Audit findings by id

| id | before | after |
| --- | ---: | ---: |
| D01 | 3 | 0 |
| D04 | 1 | 0 |
| L01 | 1 | 0 |
| L04 | 1 | 0 |
| L05 | 1 | 0 |
| L06 | 2 | 0 |
| L13 | 1 | 0 |
| M02 | 1 | 1 |
| S01 | 4 | 0 |
| S02 | 2 | 0 |
| S07 | 1 | 0 |
| S08 | 1 | 0 |
| S09 | 2 | 0 |
| T01 | 1 | 0 |

### Compiler warnings in the target files: 4 fixed, 0 new, 0 unchanged

**fixed**
- `engine/hcDFragment4D.cpp:41` declaration of ‘numIndices’ shadows a member of ‘hcDFragment4D’ [-Wshadow]
- `engine/hcDFragment4D.cpp:41` declaration of ‘numVertices’ shadows a member of ‘hcDFragment4D’ [-Wshadow]
- `engine/hcDFragment4D.cpp:87` declaration of ‘sideLength’ shadows a member of ‘CubeSimple4D’ [-Wshadow]
- `engine/hcDFragment4D.cpp:99` conversion from ‘double’ to ‘float’ may change value [-Wfloat-conversion]

### clang-tidy by check

| check | before | after |
| --- | ---: | ---: |
| cppcoreguidelines-avoid-magic-numbers | 59 | 5 |
| bugprone-derived-method-shadowing-base-method | 3 | 2 |
| cppcoreguidelines-init-variables | 5 | 0 |
| modernize-use-equals-default | 3 | 0 |
| cppcoreguidelines-owning-memory | 1 | 2 |
| cppcoreguidelines-special-member-functions | 2 | 0 |
| cppcoreguidelines-explicit-virtual-functions,modernize-use-override | 2 | 0 |
| google-explicit-constructor | 2 | 0 |
| cppcoreguidelines-prefer-member-initializer | 1 | 0 |
| google-build-using-namespace | 1 | 0 |
| modernize-avoid-c-arrays | 0 | 1 |
| cppcoreguidelines-narrowing-conversions | 1 | 0 |
| cppcoreguidelines-pro-type-member-init | 1 | 0 |
| cppcoreguidelines-slicing | 1 | 0 |

### doxygen by category

| category | before | after |
| --- | ---: | ---: |
| config | 2 | 2 |
| incomplete | 3 | 0 |
| other | 1 | 0 |
| undocumented | 10 | 0 |

## What changed, by pass

Two classes: `hcDFragment4D`, a fragment of 4D vertices which hcDProjected4DObject projects into a 3D one on the
CPU, and `CubeSimple4D`, the tesseract of scene 1.

- **tests** — 4 characterization tests in the headless GL context: the tesseract's 16 vertices (the unit
  hypercube) and 144 indices, its colours and draw options, not uploaded; its side scaling the transformation;
  copies; `dump()`. F4D1, F4D2 skipped. Under ASan, LeakSanitizer reported F4D2 at exit (`5786ba1`).
- **fixes**, as decided, each test shown failing first: F4D2 (`204a81a`) — the vertex array freed once copied
  (LeakSanitizer around one tesseract); F4D1 (`fd78299`) — one transformation, the base's; scene 1's turning kept
  in a double matrix of test3Dapp's own (8 checks failed before).
- **A structure** — rule of zero for both; `hcDFragment4D`'s default empty; `CubeSimple4D`'s `init` a private
  `makeMesh()`, its constructor `explicit`, `sideLength` private; `CubeSimple4D::dump()`, declared and never
  defined, defined (`7fd5b0c`).
- **B memory** — the cube's `hcDFragment4D::init(16, 144)` before `createFragmentByArrayTF` gone (`3819d28`).
- **C const** — nothing left to do: 0 warnings since A and F4D1, no const findings.
- **D cleanup** — the commented-out `Cube4D::set`, 400 lines, deleted as decided; the debug output on every
  tesseract, `<iostream>`, `using namespace std`, the unreachable `exit(1)`; the colours a table. 541 → 79 lines
  (`1d68bd2`).
- **E docs** — `\file`, both classes, every member (`ec4d5e3`). doxygen 16 → 0.
- **F tests** — moves, the empty default, the cube's `dump()`; static_asserts: explicit, copies, nothrow moves, one
  transformation (`3492da5`). 7 tests, 8 under ASan (the leak check).

## API changes and the call sites updated

- `hcDFragment4D::TFfrag` is the base's `MatrixNxN<5, float>`, no longer a `Matrix5x5` of its own:
  `engine/application.h` (a `Matrix5x5 tesseractTF` member of test3Dapp) and `engine/application.cpp` (set from the
  fragment at init; turned and set into the fragment each frame, instead of turning the fragment's through a cast).
  `hcDProjected4DObject`'s projection compiles unchanged.
- `hcDFragment4D(n, m)`, `hcDFragment4D::init(n, m)`, `CubeSimple4D::init(length)` removed — no caller outside;
  `CubeSimple4D`'s constructor `explicit`, `sideLength` private — no reader outside.

## Behaviour changes (each one deliberate)

- F4D1, F4D2, as decided.
- A default `hcDFragment4D` is empty instead of one zero vertex (hcDProjected4DObject's default constructor, the
  only place one would stay unset, exits).
- stdout no longer gets "TFfrag not loaded", "create_new" and "create fragment" with every tesseract.

## Deliberately left, with reason

- **The cube's raw arrays** — the storage decision (hcDFragmentND).
- **`TFfrag.scale(sideLength)`** scales the homogeneous entry too, and the projection divides by component 3
  afterwards (hcDFragment3D); for the side-1 tesseract it makes no difference — for hcDFragment3D's unit.
- **clang-tidy 10** — `avoid-magic-numbers` 5 (a template argument, the draw colour), `owning-memory` 2 (the
  arrays, decided), `avoid-c-arrays` 1 (the colour table), `derived-method-shadowing-base-method` 2 (the `dump()`s,
  non-virtual as the base's: called on their own types; making them virtual would change what a call through the
  base prints).

## Verification

- full build: `make -j16 all test`, 0 errors; the pair at 0 warnings with the project's flags and the strict set.
- tests: `make check` — 47 of 47 binaries passed; `test_hcDFragment4D` 7/7.
- sanitizers: `make check-asan` — 47 of 47 passed, no AddressSanitizer, LeakSanitizer or UBSan report;
  `test_hcDFragment4D` 8/8 there, its leak check among them.
- F4D1's rotation: scene 1's turning simulated over 10 000 frames at 60 fps — the projected corners of the old path
  (double matrix, turned in place) and the new (double state, set into the float matrix) differ by one float step,
  6e-8, at most; turning in float would have drifted to 2e-6 and on.
- frame time, A/B against `72108c6` (the state before the unit), alternating, medians of 60 s after a cool-down, on
  a machine the user works on:
  - scene 1, the tesseract, whose per-frame path changed: 979, 1010, 972, 989 fps before; 982, 949, 1003, 949
    after — overlapping, the after mean 1.7 % lower. The changed work itself, timed alone: 2.3–2.5 µs a frame
    before, 2.4 µs after — it cannot make the 18 µs between the means: noise;
  - scene 2: 144 before, 146 after.
- doxygen: 0 (the two left are the Doxyfile's config notices).

## Commits

- tests `5786ba1` · fixes F4D2 `204a81a` · F4D1 `fd78299`
- passes: A `7fd5b0c` · B `3819d28` · C — (nothing left) · D `1d68bd2` · E `ec4d5e3` · F `3492da5`
