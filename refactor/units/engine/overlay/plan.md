# Refactoring plan: engine/overlay

Files: `engine/overlay.h`, `engine/overlay.cpp`. Classes: Overlay.
Snapshot `before` taken 2026-10-02T14:48:07 @ 92cd946.

| | before |
| --- | ---: |
| audit score (high / medium / low) | 22 (0 / 6 / 10) |
| public members documented | 0 / 19 |
| compiler warnings in the target files | 15 |
| clang-tidy diagnostics | 58 |
| doxygen warnings | 20 |
| tests referencing the unit | tests/support/globals.cpp:16 |

Call sites (`usages.py Overlay`): 10 files outside the unit.
- **Live:** hcMenu2D derives from it: scene 2's menu, through `createFrame`, `createCanvas`, `paintCanvas`, `draw`
  and `visible`. interpMagField toggles `visible`. main.cpp sets `gl_programID`, and main.cpp and
  tests/support/globals.cpp define it.
- **Parked users of the text and animation screens:** PFSS_visualization (`src/pfss.cpp`: `init`,
  `createAnimationScreen`) and VisMagfield (`src/visMagfield.cpp`: `init`, `addTextTexture`).

## Findings that decide the plan

- **OV1, `createTextLabel`:** declared as a member and never defined, so a call does not link. overlay.cpp defines
  a free function of that name instead, at namespace scope, that ignores its parameters and returns 0. Nothing calls
  either. A stub, never written: refactor or go, the user's decision.
- **OV2, the text's width is checked in the height's scale.** `addTextTexture` and `addTextToAnimationScreen`
  compute the text's relative width as `reqWidth / heightPixelScale` (overlay.cpp:89, :133, the TODO's question),
  while the image is `relWidth * widthPixelScale` pixels wide. Right only for a square window. On a wide one a
  text that fits is refused; on a tall one a text that does not fit is drawn clipped. negotiator's `getRelWidth`
  is the conversion.
- **OV3, the copies:** the copy constructor and the assignment print and call `exit(1)`. Nothing copies an
  Overlay. hcMenu2D's do the same (hcMenu's unit).
- **OV4, the error messages name other functions:** "firstNumLaplace::loadAnimation" and "LaplaceSolver::init",
  copied in with the code; on stdout. They go to `PRINTERR` naming the function (pass D).
- **S07, `init()`/`clear()`:** the constructor calls `init()`. pfss.cpp and visMagfield.cpp call `init()` to empty
  the overlay, as hcSceneND's `init()` empties a scene. `init()` stays with that meaning, documented; `clear()`
  goes (nobody outside calls it; hcMenu2D's own hides it).
- **M02:** four `new`s, the fragment taken over by the object and the object by `objects`. `unique_ptr` until
  taken. The three rectangles (text screen, animation screen, canvas) are the same code but for the number of
  texture slots: one private helper.
- **L13:** the two `exit(1)` are OV3's.
- **Not findings:**
  - `objectAt()` of an empty slot throws `std::out_of_range` (hcSet): a wrong id is reported, not a crash;
  - `init()` deletes the objects before the scene forgets them, but the scene only compares addresses
    (hcSceneND::removeElement).
- **The rest** (`before/audit.md`, 15 warnings): the commented-out code, the `char[1000]` file name, the unused
  length loop in `addTextTexture` (`j`), the conversions, `draw` without `override`, docs 0/19.

## Decided at the gate (2026-10-02)

- **OV1: deleted**, the declaration and the free stub.
- **OV2: fixed**, the width in the width's scale.
- **OV3: deleted**, the copies, with the moves.
- Without a question: the passes as planned.

## Plan

| # | Findings | Change | Behaviour | API / call sites | Pass |
| --- | --- | --- | --- | --- | --- |
| 1 | T01 | characterization tests: tests/test_overlay.cpp (HeadlessGL, the 2D shader's uniforms, a framebuffer of its own) | — | — | tests |
| 2 | OV2 | the width in the width's scale | **changed**, for a window that is not square | — | fix |
| 3 | OV1 | the declaration and the stub deleted | — | the declaration; 0 call sites | fix |
| 4 | OV3, S01, L13 | the copies deleted | the copies did not run | 0 call sites | A |
| 5 | S07, S08 | default member initializers, `objects` with 128 slots; the destructor and `clear()` gone; `init()` empties | preserved | `clear()` gone, 0 call sites | A |
| 6 | S06 | `draw` `override`, the parameter named | preserved | — | A |
| 7 | S09 | `objects` private: nothing outside uses it; `visible` and `font` stay public, documented | preserved | 0 call sites | A |
| 8 | M02 | `unique_ptr` until taken; one helper for the rectangles | preserved | — | B |
| 9 | M07 | the font's path a `std::string`; the text `const std::string&` | preserved | call sites compile unchanged | B |
| 10 | S10 | `gl_programID` an `inline static`, 0 at first; its two definitions gone | preserved | main.cpp, tests/support/globals.cpp | B |
| 11 | C* | const locals, the negotiator's conversions | preserved | — | C |
| 12 | OV4, L04, L05, L06 | `PRINTERR`; the commented-out code and the unused loop gone; the TODO answered by OV2 | messages to stderr | — | D |
| 13 | D01, D04 | `\file`, the class, every member | — | — | E |
| 14 | T | the contract | — | — | F |

## Behaviour changes proposed

- OV2, as above. Today's window is square (1024 × 1024), so the program's pictures do not change.
- OV4: the messages go to stderr, naming the right function.

## Deferred, with reason

- **The font is loaded from `../data/Roboto-Regular.ttf` on every call**, relative to the working directory, as
  drawfunc and interpMagField load it: the project's data path, one convention to decide project-wide.
- **`font`, loaded by hcMenu2D and never drawn with:** hcMenu's unit.

## Questions for the user

- Asked and answered at the gate, above.

## Risks

- Overlay draws only with a GL context. The tests run headless (llvmpipe or the GPU) and skip without one.
- hcMenu2D's tests (tests/test_hcMenu.cpp) cover the live path: the canvas painted, updated in place.
