# Refactoring plan: src/pfssSolutionInfo

Files: `src/pfssSolutionInfo.h`, `src/pfssSolutionInfo.cpp`. Classes: PFSSsolutionInfo.
Snapshot `before` taken 2026-10-04T12:51:21 @ 7c2b334 (dirty tree: 1 files).

| | before |
| --- | ---: |
| audit score (high / medium / low) | 34 (0 / 9 / 16) |
| public members documented | 25 / 28 |
| compiler warnings in the target files | 24 |
| clang-tidy diagnostics | 39 |
| doxygen warnings | 22 |
| tests referencing the unit | tests/test_XuBorovskyCompare.cpp:16, tests/test_euv.cpp:203, tests/test_filenames.cpp:11, tests/test_footpointData.cpp:9, (tests/test_probePI.cpp: the scratch probe, deleted) |

Call sites: 20 files - the solution, the maps and their drawing, footpointData, filenames, the analyses; their tests
use the constructor. **Live, not at start:** the solutions load on demand, neither scene's start reads one. The record
is embedded in the map files (`MagMapping::exportBinary`, `magMapping.cpp:339`): its layout stays. `init` is called
from `filenames.cpp:477` and four times from `pfssSolution.cpp`; `initNULL` and `clear` from nowhere; the comparison
operators from nowhere. `footpointData` writes `toString()` into its record lines: its format stays.

## Findings that decide the plan

Run in a scratch probe before the gate.

- **PI1, the default leaves three fields unset** (`cpp:124-137`): `model`, `group` and `solutionSteps` - the probe's
  0xABABABAB through; UBSan stops at reading the model ("not a valid value for type 'modelID'").
- **PI2, the copies leave out `solutionSteps`** (`cpp:31-66`): the copy constructor leaves it unset, the assignment
  keeps the target's (5 for 1234) - though the binary record writes and reads it.
- **PI3, a record read back loses its float size** (`cpp:183-185`): `importBinary` reads it into a local, the member
  stays as it was - 0 for 8.
- **PI4, the record writes its floats at `sizeofFloat` bytes of a double** (`cpp:168-169`): with 4, the low half of
  each double - `rss` 1.74e9 reads back 9.86e-32, `ell` 1.25 reads 0; with 0, a default info's, nothing: its 137
  bytes cannot be read back. Every solution here is made with `sizeof(hcFloat)`.
- **PI5, a record cut short reads as whole** (`cpp:180-202`): no stream state is checked and SynopticInfo's result
  is dropped - 8 of the 153 cuts (from 145 bytes: the last two fields) read as a whole record (AC17's, ST13's bug).
- **PI6, equal and greater at once** (`cpp:68-122`): `==` compares neither the method nor the model, group or float
  size; `>` orders by the method - two infos differing only in it are `==` and `>`, and `<` (not greater, not equal)
  says neither. Nothing uses the comparisons.
- **PI7, `dump` leaves cout left-aligned** (`cpp:227`, IN14's).
- **The read deletes a `new double` through a `char *`** (`cpp:186`, `:200`) - ASan's new-delete-type-mismatch; pass B
  reads into a double. SynopticInfo's `importBinary` does the same first (`synPhotMagfield.cpp:119-125`, and
  `MagMapping::importBinary`): tests that read a record skip under ASan until those units are done - recorded open.

**Structure:** initNULL/init/clear; a hand-written copy and assignment through C casts; three non-const comparisons;
a `typedef uint` and an unused boost/regex with its `using namespace`. 24 warnings, 22 doxygen.

## Decided at the gate (2026-10-04)

- **Fixed**, each its own commit with its test failing first: the defaults and copies (PI1, PI2), the order (PI6),
  `dump`'s cout (PI7).
- **Deferred, explained on two pages as asked - the problem and its solution:** the binary record (PI3, PI4, PI5),
  `binary-record.pdf`. Pinned by tests, marked where it acts.

## Plan

| # | Findings | Change | Behaviour | API / call sites | Pass |
| --- | --- | --- | --- | --- | --- |
| 1 | T01 | characterization tests: construction, copies, the record's round trip and its layout, toString, dump, the order | - | - | tests |
| 2 | asked | the fixes chosen at the gate, each its own commit, test first | changed | - | fix |
| 3 | S01, S03, S07 | rule of zero, default member initialisers; initNULL and clear out, init kept; const comparisons | preserved | pair only | A |
| 4 | M02 | the read into a double; no C casts | preserved | - | B |
| 5 | C01 | const | preserved | - | C |
| 6 | L | the typedef, boost and the C casts out | preserved | - | D |
| 7 | D01 | the class, its record's layout, its members' units | - | - | E |
| 8 | T | the contract | - | - | F |

## Questions for the user

- Which fixes: the defaults and copies, the record, the order, cout - asked and decided.
