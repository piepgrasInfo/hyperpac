# Refactoring plan: engine/application

Files: `engine/application.h`, `engine/application.cpp`. Classes: Application, test2Dapp, test3Dapp, TurningCube3D, TurningCube4D, TurningCube5D, starSystemApp, Delaunay.
Snapshot `before` taken 2026-10-02T18:02:56 @ a22ece2.

| | before |
| --- | ---: |
| audit score (high / medium / low) | 126 (9 / 18 / 45) |
| public members documented | 26 / 103 |
| compiler warnings in the target files | 52 |
| clang-tidy diagnostics | 240 |
| doxygen warnings | 91 |
| tests referencing the unit | tests/test_application.cpp:11, tests/test_applicationManager.cpp:6, tests/test_drawfunc.cpp:37 |

Call sites: drawfunc.cpp's ApplicationManager holds the applications, each a singleton made by `exemplar()`:
- scene 0, test2Dapp;
- scene 1, test3Dapp;
- scene 2, starSystemApp;
- Delaunay.

It reads `title` for the F1 menu and calls `init`/`drawFunc`/`control`/`handle`. Tests: test_application.cpp (the
keys), test_applicationManager.cpp, test_drawfunc.cpp, test_hcStarSystem.cpp (starSystemApp's keys).

## Findings that decide the plan

- **AP1, the title:** `malloc`, a hand-written `strlen`, `strncpy`, `free` in the destructor. A `std::string`.
- **AP2, test3Dapp owns what it never frees:**
  - twelve objects made with `new` in init() (sphere, cubes, projections, lines);
  - every `new hcDObject3D(*x)` it appends to its scene, which holds them by address;
  - the turning cubes' objects and projections.
  The singleton lives to the end, so nothing is reported; the objects should be the app's, freed with it. test2Dapp
  hands its fragments to its objects, which own them.
- **AP3, Delaunay's `numPoints`** is uninitialized until init(), but Page Up and Down are bound in the constructor.
  A key before the first frame steps from garbage. A default member initializer, 1300 as init() sets it.
- **AP4, Delaunay's point arrays:**
  - `new Vec3D[10]` three times, and `posCartData`, allocated and unused in morePoints() and fewerPoints();
  - init() appends a `new hcDObject3D` its scene never frees.
- **Debug output:** test3Dapp's init() prints "Tesseract created" and "3D projected Tesseract created"; fewerPoints()
  prints "Retriangulation successfull".
- **Parked:** five applications commented out in both files: laplaceSolverApp, bulletWorld, and three PFSS ones
  (PFSSapp, PFSSfirstTest, PFSSanimation2). They name APIs that have moved on; they do not compile as they are.
- **Unused:**
  - `outerCam`, set by the applications and read by nothing;
  - `extern GLuint overlayProgramID` in the source, drawfunc's.
- **Pre-C++11 idioms:** the copy constructors declared private and never defined; `virtual` without `override`.
- **The rest** (`before/audit.md`, 52 warnings): unused parameters, `NULL`, C casts, docs 26/103.

## Decided at the gate (2026-10-02)

- **The debug prints stay:** test3Dapp's two start lines and Delaunay's "Retriangulation successfull", left as they
  are, kept out of PRINTERR.
- **Go:** the three commented-out PFSS applications, and `outerCam` with every assignment to it.
- **Stay parked:** laplaceSolverApp and bulletWorld, commented out as they are.
- **The API changes as planned:** the title a `std::string`; test3Dapp's and Delaunay's objects owned; the copies
  `= delete`.

## Plan

| # | Findings | Change | Behaviour | API / call sites | Pass |
| --- | --- | --- | --- | --- | --- |
| 1 | T | characterization tests in test_application.cpp: titles, test3Dapp's scene and turning cubes, test2Dapp's scene each frame, Delaunay's start | — | — | tests |
| 2 | — | as decided at the gate | — | — | fixes/D |
| 3 | S01, S06, S08, AP3 | `= delete` copies; `override`; default member initializers | preserved (AP3: no garbage) | — | A |
| 4 | AP1, AP2, AP4, M* | the title a `std::string`; test3Dapp's and Delaunay's objects owned; the arrays vectors; `nullptr` | preserved; freed at the end | `title`: drawfunc reads it as a string already | B |
| 5 | C | const, `[[nodiscard]]` | preserved | — | C |
| 6 | L* | PRINTERR; unused parameters; the unused extern; the parked parts as decided | — | — | D |
| 7 | D | `\file`, every class, every public member | — | — | E |
| 8 | T | the contract | — | — | F |

## Questions for the user

- Asked and answered at the gate, above.
