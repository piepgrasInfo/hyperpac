# Refactored: engine/hcStarSystem

## engine/hcStarSystem — before → after

| | before | after |
| --- | ---: | ---: |
| audit score | 44 | 11 |
| high / medium / low | 0 / 12 / 20 | 0 / 1 / 9 |
| public members documented | 11 / 42 | 34 / 34 |
| compiler warnings (target files) | 31 | 0 |
| compiler warnings (other headers) | 0 | 0 |
| clang-tidy diagnostics | 291 | 33 |
| doxygen warnings | 41 | 2 |
| tests referencing the unit | 1 | 1 |

before: 2026-10-02T12:33:16 @ 62811cc
after: 2026-10-02T13:33:50 @ 278e45a (dirty tree: 4 files)

### Audit findings by id

| id | before | after |
| --- | ---: | ---: |
| C01 | 1 | 1 |
| C02 | 1 | 1 |
| C05 | 2 | 1 |
| D01 | 3 | 0 |
| D02 | 1 | 0 |
| D04 | 1 | 0 |
| D05 | 2 | 2 |
| L01 | 1 | 1 |
| L04 | 1 | 0 |
| L05 | 1 | 0 |
| L06 | 1 | 0 |
| L09 | 1 | 0 |
| L10 | 0 | 1 |
| L13 | 1 | 0 |
| M02 | 1 | 0 |
| M04 | 1 | 0 |
| M08 | 1 | 1 |
| S01 | 3 | 0 |
| S02 | 2 | 0 |
| S06 | 2 | 1 |
| S07 | 2 | 0 |
| S08 | 2 | 0 |
| S09 | 2 | 2 |

### Compiler warnings in the target files: 15 fixed, 0 new, 0 unchanged

**fixed**
- `engine/hcStarSystem.cpp:80` declaration of ‘path’ shadows a member of ‘hcStarSystem’ [-Wshadow]
- `engine/hcStarSystem.cpp:44` base class ‘class hcScene3D’ should be explicitly initialized in the copy constructor [-Wextra]
- `engine/hcStarSystem.cpp:236` unused parameter ‘other’ [-Wunused-parameter]
- `engine/hcStarSystem.cpp:80` declaration of ‘camera’ shadows a member of ‘hcStarSystem’ [-Wshadow]
- `engine/hcStarSystem.cpp:103` conversion from ‘double’ to ‘float’ changes value from ‘5.0000000000000001e-3’ to ‘4.99999989e-3f’ [-Wfloat-conversion]
- `engine/hcStarSystem.cpp:128` unused parameter ‘element’ [-Wunused-parameter]
- `engine/hcStarSystem.cpp:168` unused parameter ‘programID’ [-Wunused-parameter]
- `engine/hcStarSystem.cpp:173` unused parameter ‘timediff’ [-Wunused-parameter]
- `engine/hcStarSystem.cpp:181` declaration of ‘speedConstant’ shadows a global declaration [-Wshadow]
- `engine/hcStarSystem.cpp:194` conversion from ‘int128’ {aka ‘__int128’} to ‘double’ may change value [-Wconversion]
- `engine/hcStarSystem.cpp:190` conversion from ‘double’ to ‘float’ may change value [-Wfloat-conversion]
- `engine/hcStarSystem.cpp:194` conversion from ‘double’ to ‘int128’ {aka ‘__int128’} may change value [-Wfloat-conversion]
- `engine/hcStarSystem.cpp:236` base class ‘class hcStarSystem’ should be explicitly initialized in the copy constructor [-Wextra]
- `engine/hcStarSystem.cpp:243` declaration of ‘path’ shadows a member of ‘hcSolarSystem’ [-Wshadow]
- `engine/hcStarSystem.cpp:397` conversion to ‘uint’ {aka ‘unsigned int’} from ‘int’ may change the sign of the result [-Wsign-conversion]

### clang-tidy by check

| check | before | after |
| --- | ---: | ---: |
| cppcoreguidelines-avoid-magic-numbers | 181 | 21 |
| misc-const-correctness | 56 | 5 |
| modernize-use-nullptr | 10 | 0 |
| modernize-use-auto | 10 | 0 |
| cppcoreguidelines-pro-type-member-init | 6 | 1 |
| cppcoreguidelines-narrowing-conversions | 6 | 0 |
| cppcoreguidelines-explicit-virtual-functions,modernize-use-override | 5 | 0 |
| misc-unused-parameters | 5 | 0 |
| bugprone-derived-method-shadowing-base-method | 4 | 0 |
| cppcoreguidelines-special-member-functions | 2 | 2 |
| google-build-using-namespace | 1 | 1 |
| google-explicit-constructor | 2 | 0 |
| modernize-use-equals-default | 1 | 0 |
| modernize-return-braced-init-list | 0 | 1 |
| bugprone-copy-constructor-init | 1 | 0 |
| modernize-avoid-c-arrays | 0 | 1 |
| readability-inconsistent-declaration-parameter-name | 1 | 0 |
| modernize-pass-by-value | 0 | 1 |

### doxygen by category

| category | before | after |
| --- | ---: | ---: |
| config | 2 | 2 |
| incomplete | 7 | 0 |
| undocumented | 32 | 0 |

## What changed, by pass

Two classes. **hcStarSystem** is a 3D scene of bodies on a common clock, with the animation's keys; **hcSolarSystem**
is the Sun and nine planets. InterplanetaryMagField derives from it: scene 2. 106 + 418 lines became 159 + 278.

- **Gate** (`8c2f788`): SS1, the planets' rotations from the IAU's elements; SS3, the exiting members deleted.
- **Tests** (`ca5d906`): six more beside the keys' four; the solar system's and SPICE's where the data is.
- **Fixes**, each with its test failing first:
  - SS1 (`1b8a9dc`): each planet's pole, W at J2000 and rate from pck00010. Before, they were 30° to 180° off
    SPICE's IAU frames; now within 0.001°, Jupiter 0.002, Mercury and Neptune 0.01;
  - SS3 (`16fa6cf`): the six members that exited or copied nothing, deleted.
- **A** (`48ea4a0`): default member initializers and constructors in place of `initNULL`/`clear`/`init` in both
  classes; the empty destructors gone.
- **B** (`8b2c72c`):
  - planets held by `unique_ptr` until taken; the pointers are the bodies themselves (SS2);
  - the path a string; explicit constructors.
- **C** (`ddafb6b`): the locals const.
- **D** (`22e378a`):
  - `PRINTERR`;
  - `control()`'s conversions explicit;
  - `minimumBodySize`;
  - no shadowing;
  - `sun_h` (dead) and commented code gone.
- **E** (`6883f6d`): the file, both classes, every member.
- **F** (`20e89a4`): the contract as `static_assert`s, a path that cannot be made, the pointers held; 11 tests.
- **After the snapshot** (`278e45a`): the bodies as one table with two loops, the moves deleted, a parameter name.

## API changes and the call sites updated

- **Gone:**
  - the default constructors, copies and assignments of both classes (deleted), with their moves;
  - `initNULL()`, `clear()` and `init()` of both;
  - `sun_h`.
  InterplanetaryMagField defines its own `initNULL`/`clear`/`init` and deletes its copies; nothing else used them.
- **Changed:**
  - the constructors take `const std::string&` and are explicit; InterplanetaryMagField passes a `const char*`,
    which converts;
  - `appendObject`'s parameter is named `object`.
- **New:** `minimumBodySize`.

## Behaviour changes (each one deliberate)

- **SS1:** the planets turn by the IAU's elements. Their maps turn to their IAU meridians, and Venus's and
  Uranus's frames are no longer upside down. The Earth no longer gains 270° a decade. Scene screenshots change.
- **On the rare failure path:**
  - a planet the scene does not take is deleted, not leaked;
  - the bodies after it are not made.
- **Messages:** errors go to stderr through `PRINTERR`.

## Deliberately left, with reason

- **S06:** `update`, `draw(float, GLuint)` and `control` are introduced here, not overridden: InterplanetaryMagField
  overrides them.
- **S09, public data:**
  - the date, the light, the path and the bodies' set are what InterplanetaryMagField reads and sets;
  - the planets' pointers likewise.
  The class docs say so.
- **C01, `removeElement` const:** it removes.
- **C02, `GLuint` by value:** an integer.
- **C05, `[[nodiscard]]` on `handle`:** the program's dispatch may drop it.
- **`drawScale`, a double beside the global float:** InterplanetaryMagField uses it. The same value, documented.
- **The Sun's W, 84.1° (hcConstants) beside the IAU's 84.176°:** the user named those constants with OR5.
- **The poles' slow precession and the small nutations:** left out, documented; at most 0.06° in this era.
- **clang-tidy, 33 left:** the bodies' data (21 magic numbers), the macros' `mess` (5), and style.

## Verification

- full build: `make -j16`, 0 errors. The pair has 0 warnings with the strict set (31 before), and doxygen reports 0
  (41 before).
- tests: `make check` — 62 of 62 binaries, 1227 tests; `test_hcStarSystem` 11.
- sanitizers: `make check-asan`, with `float-cast-overflow` — 62 of 62, 1231 tests, no report.
- frame time: level 8's end, next.

## Commits

- plan and gate `8c2f788` · tests `ca5d906` · SS1 `1b8a9dc` · SS3 `16fa6cf`
- passes: A `48ea4a0` · B `8b2c72c` · C `ddafb6b` · D `22e378a` · E `6883f6d` · F `20e89a4` · after-snapshot
  `278e45a`
