# Refactoring plan: engine/fonthandler

Files: `engine/fonthandler.h`, `engine/fonthandler.cpp`. Class: `Fonthandler` — a FreeType library and face for one
font file at one size: measures a text (`getImgDim`) and prints it into an RGBA image (`printTextToImage`).
Snapshot `before` taken 2026-09-28 @ 3ed25dd. Level 5 (Rendering / GL).

| | before |
| --- | ---: |
| audit score (high / medium / low) | 33 (0 / 9 / 15) |
| public members documented | 3 / 15 |
| compiler warnings in the target files | 30 |
| clang-tidy diagnostics | 71 |
| doxygen warnings | 19 |
| tests referencing the unit | `tests/test_hcMenu.cpp:83` (constructs one) |

Callers: the menus (`hcMenu.cpp`: `hcMenuLabel::font`, a static; `hcMenu2D::font`, re-`init`ed from another
font's `filename` and `size`), the overlay (`overlay.cpp:84,128`), PFSS's labels (`pfss.cpp:1446`),
`drawfunc.cpp:70` and `interpMagField.cpp:208` (`stdFont`, a static — loaded before `main`). All measure with
`getImgDim(text, 0, 0, …)` and print with `printTextToImage(text, colour, 0, 0, …)`. Read outside: `size`,
`filename`; **not** `library`, `face`, `slot`. No caller calls `clear()` or assigns a Fonthandler.

## Findings

- **S01 medium** — confirmed: it owns two FreeType handles and writes a destructor and a copy constructor, no
  assignment (FO2).
- **L13** — `exit(1)` in `init()` (FO3).
- **M05/M04** — C casts, `NULL`; `#define WIDTH 640`, `HEIGHT 480` unused; `strncpy` into a 2-byte buffer to print
  one char; `printf("%u")` for signed `FT_Int`s.
- **D01** — 12 of 15 public members undocumented; the source's doc blocks name parameters that do not exist
  (`*text`, `textLength`).

| id | where | what |
| --- | --- | --- |
| FO1 | `cpp:62-68` | `clear()` frees the face and the library but keeps the pointers: the destructor after an explicit `clear()` frees them again. |
| FO2 | `h:9-38` | no copy assignment: the implicit one copies the handles, and both objects' destructors free them. |
| FO3 | `cpp:38-60` | a font file that is missing or unreadable ends the program: three errors printed, `exit(1)` — before `main` for the static `stdFont`, which is why test binaries die outside `bin/`. |
| FO5 | `cpp:143-144` | `getImgDim` adds the pen's y, in 1/64 pixel, to heights in pixels: a non-zero `startPosY` makes the height 64× too large. Every caller passes 0. |
| FO9 | `cpp:26-31` | the copy constructor reloads the source's file: for a font never loaded that is the empty name, and `init()` calls `exit(1)`. |

## Plan

| # | Change | Behaviour | Pass |
| --- | --- | --- | --- |
| 1 | tests with `../data/Roboto-Regular.ttf` (run in `bin/`, as `make check`): load, measure, print, `setCharSize`, the copy; FO1–FO9 skipped | — | tests |
| 2 | FO1, FO3, FO9, FO2, FO5 as decided | changed | fix |
| 3 | the handles in `unique_ptr`s with FreeType's deleters, private; `slot` gone (it is `face->glyph`); copy by reloading, moves, copy-and-swap; default member initializers | preserved (after the fixes) | A |
| 4 | the two identical pen setups → one; casts; `nullptr`; `const` | preserved | C |
| 5 | errors through `PRINTERR`; the unused macros, `strncpy`, `math.h` out; guard | preserved | D |
| 6 | `\file`, class block (the image's row order, units: points at 100 dpi, 26.6 pen), every member | — | E |
| 7 | contract tests | — | F |

## Decisions (asked 2026-09-28, answered)

1. FO1/FO2, FO9 and FO5 fixed.
2. FO3: a missing or unreadable font is reported through `PRINTERR` and leaves the Fonthandler unloaded — it
   measures every text as the empty text and draws nothing — instead of ending the program.

## Risks

- Every menu, label and overlay text goes through `printTextToImage`: a hash over rendered images of several
  texts and sizes checks each pass bit for bit.
