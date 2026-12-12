# Refactored: engine/application

## engine/application — before → after

| | before | after |
| --- | ---: | ---: |
| audit score | 126 | 29 |
| high / medium / low | 9 / 18 / 45 | 0 / 0 / 29 |
| public members documented | 26 / 103 | 103 / 103 |
| compiler warnings (target files) | 52 | 0 |
| compiler warnings (other headers) | 74 | 74 |
| clang-tidy diagnostics | 240 | 127 |
| doxygen warnings | 91 | 2 |
| tests referencing the unit | 3 | 3 |

before: 2026-10-02T18:02:56 @ a22ece2
after: 2026-10-02T19:59:41 @ f4ba679

### Audit findings by id

| id | before | after |
| --- | ---: | ---: |
| C02 | 5 | 5 |
| C05 | 2 | 2 |
| D01 | 10 | 0 |
| D02 | 4 | 4 |
| D03 | 0 | 1 |
| D04 | 1 | 0 |
| D05 | 3 | 1 |
| L01 | 1 | 1 |
| L03 | 1 | 0 |
| L04 | 1 | 1 |
| L05 | 6 | 2 |
| L06 | 3 | 3 |
| L09 | 1 | 1 |
| M01 | 5 | 0 |
| M02 | 2 | 0 |
| M03 | 3 | 0 |
| M04 | 1 | 0 |
| M08 | 4 | 4 |
| S01 | 8 | 0 |
| S06 | 4 | 0 |
| S08 | 3 | 0 |
| S09 | 5 | 5 |

### Compiler warnings in the target files: 26 fixed, 0 new, 0 unchanged

**fixed**
- `engine/application.h:45` unused parameter ‘timediff’ [-Wunused-parameter]
- `engine/application.h:195` declaration of ‘window’ shadows a member of ‘test3Dapp’ [-Wshadow]
- `engine/application.h:195` declaration of ‘programID’ shadows a member of ‘test3Dapp’ [-Wshadow]
- `engine/application.h:117` conversion from ‘double’ to ‘float’ changes value from ‘2.48e+0’ to ‘2.48000002e+0f’ [-Wfloat-conversion]
- `engine/application.h:254` declaration of ‘window’ shadows a member of ‘starSystemApp’ [-Wshadow]
- `engine/application.h:254` declaration of ‘programID’ shadows a member of ‘starSystemApp’ [-Wshadow]
- `engine/application.h:331` conversion from ‘double’ to ‘float’ changes value from ‘1.0000000000000001e-1’ to ‘1.00000001e-1f’ [-Wfloat-conversion]
- `engine/application.h:331` conversion from ‘double’ to ‘float’ may change value [-Wfloat-conversion]
- `engine/application.h:331` conversion from ‘double’ to ‘float’ changes value from ‘-1.0000000000000001e-1’ to ‘-1.00000001e-1f’ [-Wfloat-conversion]
- `engine/application.h:329` declaration of ‘window’ shadows a member of ‘Delaunay’ [-Wshadow]
- `engine/application.h:329` declaration of ‘programID’ shadows a member of ‘Delaunay’ [-Wshadow]
- `engine/application.cpp:31` declaration of ‘window’ shadows a member of ‘Application’ [-Wshadow]
- `engine/application.cpp:31` declaration of ‘programID’ shadows a member of ‘Application’ [-Wshadow]
- `engine/application.cpp:31` declaration of ‘title’ shadows a member of ‘Application’ [-Wshadow]
- `engine/application.cpp:39` use of old-style cast to ‘char*’ [-Wold-style-cast]
- `engine/application.cpp:584` unused parameter ‘timediff’ [-Wunused-parameter]
- `engine/application.cpp:584` unused parameter ‘dt’ [-Wunused-parameter]
- `engine/application.cpp:584` unused parameter ‘scrollX’ [-Wunused-parameter]
- `engine/application.cpp:584` unused parameter ‘scrollY’ [-Wunused-parameter]
- `engine/application.cpp:584` unused parameter ‘updateCamera’ [-Wunused-parameter]
- `engine/application.cpp:657` conversion from ‘double’ to ‘float’ changes value from ‘9.585430146177809e-10’ to ‘9.58543023e-10f’ [-Wfloat-conversion]
- `engine/application.cpp:323` declaration of ‘cube’ shadows a member of ‘test3Dapp’ [-Wshadow]
- `engine/application.cpp:336` declaration of ‘speedConstant’ shadows a global declaration [-Wshadow]
- `engine/application.cpp:343` conversion from ‘int128’ {aka ‘__int128’} to ‘double’ may change value [-Wconversion]
- `engine/application.cpp:672` conversion from ‘double’ to ‘float’ may change value [-Wfloat-conversion]
- `engine/application.cpp:657` declaration of ‘drawScale’ shadows a global declaration [-Wshadow]

### clang-tidy by check

| check | before | after |
| --- | ---: | ---: |
| cppcoreguidelines-avoid-magic-numbers | 132 | 112 |
| cppcoreguidelines-owning-memory | 35 | 0 |
| misc-const-correctness | 13 | 0 |
| cppcoreguidelines-explicit-virtual-functions,modernize-use-override | 12 | 0 |
| modernize-use-auto | 10 | 0 |
| cppcoreguidelines-special-member-functions | 5 | 5 |
| cppcoreguidelines-narrowing-conversions | 9 | 0 |
| modernize-use-equals-delete | 4 | 4 |
| bugprone-integer-division | 2 | 2 |
| cert-err33-c | 2 | 2 |
| misc-unused-parameters | 3 | 0 |
| cppcoreguidelines-pro-type-member-init | 3 | 0 |
| cppcoreguidelines-prefer-member-initializer | 3 | 0 |
| google-build-using-namespace | 1 | 1 |
| cppcoreguidelines-no-malloc | 2 | 0 |
| cppcoreguidelines-avoid-non-const-global-variables | 1 | 0 |
| modernize-use-nullptr | 1 | 0 |
| modernize-pass-by-value | 0 | 1 |
| modernize-deprecated-headers | 1 | 0 |
| cppcoreguidelines-pro-type-cstyle-cast | 1 | 0 |

### doxygen by category

| category | before | after |
| --- | ---: | ---: |
| config | 2 | 2 |
| incomplete | 3 | 0 |
| undocumented | 86 | 0 |

## What changed, by pass

**Application** and its live singletons: **test2Dapp** (scene 0), **test3Dapp** (scene 1), **starSystemApp** (scene
2), **Delaunay**; laplaceSolverApp and bulletWorld parked, commented out. 429 + 1,012 lines became 493 + 680, the
three PFSS applications gone and the header documented.

- **Gate** (`f31981b`):
  - the debug prints stay;
  - the three PFSS applications and `outerCam` go;
  - laplaceSolverApp and bulletWorld stay parked;
  - the title a string, the objects owned.
- **Tests** (`751f7d0`): 5 more beside the two key tests:
  - the titles;
  - test3Dapp's 30 objects and its cubes turning in each basic plane;
  - test2Dapp's scene made anew each frame.
  The scenes draw with a minimal linked program: program 0 has no uniforms, and the scenes check GL's errors. AP2's
  leak was suppressed until pass B, as tests/sanitizer.supp's rule has it.
- **Fixes**, each with its test failing first: AP3 (`c855a83`), Delaunay's point count before its first frame.
- **A** (`c0cf809`): default member initializers, the base's initializer list, `override`, the copies `= delete`.
- **B** (`111c60e`):
  - the title a `std::string` (AP1);
  - test3Dapp owns its objects through `place()`, the fragment pointers observing (AP2); the suppression left;
  - Delaunay's arrays vectors and its six seeds written once. Its scene object has a cloud of its own instead of
    taking over the member `gridVis` (AP4);
  - `fragmentForAnObject()` says what `*(new …)` meant.
- **C** (`fbbd31f`): const locals.
- **D** (`4a129ac`):
  - the PFSS applications, `outerCam` and the unused extern gone;
  - the warnings: shadowing, unused parameters, the projections' conversions (values unchanged), int128;
  - the commented-out debug traces gone.
- **E** (`1654be5`): the file, the base, every live application and member.
- **F** (`f4ba679`): the contract as `static_assert`s; the 3D test owning every object in its scene's order.

## API changes and the call sites updated

- **Gone:**
  - `outerCam` (read by nothing);
  - the three commented-out PFSS applications;
  - the constructors' and `exemplar()`s' shadowing parameter names.
- **Changed:**
  - `title` is a `std::string`, the constructor takes `const std::string&`. drawfunc's F1 menu reads it into an
    hcMenuLabel, which takes a string;
  - test3Dapp's fragment pointers observe fragments their objects own, and `cube` is a `unique_ptr`;
  - the copies are `= delete`.
- **New:**
  - test3Dapp's `objects`;
  - Delaunay's `gridObject`;
  - the protected `Application::fragmentForAnObject()`.

## Behaviour changes (each one deliberate)

- **AP2, AP4:** test3Dapp's objects and Delaunay's scene object are freed with their singletons at the end, where they
  were lost; their GL buffers go with them, the context still current.
- **AP3:** Delaunay's Page Up or Down before its first frame steps from 1300, not 0.
- **Not a change:** the pictures. The projections' constants are the same floats; the objects are made in the same
  order and placed in the same slots.

## Deliberately left, with reason

- **The debug prints**, as decided: "Tesseract created", "3D projected Tesseract created", "Retriangulation
  successfull".
- **The parked laplaceSolverApp and bulletWorld**, as decided. They still name `outerCam` and older APIs, as parked
  code names what has moved on.
- **Delaunay cannot start:** `SphericalDelaunyTriangulation::createTriangulation_proj()` falls off its end without
  returning its bool, and GCC traps there. It belongs to the Delaunay unit (BUGS.md); its start's test is skipped
  saying so.
- **S09, the public scene parts:** each application's scene is its own and nothing outside reads it but the tests;
  documented.
- **M08, C02:** the window pointer is GLFW's; `GLuint` is an integer.
- **L09, test3Dapp::init, 148 lines:** a scene's list of objects, each a few lines.
- **clang-tidy, 127 left:**
  - the scenes' coordinates and sizes (112);
  - the deleted copies in the private sections (4 + 5);
  - `fflush`'s result (2) beside the kept prints;
  - deliberate integer halves (2);
  - `using namespace std` in the source (1);
  - the title by value (1).

## Verification

- full build: `make -j16`, 0 errors. The pair has 0 warnings with the strict set (52 before; the 74 in the src headers
  it includes are theirs), and doxygen reports 0 (91 before) but the two config notices.
- tests: `make check` — 64 of 64 binaries, 1303 tests; `test_application` 7, test_applicationManager 9, test_drawfunc
  10 after every pass.
- sanitizers: `make check-asan` — 64 of 64, 1307 tests, no report; AP2's suppression gone.
- frame time and the pictures: at level 9's end, next.

## Commits

- plan and gate `f31981b` · tests `751f7d0` · AP3 `c855a83`
- passes: A `c0cf809` · B `111c60e` · C `fbbd31f` · D `4a129ac` · E `1654be5` · F `f4ba679`
