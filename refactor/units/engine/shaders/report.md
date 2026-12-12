# Refactored: engine/shaders

## engine/shaders — before → after

| | before | after |
| --- | ---: | ---: |
| audit score | 10 | 1 |
| high / medium / low | 1 / 1 / 3 | 0 / 0 / 1 |
| public members documented | 0 / 0 | 0 / 0 |
| compiler warnings (target files) | 3 | 0 |
| compiler warnings (other headers) | 0 | 0 |
| clang-tidy diagnostics | 14 | 3 |
| doxygen warnings | 2 | 2 |
| tests referencing the unit | 0 | 1 |

before: 2026-09-28T11:50:38 @ d46caea
after: 2026-09-28T12:16:15 @ 81eaead (dirty tree: 1 files)

### Audit findings by id

| id | before | after |
| --- | ---: | ---: |
| D04 | 1 | 0 |
| L01 | 1 | 0 |
| L03 | 1 | 0 |
| L04 | 1 | 1 |
| M04 | 1 | 0 |
| T01 | 1 | 0 |

### Compiler warnings in the target files: 1 fixed, 0 new, 0 unchanged

**fixed**
- `engine/shaders.cpp:93` conversion to ‘std::vector<char>::size_type’ {aka ‘long unsigned int’} from ‘int’ may change the sign of the result [-Wsign-conversion]

### clang-tidy by check

| check | before | after |
| --- | ---: | ---: |
| misc-const-correctness | 3 | 3 |
| modernize-use-nullptr | 5 | 0 |
| readability-redundant-string-init | 2 | 0 |
| modernize-deprecated-headers | 2 | 0 |
| cppcoreguidelines-init-variables | 1 | 0 |
| google-build-using-namespace | 1 | 0 |

### doxygen by category

| category | before | after |
| --- | ---: | ---: |
| config | 2 | 2 |

## What changed, by pass

One free function, `LoadShaders`: read two GLSL files, compile, link, return the program.

- **tests** — 7 tests in a GL context without a display (`tests/support/headlessGL.h`): a valid pair links,
  the project's five shader pairs link, a missing vertex file gives 0; SH1–SH3 skipped (`0c5c7ab`).
- **fixes** — SH3 (`94d8daa`), SH2 (`a6897ae`), SH1 (`670a10a`), each with a test that fails without it.
- **A, B** — nothing: one free function, its buffers vectors already.
- **C const** — the info logs' sizes made `size_t` explicitly, `nullptr` (`38a286f`). 3 warnings → 0.
- **D cleanup** — the two copies of the read loop and of the compile-and-check block are file-local
  `readSource()` and `compile()`, one `infoLog()` for shaders and programs; errors and GL's logs through
  `PRINTERR` instead of a mix of `printf` and `cout`, progress still on stdout; C headers and
  `using namespace std` out; Makefile dependencies regenerated (`1c4faf9`).
- **E docs** — `\file`, the contract; guard `HCSHADERS_H` (`265185a`).
- **F tests** — the linked shaders are flagged for deletion, kept only by the program (`81eaead`). 8 tests.

## API changes and the call sites updated

- None: the signature is unchanged; `drawfunc.cpp:71-75` and `main.cpp:628` compile as they were.

## Behaviour changes (each one deliberate)

- SH1–SH3 (decided): every failure returns 0 — a shader that does not compile, a program that does not link,
  a missing fragment file — reports its reason and leaves nothing behind. Before, only a missing vertex file
  returned 0, and it leaked two shader objects. The project's shaders all link (tested), so the running
  program draws as before.
- Errors go to stderr through `PRINTERR` ("'…' could not be opened", GL's log with the file); the progress
  lines ("Compiling shader: …", "Linking program (ProgramID: n)") stay on stdout.

## Deliberately left, with reason

- The callers do not check for 0: `drawfunc` uses the IDs as they come — a failing program now shows as no
  program (glUseProgram(0)) instead of a broken one; checking is the callers' units'.
- The progress lines on stdout: the engine's startup log.
- **clang-tidy 3**: `misc-const-correctness`, inside `PRINTERR` (as in every unit). **The audit's 1**: L04 —
  the progress lines on stdout, above.

## Verification

- full build: `make -j all test`, 0 errors; the pair at 0 warnings on `tu.py check --werror`;
  `tools/genmakedeps.py --check` up to date.
- tests: `make check` — 38 binaries, all passed; `test_shaders` 8/8 (in a headless EGL context).
- sanitizers: `make check-asan` — 38 binaries, clean. (A first run crashed `test_hcStarSystem_asan` inside
  ASan's registration of globals, before `main`: an object left half-written by a build of mine that was
  interrupted; rebuilt from scratch, clean.) `shaders.cpp` itself built with `-fsanitize=address,undefined`:
  clean.
- doxygen: 0 for the pair (the two left are the Doxyfile's config notices).

## Commits

- plan `ccab22e` · tests `0c5c7ab`
- fixes: SH3 `94d8daa` · SH2 `a6897ae` · SH1 `670a10a`
- passes: C `38a286f` · D `1c4faf9` · E `265185a` · F `81eaead` (A and B: nothing to do)
