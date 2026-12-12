# Refactored: engine/overlay

## engine/overlay — before → after

| | before | after |
| --- | ---: | ---: |
| audit score | 22 | 4 |
| high / medium / low | 0 / 6 / 10 | 0 / 0 / 4 |
| public members documented | 0 / 19 | 12 / 12 |
| compiler warnings (target files) | 15 | 0 |
| compiler warnings (other headers) | 0 | 0 |
| clang-tidy diagnostics | 58 | 12 |
| doxygen warnings | 20 | 2 |
| tests referencing the unit | 1 | 2 |

before: 2026-10-02T14:48:07 @ 92cd946
after: 2026-10-02T15:36:34 @ 0feeda9

### Audit findings by id

| id | before | after |
| --- | ---: | ---: |
| C02 | 1 | 1 |
| D01 | 2 | 0 |
| D02 | 0 | 1 |
| D04 | 1 | 0 |
| L04 | 1 | 0 |
| L05 | 1 | 0 |
| L06 | 1 | 0 |
| L13 | 1 | 0 |
| M02 | 1 | 0 |
| M07 | 1 | 0 |
| S01 | 1 | 0 |
| S06 | 1 | 0 |
| S07 | 1 | 0 |
| S08 | 1 | 0 |
| S09 | 1 | 1 |
| S10 | 1 | 1 |

### Compiler warnings in the target files: 9 fixed, 0 new, 0 unchanged

**fixed**
- `engine/overlay.cpp:11` unused parameter ‘other’ [-Wunused-parameter]
- `engine/overlay.cpp:133` conversion from ‘uint’ {aka ‘unsigned int’} to ‘float’ may change value [-Wconversion]
- `engine/overlay.cpp:122` conversion from ‘float’ to ‘uint’ {aka ‘unsigned int’} may change value [-Wfloat-conversion]
- `engine/overlay.cpp:104` conversion to ‘uint’ {aka ‘unsigned int’} from ‘int’ may change the sign of the result [-Wsign-conversion]
- `engine/overlay.cpp:108` conversion to ‘int’ from ‘uint’ {aka ‘unsigned int’} may change the sign of the result [-Wsign-conversion]
- `engine/overlay.cpp:111` unused parameter ‘pos’ [-Wunused-parameter]
- `engine/overlay.cpp:111` unused parameter ‘text’ [-Wunused-parameter]
- `engine/overlay.cpp:111` unused parameter ‘font’ [-Wunused-parameter]
- `engine/overlay.cpp:196` conversion from ‘double’ to ‘float’ changes value from ‘1.0e-2’ to ‘9.99999978e-3f’ [-Wfloat-conversion]

### clang-tidy by check

| check | before | after |
| --- | ---: | ---: |
| cppcoreguidelines-avoid-magic-numbers | 16 | 7 |
| misc-const-correctness | 7 | 5 |
| cppcoreguidelines-narrowing-conversions | 9 | 0 |
| cppcoreguidelines-init-variables | 6 | 0 |
| cppcoreguidelines-owning-memory | 4 | 0 |
| modernize-use-auto | 4 | 0 |
| misc-unused-parameters | 4 | 0 |
| cppcoreguidelines-prefer-member-initializer | 2 | 0 |
| cppcoreguidelines-explicit-virtual-functions,modernize-use-override | 2 | 0 |
| readability-non-const-parameter | 1 | 0 |
| cppcoreguidelines-special-member-functions | 1 | 0 |
| modernize-avoid-c-arrays | 1 | 0 |
| cppcoreguidelines-pro-bounds-array-to-pointer-decay | 1 | 0 |

### doxygen by category

| category | before | after |
| --- | ---: | ---: |
| config | 2 | 2 |
| undocumented | 18 | 0 |

## What changed, by pass

One class: **Overlay**, a 2D scene drawn in front of the view that owns its frames, canvases, and text and animation
screens. hcMenu2D derives from it: scene 2's menu. 42 + 216 lines became 130 + 147, the header mostly documentation.

- **Gate** (`bb73651`): OV1, `createTextLabel` deleted; OV2, the width's scale fixed; OV3, the copies deleted.
- **Tests** (`e23a25c`): 17, headless with a 2D program and a framebuffer of their own. Placement is read through
  `objectClicked`, the pictures from the framebuffer and the textures from GL.
- **Fixes**, each with its test failing first:
  - OV2 (`f7b1650`): a text's width measured in the width's scale, not the height's;
  - OV1 (`0a7d39b`): `createTextLabel`'s declaration, never defined, and the free stub of that name, deleted.
- **A** (`e0878db`):
  - the copies deleted, with the moves (OV3);
  - default member initializers, the constructor defaulted;
  - `clear()` and the destructor gone;
  - `init()` kept, emptying, the scene forgetting before the objects go;
  - `draw` `override`;
  - the objects' set private.
- **B** (`36c13de`):
  - `unique_ptr` until the set takes an object. The three rectangles and the frame were one code four times: now
    `inFront()` and `appendInFront()`;
  - the texts `const std::string&`; the font's path one constant;
  - the `char[1000]`, the unread hand-written `strlen` and the commented-out buffers gone;
  - `gl_programID` an `inline static`, its two definitions gone.
- **C** (`c3d7d20`):
  - const locals;
  - negotiator's pixel conversions;
  - one helper for the white text image;
  - `paintCanvas` takes its image by const reference.
- **D** (`2ceb494`):
  - `PRINTERR`, saying what is wrong (OV4);
  - the frame's border hcDFrame2D's default;
  - `initialSlots`; the destructor declared;
  - the includes.
- **E** (`09d1fec`): the file, the class, every member.
- **F** (`0feeda9`): the contract as `static_assert`s; a repaint at another size, more texts than frames, an empty
  slot throwing, errors on stderr. 21 tests.

## API changes and the call sites updated

- **Gone:**
  - the copy constructor and assignment, and the moves (deleted);
  - `clear()` and `createTextLabel()`;
  - `objects` from the public interface, now private.
  Nothing outside the pair used any of them.
- **Changed:**
  - `addTextTexture` and `addTextToAnimationScreen` take `const std::string&`; visMagfield.cpp's char buffers
    convert;
  - `paintCanvas` takes `const hcImageRGBA&`; hcMenu2D's call compiles unchanged;
  - `gl_programID` is an `inline static`, 0 at first; its definitions in main.cpp and tests/support/globals.cpp are
    deleted.

## Behaviour changes (each one deliberate)

- **OV2:** on a window that is not square, a text is checked against its screen's width in the width's scale. A
  fitting text is no longer refused on a wide window, and one too wide is no longer drawn clipped on a tall window.
  The program's window is 1024 × 1024, so its pictures do not change.
- **OV4:** the errors go to stderr through `PRINTERR`. They say what is wrong instead of naming
  firstNumLaplace::loadAnimation and LaplaceSolver::init.
- **Not a change:** `init()` now empties the scene before deleting the objects. The order was harmless before, since
  the scene only compares addresses.

## Deliberately left, with reason

- **S10, `gl_programID`, a mutable static:** the program main() loads once for every overlay; tests set it.
- **S09, `visible` and `font` public:**
  - `visible` is what interpMagField's F2 toggles;
  - `font` is used by nothing: hcMenu2D declares a font of its own, which hides it, loads it and never draws with
    it. Whether both go is a question for hcMenu's gate (corrected after the record: the first version of this
    report said hcMenu2D loaded Overlay's).
- **C02:** `GLuint` is an integer, and `appendInFront` takes its `unique_ptr` as a sink.
- **D02, the private members' plain comments:** as in hcSceneND.
- **The font is loaded from `../data/Roboto-Regular.ttf` on every text**, relative to the working directory, as
  drawfunc and interpMagField load it. The project's data path is one convention, to decide project-wide.
- **The two text functions' different answers to a text too large:** the animation screen reports it and draws it
  clipped, the text screen refuses it. Both are documented; their callers rely on them.
- **clang-tidy, 12 left:** the colours' channels (7), and `PRINTERR`'s `mess` (5).

## Verification

- full build: `make -j16`, 0 errors. The pair has 0 warnings with the strict set (15 before), and doxygen reports 0
  (20 before) but the two config notices.
- tests: `make check` — 63 of 63 binaries, 1248 tests; `test_overlay` 21; `test_hcMenu`'s 11 throughout.
- sanitizers: `make check-asan` — 63 of 63, 1252 tests, no report.
- frame time: at level 9's end, as decided.

## Commits

- plan and gate `bb73651` · tests `e23a25c` · OV2 `f7b1650` · OV1 `0a7d39b`
- passes: A `e0878db` · B `36c13de` · C `c3d7d20` · D `2ceb494` · E `09d1fec` · F `0feeda9`
- the Makefile's dependencies for the last unit's hcStarSystem.o (`5aae5e4`)
