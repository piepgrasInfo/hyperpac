# Refactored: src/swregimes

## src/swregimes — before → after

| | before | after |
| --- | ---: | ---: |
| audit score | 51 | 6 |
| high / medium / low | 1 / 16 / 14 | 0 / 1 / 4 |
| public members documented | 3 / 22 | 15 / 15 |
| compiler warnings (target files) | 39 | 0 |
| compiler warnings (other headers) | 0 | 0 |
| clang-tidy diagnostics | 110 | 13 |
| doxygen warnings | 24 | 2 |
| tests referencing the unit | 0 | 1 |

before: 2026-10-03T13:34:35 @ b09ef12
after: 2026-10-03T15:15:08 @ 74b4c9d

### Audit findings by id

| id | before | after |
| --- | ---: | ---: |
| C01 | 2 | 1 |
| C02 | 2 | 0 |
| C05 | 1 | 1 |
| D01 | 4 | 0 |
| D04 | 1 | 0 |
| L01 | 1 | 1 |
| L04 | 1 | 0 |
| L05 | 1 | 0 |
| L09 | 1 | 1 |
| M02 | 1 | 0 |
| M04 | 1 | 0 |
| S01 | 3 | 0 |
| S02 | 2 | 0 |
| S03 | 6 | 0 |
| S04 | 2 | 0 |
| S09 | 2 | 2 |
| T01 | 1 | 0 |

### Compiler warnings in the target files: 4 fixed, 0 new, 0 unchanged

**fixed**
- `src/swregimes.cpp:151` conversion from ‘long int’ to ‘uint’ {aka ‘unsigned int’} may change value [-Wconversion]
- `src/swregimes.cpp:254` declaration of ‘filename’ shadows a member of ‘SWregime’ [-Wshadow]
- `src/swregimes.cpp:288` conversion to ‘int’ from ‘uint’ {aka ‘unsigned int’} may change the sign of the result [-Wsign-conversion]
- `src/swregimes.cpp:315` conversion to ‘uint’ {aka ‘unsigned int’} from ‘int’ may change the sign of the result [-Wsign-conversion]

### clang-tidy by check

| check | before | after |
| --- | ---: | ---: |
| misc-const-correctness | 44 | 8 |
| cppcoreguidelines-avoid-magic-numbers | 37 | 0 |
| readability-make-member-function-const | 6 | 0 |
| performance-inefficient-string-concatenation | 0 | 4 |
| performance-unnecessary-value-param | 3 | 0 |
| google-explicit-constructor | 2 | 0 |
| cppcoreguidelines-prefer-member-initializer | 2 | 0 |
| modernize-use-nullptr | 2 | 0 |
| google-build-using-namespace | 1 | 1 |
| cppcoreguidelines-pro-type-member-init | 2 | 0 |
| readability-container-size-empty | 2 | 0 |
| cppcoreguidelines-narrowing-conversions | 2 | 0 |
| cppcoreguidelines-special-member-functions | 2 | 0 |
| clang-analyzer-optin.cplusplus.UninitializedObject | 1 | 0 |
| cppcoreguidelines-init-variables | 1 | 0 |
| modernize-use-auto | 1 | 0 |
| cppcoreguidelines-owning-memory | 1 | 0 |
| modernize-use-equals-default | 1 | 0 |

### doxygen by category

| category | before | after |
| --- | ---: | ---: |
| config | 2 | 2 |
| stale-doc | 2 | 0 |
| undocumented | 20 | 0 |

## What changed, by pass

**SWstream, SWregime**: solar wind streams (ICMEs) from three published lists, one a line, and a list's streams
of one spacecraft or all, looked up by date. Parked: the lists are not in the repository.

- **Gate** (in `2be2c6f`'s plan): refactored; SW1, SW2, SW3 fixed.
- **Tests** (`2be2c6f`), 0 -> 13: the three formats, the comparisons, a list by spacecraft, the lookup against a
  linear search on 2000 dates; copies that copied nothing and SC_NONE that loaded nothing, pinned.
- **SW1** (`59beae7`): copies copy - the hand-written copies that printed "ass op not implemented" gone.
- **SW2** (`e701a90`): a line that is no stream is skipped - the spacecraft starts as SC_NONE, `valid()` says
  whether a line was read.
- **SW3** (`83fc68d`): SC_NONE loads every stream; `getStreamAt` a plain search, right for overlapping streams.
- **A** (`cf02b87`): default constructors that construct nothing (they reported an empty line, a file ''); the
  line's and the file's constructors explicit.
- **B** (`2ee0623`): `from_chars`; the regexes compiled once; `make_unique` released into the owning list;
  `nullptr`.
- **C** (`7d5a407`): `operator==` and a three-way `operator<=>` on the start replace five non-const comparisons;
  `dump()` const; const references; `[[nodiscard]]`; 41 locals const.
- **D** (`409da9d`): PRINTERR, saying what is wrong with a line; the commented-out debug code; the spacecraft's
  name from enum.h; `empty()`.
- **E** (`44be143`): `\file` - the three formats - both classes, every member; doxy_check 0.
- **SL1, in the engine** (`8af8679`): pass F's test of a moved list found that every moved-from `hcSortedList`
  claimed its elements and crashed in its destructor, and that `hcSortedListStorage`'s move assignment leaked -
  and, once written, picked the base's sharing assignment. Fixed in engine/hcSortedList.h, its own tests.
- **F** (`74b4c9d`): the contract - values, explicit, ordered, copied and moved. 19 tests.

## API changes and the call sites updated

- **`SWstream()` and `SWregime()`** defaulted; the line's and the file's constructors explicit and by const
  reference. interpMagField.cpp:1246-1248 compile unchanged.
- **`valid()`** new; **`operator<=>`** replaces `<`, `>`, `<=`, `>=` (rewritten from it; the sorted list's calls
  unchanged); the copies generated.
- **`loadFile(const std::string &)`**; XuBorovskyCompare's uses unchanged.
- **Outside the unit:** hcSortedList's and hcSortedListStorage's moves defined (SL1); their signatures unchanged.

## Behaviour changes (each one deliberate)

- **SW1:** a copied stream or list is the original.
- **SW2:** a line that is no stream is not loaded; no indeterminate spacecraft is read.
- **SW3:** SC_NONE loads every spacecraft's streams; `getStreamAt` finds a stream under overlapping ones.
- **A default stream or list** reports nothing.
- **SL1:** moving a sorted list no longer crashes its moved-from object; moving into a storage list frees what it
  held.
- **The reports** go to stderr through PRINTERR (the unknown list's went to stdout).

## Deliberately left, with reason

- **`getStreamAt` non-const** (C01): XuBorovskyCompare keeps the stream as `SWstream *`; a const overload is its
  unit's to use.
- **The line's constructor, 139 lines** (L09): three formats, one branch each; a function per format would read
  better - noted, not done in this pass.
- **`loadFile` without `[[nodiscard]]`**: the constructor calls it and reports through it.
- **Public data** (S09): plain records, documented.
- **clang-tidy, 13:** PRINTERR's `mess`, string concatenations in error messages, `using namespace std` in the
  source.

## Verification

- full build: `make -j16`, 0 errors; the pair 0 warnings with the strict set (39 before); doxygen 0 but config.
- tests: test_swregimes 19, test_hcSortedList 15, plain and under ASan/UBSan.
- `make check`: 72 of 72 binaries, 1489 tests; `make check-asan`: 72 of 72, 1479, no report.
- `tools/genmakedeps.py --check`: up to date.

## Commits

`2be2c6f` tests, `59beae7` SW1, `e701a90` SW2, `83fc68d` SW3, `cf02b87` A, `2ee0623` B, `7d5a407` C, `409da9d` D,
`44be143` E, `8af8679` SL1 (engine), `74b4c9d` F, and the record.
