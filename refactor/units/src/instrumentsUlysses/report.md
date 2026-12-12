# Refactored: src/instrumentsUlysses

## src/instrumentsUlysses — before → after

| | before | after |
| --- | ---: | ---: |
| audit score | 99 | 14 |
| high / medium / low | 1 / 27 / 40 | 0 / 1 / 12 |
| public members documented | 32 / 80 | 70 / 70 |
| compiler warnings (target files) | 60 | 0 |
| compiler warnings (other headers) | 0 | 0 |
| clang-tidy diagnostics | 332 | 89 |
| doxygen warnings | 65 | 2 |
| tests referencing the unit | 1 | 2 |

before: 2026-10-03T22:27:59 @ 4ebb262
after: 2026-10-03T22:59:00 @ 8dc9204

### Audit findings by id

| id | before | after |
| --- | ---: | ---: |
| C01 | 1 | 0 |
| C02 | 3 | 0 |
| C05 | 3 | 3 |
| D01 | 12 | 0 |
| D04 | 1 | 0 |
| L01 | 1 | 1 |
| L04 | 1 | 0 |
| L06 | 7 | 5 |
| L13 | 1 | 0 |
| M02 | 1 | 1 |
| M04 | 1 | 0 |
| M05 | 1 | 0 |
| M09 | 0 | 1 |
| S01 | 12 | 0 |
| S02 | 6 | 0 |
| S04 | 6 | 0 |
| S06 | 6 | 0 |
| S08 | 3 | 0 |
| S09 | 3 | 3 |

### Compiler warnings in the target files: 19 fixed, 0 new, 0 unchanged

**fixed**
- `src/instrumentsUlysses.cpp:369` base class ‘class Observation’ should be explicitly initialized in the copy constructor [-Wextra]
- `src/instrumentsUlysses.cpp:740` conversion to ‘uint’ {aka ‘unsigned int’} from ‘int’ may change the sign of the result [-Wsign-conversion]
- `src/instrumentsUlysses.cpp:222` base class ‘class ObservationSpeed’ should be explicitly initialized in the copy constructor [-Wextra]
- `src/instrumentsUlysses.cpp:834` conversion from ‘long int’ to ‘uint’ {aka ‘unsigned int’} may change value [-Wconversion]
- `src/instrumentsUlysses.cpp:255` use of old-style cast to ‘double’ [-Wold-style-cast]
- `src/instrumentsUlysses.cpp:255` useless cast to type ‘double’ [-Wuseless-cast]
- `src/instrumentsUlysses.cpp:744` conversion from ‘double’ to ‘uint’ {aka ‘unsigned int’} may change value [-Wfloat-conversion]
- `src/instrumentsUlysses.cpp:429` declaration of ‘num’ shadows a member of ‘ObsULYSSES_VHMFGM’ [-Wshadow]
- `src/instrumentsUlysses.cpp:464` declaration of ‘spacecraft’ shadows a member of ‘InstULYSSES_SWICS’ [-Wshadow]
- `src/instrumentsUlysses.cpp:464` declaration of ‘directory’ shadows a member of ‘InstULYSSES_SWICS’ [-Wshadow]
- `src/instrumentsUlysses.cpp:630` declaration of ‘breaker’ shadows a previous local [-Wshadow]
- `src/instrumentsUlysses.cpp:743` declaration of ‘year’ shadows a previous local [-Wshadow]
- `src/instrumentsUlysses.cpp:613` unused variable ‘breaker’ [-Wunused-variable]
- `src/instrumentsUlysses.cpp:572` declaration of ‘spacecraft’ shadows a member of ‘InstULYSSES_SWOOPS’ [-Wshadow]
- `src/instrumentsUlysses.cpp:572` declaration of ‘directory’ shadows a member of ‘InstULYSSES_SWOOPS’ [-Wshadow]
- `src/instrumentsUlysses.cpp:682` declaration of ‘spacecraft’ shadows a member of ‘InstULYSSES_VHMFGM’ [-Wshadow]
- `src/instrumentsUlysses.cpp:682` declaration of ‘directory’ shadows a member of ‘InstULYSSES_VHMFGM’ [-Wshadow]
- `src/instrumentsUlysses.cpp:740` declaration of ‘yr’ shadows a previous local [-Wshadow]
- `src/instrumentsUlysses.cpp:852` declaration of ‘i’ shadows a previous local [-Wshadow]

### clang-tidy by check

| check | before | after |
| --- | ---: | ---: |
| cppcoreguidelines-avoid-magic-numbers | 114 | 67 |
| misc-const-correctness | 73 | 7 |
| bugprone-unchecked-string-to-number-conversion | 60 | 0 |
| modernize-use-auto | 10 | 7 |
| cppcoreguidelines-explicit-virtual-functions,modernize-use-override | 12 | 0 |
| cppcoreguidelines-narrowing-conversions | 6 | 0 |
| cppcoreguidelines-special-member-functions | 6 | 0 |
| modernize-use-equals-default | 6 | 0 |
| readability-container-size-empty | 6 | 0 |
| google-explicit-constructor | 6 | 0 |
| cppcoreguidelines-owning-memory | 3 | 3 |
| modernize-use-nodiscard | 5 | 0 |
| cppcoreguidelines-init-variables | 5 | 0 |
| clang-analyzer-deadcode.DeadStores | 3 | 0 |
| cppcoreguidelines-pro-type-member-init | 3 | 0 |
| bugprone-parent-virtual-call | 3 | 0 |
| modernize-return-braced-init-list | 0 | 3 |
| modernize-use-nullptr | 3 | 0 |
| google-build-using-namespace | 1 | 1 |
| performance-unnecessary-value-param | 2 | 0 |
| performance-inefficient-vector-operation | 0 | 1 |
| modernize-use-using | 1 | 0 |
| readability-make-member-function-const | 1 | 0 |
| bugprone-command-processor | 1 | 0 |
| bugprone-unused-local-non-trivial-variable | 1 | 0 |
| cert-err33-c | 1 | 0 |

### doxygen by category

| category | before | after |
| --- | ---: | ---: |
| config | 2 | 2 |
| incomplete | 9 | 0 |
| stale-doc | 6 | 0 |
| undocumented | 48 | 0 |

## What changed, by pass

**ObsULYSSES_SWICS, -SWOOPS, -VHMFGM** - a line of each instrument's files - and **InstULYSSES_SWICS, -SWOOPS,
-VHMFGM**: scene 2 mounts the three and asks SWICS's speed every frame (no data in the repository: no records).
**unpackSWOOPS** parked.

- **Gate** (in `12466c3`'s plan): UL13, UL4 + UL5, UL3 + UL12, UL1 + UL14 fixed; UL2 with whole records and a
  fallback in src/instrument; unpackSWOOPS refactored. Every finding was run in a scratch probe before the gate.
- **Tests** (`12466c3`), 0 -> 17: the records from lines built from the files' columns, averaged, cloned, as text;
  the instruments' ids, loaders over a temporary directory, a compilation's size, copies. Findings pinned.
- **UL13** (`7c73bf0`): the magnetometer's id.
- **UL4, UL5** (`6b58e7f`): SWOOPS's speed; its velocity turned at the craft's HAE position from the trajectory, the
  line's position and RTN velocity kept and written back.
- **UL16** (`1582c67`), found by UL5's round trip: the text's signs.
- **UL3, UL12** (`ded8e5b`): densities in 1/m^3; the files' times UT.
- **UL1, UL14** (`6973a86`): default records zero; the instruments' copies; SWICS's text.
- **UL15** (`4d12fe4`), found after the gate: a short line is no record.
- **UL2** (`939b13f` in src/instrument, `21966ac`): a compilation that cannot be read is made again; the records
  write and read their own fields.
- **A** (`41c99a3`): the records by the rule of zero; explicit constructors; override.
- **B** (`504fc16`): from_chars for 70 atoi/atof/strtol; make_unique into the lists.
- **C** (`cf2902d`): references for the lines and positions; const; 71 locals const.
- **D** (`350c26b`): one loader for the three, the dates read by one function per file kind (shared with the
  records), regexes once, empty lines skipped quietly; commented code gone, the TODOs specific.
- **unpackSWOOPS** (`b2ec478`): parameters, whole-name matches, unzip without a shell (UL17), the daily files read
  once, only the years it has.
- **E** (`9836799`): every class and member documented - lines, units, frames, binary layouts.
- **Strict warnings** (`6f0ee4c`): unsigned fields, the shadowing parameters renamed.
- **F** (`8dc9204`): UL18 - `+=` of another kind throws; SWICS's averaging over its table; the dumps through their
  parents; std::array; the contract. 26 tests.

## API changes and the call sites updated

- **ObsULYSSES_SWOOPS** takes the craft's HAE position (optional) and keeps `posHG` and `velRTN`; its `pos_HAE` is
  that position. The loader passes the trajectory's.
- **The records** override exportBinary/importBinary; their line constructors are explicit and take `const &`.
- **The instruments' constructors** are explicit; their copies and assignments are the generated ones.
- **unpackSWOOPS** takes the archive's and the output's directories (the old paths their defaults) and returns
  `bool`.
- **src/instrument** (`939b13f`): loadObservations and resample make an unreadable compilation again.
- Callers: interpMagField's three `new InstULYSSES_*("dir", ulysses)` compile unchanged; test_instrument's
  compilation size follows SWOOPS's record (`21966ac`).

## Behaviour changes (each one deliberate)

- **UL1-UL5, UL12-UL18** as listed in BUGS.md.
- **Old compilations** of Ulysses' instruments are refused and made again from the data.
- **A line that is no record** is reported and left a record of nothing; the loaders skip empty lines quietly.
- **unpackSWOOPS** writes only the years it has records for, and reports.
- **The instruments' dumps** print their parents' lines.

## Deliberately left, with reason

- **SWICS's speed is the alpha particles'**, its densities kept as the file gives them (alpha's divided by 10^6),
  and **the sample periods 0** (the getters take six hours): physics to decide with the data - TODOs, the plan.
- **`clone()` returns a raw pointer** (M02): covariant; the caller owns it, documented.
- **Magic numbers** (67, clang-tidy): the files' column indices and unit factors, each named by its comment.
- **`numberOf` and `run`** repeat src/instrument's: both belong in engine/hcTools - a next candidate, with
  instrumentsSTEREO's `std::system`.

## Verification

- full build: `make -j16`, 0 errors; the pair 0 warnings with the strict set (60 before); doxygen 0 but config.
- tests: test_instrumentsUlysses 26, test_instrument 50, plain and under ASan/UBSan (the whole log grepped).
- `make check`: 76 of 76 binaries, 1598 tests; `make check-asan`: 76 of 76, 1587, no report (the whole log grepped) - at `8dc9204`.
- `tools/genmakedeps.py --check`: up to date.
- Scene 2 smoke run (`shots.sh`, a frame 5 s in): byte-identical to level 10's end; the three instruments report
  their missing data directories, as before.

## Commits

`12466c3` tests, `7c73bf0` UL13, `6b58e7f` UL4/UL5, `1582c67` UL16, `ded8e5b` UL3/UL12, `6973a86` UL1/UL14, `4d12fe4`
UL15, `939b13f` + `21966ac` UL2, `41c99a3` A, `504fc16` B, `cf2902d` C, `350c26b` D, `b2ec478` unpackSWOOPS,
`9836799` E, `6f0ee4c` strict warnings, `8dc9204` F, and the record.
