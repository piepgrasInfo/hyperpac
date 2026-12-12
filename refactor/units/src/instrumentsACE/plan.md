# Refactoring plan: src/instrumentsACE

Files: `src/instrumentsACE.h`, `src/instrumentsACE.cpp`. Classes: ObsACE_SWEPAM_full, ObsACE_SWESWI, ObsACE_MAG_4min, InstACE_SWEPAM_full, InstACE_SWESWI, InstACE_MAG_4min.
Snapshot `before` taken 2026-10-03T23:09:25 @ b1325ad.

| | before |
| --- | ---: |
| audit score (high / medium / low) | 93 (1 / 26 / 36) |
| public members documented | 29 / 75 |
| compiler warnings in the target files | 112 |
| clang-tidy diagnostics | 341 |
| doxygen warnings | 69 |
| tests referencing the unit | none |

Call sites: **parked** - scene 2 would mount SWESWI and MAG 4min on ACE (`interpMagField.cpp:422-423`), but ACE's
craft is commented out (`:325`), so nothing makes them; SWEPAM is commented out there too. XuBorovskyCompare reads
them (`interpMagField.cpp:1294`, the batch analysis), after `exit(1)` in `computeRotationsAndExit`. instrument's
compilations read their records through `newObservation()`. The audit's mediums are the structure (hand-written
copies, implicit constructors) and the docs.

## Findings that decide the plan

Run in a scratch probe before the gate (its output below; SPICE's kernels loaded, as GSE2HAE needs them).

- **AC1, the plasma records' velocity turned at 1977** (`cpp:71-74`, `:281-284`): SWEPAM's and SWESWI's records turn
  the RTN velocity at the craft's HAE position - GSE2HAE(posGSE, date) - before `date` is set: at the default date,
  1977-01-01, where the Earth is elsewhere. A record of 2007-07-02 stored (-78357, 392250, 20) m/s; at its own date
  the velocity is (70458, -393746, 7) - nearly opposite.
- **AC4, averaging divides the ACE epoch it never summed** (`:110`, `:142`): the epochs 100000 and 100060 average to
  50000.
- **AC17, a record cut short reads as whole** (`:181-201`, `:404-427`): the trailing raw reads are not checked - IN5's
  bug in these records.
- **AC8, a short line is a record** (`:33`, `:238`, `:482`): the check asks strParser for an empty field, which it
  never gives - UL15's bug.
- **AC-defaults:** a record made without a line (the compilation reader's) leaves its own fields uninitialised -
  SWESWI's two bool flags among them (UL1's bug).
- **AC10, the instruments' copies** print "ass operator not implemented", the assignment copies nothing (UL14's).
- **AC5, `+=` of another kind dereferences a null** (UL18's); **AC6, the dumps leave cout left-aligned** (recorded in
  BUGS.md by instrument's refactoring).

**Structure:** hand-written copies; SWEPAM and SWESWI one class twice (SWESWI adds three flags); the three loaders one
loop three times, a regex per file; atof/strtol; the -9999.9 fill values compared field by field; commented-out
code (the old sums, `spacecraft->getPos`); the plasma records write the speed base twice in their binary record (a
format kept: no bug, the compilations read it). 112 warnings; 69 doxygen.

## Decided at the gate (2026-10-04)

- **Refactored**, though parked.
- **Fixed**, each its own commit with its test failing first: AC8 + the defaults + AC10 (a short line, default
  records, the instruments' copies), AC5 + AC6 (`+=` of another kind, the dumps' cout alignment).
- **Deferred, each explained on two pages as asked:** AC1 (`velocity-at-1977.pdf`: measured over 180 months, the
  velocity's direction off by 91 degrees on average, 166.7 at worst, its length right) and AC4 + AC17
  (`epoch-and-cut-records.pdf`: a bin's epoch divided by its record count; every cut of a record from 112 bytes on
  read as whole).
- **Found by the characterization tests under UBSan, fixed as its own item and told - IN15:** instrument's
  ObservationVelocity, the second base of the plasma records, placed at offset 24 though its type needs 16 (IN12's
  kind); alignas(16) on it and its siblings, in src/instrument.h.

## Plan

| # | Findings | Change | Behaviour | API / call sites | Pass |
| --- | --- | --- | --- | --- | --- |
| 1 | T01 | characterization tests (SPICE's kernels, skipped without them) | - | - | tests |
| 2 | asked | the fixes chosen at the gate, each its own commit, test first | changed | - | fix |
| 3 | S01, S02 | rule of zero, explicit, default member initialisers; SWESWI on SWEPAM's parse | preserved | - | A |
| 4 | M | from_chars, make_unique, one loader | preserved | - | B |
| 5 | C | const | preserved | getPos const | C |
| 6 | L | commented code, regexes once, PRINTERR | preserved | - | D |
| 7 | D01 | every class and member: the files' columns, units, frames | - | - | E |
| 8 | T | the contract | - | - | F |

## Questions for the user

- Refactor or go (the unit is parked) - asked.
- Which fixes - asked.

## Risks

- GSE2HAE needs SPICE's kernels (data/kernels, not in git): the tests that make plasma records skip without them.
