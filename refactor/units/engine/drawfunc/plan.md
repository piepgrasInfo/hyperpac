# Refactoring plan: engine/drawfunc

Files: `engine/drawfunc.h`, `engine/drawfunc.cpp`. Classes: none.
Snapshot `before` taken 2026-09-27T14:23:14 @ d8bc6ec.

| | before |
| --- | ---: |
| audit score (high / medium / low) | 16 (1 / 2 / 7) |
| public members documented | 0 / 0 |
| compiler warnings in the target files | 5 |
| clang-tidy diagnostics | 42 |
| doxygen warnings | 2 |
| tests referencing the unit | none |

Call sites: `main.cpp:639` calls `drawFunc(window)`; `engine/application.cpp:16` declares `extern GLuint
overlayProgramID`. Nothing else outside uses the pair — the other eight globals are its own (the matches
elsewhere are unrelated locals of the same names). `doFunnyStuffWithScene` is declared and defined nowhere.

## What this unit is

The program's main loop. `drawFunc()` loads the five shader programs, creates the applications (2D and 3D
tests, the star system, Delaunay) into an `ApplicationContainer`, builds the application menu, and renders until
Escape: each frame the applications that are switched on get `control()` and `drawFunc()`, the menu draws, the
buffers swap. F1 opens the menu; while it is open `menuControl()` reads the keys: a digit picks an application,
D switches its drawing on or off, M toggles the mouse, Escape and F1 close it.

`drawFunc()` needs a window and an OpenGL context: it is not tested, and is changed only mechanically.
`menuControl()` is tested through a fake keyboard (glfwGetKey/glfwSetInputMode defined in the test binary).

## Findings

| id | where | what |
| --- | --- | --- |
| **DF1** | `cpp:288-305, 488-500` | Escape at an application's level goes back to the top level on the **press** — and the top level's Escape, which acts on the **release** and shares the key's latch, then closes the whole menu (`TheMenuKeys`). The comment at `cpp:297` (`TODO: might be necessary to push down to else if`) is the author circling it. |
| — | `cpp:224-523` | 17 static latches and fifteen copies of one press/release block, 300 lines; `GLFW_KEY_0` handled twice (the second is dead); two latches never used (`key_pressed_c`, `key_pressed_v`: the 2 unused-variable warnings). |
| — | `cpp:11-20` | nine globals at namespace scope: only `overlayProgramID` is read elsewhere; `delta` is written and never read; `lastPrintTime`, `lastRendTime`, `deltaTime` belong in `drawFunc()`. |
| — | `cpp:54-79` | the other applications wired in as commented-out code (`PFSSapp`, `PFSSanimation2`, `bulletWorld`, `laplaceSolverApp`, shadows). |
| — | `cpp:81, 219` | `drawApp[2] = true; // TODO this defines which application to draw`; `glfwTerminate()` commented out with its own TODO. |
| — | | `printf` progress lines; `char fileNam[1000]` for the font path; the frame time narrowed to float twice, silently (3 float-conversion warnings, one of them `delta`). |

Observed and left: closing with F1 captures the mouse, closing with Escape leaves it free.

## Plan

| # | Findings | Change | Behaviour | API / call sites | Pass |
| --- | --- | --- | --- | --- | --- |
| 1 | T01 | characterization tests (`c3aef36`) | — | — | tests |
| 2 | DF1 | as decided | per decision | — | fix |
| 3 | the latches | a key-edge helper and one loop over the digits in place of the fifteen blocks; the latches one file-local state | preserved (the tests) | — | A |
| 4 | globals, casts, markers | the loop's own variables local to it, the rest file-local (`overlayProgramID` stays external), `delta` gone; the frame time narrowed once, named; the first application shown a named constant; the commented-out applications become a note of which exist; `PRINTMSG` for progress | output only | `overlayProgramID` kept | C + D |
| 5 | D04 | `\file`, both functions, the keys | — | — | E |

`doFunnyStuffWithScene`: kept declared, documented as not implemented, recorded — as M7, X8, B13.

## Questions for the user

DF1.

## Decided, 2026-09-27

**DF1: back one level** — Escape at an application's level returns to the top level; a second Escape closes.
