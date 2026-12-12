# Refactored: src/carRotInfo

## src/carRotInfo — before → after

| | before | after |
| --- | ---: | ---: |
| audit score | 80 | 24 |
| high / medium / low | 3 / 21 / 23 | 0 / 6 / 12 |
| public members documented | 31 / 66 | 57 / 57 |
| compiler warnings (target files) | 18 | 0 |
| compiler warnings (other headers) | 0 | 0 |
| clang-tidy diagnostics | 116 | 22 |
| doxygen warnings | 63 | 2 |
| tests referencing the unit | 0 | 1 |

before: 2026-10-03T17:48:13 @ bcb2d96
after: 2026-10-03T18:13:31 @ e77cb20

### Audit findings by id

| id | before | after |
| --- | ---: | ---: |
| C01 | 3 | 2 |
| C03 | 1 | 0 |
| C05 | 3 | 3 |
| D01 | 3 | 0 |
| D03 | 0 | 2 |
| D04 | 1 | 0 |
| D05 | 1 | 1 |
| L01 | 1 | 1 |
| L04 | 1 | 0 |
| L13 | 1 | 0 |
| M01 | 2 | 0 |
| M02 | 1 | 1 |
| M03 | 1 | 0 |
| M04 | 1 | 0 |
| M07 | 1 | 0 |
| M08 | 1 | 0 |
| M09 | 1 | 1 |
| S01 | 3 | 0 |
| S02 | 2 | 0 |
| S03 | 6 | 1 |
| S04 | 3 | 0 |
| S07 | 3 | 3 |
| S08 | 3 | 0 |
| S09 | 3 | 3 |
| S10 | 1 | 1 |
| T01 | 1 | 0 |

### Compiler warnings in the target files: 6 fixed, 0 new, 0 unchanged

**fixed**
- `src/carRotInfo.cpp:98` declaration of ‘CRnum’ shadows a member of ‘crInfo’ [-Wshadow]
- `src/carRotInfo.cpp:530` conversion to ‘int’ from ‘uint’ {aka ‘unsigned int’} may change the sign of the result [-Wsign-conversion]
- `src/carRotInfo.cpp:463` unused parameter ‘other’ [-Wunused-parameter]
- `src/carRotInfo.cpp:463` base class ‘class crInfo’ should be explicitly initialized in the copy constructor [-Wextra]
- `src/carRotInfo.cpp:521` use of old-style cast to ‘class crInfo*’ [-Wold-style-cast]
- `src/carRotInfo.cpp:546` conversion to ‘uint’ {aka ‘unsigned int’} from ‘int’ may change the sign of the result [-Wsign-conversion]

### clang-tidy by check

| check | before | after |
| --- | ---: | ---: |
| cppcoreguidelines-avoid-magic-numbers | 21 | 7 |
| modernize-use-nullptr | 27 | 0 |
| cppcoreguidelines-owning-memory | 13 | 1 |
| bugprone-derived-method-shadowing-base-method | 7 | 6 |
| misc-const-correctness | 3 | 6 |
| cppcoreguidelines-pro-bounds-array-to-pointer-decay | 8 | 0 |
| readability-make-member-function-const | 6 | 1 |
| cppcoreguidelines-pro-type-member-init | 6 | 0 |
| cppcoreguidelines-narrowing-conversions | 5 | 0 |
| bugprone-unchecked-string-to-number-conversion | 3 | 0 |
| modernize-avoid-c-arrays | 3 | 0 |
| cppcoreguidelines-special-member-functions | 3 | 0 |
| google-explicit-constructor | 2 | 0 |
| misc-unused-parameters | 2 | 0 |
| google-build-using-namespace | 1 | 1 |
| modernize-return-braced-init-list | 1 | 0 |
| bugprone-copy-constructor-init | 1 | 0 |
| cppcoreguidelines-init-variables | 1 | 0 |
| clang-analyzer-security.ArrayBound | 1 | 0 |
| readability-convert-member-functions-to-static | 1 | 0 |
| cppcoreguidelines-explicit-virtual-functions,modernize-use-override | 1 | 0 |

### doxygen by category

| category | before | after |
| --- | ---: | ---: |
| config | 2 | 2 |
| incomplete | 28 | 0 |
| undocumented | 33 | 0 |

## What changed, by pass

**crInfo, crInfoList, crListElement**: Carrington rotations - their start dates (a static table from
config/crlist), a rotation's record (SynopticInfo's and PFSSsolutionInfo's base), and scene 2's list of rotations
with the solutions filed under each. Live.

- **Gate** (in `e6d9dbc`'s plan): CR1, CR3, CR5, CR4 fixed; the arrays' API kept - vectors inside, the pointers and
  counts as views, the linked list, copies deleted; the default record's lookup of rotation 0 kept (not chosen).
- **Tests** (`e6d9dbc`), 0 -> 15: the table against crlist's own calendar column and hcDate's Carrington count; a
  record, its comparisons, its binary layout; the list; pinned: OWN counted as HMI's, the last rotation outside the
  list, copies that exit(1), an unloaded table.
- **CR1** (`0a4e7e7`): an own solution counted as own - it was counted in `numHMI`, and one after an HMI solution
  read through a null pointer (SIGSEGV).
- **CR3** (`7d60903`): a blank line in crlist no longer overflows the table (the first pass counts records).
- **CR5** (`30d7527`): a cleared table is unloaded - count 0, pointers null; `getCRnumber` of an unloaded table
  reports instead of reading a null pointer.
- **CR4** (`28ec18c`): dates in the list's last rotation (2172) are 2172's, not INT_MAX.
- **A** (`724a9ed`): crInfo by the rule of zero; the list's and element's copies deleted (they called `exit(1)`);
  default member initialisers; explicit constructors.
- **B** (`e103820`): vectors behind the table's and each element's arrays, the public pointers and counts views;
  the loader on strings and `from_chars`; `make_unique` released into the owning chain; `nullptr`.
- **C** (`70a788e`): comparisons, `exportBinary`, `dump` const; `[[nodiscard]]`; locals const.
- **D** (`3ee173d`): one lookup for start and stop; `getCRnumber` linear instead of quadratic (it searched the table
  for every rotation it stepped over); PRINTERR; moves deleted with the copies.
- **CR6** (`e0e383c`): `crInfo::dump()` no longer leaves `cout` left-aligned (as IS2). Found in pass D.
- **E** (`16e306f`): `\file`, the three classes, the binary layout, the table's columns; doxy_check 0.
- **F** (`e77cb20`): the contract - values, views through a thousand appends, reloading, clearing. 20 tests.

## API changes and the call sites updated

- **None for callers**, as decided: the public pointers, counts, `first`/`last`/`prev`/`next`, `initNULL`/`init`/
  `clear` stay.
- **Deleted:** the list's and element's copies (they called `exit(1)`) and moves; `addElementToArray` (no caller).
- **const / `[[nodiscard]]`** on the comparisons, `exportBinary`, the dates, `getCRnumber`, `getcrListElement`.
- **`explicit`** constructors of crInfo and crListElement.

## Behaviour changes (each one deliberate)

- **CR1:** own solutions are counted as own; HMI's count is HMI's.
- **CR3:** a blank line in crlist loses no rotation and overflows nothing.
- **CR5:** after `clearStaticMembers()` the table reads as unloaded; `getCRnumber` of an unloaded table reports and
  gives INT_MIN.
- **CR4:** a date in rotation 2172 is 2172's.
- **CR6:** `crInfo::dump()` restores `cout`'s flags and fill.
- **`getCRnumber`** is linear in the table, not quadratic - the same answers.
- **The reports** go to stderr through PRINTERR and name the rotation or date.

## Deliberately left, with reason

- **Two-phase `initNULL`/`init`/`clear`** (S07 x3): SynopticInfo calls crInfo's by name; the API kept as decided.
- **Public data** (S09): the pointers, counts and links, kept as decided.
- **The static table** (S10): the program's one rotation list; the API kept.
- **Five comparisons** instead of `<=>` (S03): SynopticInfo calls `crInfo::operator>` and `<` by name.
- **`getcrListElement` non-const** (C01): it hands out the list's elements to change; `appendObservatory` appends.
- **`[[nodiscard]]` on the I/O and appends** (C05): their callers ignore the results today (SynopticInfo's I/O,
  helioMagfield.cpp:109) - their units'.
- **The default record still looks up rotation 0**, and reports when the table is not loaded - the other option.
- **clang-tidy, 22:** PRINTERR's `mess`; the table's field indices and `dump`'s widths; `getcrListElement`'s const;
  the owning list's `delete`; crListElement's `clear`/`initNULL` hiding crInfo's (kept API).

## Verification

- full build: `make -j16`, 0 errors; the pair 0 warnings with the strict set (18 before); doxygen 0 but config.
- tests: test_carRotInfo 20, plain and under ASan/UBSan.
- `make check`: 73 of 73 binaries, 1509 tests; `make check-asan`: 73 of 73, 1499, no report.
- `tools/genmakedeps.py --check`: up to date. Scene 2 starts, no rotation reported, its frame pixel-identical to level 10's end.

## Commits

`e6d9dbc` tests, `0a4e7e7` CR1, `7d60903` CR3, `30d7527` CR5, `28ec18c` CR4, `724a9ed` A, `e103820` B, `70a788e` C,
`3ee173d` D, `e0e383c` CR6, `16e306f` E, `e77cb20` F, and the record.
