# Refactored: src/footpointData

## src/footpointData — before → after

| | before | after |
| --- | ---: | ---: |
| audit score | 41 | 17 |
| high / medium / low | 1 / 13 / 10 | 0 / 6 / 5 |
| public members documented | 0 / 30 | 28 / 28 |
| compiler warnings (target files) | 31 | 0 |
| compiler warnings (other headers) | 0 | 0 |
| clang-tidy diagnostics | 77 | 35 |
| doxygen warnings | 33 | 2 |
| tests referencing the unit | 0 | 1 |

before: 2026-10-03T12:55:03 @ 9433a24
after: 2026-10-03T13:33:32 @ ac97e84 (dirty tree: 6 files)

### Audit findings by id

| id | before | after |
| --- | ---: | ---: |
| C01 | 1 | 1 |
| C02 | 1 | 0 |
| C05 | 1 | 0 |
| D01 | 2 | 0 |
| D04 | 1 | 0 |
| L01 | 1 | 1 |
| L04 | 1 | 1 |
| L08 | 1 | 0 |
| L10 | 2 | 2 |
| M02 | 1 | 0 |
| S01 | 1 | 0 |
| S02 | 1 | 0 |
| S03 | 6 | 6 |
| S04 | 1 | 0 |
| S07 | 1 | 0 |
| S08 | 1 | 0 |
| S09 | 1 | 1 |
| T01 | 1 | 0 |

### Compiler warnings in the target files: 17 fixed, 0 new, 0 unchanged

**fixed**
- `src/footpointData.cpp:30` C++20 says that these are ambiguous, even though the second is reversed: 
- `src/footpointData.cpp:51` unused parameter ‘fn’ [-Wunused-parameter]
- `src/footpointData.cpp:101` declaration of ‘ratioOC’ shadows a member of ‘FootpointData’ [-Wshadow]
- `src/footpointData.cpp:101` declaration of ‘ratioRand’ shadows a member of ‘FootpointData’ [-Wshadow]
- `src/footpointData.cpp:101` declaration of ‘euvNumInvalidPixels’ shadows a member of ‘FootpointData’ [-Wshadow]
- `src/footpointData.cpp:101` declaration of ‘euvNumPhi’ shadows a member of ‘FootpointData’ [-Wshadow]
- `src/footpointData.cpp:101` declaration of ‘euvNumTheta’ shadows a member of ‘FootpointData’ [-Wshadow]
- `src/footpointData.cpp:100` declaration of ‘wavelength’ shadows a member of ‘FootpointData’ [-Wshadow]
- `src/footpointData.cpp:100` declaration of ‘latThresh’ shadows a member of ‘FootpointData’ [-Wshadow]
- `src/footpointData.cpp:100` declaration of ‘mapMaxSinLat’ shadows a member of ‘FootpointData’ [-Wshadow]
- `src/footpointData.cpp:100` declaration of ‘mapNumPhi’ shadows a member of ‘FootpointData’ [-Wshadow]
- `src/footpointData.cpp:100` declaration of ‘mapNumTheta’ shadows a member of ‘FootpointData’ [-Wshadow]
- `src/footpointData.cpp:99` declaration of ‘statsRandMean’ shadows a member of ‘FootpointData’ [-Wshadow]
- `src/footpointData.cpp:99` declaration of ‘statsClosed’ shadows a member of ‘FootpointData’ [-Wshadow]
- `src/footpointData.cpp:99` declaration of ‘statsOpen’ shadows a member of ‘FootpointData’ [-Wshadow]
- `src/footpointData.cpp:98` declaration of ‘statsFoot’ shadows a member of ‘FootpointData’ [-Wshadow]
- `src/footpointData.cpp:293` conversion to ‘uint’ {aka ‘unsigned int’} from ‘int’ may change the sign of the result [-Wsign-conversion]

### clang-tidy by check

| check | before | after |
| --- | ---: | ---: |
| cppcoreguidelines-avoid-magic-numbers | 19 | 31 |
| bugprone-unchecked-string-to-number-conversion | 32 | 0 |
| cppcoreguidelines-prefer-member-initializer | 16 | 0 |
| cppcoreguidelines-pro-type-member-init | 3 | 0 |
| misc-const-correctness | 1 | 1 |
| google-build-using-namespace | 1 | 1 |
| modernize-return-braced-init-list | 0 | 1 |
| performance-unnecessary-value-param | 1 | 0 |
| performance-enum-size | 0 | 1 |
| cppcoreguidelines-special-member-functions | 1 | 0 |
| google-explicit-constructor | 1 | 0 |
| modernize-use-nodiscard | 1 | 0 |
| modernize-use-using | 1 | 0 |

### doxygen by category

| category | before | after |
| --- | ---: | ---: |
| config | 2 | 2 |
| stale-doc | 1 | 0 |
| undocumented | 30 | 0 |

## What changed, by pass

**FootpointData**: one record of pfssSolution's EUV footpoint analysis - what was compared, the brightness found -
written as a 130-field line of a record file and read back; the file's clearing of duplicates and, now, sorting.

- **Gate** (in `d69d319`'s plan): FD1 fixed, damaged lines kept verbatim; FD2 deferred; both file functions kept,
  `sortFootpointFile` written.
- **Tests** (`d69d319`), 0 -> 12: a record, its line and reading it back, the key and the order, the file cleared
  and sorted, a blank line becoming a default record.
- **FD1** (`4a20560`): a blank line skipped, a damaged one reported and kept after the records; `fromString` says
  whether the line was a record.
- **`sortFootpointFile`** (`98530a3`): written - the records sorted, damaged lines kept after them - and declared;
  reading and writing a record file shared with the clearing.
- **A** (`9d6b0db`): default member initialisers for `initNULL()`; the rule of zero for the hand-written copies;
  the line's constructor explicit.
- **B** (`082d1a8`): the line read into one vector of fields instead of 130 named locals; the five statistics from
  their slices; `from_chars` for `atoi`/`atof`; `make_unique` released into the owning list.
- **C** (`a20b8ea`): const references, `[[nodiscard]]`. The comparisons stay non-const (PFSSsolutionInfo's are).
- **D** (`907c0ec`): the line's fields an enum of positions; the constructor initialising, its parameters no
  longer shadowing (14); PRINTERR; `std::isinf`; the second `uint` typedef gone.
- **E** (`e869780`): `\file`, the class - key, order, the 130 fields - every member; doxy_check 0.
- **F** (`196c50c`): a value; explicit; a line the old code wrote is written and re-read character for character;
  sorting is idempotent. 15 tests.

## API changes and the call sites updated

- **`fromString` returns whether the line was a record** (`[[nodiscard]]`); no caller outside the unit.
- **`sortFootpointFile` declared** (it was defined, empty, undeclared).
- **Gone:** `initNULL()`, the hand-written copy constructor and assignment (generated now); no caller outside.
- **The constructor** takes the solution and statistics by const reference; the line's constructor is explicit.
  pfssSolution.cpp:519 and :661 compile unchanged.

## Behaviour changes (each one deliberate)

- **FD1:** clearing a record file no longer turns a blank or damaged line into a default record; a damaged line is
  reported and kept, after the records.
- **`sortFootpointFile`** sorts; it did nothing.
- **A line that is no record** is reported through PRINTERR with its field count.

## Deliberately left, with reason

- **FD2**, deferred: the model, group and daily ID are not in the line - PFSSsolutionInfo's `toString()` (BUGS.md).
- **The comparisons, non-const** (S03, C01): PFSSsolutionInfo's are non-const; its unit first.
- **The 16-parameter constructor** (L10): the analysis's results, one call site.
- **Public data** (S09): a plain record, said in its doc.
- **"Duplicate data found!" and the dumps on stdout** (L04): the clearing's report of what it removes.
- **clang-tidy, 35:** the line's column widths and the percentiles' indices (the format); PRINTERR's `mess`;
  `using namespace std` in the source.
- **For pfssSolution** (BUGS.md): its random pixels outside the latitude band; `insertFootpointData`'s reading,
  removal loop and four-decimal mismatch.

## Verification

- full build: `make -j16`, 0 errors; the pair 0 warnings with the strict set (31 before); doxygen 0 but config.
- tests: test_footpointData 15, plain and under ASan.
- `make check`: 71 of 71 binaries, 1468 tests; `make check-asan`: 71 of 71, 1458, no report - at `196c50c`;
  `ac97e84` changed comments only (test_footpointData 15, plain and under ASan, and the build, again).
- `tools/genmakedeps.py --check`: up to date.

## Commits

`d69d319` tests, `4a20560` FD1, `98530a3` sortFootpointFile, `9d6b0db` A, `082d1a8` B, `a20b8ea` C, `907c0ec` D,
`e869780` E, `196c50c` F, `ac97e84` E's RecordFile, and the record.
