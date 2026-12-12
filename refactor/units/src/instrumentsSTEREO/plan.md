# Refactoring plan: src/instrumentsSTEREO

Files: `src/instrumentsSTEREO.h`, `src/instrumentsSTEREO.cpp`. Classes: ObsSTEREO_PLASTIC_1min, ObsSTEREO_MAG_1min, InstSTEREO_PLASTIC_1min, InstSTEREO_MAG_1min.
Snapshot `before` taken 2026-10-04T00:59:03 @ f452886.

| | before |
| --- | ---: |
| audit score (high / medium / low) | 65 (1 / 18 / 24) |
| public members documented | 4 / 38 |
| compiler warnings in the target files | 43 |
| clang-tidy diagnostics | 201 |
| doxygen warnings | 46 |
| tests referencing the unit | none |

Call sites: **parked** - STEREO A's and B's crafts are commented out in scene 2 (`interpMagField.cpp:319-321`), so
their PLASTIC and MAG instruments (`:377-395`) are never made; XuBorovskyCompare's batch analysis reads them
(`interpMagField.cpp:1306-1318`), after `exit(1)`. instrument's compilations read their records through
`newObservation()`. Commented out in the pair: the UCLA plasma record and instrument (another data source), an older
MAG reader (another file format), and `unpackPlasticFiles`, which needs a class that no longer exists - its
declaration in the header is live, its definition commented.

## Findings that decide the plan

Run in a scratch probe before the gate (SPICE's kernels loaded: PLASTIC's records go through HEEQ2HAE).

- **ST2 + ST5, averages count a missing value as 0** (PLASTIC `cpp:89-111`, MAG `:413-431`): their `+=` sums plainly,
  where the bases' and ACE's make a sum with a missing value missing. One present and one missing density average to
  2.5e6 for 5e6; |B| to 1.5e-9 T for 3e-9.
- **ST11, a short line is a record** (`:32`, `:338`): the check asks strParser for an empty field, which it never
  gives (UL15's bug) - and PLASTIC checks field 17 but reads to 39, MAG checks 14 and reads to 24. A 20-field PLASTIC
  line made a record at the origin, its velocity turned in a meaningless frame; a 16-field MAG line a record without
  a field.
- **ST6, one bad time stops the MAG load** (`:888-892`): a line without a valid time of day returns from the loader -
  the probe's file of two records and a bad line between loaded one.
- **The patterns of the other units:** a default MAG record leaves `b_abs` uninitialised (UL1's bug); the
  instruments' copies print "not implemented", the assignment copies nothing (UL14's); `+=` of another kind
  dereferences a null (UL18's); the dumps leave cout left-aligned (IN14's, recorded); a record cut in its own values
  reads as whole (AC17's - here fixed with the rest, not deferred, if chosen).

**Structure:** hand-written copies; atof/strtol; the loaders one loop twice, regexes per file and per line; commented
code (debug prints, the parked parts); a declared but undefined `unpackPlasticFiles`. 43 warnings; 46 doxygen.

## Decided at the gate (2026-10-04)

- **Refactored**, though parked.
- **Fixed**, each its own commit with its test failing first: the defaults (MAG's `b_abs`), the instruments' copies,
  `+=` of another kind, the dumps' cout alignment.
- **Deferred, each explained on two pages as asked:** ST2 + ST5 (`averages-with-gaps.pdf`: a bin with k of n samples
  missing comes out k/n low), ST11 + ST6 (`short-lines-and-bad-times.pdf`: short lines read as records, one bad time
  ends MAG's load), the cut records - **ST13** (`cut-records.pdf`: every cut of a PLASTIC record from 112 bytes on, of
  a MAG record from 52, reads as whole).
- **The commented-out parked parts kept**, each marked with a line saying what it is: the UCLA record and instrument,
  the older MAG reader, unpackPlasticFiles and its declaration.

## Plan

| # | Findings | Change | Behaviour | API / call sites | Pass |
| --- | --- | --- | --- | --- | --- |
| 1 | T01 | characterization tests (SPICE for PLASTIC, skipped without) | - | - | tests |
| 2 | asked | the fixes chosen at the gate, each its own commit, test first | changed | - | fix |
| 3 | S01, S02 | rule of zero, explicit, default member initialisers | preserved | - | A |
| 4 | M | from_chars, make_unique, one loader | preserved | - | B, D |
| 5 | C | const | preserved | - | C |
| 6 | L | commented code per the gate, regexes once, PRINTERR | preserved | - | D |
| 7 | D01 | every class and member: the files' columns, units, frames | - | - | E |
| 8 | T | the contract | - | - | F |

## Questions for the user

- Refactor or go; which fixes; the commented-out parked parts - asked.
