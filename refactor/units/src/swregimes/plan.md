# Refactoring plan: src/swregimes

Files: `src/swregimes.h`, `src/swregimes.cpp`. Classes: SWstream, SWregime.
Snapshot `before` taken 2026-10-03T13:34:35 @ b09ef12.

| | before |
| --- | ---: |
| audit score (high / medium / low) | 51 (1 / 16 / 14) |
| public members documented | 3 / 22 |
| compiler warnings in the target files | 39 |
| clang-tidy diagnostics | 110 |
| doxygen warnings | 24 |
| tests referencing the unit | none |

Call sites: `src/XuBorovskyCompare.{h,cpp}` (a regime to include or exclude in the solar wind analyses, by
pointer and reference) and `src/interpMagField.cpp:1246-1248` - three regimes made after `exit(1)` in
`computeRotationsAndExit`, never reached. The lists (`../data/icme/`) are not in the repository. **Parked.**

## Findings that decide the plan

- **SW1, a copy copies nothing** (`src/swregimes.cpp:165-178`, `:238-252`): both classes' copy constructor and
  assignment print "ass op not implemented" and leave the copy as it was - a stream's dates default, its
  spacecraft uninitialised; a regime empty. Pinned by `ACopyCopiesNothing`. Every member is a value or an owning
  container that copies itself: the rule of zero copies correctly.
- **SW2, a line that is no stream** (`:21-163`, `:266-275`): the constructor returns early - an empty line, an
  unknown format, a bad time, an unknown STEREO spacecraft - and leaves `spacecraft` uninitialised, which
  `loadFile` then compares with the regime's: an indeterminate value read; a Cane-Richardson line with a bad
  time is an ACE stream of default dates, and is loaded.
- **SW3, "SC_NONE loads all" loads none** (`:226-235`, `:271`): the constructor's doc says to leave the spacecraft
  empty to load every stream; `loadFile` keeps only streams whose spacecraft equals SC_NONE - none
  (`NoSpacecraftLoadsNoStream`). Loading all mixes spacecraft, whose streams may overlap, which the hand-written
  binary search in `getStreamAt` (`:279-318`) assumes they do not.
- **`getStreamAt`** is right for streams that do not overlap: a test compares it with a linear search on 2000
  dates.
- **The rest:** `strtol` with an unused end pointer, three regexes compiled per line, `cerr`/`cout` with
  `__FILE__`, the spacecraft's name by a ternary chain (enum.h has the table), commented-out debug prints, a
  default argument that makes `SWstream()` report an empty line, `NULL`, non-const comparisons and `dump()`s.
- **Audit:** T01 (tests), S01/S03/S07 (A, C), M02 (B), D01 (E). 39 warnings, mostly sign-conversion (`strtol`).

## Decided at the gate (2026-10-03)

- **Refactored**, parked as it is.
- **SW1, SW2, SW3 fixed**, each in its own commit with its test failing first: copies copy (the rule of zero); a
  line that is no stream is reported and skipped; SC_NONE loads every spacecraft's streams, and `getStreamAt`
  becomes a plain search, right for overlapping streams.

## Plan

| # | Findings | Change | Behaviour | API / call sites | Pass |
| --- | --- | --- | --- | --- | --- |
| 1 | T01 | tests: the three formats, the comparisons, a list by spacecraft, the lookup against a linear search | — | — | tests |
| 2 | SW1-SW3 | as decided | **changed** | — | fix |
| 3 | S01 | the rule of zero; `explicit` line constructor | preserved after SW1 | — | A |
| 4 | M02 | `from_chars`; `make_unique` into the owning list; regexes compiled once | preserved | — | B |
| 5 | S03, C | comparisons and `dump()` const; const references; `[[nodiscard]]` | preserved | — | C |
| 6 | L | PRINTERR; the spacecraft's name from enum.h; commented code; `nullptr` | preserved | — | D |
| 7 | D01 | `\file`, the formats, both classes | — | — | E |
| 8 | T | the contract | — | — | F |

## Risks

- The lists are not here to read: the tests make lines in their formats from the parser itself and the papers'
  descriptions; a real list may hold variants the parser never saw.
