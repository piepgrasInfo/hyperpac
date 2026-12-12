# Tests

GoogleTest, one binary per `tests/test_<unit>.cpp`, linked against every project
object except `main.o` (`gtest_main` supplies `main`). Adding a test file is all it
takes; the Makefile picks it up by name.

```sh
make check                       # build the project objects if needed, build and run every test
make check SANITIZE=1            # the same with AddressSanitizer + UBSan (binaries bin/test_*_asan)
make check-asan                  # short for the line above
make SANITIZE=1                  # bin/hyperpac_asan: the program itself with the checks
make test                        # only build the test binaries
bin/test_hcMatrix                # one binary
bin/test_hcMatrix --gtest_filter='hcMatrix.Entries*'
bin/test_laplaceSolver --gtest_list_tests
```

`SANITIZE=1` compiles the checks into the tests *and* into the code they test: the
project's own objects (`engine/`, `src/`, `main.cpp`) are built a second time into
`bin/asan/`, and the `_asan` binaries link those. Unchecked, and shared with the plain
build in `bin/`: the bundled C libraries (SOIL, triangle) and what `nvcc` compiles when
`CUDA=1` — `hcVec`, `hcMatrix`, `hcQuaternion`, `hcLine`, `grids`, `ellipticalGrid`,
`testEnv` and the `.cu` files; their header code is checked wherever it is included.
LeakSanitizer runs with it; known leaks in project code are listed in `sanitizer.supp`,
each with the refactoring finding that removes it. A test that runs into a known, open
finding which AddressSanitizer stops at skips itself under ASan with the finding's id
(`#ifdef __SANITIZE_ADDRESS__`), as the padding test of `textureContainer` does (TC2).

The binaries run with `bin/` as working directory, like the program: a file-scope
`Fonthandler` in `src/interpMagField.cpp` loads `../data/Roboto-Regular.ttf` at
start-up, and `dirData` is `../data/`. No engine is made: the window's state
(`windowState()`, `engine/hcWindowState.h`) holds the program's defaults until one is,
and every global and static member is defined in its own unit - `main.cpp` defines
nothing the tests need.

## Conventions

- **Characterization first.** A test pins what the code does today, written before
  the code is refactored (`refactor/units/<unit>/plan.md`, item 1 of every plan).
  When today's behaviour is a bug, the test that describes the *correct* behaviour is
  written anyway and marked `GTEST_SKIP() << "<file:line> <what is wrong>"`; it goes
  live when the fix lands, and the skip count in the summary is the list of known
  bugs.
- One suite per class (`TEST(hcDate, …)`), a fixture (`TEST_F`) where a temp
  directory or the like is needed. Test names say what is asserted, not what is
  called.
- No stdin, no network, no absolute paths, no dependence on the working directory.
  Files go to `std::filesystem::temp_directory_path()` under a per-process name and
  are removed in `TearDown`.
- Values in assertions are computed independently (by hand, from the formula, from
  a known case such as the Julian Day of J2000), not copied from the program's output.
- Floating point: `EXPECT_NEAR`/`EXPECT_DOUBLE_EQ` with a tolerance you can justify.
- A test may not take longer than a second without a comment saying why.

## What exists

One binary per `tests/test_<unit>.cpp`, 94 of them; a selection. The suites of hcCore's units (`hcConstants`,
`hcTime`, `hcTools`, `hcSink`, `hcSet`, `hcSortedList`, `hcGraph`, `hcCSP` and its search, and `hcFloat`'s default) are
in `extern/hcCore/tests` and run in hcCore.

| binary | covers | notes |
| --- | --- | --- |
| `test_input` | `engine/input` | events from GLFW's callbacks (faked), key bindings: press/release, modifiers, first match |
| `test_applicationManager` | `engine/applicationManager` | shown applications, their stacking, which one an event reaches |
| `test_drawfunc` | `engine/drawfunc` | the loop's keys, the application menu's keys, the menu's table |
| `test_hcMenu` | `engine/hcMenu` (`hcMenu2D`) | clicks on a menu, a hidden menu — in a headless GL context |
| `test_hcStarSystem` | `engine/hcStarSystem`, `src/interpMagField` | the star system's keys and the interplanetary field's; the latter ~20 s, and only with `../data` |
| `test_application` | `engine/application` | which application binds which keys — in a headless GL context |

Skipped tests (`[  SKIPPED ]` in the summary) are the known bugs: each carries the
`file:line` and the expected behaviour, and turns green when the fix lands.

Code that makes GL objects runs in an OpenGL context without a display:
`tests/support/headlessGL.h` makes one on GLFW's null platform with an EGL context
(Mesa renders offscreen) and skips the tests where there is none. Input is faked by
defining the GLFW input calls in the test binary (`glfwGetKey`, `glfwGetMouseButton`,
the callback setters): the binary's definitions take the place of the library's.
Five binaries call the CUDA runtime and are built only with CUDA (`cuda_interface`, `grids`, `laplaceSolver`,
`testEnv`, `pfssSolution`); their device tests skip where there is no device. `refactor/HANDOFF.md` lists what can
and cannot be tested per unit.
