# Refactored: engine/applicationManager

## engine/applicationManager — before → after

| | before | after |
| --- | ---: | ---: |
| audit score | 3 | 2 |
| high / medium / low | 0 / 1 / 1 | 0 / 1 / 0 |
| public members documented | 17 / 17 | 17 / 17 |
| compiler warnings (target files) | 0 | 0 |
| compiler warnings (other headers) | 4 | 4 |
| clang-tidy diagnostics | 0 | 0 |
| doxygen warnings | 2 | 2 |
| tests referencing the unit | 2 | 2 |

before: 2026-10-12T16:40:08 @ a6eefcb (dirty tree: 17 files)
after: 2026-10-12T16:40:46 @ 24762b8 (dirty tree: 16 files)

### Audit findings by id

| id | before | after |
| --- | ---: | ---: |
| C01 | 1 | 1 |
| D05 | 1 | 0 |

### Compiler warnings in the target files: 0 fixed, 0 new, 0 unchanged

### doxygen by category

| category | before | after |
| --- | ---: | ---: |
| config | 2 | 2 |

## What changed, by pass

The applications stacked - shown or hidden, drawn bottom first, each event offered to the topmost first - written
during the run (level 9), tested then (tests/test_applicationManager.cpp, 9), documented, warning-free; never a unit
of its own. Read in full.

- **E** (`24762b8`): the four deleted special members shared one brief (D05); each now says its own reason.

## API changes and the call sites updated

None.

## Behaviour changes (each one deliberate)

None.

## Deliberately left, with reason

- **C01 `shownFlag()` const**: it hands out a writable pointer to a member, for the menu's checkbox - not const.
- **The 4 warnings in other headers**: hcDObjectND.h's and hcStarSystem.h's -Woverloaded-virtual, as recorded in their
  units.

## Verification

- doxy_check 0 besides the Doxyfile's notices; `make -j16`; test_applicationManager 9 passed; the full suites at the
  batch's end.

## Commits

`24762b8`.
