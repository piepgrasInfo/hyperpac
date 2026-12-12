# Refactored: engine/drawfunc

## engine/drawfunc — before → after

| | before | after |
| --- | ---: | ---: |
| audit score | 16 | 3 |
| high / medium / low | 1 / 2 / 7 | 0 / 1 / 1 |
| public members documented | 0 / 0 | 10 / 10 |
| compiler warnings (target files) | 5 | 0 |
| compiler warnings (other headers) | 165 | 165 |
| clang-tidy diagnostics | 42 | 20 |
| doxygen warnings | 2 | 2 |
| tests referencing the unit | 0 | 1 |

before: 2026-09-27T14:23:14 @ d8bc6ec
after: 2026-09-27T14:32:54 @ 683ce89 (dirty tree: 4 files)

### Audit findings by id

| id | before | after |
| --- | ---: | ---: |
| D04 | 1 | 0 |
| L03 | 1 | 0 |
| L04 | 1 | 0 |
| L06 | 3 | 0 |
| M02 | 1 | 1 |
| M04 | 1 | 0 |
| M07 | 1 | 0 |
| M08 | 0 | 1 |
| T01 | 1 | 0 |

### Compiler warnings in the target files: 3 fixed, 0 new, 0 unchanged

**fixed**
- `engine/drawfunc.cpp:187` conversion from ‘double’ to ‘float’ may change value [-Wfloat-conversion]
- `engine/drawfunc.cpp:241` unused variable ‘key_pressed_c’ [-Wunused-variable]
- `engine/drawfunc.cpp:243` unused variable ‘key_pressed_v’ [-Wunused-variable]

### clang-tidy by check

| check | before | after |
| --- | ---: | ---: |
| cppcoreguidelines-avoid-magic-numbers | 14 | 8 |
| misc-const-correctness | 9 | 6 |
| cppcoreguidelines-avoid-non-const-global-variables | 9 | 5 |
| cppcoreguidelines-narrowing-conversions | 3 | 0 |
| cppcoreguidelines-owning-memory | 1 | 1 |
| modernize-use-nullptr | 1 | 0 |
| modernize-deprecated-headers | 1 | 0 |
| cert-err33-c | 1 | 0 |
| modernize-use-auto | 1 | 0 |
| cppcoreguidelines-pro-bounds-array-to-pointer-decay | 1 | 0 |
| modernize-avoid-c-arrays | 1 | 0 |

### doxygen by category

| category | before | after |
| --- | ---: | ---: |
| config | 2 | 2 |

## What changed, by pass

- **Tests first** (`c3aef36`) — `drawFunc()` needs a window and a GL context and is not run; `menuControl()` reads
  GLFW only through `glfwGetKey()` and `glfwSetInputMode()`, which the test binary defines itself, taking the
  place of libglfw's — a fake keyboard. One scripted session, frame by frame (the menu keeps state).
- **DF1** (`7855813`) — Escape at an application's level goes back one level instead of closing the menu.
- **A** (`f41108e`) — a `KeyLatch` and a `MenuKeys` state instead of seventeen statics and fifteen copies of one
  block (300 lines → 40); the digits one loop in the old order; the doubled 0 and the unused C and V latches
  gone; the loop's F1 and Tab latches too.
- **C + D** (`a71b51c`) — of nine globals only `overlayProgramID` (read by `application.cpp`) stays external; the
  loop's clocks are locals, the rest file-local, the dead `delta` gone; the frame time narrowed once; named
  constants for the container's size and the first application shown; the commented-out applications a note;
  the misleading "GLFW terminated" message gone; `PRINTMSG`.
- **E** (`e52bb2a`, `683ce89`) — `\file` with a table of the keys, press or release, in and out of the menu;
  both functions; the file-local latch and state.
- **F** — nothing new to assert: the functions' contract is the session's.

## API changes and the call sites updated

- The globals `lastPrintTime`, `lastRendTime`, `key_pressed`, `deltaTime`, `delta`, `scrollX`, `scrollY`,
  `mouseDisabled`, `numApps` and the function `scroll` no longer have external linkage; none was named outside
  (checked for `extern`s and by the full build and link). `overlayProgramID` stays.

## Behaviour changes (each one deliberate)

- **DF1** (decided) — Escape at an application's level goes back up, on the release.
- Output — the progress and frame-rate lines are `PRINTMSG`'s, and the "GLFW terminated" line, which was
  printed although nothing terminated GLFW, is gone.

## Deliberately left, with reason

- `doFunnyStuffWithScene` — declared, not implemented; kept, documented, recorded (as M7, X8, B13).
- **M02** — `new hcTable(true)`: the menu takes the root entry as a raw pointer and deletes it (hcMenu's API).
- Closing the menu with F1 captures the mouse; closing it with Escape leaves it free — documented in the table.
- `glfwTerminate()` stays uncalled: the original's note says calling it ended the program; a `\todo`.
- drawFunc() is untested: it needs a GL context. Its changes are mechanical and the full build links them.

## Verification

- full build `make -j16 all`: 0 errors, links. tests: 27 suites, plain and under ASan/UBSan/LSan.
- `tu.py check --werror` 0 in the pair; `doxy_check.py` 0 besides the Doxyfile's 2 config notices.

## Commits

`c3aef36` tests · `46d9bb8` plan · `7855813` DF1 · `f41108e` A · `a71b51c` C + D · `e52bb2a`, `683ce89` E
