# Refactored: engine/hcMenu

## engine/hcMenu — before → after

| | before | after |
| --- | ---: | ---: |
| audit score | 223 | 35 |
| high / medium / low | 4 / 61 / 81 | 0 / 0 / 35 |
| public members documented | 86 / 225 | 157 / 157 |
| compiler warnings (target files) | 189 | 0 |
| compiler warnings (other headers) | 0 | 0 |
| clang-tidy diagnostics | 456 | 59 |
| doxygen warnings | 193 | 2 |
| tests referencing the unit | 3 | 3 |

before: 2026-10-02T15:41:34 @ 97a344e
after: 2026-10-02T17:02:36 @ e309f5c (dirty tree: 3 files)

### Audit findings by id

| id | before | after |
| --- | ---: | ---: |
| C01 | 3 | 0 |
| C02 | 1 | 2 |
| C03 | 3 | 0 |
| C05 | 7 | 7 |
| D01 | 24 | 0 |
| D02 | 0 | 3 |
| D03 | 0 | 1 |
| D04 | 1 | 0 |
| D05 | 1 | 0 |
| L01 | 1 | 1 |
| L02 | 1 | 0 |
| L04 | 1 | 0 |
| L06 | 14 | 0 |
| L09 | 1 | 1 |
| L11 | 6 | 6 |
| L13 | 1 | 0 |
| M01 | 3 | 0 |
| M02 | 1 | 0 |
| M03 | 1 | 0 |
| M04 | 2 | 0 |
| M05 | 1 | 0 |
| M07 | 1 | 0 |
| M08 | 3 | 0 |
| S01 | 14 | 0 |
| S02 | 6 | 0 |
| S04 | 5 | 0 |
| S05 | 1 | 1 |
| S06 | 8 | 1 |
| S07 | 12 | 0 |
| S08 | 10 | 0 |
| S09 | 12 | 11 |
| S10 | 2 | 2 |

### Compiler warnings in the target files: 38 fixed, 0 new, 0 unchanged

**fixed**
- `engine/hcMenu.cpp:69` declaration of ‘aspectRatio’ shadows a member of ‘hcMenuSizeStruct’ [-Wshadow]
- `engine/hcMenu.cpp:2202` conversion from ‘double’ to ‘float’ may change value [-Wfloat-conversion]
- `engine/hcMenu.cpp:476` unused parameter ‘width’ [-Wunused-parameter]
- `engine/hcMenu.cpp:476` unused parameter ‘height’ [-Wunused-parameter]
- `engine/hcMenu.cpp:247` unused parameter ‘pixDelta’ [-Wunused-parameter]
- `engine/hcMenu.cpp:315` declaration of ‘textColor’ shadows a member of ‘hcMenuLabel’ [-Wshadow]
- `engine/hcMenu.cpp:315` declaration of ‘bgColor’ shadows a member of ‘hcMenuLabel’ [-Wshadow]
- `engine/hcMenu.cpp:747` base class ‘class hcMenuPayload’ should be explicitly initialized in the copy constructor [-Wextra]
- `engine/hcMenu.cpp:399` declaration of ‘text’ shadows a member of ‘hcMenuLabel’ [-Wshadow]
- `engine/hcMenu.cpp:1609` declaration of ‘aspectRatio’ shadows a global declaration [-Wshadow]
- `engine/hcMenu.cpp:1609` use of old-style cast to ‘double’ [-Wold-style-cast]
- `engine/hcMenu.cpp:372` variable ‘residualPixels’ set but not used [-Wunused-but-set-variable=]
- `engine/hcMenu.cpp:2021` unused parameter ‘other’ [-Wunused-parameter]
- `engine/hcMenu.cpp:454` declaration of ‘pos’ shadows a member of ‘hcSlider’ [-Wshadow]
- `engine/hcMenu.cpp:607` base class ‘class hcMenuImage’ should be explicitly initialized in the copy constructor [-Wextra]
- `engine/hcMenu.cpp:754` declaration of ‘active’ shadows a member of ‘hcCheckbox’ [-Wshadow]
- `engine/hcMenu.cpp:754` declaration of ‘externUpdate’ shadows a member of ‘hcCheckbox’ [-Wshadow]
- `engine/hcMenu.cpp:754` declaration of ‘externPrepare’ shadows a member of ‘hcCheckbox’ [-Wshadow]
- `engine/hcMenu.cpp:771` declaration of ‘checked’ shadows a member of ‘hcCheckbox’ [-Wshadow]
- `engine/hcMenu.cpp:1241` conversion from ‘double’ to ‘uint’ {aka ‘unsigned int’} may change value [-Wfloat-conversion]
- `engine/hcMenu.cpp:1802` conversion to ‘int’ from ‘uint’ {aka ‘unsigned int’} may change the sign of the result [-Wsign-conversion]
- `engine/hcMenu.cpp:2136` use of old-style cast to ‘float’ [-Wold-style-cast]
- `engine/hcMenu.cpp:1854` conversion from ‘uint’ {aka ‘unsigned int’} to ‘float’ may change value [-Wconversion]
- `engine/hcMenu.cpp:1854` conversion from ‘float’ to ‘uint’ {aka ‘unsigned int’} may change value [-Wfloat-conversion]
- `engine/hcMenu.cpp:2098` conversion to ‘uint’ {aka ‘unsigned int’} from ‘int’ may change the sign of the result [-Wsign-conversion]
- `engine/hcMenu.cpp:1434` declaration of ‘numCols’ shadows a member of ‘hcTable’ [-Wshadow]
- `engine/hcMenu.cpp:1434` declaration of ‘numRows’ shadows a member of ‘hcTable’ [-Wshadow]
- `engine/hcMenu.cpp:1434` declaration of ‘padding’ shadows a member of ‘hcTable’ [-Wshadow]
- `engine/hcMenu.cpp:1344` conversion from ‘double’ to ‘float’ changes value from ‘1.0e-2’ to ‘9.99999978e-3f’ [-Wfloat-conversion]
- `engine/hcMenu.cpp:1800` declaration of ‘insertPosY’ shadows a previous local [-Wshadow]
- `engine/hcMenu.cpp:1997` declaration of ‘root’ shadows a member of ‘hcMenu’ [-Wshadow]
- `engine/hcMenu.cpp:2021` base class ‘class hcMenu’ should be explicitly initialized in the copy constructor [-Wextra]
- `engine/hcMenu.cpp:2063` declaration of ‘window’ shadows a member of ‘hcMenu2D’ [-Wshadow]
- `engine/hcMenu.cpp:2063` declaration of ‘font’ shadows a member of ‘hcMenu2D’ [-Wshadow]
- `engine/hcMenu.cpp:2063` declaration of ‘root’ shadows a member of ‘hcMenu2D’ [-Wshadow]
- `engine/hcMenu.cpp:2115` unused parameter ‘programID’ [-Wunused-parameter]
- `engine/hcMenu.cpp:2136` conversion from ‘int’ to ‘float’ may change value [-Wconversion]
- `engine/hcMenu.cpp:2203` conversion from ‘float’ to ‘int’ may change value [-Wfloat-conversion]

### clang-tidy by check

| check | before | after |
| --- | ---: | ---: |
| misc-const-correctness | 75 | 17 |
| cppcoreguidelines-narrowing-conversions | 88 | 0 |
| cppcoreguidelines-avoid-magic-numbers | 50 | 36 |
| cppcoreguidelines-explicit-virtual-functions,modernize-use-override | 49 | 0 |
| modernize-use-nullptr | 27 | 0 |
| cppcoreguidelines-pro-type-member-init | 23 | 0 |
| cppcoreguidelines-init-variables | 19 | 0 |
| cppcoreguidelines-owning-memory | 18 | 0 |
| misc-unused-parameters | 17 | 0 |
| bugprone-derived-method-shadowing-base-method | 15 | 0 |
| cppcoreguidelines-special-member-functions | 12 | 0 |
| cppcoreguidelines-pro-bounds-array-to-pointer-decay | 9 | 0 |
| modernize-redundant-void-arg | 7 | 0 |
| bugprone-copy-constructor-init | 7 | 0 |
| google-explicit-constructor | 6 | 0 |
| cert-err33-c | 6 | 0 |
| readability-make-member-function-const | 5 | 0 |
| readability-simplify-boolean-expr | 5 | 0 |
| bugprone-integer-division | 2 | 2 |
| modernize-avoid-c-arrays | 3 | 0 |
| clang-analyzer-core.DivideZero | 2 | 1 |
| google-build-using-namespace | 1 | 1 |
| modernize-use-equals-default | 2 | 0 |
| bugprone-branch-clone | 1 | 1 |
| readability-inconsistent-declaration-parameter-name | 2 | 0 |
| readability-convert-member-functions-to-static | 1 | 0 |
| bugprone-unhandled-self-assignment | 1 | 0 |
| modernize-use-auto | 1 | 0 |
| cppcoreguidelines-prefer-member-initializer | 1 | 0 |
| bugprone-unused-return-value | 0 | 1 |
| clang-analyzer-deadcode.DeadStores | 1 | 0 |

### doxygen by category

| category | before | after |
| --- | ---: | ---: |
| config | 2 | 2 |
| incomplete | 60 | 0 |
| stale-doc | 1 | 0 |
| undocumented | 130 | 0 |

## What changed, by pass

Twelve classes:
- **hcMenuSizeStruct**, a size;
- **hcMenuPayload** and its payloads: hcSlider, hcMenuLabel, hcMenuImage, hcMenuScribbleImage, hcCheckbox;
- **hcMenuEntry** and its arrangements: hcMenuLooseCollection, hcTable;
- **hcMenu** and **hcMenu2D**, the menu shown as an overlay.

drawfunc's F1 application menu and scene 2's F2 overlay are built of them. 432 + 2,226 lines became 766 + 1,630, the
header mostly documentation.

- **Gate** (`737b8a2`): seven bug groups fixed, the copies deleted, the API changes. Nothing parked was selected to
  go, so all of it stays.
- **Tests** (`dd4864c`): 32 more beside test_hcMenu's earlier 11. Payloads of known colours are laid out and
  clicked, and their pixels found in the images.
- **Fixes**, each with its test failing first:
  - MN5 (`f1ae14e`): the size check compares the width with the width;
  - MN6 (`bc3b285`): a payload that draws nothing leaves its room empty, in both containers;
  - MN4 (`4980f16`): the table's clicks land where its cells are drawn. It has no idle strips, lays out from the top,
    and scrolls only when drawn smaller, deciding vertically by the height;
  - MN8 (`94e2e76`): the scroll bars sized from the content shown;
  - MN3 (`6d05fd4`): the mouse's y from `relPosition[1]`;
  - MN2 (`765adc4`): each menu has a click of its own, and a press starts it afresh;
  - MN9 (`8ac6162`): no debug prints on clicks;
  - MN11 (`8d99a11`), asked during pass D: a loose collection's payload without room is left out, reported. It no
    longer ends the program.
- **A** (`ed138da`):
  - constructors and default member initializers for all twelve init/clear triads;
  - the copies deleted (MN10), and with them the default constructors that exited;
  - `override` and `explicit`;
  - the label's text set by one `assign()`;
  - interpMagField's `clear()` call, which did nothing, gone.
- **B** (`1d25f4c`):
  - the root a `unique_ptr`; the label's text a `std::string`; the table's arrays vectors;
  - the demo table's leaked flag a member;
  - the checkbox's flag a reference;
  - `std::string` for texts and files; `nullptr`; `static_cast`.
- **C** (`747e443`):
  - const locals, in the project's west const;
  - const and `[[nodiscard]]` getters; `dump() const`.
- **D** (`53576f0`):
  - PRINTERR throughout; the dumps that printed "TODO!" written;
  - the markers answered, the commented debug code gone;
  - the image loaders virtual;
  - the strict set's 189 warnings to 0, the conversions explicit with their values;
  - the include guard `HCMENU_H`.
- **E** (`ea56ae2`): the file, every class and every public member.
- **F** (`9afc479`): the contract as `static_assert`s; the root owned, a label re-measured, the loaders through the
  base, a spanning cell, a menu asked too small, a removed payload. 52 tests.
- **After the snapshot** (`e309f5c`): the label's colours initialized; distinct briefs.

## API changes and the call sites updated

- **Gone:**
  - every `initNULL()`, `clear()` and `init()`;
  - the copies and moves of the payloads, hcMenu and hcMenu2D (MN10);
  - hcCheckbox's and hcMenu2D's default constructors.
- **Changed:**
  - hcMenu and hcMenu2D take `std::unique_ptr<hcMenuEntry>`: drawfunc.cpp passes its table without `release()`,
    interpMagField.cpp makes its collection with `make_unique`, and the tests;
  - hcCheckbox takes `bool&` and two `const std::function<void()>&`: drawfunc.cpp passes `*apps.shownFlag(i)`;
  - hcMenuLabel's text, `setText`, `initLabelFont` and the images' `loadFromFile` take `std::string`. The label's
    `text` is a `std::string`, which test_drawfunc's `std::string(…text)` takes as it is;
  - hcTable's arrays are `std::vector`s, indexed as before;
  - `hcMenuSizeStruct(min, max, ratio)` in place of `size.init(…)`: the tests' payloads;
  - `hcMenuImage::loadFromFile` and `loadSingleColor` are virtual;
  - the constructors are explicit.
- **New:** hcMenuEntry's scroll geometry (`visibleDrawWidth/Height`, `scrollStartX/Y`, `vertical/horizontalScrollerLength`);
  `hcMenuLooseCollection(uint)`, declared before and never defined.
- **Unchanged as decided:** the slider, the demo table, the fonts, hcMenu2D's `pixWidthReq`/`pixHeightReq`,
  `freeCheckboxImages()`.

## Behaviour changes (each one deliberate)

- **MN4:** the F1 menu is 50 pixels smaller each way, and its checkboxes can be clicked where they are drawn.
- **MN5, MN6:** a column of one-character labels is drawn instead of segfaulting; a too narrow label is refused
  instead of being drawn at font size 0; a payload that draws nothing is left out, reported.
- **MN11:** a loose collection's payload without room is left out, reported; the program goes on.
- **MN2, MN3, MN8:** each menu's clicks are its own; a menu off the middle maps the mouse's height right; a table
  drawn smaller than required scrolls with bars of the right size. None was visible in the program.
- **MN9:** clicks print nothing on stdout.
- **Messages:** the errors go to stderr through PRINTERR, saying what is wrong. The label without room no longer
  dumps itself to stdout.
- **The demo table** no longer exits after a payload it failed to take (it cannot fail); its report at the end
  stays.

## Deliberately left, with reason

- **S09, public data:** the payloads' place, size and image are what the parents and the program set and read; the
  table's spans are set from outside and its sizes read by the tests; hcMenuEntry's scroll state likewise. The
  class docs say so.
- **S10, the statics:** the label font and the checkbox images, defined in main.cpp. They belong to BUGS.md's
  project-wide row.
- **C05, `[[nodiscard]]`:** not on `hasToBeRedrawn`, `setText` or `loadFromFile`. draw() and the star system call
  them for what they do.
- **C02, S05:** the `unique_ptr` parameters are sinks; `GLuint` is an integer; hcMenu's destructor stays virtual,
  hcMenu2D deriving from it.
- **L11, the bool pairs:** clickHitPayload's out-flags and the checkbox's flag and activity. An enum per flag would
  change every call site for little.
- **L09, hcTable::hasToBeRedrawn, 158 lines:** split it with the layout arithmetic, which MN4 kept as it was.
- **The loose collection does not hit-test its payloads:** a feature, deferred.
- **The parked parts kept, as decided:** hcSlider, hcTable(bool) with its commented-out image alternatives and
  `exit`s, the commented-out hcTable(float, ApplicationContainer&).
- **clang-tidy, 59 left:**
  - colours and sizes (36), PRINTERR's `mess` (17);
  - the demo's twin branches (1);
  - `using namespace std` in the source (1);
  - the `(void)release()` idiom (1);
  - integer halves of pixel sizes, deliberate (2);
  - the analyzer's division by zero in the label's redraw (1): unreachable once the pixel scale is set, an
    unloaded font measuring every text as 1 × 1.

## Verification

- full build: `make -j16`, 0 errors. The pair has 0 warnings with the strict set (189 before), and doxygen reports 0
  (193 before) but the two config notices.
- tests: `make check` — 63 of 63 binaries, 1289 tests; `test_hcMenu` 52, test_drawfunc 10, test_hcStarSystem 11 after
  every pass.
- sanitizers: `make check-asan` — 63 of 63, 1293 tests, no report.
- the probes before the gate: two throwaway test binaries, removed. One measured an empty label, the size check and
  a table of narrow labels (which segfaulted); the other mapped where a table's rows are drawn and where clicks hit
  them.
- frame time: at level 9's end, as decided.

## Commits

- plan and gate `737b8a2` · tests `dd4864c`
- fixes: MN5 `f1ae14e` · MN6 `bc3b285` · MN4 `4980f16` · MN8 `94e2e76` · MN3 `6d05fd4` · MN2 `765adc4` · MN9 `8ac6162`
  · MN11 `8d99a11`
- passes: A `ed138da` · B `1d25f4c` · C `747e443` · D `53576f0` · E `ea56ae2` · F `9afc479` · after-snapshot `e309f5c`
- alongside: overlay's font corrected (`66780f7`), overlay.o's dependencies (`c232b13`)
