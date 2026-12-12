# Refactored: engine/fonthandler

## engine/fonthandler — before → after

| | before | after |
| --- | ---: | ---: |
| audit score | 33 | 11 |
| high / medium / low | 0 / 9 / 15 | 0 / 1 / 9 |
| public members documented | 3 / 15 | 13 / 13 |
| compiler warnings (target files) | 30 | 0 |
| compiler warnings (other headers) | 0 | 0 |
| clang-tidy diagnostics | 71 | 25 |
| doxygen warnings | 19 | 2 |
| tests referencing the unit | 2 | 3 |

before: 2026-09-28T12:31:37 @ 3ed25dd
after: 2026-09-28T13:55:09 @ 098a6bb (dirty tree: 5 files)

### Audit findings by id

| id | before | after |
| --- | ---: | ---: |
| C01 | 1 | 0 |
| C02 | 1 | 3 |
| C04 | 2 | 0 |
| D01 | 2 | 0 |
| D04 | 1 | 0 |
| L01 | 1 | 1 |
| L03 | 1 | 0 |
| L04 | 1 | 0 |
| L06 | 1 | 1 |
| L10 | 4 | 4 |
| L13 | 1 | 0 |
| M03 | 1 | 0 |
| M04 | 1 | 0 |
| M05 | 1 | 0 |
| M07 | 1 | 0 |
| M08 | 1 | 0 |
| S01 | 1 | 0 |
| S07 | 1 | 1 |
| S08 | 1 | 0 |
| S09 | 1 | 1 |

### Compiler warnings in the target files: 12 fixed, 0 new, 0 unchanged

**fixed**
- `engine/fonthandler.cpp:96` declaration of ‘size’ shadows a member of ‘Fonthandler’ [-Wshadow]
- `engine/fonthandler.cpp:38` declaration of ‘filename’ shadows a member of ‘Fonthandler’ [-Wshadow]
- `engine/fonthandler.cpp:91` conversion to ‘unsigned int’ from ‘FT_Int’ {aka ‘int’} may change the sign of the result [-Wsign-conversion]
- `engine/fonthandler.cpp:78` conversion to ‘FT_Int’ {aka ‘int’} from ‘unsigned int’ may change the sign of the result [-Wsign-conversion]
- `engine/fonthandler.cpp:198` conversion to ‘uint’ {aka ‘unsigned int’} from ‘FT_Int’ {aka ‘int’} may change the sign of the result [-Wsign-conversion]
- `engine/fonthandler.cpp:178` use of old-style cast to ‘FT_Fixed’ {aka ‘long int’} [-Wold-style-cast]
- `engine/fonthandler.cpp:133` conversion to ‘FT_ULong’ {aka ‘long unsigned int’} from ‘__gnu_cxx::__alloc_traits<std::allocator<char>, char>::value_type’ {aka ‘char’} may change the sign of the result [-Wsign-conversion]
- `engine/fonthandler.cpp:150` conversion from ‘FT_Pos’ {aka ‘long int’} to ‘uint’ {aka ‘unsigned int’} may change value [-Wconversion]
- `engine/fonthandler.cpp:187` conversion to ‘FT_ULong’ {aka ‘long unsigned int’} from ‘char’ may change the sign of the result [-Wsign-conversion]
- `engine/fonthandler.cpp:198` conversion from ‘FT_Pos’ {aka ‘long int’} to ‘FT_Int’ {aka ‘int’} may change value [-Wconversion]
- `engine/fonthandler.cpp:198` conversion to ‘FT_Int’ {aka ‘int’} from ‘uint’ {aka ‘unsigned int’} may change the sign of the result [-Wsign-conversion]
- `engine/fonthandler.cpp:171` unused variable ‘j’ [-Wunused-variable]

### clang-tidy by check

| check | before | after |
| --- | ---: | ---: |
| cppcoreguidelines-avoid-magic-numbers | 20 | 12 |
| bugprone-implicit-widening-of-multiplication-result | 6 | 6 |
| cppcoreguidelines-init-variables | 9 | 0 |
| misc-const-correctness | 4 | 5 |
| modernize-use-nullptr | 8 | 0 |
| cppcoreguidelines-prefer-member-initializer | 6 | 0 |
| cppcoreguidelines-narrowing-conversions | 5 | 0 |
| cppcoreguidelines-pro-type-member-init | 3 | 0 |
| cppcoreguidelines-pro-bounds-array-to-pointer-decay | 2 | 0 |
| google-build-using-namespace | 1 | 1 |
| cppcoreguidelines-special-member-functions | 1 | 1 |
| cppcoreguidelines-macro-usage | 2 | 0 |
| modernize-avoid-c-arrays | 1 | 0 |
| readability-make-member-function-const | 1 | 0 |
| readability-convert-member-functions-to-static | 1 | 0 |
| modernize-deprecated-headers | 1 | 0 |

### doxygen by category

| category | before | after |
| --- | ---: | ---: |
| config | 2 | 2 |
| other | 2 | 0 |
| param-mismatch | 5 | 0 |
| undocumented | 10 | 0 |

## What changed, by pass

One class, `Fonthandler`: a FreeType library and face for one font file at one size.

- **tests** — 10 characterization tests with the project's own font (read from `../data` as the program
  does; skipped outside `bin/`): file and size, measurements pinned for four texts and a start column, the
  character size, printing (313 pixels for "Hello" at 14 pt), the copy; 5 green plain and with the pair
  instrumented, FO1–FO9 skipped — four of them would have ended the binary (`a5981ee`).
- **fixes** — FO1 (`498aea2`), FO3 (`832c20d`), FO9 (`a2330aa`), FO2 (`b3f9c07`), FO5 (`3282b8e`), each with a
  test that fails, segfaults or exits without it.
- **A structure** — the library and face are private `unique_ptr`s with FreeType's deleters, the face
  declared after the library so that it goes first; `slot` gone (it was `face->glyph`); copies load their
  own face, moves take it, copy-and-swap; `size` starts at 0; `drawBitmap` private (`ab34b8a`).
- **B memory** — nothing left after A.
- **C const** — the glyph transform, built twice from `cos`/`sin` of 0 through C casts, is one
  `noTransform()`; every conversion spelled out, computing as before (a char's character code sign-extends as
  it did); parameters no longer shadow `size`/`filename`; `drawBitmap` static (`db606b4`). 30 warnings → 0.
- **D cleanup** — FreeType errors through `PRINTERR`; a glyph reaching outside the image reported once per
  glyph instead of twice per pixel; `init` no longer calls `checkFileEx` (the load failure names the file); the
  unused macros, `math.h`, `negotiator.h`, `strncpy` and the commented-out code gone; Makefile dependencies
  regenerated (`fe8f70a`).
- **E docs** — `\file`, the class and every member; the source's doc blocks with non-existent parameters gone
  (`4519ae8`). doxygen 19 → 0.
- **F tests** — moves `noexcept`; a move takes the face and leaves the source unloaded (`537484e`). 11 tests.

## API changes and the call sites updated

- `library`, `face` private (no outside use), `slot` removed (no outside use); `drawBitmap` private.
- Copy assignment added (was implicit and wrong), move constructor and assignment added.
- Parameter names only: `fontFile`, `charSize`. No call site changed.

## Behaviour changes (each one deliberate)

- FO3 (decided): a missing or unreadable font no longer ends the program: it is reported and the font stays
  unloaded — no text drawn. The program run from the wrong directory now starts without texts instead of
  exiting; every test binary now runs from any directory (checked: `bin/test_hcImage` from the repository
  root, 67 passed, one line about the font).
- FO1, FO2, FO9 (decided): no double frees; copying an unloaded font works.
- FO5 (decided): a non-zero start row adds its pixels, not 64 times them; every caller measures from (0, 0).
- Messages: through `PRINTERR`; the out-of-image report once per glyph.

## Deliberately left, with reason

- Texts are one byte per character: UTF-8 strings render their multi-byte characters as missing glyphs, as
  before (the char's value, sign-extended, is the character code). Decoding UTF-8 is a feature, not this
  refactoring.
- `getImgDim`'s "+1 might be wrong, but printing an f would otherwise throw an error": the author's measured
  margin, documented.
- `clear()` keeps `size` and `filename` (as before); the documentation says so.
- **clang-tidy 25**: `avoid-magic-numbers` 12 (FreeType's 64 of 26.6 fixed point, 100 dpi, the 16.16 identity);
  `implicit-widening` 6 (pixel positions × 64 in `uint`, widened to FreeType's `long` — exact below 2²⁶ pixels);
  `misc-const-correctness` 5 (inside `PRINTERR`); `special-member-functions` 1 (copy-and-swap: one assignment
  for both); `using-namespace` 1 (allowed in a source). **The audit's**: S07 — `init()`/`clear()` stay public:
  hcMenu re-initialises its fonts with them; S09 — `size`, `filename` read by hcMenu; L10 — the text
  functions' seven parameters, their callers' shape; L06 — the author's "+1" margin, documented; C02 — FreeType
  handles and copy-and-swap by value, as intended.

## Verification

- full build: `make -j all test`, 0 errors; the pair at 0 warnings on `tu.py check --werror`;
  `tools/genmakedeps.py --check` up to date.
- tests: `make check` — 39 binaries, all passed; `test_fonthandler` 11/11.
- sanitizers: `make check-asan` — 39 binaries, clean; `fonthandler.cpp` itself built with `-fsanitize=address,undefined`:
  clean.
- bit-identical: a temporary hash over every measurement and rendered image (7 texts, 4 sizes, 2 start points
  each, copies, assignment, the unloaded font) matched after passes A, C, D and E; the file was never committed.
- doxygen: 0 for the pair (the two left are the Doxyfile's config notices).

## Commits

- plan `b04b134` · tests `a5981ee`
- fixes: FO1 `498aea2` · FO3 `832c20d` · FO9 `a2330aa` · FO2 `b3f9c07` · FO5 `3282b8e`
- passes: A `ab34b8a` · C `db606b4` · D `fe8f70a` · E `4519ae8` · F `537484e` · residue `098a6bb`
