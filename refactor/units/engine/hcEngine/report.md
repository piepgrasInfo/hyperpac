# Refactored: engine/hcEngine

## engine/hcEngine — before → after

| | before | after |
| --- | ---: | ---: |
| audit score | 33 | 3 |
| high / medium / low | 1 / 7 / 14 | 0 / 0 / 3 |
| public members documented | 0 / 15 | 9 / 9 |
| compiler warnings (target files) | 13 | 0 |
| compiler warnings (other headers) | 0 | 0 |
| clang-tidy diagnostics | 29 | 17 |
| doxygen warnings | 16 | 2 |
| tests referencing the unit | 0 | 1 |

before: 2026-10-02T17:04:57 @ 90f5972
after: 2026-10-02T17:54:00 @ 2af9d20 (dirty tree: 3 files)

### Audit findings by id

| id | before | after |
| --- | ---: | ---: |
| C01 | 1 | 0 |
| C05 | 1 | 0 |
| D01 | 2 | 0 |
| D02 | 0 | 1 |
| D04 | 1 | 0 |
| L02 | 1 | 0 |
| L03 | 1 | 0 |
| L04 | 1 | 0 |
| L06 | 1 | 0 |
| L09 | 1 | 0 |
| L13 | 1 | 0 |
| M03 | 1 | 0 |
| M04 | 1 | 0 |
| M05 | 1 | 0 |
| M06 | 1 | 0 |
| M07 | 1 | 0 |
| M09 | 0 | 1 |
| S01 | 2 | 0 |
| S07 | 1 | 0 |
| S08 | 1 | 0 |
| S09 | 1 | 1 |
| T01 | 1 | 0 |

### Compiler warnings in the target files: 9 fixed, 0 new, 0 unchanged

**fixed**
- `engine/hcEngine.cpp:13` unused parameter ‘other’ [-Wunused-parameter]
- `engine/hcEngine.cpp:52` declaration of ‘path’ shadows a member of ‘hcEngine’ [-Wshadow]
- `engine/hcEngine.cpp:52` declaration of ‘windowHeight’ shadows a member of ‘hcEngine’ [-Wshadow]
- `engine/hcEngine.cpp:52` declaration of ‘windowWidth’ shadows a member of ‘hcEngine’ [-Wshadow]
- `engine/hcEngine.cpp:23` conversion to ‘int’ from ‘uint’ {aka ‘unsigned int’} may change the sign of the result [-Wsign-conversion]
- `engine/hcEngine.cpp:64` format not a string literal and no format arguments [-Wformat-security]
- `engine/hcEngine.cpp:117` use of old-style cast to ‘double’ [-Wold-style-cast]
- `engine/hcEngine.cpp:117` conversion from ‘double’ to ‘float’ may change value [-Wfloat-conversion]
- `engine/hcEngine.cpp:100` unused variable ‘vidMode’ [-Wunused-variable]

### clang-tidy by check

| check | before | after |
| --- | ---: | ---: |
| cppcoreguidelines-avoid-magic-numbers | 7 | 6 |
| misc-const-correctness | 0 | 10 |
| modernize-use-nullptr | 6 | 0 |
| cppcoreguidelines-pro-type-member-init | 3 | 0 |
| cppcoreguidelines-narrowing-conversions | 3 | 0 |
| readability-make-member-function-const | 2 | 0 |
| cppcoreguidelines-special-member-functions | 1 | 1 |
| clang-analyzer-deadcode.DeadStores | 1 | 0 |
| modernize-avoid-c-arrays | 1 | 0 |
| misc-unused-parameters | 1 | 0 |
| cert-err33-c | 1 | 0 |
| modernize-use-equals-default | 1 | 0 |
| cppcoreguidelines-init-variables | 1 | 0 |
| cppcoreguidelines-pro-bounds-array-to-pointer-decay | 1 | 0 |

### doxygen by category

| category | before | after |
| --- | ---: | ---: |
| config | 2 | 2 |
| undocumented | 14 | 0 |

## What changed, by pass

One class: **hcEngine**, the program's engine. main.cpp's global `hyperpac` starts GLFW, the window, its GL
context and GLEW before main() runs. 34 + 203 lines became 71 + 130.

- **Gate** (`8f0ead3`):
  - HE1 and HE2 fixed;
  - HE3: a failed start ends main() with its reason;
  - `shutOff()` and the commented-out monitor listing go;
  - the copies and the default constructor deleted.
- **Tests** (`30fc975`): tests/test_hcEngine.cpp, the first tests of the unit. An engine opens a real window on
  GLFW's null platform with EGL:
  - GLFW is started first, so the engine's glfwInit() keeps the hints;
  - two seams in the binary: `glewInit()` accepts the missing GLX display, as the program's headless shim does, and
    `glGetError()` can fake an error;
  - GLFW is terminated at exit after Mesa's own handler, or LeakSanitizer finds the unloaded driver's allocations.
- **Fixes**, each with its test failing first:
  - HE1 (`e2c8539`): the path copied as it is, never a format;
  - HE2 (`176485c`): the window checked before it is asked its size;
  - HE3 (`136231f`): the closing GL error a failed start rather than `exit(1)`; `ignited()`; main() returns 1 with
    the reason.
- **A** (`264c352`): the deleted members; default member initializers; the start in the initializer list; no
  shadowing parameters.
- **B** (`7b9193a`): the path a `std::string`; `nullptr`.
- **C** (`b51e07a`): `[[nodiscard]] ignited()`, `dump() const`.
- **D** (`63e85bb`):
  - PRINTERR and PRINTMSG;
  - `shutOff()`, the monitor listing and the unused monitor queries gone;
  - the window's repositioning explained;
  - the casts; the include guard; the includes and the Makefile's dependencies.
- **E** (`b70c302`): the file, the class, every member.
- **F** (`868ae75`): the contract as `static_assert`s, the dump of an engine that did not start, a path longer than
  1000.
- **After the snapshot** (`2af9d20`): `[[nodiscard]] ignite()`.

## API changes and the call sites updated

- **Gone:**
  - the default constructor, the copy and the assignment (deleted), with the moves;
  - `initNULL()`, `clear()` and `shutOff()`.
  Nothing used them.
- **Changed:** `path` is a `std::string`; the constructor and `ignite()` take `const std::string&`. main.cpp's `"../"`
  and its streams of `hyperpac.path` are unchanged.
- **New:** `ignited()`. main.cpp checks it first and returns 1 when the engine did not start.

## Behaviour changes (each one deliberate)

- **HE1:** a path with `%` is kept as it is, and one longer than 1000 characters whole.
- **HE2:** a window that cannot be made is reported, GLFW terminated, no window: no null dereference.
- **HE3:** the program started without a window prints why and exits 1 instead of drawing into a null window. A GL
  error at the end of the start is reported and fails it, without `exit(1)`.
- **Messages:** the errors go to stderr through PRINTERR. The start's two lines are one PRINTMSG, the same at the
  project's verbosity.

## Deliberately left, with reason

- **S09, public data:** the path, the window and its size are what main() and negotiator read. The class doc says
  so.
- **The window is not destroyed:** it lives until the process ends. A destructor would run among the static
  destructors and could take the context from others still holding GL objects.
- **The window moved to (1080, 1000)** when the window manager makes it of another size: the author's monitors,
  harmless elsewhere, documented.
- **M09:** the GL version's `reinterpret_cast` is a string, not binary I/O.
- **clang-tidy, 17 left:**
  - PRINTERR/PRINTMSG's `mess` (10): the macro's in hcTools.h, a next candidate;
  - the clear colour, line width and window place (6);
  - the five special members without a destructor (1): rule of zero for the rest.

## Verification

- full build: `make -j16`, 0 errors. The pair has 0 warnings with the strict set (13 before), and doxygen reports 0
  (16 before) but the two config notices.
- tests: `make check` — 64 of 64 binaries, 1298 tests; `test_hcEngine` 9, each alone and together under ASan with
  leak detection.
- sanitizers: `make check-asan` — 64 of 64, 1302 tests, no report.
- the program without a display: "the engine did not start", exit status 1.
- frame time: at level 9's end, as decided.

## Commits

- plan and gate `8f0ead3` · tests `30fc975` · HE1 `e2c8539` · HE2 `176485c` · HE3 `136231f`
- passes: A `264c352` · B `7b9193a` · C `b51e07a` · D `63e85bb` · E `b70c302` · F `868ae75` · after-snapshot `2af9d20`
