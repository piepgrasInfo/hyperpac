# Refactoring plan: engine/hcMenu

Files: `engine/hcMenu.h`, `engine/hcMenu.cpp`. Classes: hcMenuSizeStruct, hcMenuPayload, hcSlider, hcMenuLabel, hcMenuImage, hcMenuScribbleImage, hcCheckbox, hcMenuEntry, hcMenuLooseCollection, hcTable, hcMenu, hcMenu2D.
Snapshot `before` taken 2026-10-02T15:41:34 @ 97a344e.

| | before |
| --- | ---: |
| audit score (high / medium / low) | 223 (4 / 61 / 81) |
| public members documented | 86 / 225 |
| compiler warnings in the target files | 189 |
| clang-tidy diagnostics | 456 |
| doxygen warnings | 193 |
| tests referencing the unit | tests/test_drawfunc.cpp:12, tests/test_hcMenu.cpp:14, tests/support/globals.cpp:14 |

Call sites: 12 classes, of which these are used outside the pair:
- **drawfunc.cpp** builds the F1 application menu: an hcTable of hcMenuLabels and hcCheckboxes, in an hcMenu2D;
- **interpMagField** builds scene 2's F2 overlay: an hcMenu2D over an hcMenuLooseCollection of two
  hcMenuScribbleImages and eight hcMenuLabels;
- **flares.cpp** puts scribbles on the scribble images;
- **main.cpp** calls `initLabelFont`, `initCheckboxImages`, `freeCheckboxImages` and defines the statics;
- the tests: test_hcMenu.cpp (11) and test_drawfunc.cpp.

Used by nothing: hcSlider, hcTable(bool), hcMenuEntry and hcMenuSizeStruct by name (they are bases and members).

## Findings that decide the plan

Checked with throwaway probes (a test binary, removed) where marked.

- **MN4, worse than BUGS.md says (probe):** hcTable's clicks are disconnected from its drawing.
  - The rows are drawn from the bottom of the image up, leaving the 50-pixel strip for a horizontal scroll bar at
    the top. determinePayloadPositions() places them from the top down, and clickHitPayload() reserves the strip at
    the bottom.
  - The click is stretched from the area beside the strips over the whole image, strips included.
  - Everything right of the first column's width counts as the vertical scroll bar.

  A table of three rows drawn at its required size, as the F1 menu is: no row can be clicked where it is drawn.
  The empty strip above them hits them instead. The strips are reserved in the required size whether or not the
  table scrolls; it never does, being drawn at least at its required size. The F1 menu's "shown" checkboxes cannot
  be clicked.
- **MN5, the size check compares the width with the required height** (`hcMenuPayload::checkSizes`, probe):
  - a label 139 × 24 passes it at 24 × 24. hasToBeRedrawn() then scales its font by `width / reqPixelWidth()`,
    which is 0;
  - a one-character label, 11 × 20, fails it in a cell of its own size. draw() then returns null and hcTable hands
    the null to `loadFromArray`: a segfault. Any column whose widest label is narrower than high does this.
- **MN6, a payload that draws nothing crashes its container:** hcTable and hcMenuLooseCollection copy the image
  draw() returns without checking it. hcMenuPayload's own draw() returns null, as hcSlider's does.
- **MN8, vertical scrolling uses the required width as the content's height:** `determineScrollability`,
  `incrementVerticallScroll` and `printVerticalScrollbar`. Unreached today: no table is drawn below its required size.
- **MN2, MN3 (BUGS.md):** userInput's click in progress is held in function statics, shared by every menu.
  getRelPosMouse takes `relPosition[0]` for y. Every menu sits at (0, 0) today.
- **MN9, debug output on clicks:**
  - hcMenuLabel::action prints "This is the action function from label …";
  - hcMenuLooseCollection::action prints "Action from hcMenuLooseCollection";
  - userInput dumps the hit position on every release.
  A click on scene 2's F2 overlay hits the collection itself and prints. The collection does not hit-test its
  payloads.
- **MN10, the copies:**
  - hcSlider's, hcMenuImage's, hcMenuScribbleImage's, hcCheckbox's (and its default constructor),
    hcMenuLooseCollection's, hcMenu's and hcMenu2D's (and its default constructor) print and call `exit(1)`;
  - hcCheckbox's assignment prints and copies nothing;
  - hcMenuLabel's copy dereferences its null text, a crash;
  - hcTable's implicit copy shares its eight arrays, a double free;
  - hcMenuEntry's copies its payloads sliced to hcMenuPayload.
  Nothing copies any of them: the payloads are held by pointer in sets.
- **Parked or unused:**
  - hcSlider, a stub (draw returns null);
  - hcTable(bool), the demo table (it leaks a `new bool`), with `doNothing()`;
  - the commented-out hcTable(float, ApplicationContainer&), which drawfunc's applicationTable() succeeded (NOTES:
    "refactor-or-go when hcMenu is refactored");
  - hcMenu2D's `font` (loaded, never drawn with), which hides Overlay's unused `font`;
  - hcMenu2D's `pixWidthReq`/`pixHeightReq` (zeroed, never read);
  - `freeCheckboxImages()`, empty.
- **Not findings:**
  - an empty label measures 1 × 1, so drawing it divides by no zero (probe);
  - `hcMenuLooseCollection::clear()` keeps the payloads, but interpMagField calls it once on a fresh root, where it
    does nothing.
- **The rest** (`before/audit.md`, 189 warnings, 456 tidy): `initNULL`/`clear`/`init` in every class; owning raw
  pointers (label text, the table's eight arrays, the menu's root); `sprintf`, `NULL`, `exit`, `printf`; docs 86/225.

## Decided at the gate (2026-10-02)

- **Fixed:** MN4 (the table's clicks where its cells are drawn, the strips only when it scrolls), MN5 and MN6 (the
  size check, a payload that draws nothing skipped), MN2, MN3 and MN8, MN9 (the debug prints).
- **Kept, refactored:** nothing selected among the parked and unused parts, so all stay: hcSlider, hcTable(bool)
  and `doNothing()`, the commented-out hcTable(float, ApplicationContainer&) as a parked block, the two fonts,
  hcMenu2D's `pixWidthReq`/`pixHeightReq`, `freeCheckboxImages()`.
- **MN10: the copies deleted**, with the moves, in every payload class, hcMenu and hcMenu2D; hcMenuSizeStruct stays a
  value type.
- **The API changes, as planned:** the root a `unique_ptr`, the checkbox's flag a reference, `std::string`,
  `explicit`, the init/clear functions gone.

## Plan

| # | Findings | Change | Behaviour | API / call sites | Pass |
| --- | --- | --- | --- | --- | --- |
| 1 | T | characterization tests in test_hcMenu.cpp: sizes, labels, images, scribbles, checkboxes, the loose collection's layout, the table's layout and hits, the menu | — | — | tests |
| 2 | MN5, MN6, MN4, MN8, MN2, MN3, MN9 | as decided, each its own commit and test | changed, as decided | — | fixes |
| 3 | MN10, S01, L13 | as decided for the copies | — | — | A |
| 4 | S07, S08, S02 | constructors and default member initializers for the init/clear triads; `explicit` | preserved | init/initNULL/clear gone; interpMagField's `clear()` call goes (it did nothing) | A |
| 5 | S06 | `override` | preserved | — | A |
| 6 | M01, M02 | the label's text a `std::string`; the table's arrays `std::vector`; the menu's root a `unique_ptr`; new'd payloads held until taken | preserved | hcMenu2D takes `std::unique_ptr<hcMenuEntry>`: drawfunc, interpMagField, tests | B |
| 7 | M03, M07, M04, M05, M08 | `std::string`, `nullptr`, `static_cast`; the checkbox's flag by reference, its functions by const reference | preserved | drawfunc | B |
| 8 | C01, C05, C03 | const, `[[nodiscard]]` | preserved | — | C |
| 9 | L04, L06, L05, L13 | PRINTERR; the markers resolved; commented code out; the include guard named for the file | messages to stderr | — | D |
| 10 | D | `\file`, every class, every public member | — | — | E |
| 11 | T | the contract | — | — | F |

## Deferred, with reason

- **hcMenuLooseCollection does not hit-test its payloads:** a click on the F2 overlay hits the collection itself.
  Its payloads have no actions but scribbles; writing the hit test is a feature, not a refactoring.
- **The statics** (the label font, the checkbox images) stay; main.cpp defines them, as BUGS.md's project-wide row
  lists. Moving them to inline statics is that row's work, one class at a time; done here for hcMenu's own if cheap.
- **hcTable's layout arithmetic** stays as it is, beyond what MN4 and MN8 need: it is unsigned throughout, and
  a rewrite would change every picture.

## Questions for the user

- the bugs to fix; the parked and unused parts; the copies; the API changes. Asked together at the gate.

## Risks

- **MN4 changes the F1 menu on screen:** without the idle strips it is 50 pixels smaller each way, and its rows
  sit where the clicks find them. The tests pin both.
- **The unit is large:** 12 classes and 2,658 lines. The passes go class by class within each pass, and test_hcMenu
  and test_drawfunc run after each.
