# Refactoring plan: src/helioMagfield

Files: `src/helioMagfield.h`, `src/helioMagfield.cpp`. Classes: HelioMagfield.
Snapshot `before` taken 2026-10-10T20:54:46 @ d6da312.

| | before |
| --- | ---: |
| audit score (high / medium / low) | 33 (1 / 8 / 12) |
| public members documented | 12 / 21 |
| compiler warnings in the target files | 21 |
| clang-tidy diagnostics | 72 |
| doxygen warnings | 21 |
| tests referencing the unit | none |

Call sites (`usages.py`): 16 files - the star system (hcStarSystem, hcSSObjects) and scene 2 own one; DPFSSsolution,
carRotInfo, euv, interpMagField, pfssSolution(_batches) and visMagfield refer to it; three tests mention it. Nothing
but VisMagfield's own exiting constructors (parked) uses its default constructor.

## Findings that decide the plan

Read in full; a scratch probe (deleted) built one in a scratch work folder under a GL context.

- **HM1, the constructors that end the program** (`helioMagfield.cpp:22-57`): the default constructor, the copy
  constructor and the assignment print "must not be used" and `exit(1)`. Deleted, only visMagfield.cpp:23 and :31 -
  VisMagfield's own default and copy constructors, which exit too - fail to build.
- **HM2, toggleSolutions leaks** (`:171-173`): two `new[]` arrays never freed - 72 bytes on every toggle (LSan).
- **HM4, a rotation with only another instrument's solution** (`:147-156`, `:254`): the fallback knows WSO, KPVT,
  GONG, MDI and HMI; for a rotation whose only solution is a daily MDI (or VER, or own) map it returns
  `&solutions[0]` - the probe showed CR 2065's solution for CR 2066 (and slot 0 may be empty).
- **HM5, the superconfig's last line** (`:129-133`): `while(config >> fn) { if(config.eof()) break; ...}` drops
  the last entry when the file does not end with a newline (probe: the second of two never tried). The shipped
  superconfig ends with one.
- **Parked:** batchRotationComputing's code after its `return` (the timing print included) and its commented blocks;
  control() is empty. VisMagfield (the other user of the default constructor) is parked.

**Structure:** initNULL/clear/init; a public `init`; raw `activeSolutionPtr` (a view into `solutions`, which owns);
`NULL`; printf/cout; the `workDir` parameter shadowing the member; a TODO with a profanity in init.

## Plan

| # | Findings | Change | Behaviour | API / call sites | Pass |
| --- | --- | --- | --- | --- | --- |
| 1 | T01 | characterization (HeadlessGL): a work folder made with its output folder; the Sun's planet; the superconfig read (a scratch dirData); the active solution by date and preference; toggling; CR 2066's real solution when the data is there | - | - | tests |
| 2 | HM1 | the three deleted; VisMagfield's two exiting constructors deleted with them | changed | visMagfield.cpp (parked) | fix |
| 3 | HM2 | std::array for the two lists | changed | - | fix |
| 4 | HM4 | the fallback takes the rotation's own solutions of any instrument; none: no active solution | changed | - | fix |
| 5 | HM5 | every entry read | changed | - | fix |
| 6 | S07 | default member initialisers; initNULL gone; init private if nothing outside calls it | preserved | - | A |
| 7 | - | `new` -> make_unique for the loaded solution; nullptr | preserved | - | B |
| 8 | - | const members and locals | preserved | - | C |
| 9 | - | PRINTERR/PRINTMSG, the TODO, the parked code marked, shadowing | preserved | - | D |
| 10 | D01 | \file, the class, every member | - | - | E |
| 11 | - | strict warnings (21), the contract | - | - | F |

## Behaviour changes proposed

HM1, HM2, HM4, HM5 as above.

## Questions for the user

- Which of HM1, HM2, HM4, HM5 to fix (HM1 touches parked VisMagfield's two exiting constructors).
- The parked batch code after the return: refactor or go.

## Risks

- Scene 2 owns one: the smoke runs (with and without key I) cover its load and draw.
