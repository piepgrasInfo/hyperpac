# Refactoring plan: src/footpointData

Files: `src/footpointData.h`, `src/footpointData.cpp`. Classes: FootpointData.
Snapshot `before` taken 2026-10-03T12:55:03 @ 9433a24.

| | before |
| --- | ---: |
| audit score (high / medium / low) | 41 (1 / 13 / 10) |
| public members documented | 0 / 30 |
| compiler warnings in the target files | 31 |
| clang-tidy diagnostics | 77 |
| doxygen warnings | 33 |
| tests referencing the unit | none |

Call sites: `src/pfssSolution.{h,cpp}` only - the EUV footpoint analysis makes a record (`:661`), reads and
rewrites the record file (`insertFootpointData`, `:509-533`, GUI only). `clearDuplicateEntriesFromFootpointFile`
has no caller; `sortFootpointFile` is defined empty and declared nowhere.

## Findings that decide the plan

- **FD1, a line that is no record is written back as a default one** (`src/footpointData.cpp:20`): the file is
  read line by line into records, and a line that does not parse - a blank line, a damaged record - becomes a
  record of defaults ("WUNKNOWN 0000 ...", reported only if not blank) and is written back as such: the damaged
  line's data are gone, a record of nothing takes its place. Pinned by `ABlankLineBecomesADefaultRecord`.
  pfssSolution's `insertFootpointData` reads the file the same way (its unit, BUGS.md).
- **FD2, the line holds neither the model nor the group** (`:282-285`): the solution's part of the line is
  `PFSSsolutionInfo::toString()`'s ten fields, and the reader sets MODEL_PFSS and GROUP_KIEL: a CSSS solution's
  record reads back as PFSS. Nor the daily ID. Fixing it changes the line's format, which PFSSsolutionInfo writes.
- **The comparisons:** `==` is the record's key - solution, map, threshold, wavelength, with 1E-6 tolerances - and
  ignores the results; `>` compares exactly, `<` is `!(> || ==)`. All five non-const. Kept as they are (the
  sorted files' order), made const.
- **Structure:** `initNULL()` and a copy constructor and assignment that copy every member: the rule of zero does
  it; `fromString` returns nothing, so no reader can tell a record from a damaged line; 95 local strings, one per
  field, and `atoi`/`atof`; a 16-parameter constructor taking statistics by value; `typedef unsigned int uint`
  again (hcTools.h has it).
- **`clearDuplicateEntriesFromFootpointFile`** makes its records with `new` into an owning sorted list; compares
  every pair, O(n^2); removes the file before writing it again.
- **Parked:** `clearDuplicateEntriesFromFootpointFile` (no caller) and `sortFootpointFile` (empty, undeclared).
- **For src/pfssSolution:** `insertFootpointData` removes matching records in a forward loop without stepping
  back - the record after a removed one is skipped; a record made in memory and one read back may differ in
  their source surface or ellipticity's last digits (written with four decimals), so `==` misses them and the
  file collects duplicates - which is what `clearDuplicateEntriesFromFootpointFile` clears.
- **Audit:** S01/S02/S03/S07/C01 (passes A, C), M02 (B), D01/D04 (E), T01 (tests). 31 warnings: 15
  sign-conversion (`atoi`), 14 shadow (the constructor's parameters), 1 unused (`sortFootpointFile`'s).

## Decided at the gate (2026-10-03)

- **FD1 fixed, nothing lost:** a blank line is skipped; a damaged line is reported and written back unchanged,
  after the sorted records.
- **FD2 deferred** to src/pfssSolutionInfo, whose `toString()` writes the line's solution part (BUGS.md).
- **Both parked functions kept:** `clearDuplicateEntriesFromFootpointFile` refactored; `sortFootpointFile`, empty
  and undeclared, written - the file's records sorted, as the clearing does without clearing - and declared.

## Plan

| # | Findings | Change | Behaviour | API / call sites | Pass |
| --- | --- | --- | --- | --- | --- |
| 1 | T01 | tests: a record, its line and reading back, the key and the order, the file cleared | — | — | tests |
| 2 | FD1 | blank lines skipped, damaged lines kept verbatim after the records | **changed** | — | fix |
| 2a | parked | `sortFootpointFile` written and declared | **new** | new declaration | own commit |
| 3 | S01, S07, S02 | default member initialisers, the rule of zero; `explicit` line constructor | preserved | — | A |
| 4 | M02 | the line read into its fields once, the statistics from slices; `from_chars` for `atoi`/`atof`; the file's records in a vector | preserved | — | B |
| 5 | S03, C01 | the comparisons const; parameters by const reference; `[[nodiscard]]` | preserved | the constructor's statistics by const reference (pfssSolution.cpp:661 unchanged) | C |
| 6 | L | PRINTERR; the `typedef`; includes; the parked parts as decided | preserved | — | D |
| 7 | D01, D04 | `\file`, the class (the line's 130 fields), every member | — | — | E |
| 8 | T | the contract | — | — | F |

## Deferred, with reason

- **FD2**, as decided: the line's solution part is PFSSsolutionInfo's.
- **pfssSolution's `insertFootpointData`:** its unit (BUGS.md).

## Risks

- Record files written by the old code must read the same: the round-trip tests read lines the old `toString()`
  wrote, pinned before the first edit.
