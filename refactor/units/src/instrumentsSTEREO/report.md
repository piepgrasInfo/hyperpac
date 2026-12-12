# Refactored: src/instrumentsSTEREO

## src/instrumentsSTEREO — before → after

| | before | after |
| --- | ---: | ---: |
| audit score | 65 | 19 |
| high / medium / low | 1 / 18 / 24 | 0 / 1 / 17 |
| public members documented | 4 / 38 | 27 / 27 |
| compiler warnings (target files) | 43 | 0 |
| compiler warnings (other headers) | 0 | 0 |
| clang-tidy diagnostics | 201 | 39 |
| doxygen warnings | 46 | 2 |
| tests referencing the unit | 0 | 1 |

before: 2026-10-04T00:59:03 @ f452886
after: 2026-10-04T02:15:13 @ 5d9d5b1

### Audit findings by id

| id | before | after |
| --- | ---: | ---: |
| C02 | 2 | 0 |
| C05 | 2 | 2 |
| C08 | 0 | 2 |
| D01 | 8 | 0 |
| D04 | 1 | 0 |
| L01 | 1 | 1 |
| L04 | 1 | 1 |
| L05 | 2 | 1 |
| L06 | 0 | 7 |
| M02 | 1 | 1 |
| M04 | 1 | 0 |
| M09 | 1 | 1 |
| S01 | 8 | 1 |
| S02 | 4 | 0 |
| S04 | 4 | 0 |
| S06 | 4 | 0 |
| S08 | 1 | 0 |
| S09 | 2 | 2 |
| T01 | 1 | 0 |

### Compiler warnings in the target files: 9 fixed, 0 new, 0 unchanged

**fixed**
- `src/instrumentsSTEREO.cpp:330` base class ‘class Observation’ should be explicitly initialized in the copy constructor [-Wextra]
- `src/instrumentsSTEREO.cpp:24` base class ‘class ObservationSpeed’ should be explicitly initialized in the copy constructor [-Wextra]
- `src/instrumentsSTEREO.cpp:886` conversion from ‘long int’ to ‘uint’ {aka ‘unsigned int’} may change value [-Wconversion]
- `src/instrumentsSTEREO.cpp:876` variable ‘ms’ set but not used [-Wunused-but-set-variable=]
- `src/instrumentsSTEREO.cpp:707` declaration of ‘spacecraft’ shadows a member of ‘InstSTEREO_PLASTIC_1min’ [-Wshadow]
- `src/instrumentsSTEREO.cpp:707` declaration of ‘directory’ shadows a member of ‘InstSTEREO_PLASTIC_1min’ [-Wshadow]
- `src/instrumentsSTEREO.cpp:871` declaration of ‘year’ shadows a previous local [-Wshadow]
- `src/instrumentsSTEREO.cpp:811` declaration of ‘spacecraft’ shadows a member of ‘InstSTEREO_MAG_1min’ [-Wshadow]
- `src/instrumentsSTEREO.cpp:811` declaration of ‘directory’ shadows a member of ‘InstSTEREO_MAG_1min’ [-Wshadow]

### clang-tidy by check

| check | before | after |
| --- | ---: | ---: |
| cppcoreguidelines-avoid-magic-numbers | 65 | 15 |
| misc-const-correctness | 67 | 4 |
| modernize-use-auto | 6 | 15 |
| bugprone-unchecked-string-to-number-conversion | 15 | 0 |
| cppcoreguidelines-explicit-virtual-functions,modernize-use-override | 10 | 0 |
| modernize-use-equals-default | 4 | 0 |
| readability-container-size-empty | 4 | 0 |
| google-explicit-constructor | 4 | 0 |
| cppcoreguidelines-init-variables | 4 | 0 |
| cppcoreguidelines-special-member-functions | 4 | 0 |
| cppcoreguidelines-owning-memory | 2 | 2 |
| modernize-use-nodiscard | 3 | 0 |
| modernize-raw-string-literal | 2 | 1 |
| performance-unnecessary-value-param | 2 | 0 |
| google-build-using-namespace | 1 | 1 |
| bugprone-parent-virtual-call | 2 | 0 |
| modernize-use-nullptr | 2 | 0 |
| clang-analyzer-deadcode.DeadStores | 2 | 0 |
| cppcoreguidelines-pro-type-member-init | 1 | 0 |
| modernize-return-braced-init-list | 0 | 1 |
| modernize-use-using | 1 | 0 |

### doxygen by category

| category | before | after |
| --- | ---: | ---: |
| config | 2 | 2 |
| incomplete | 6 | 0 |
| stale-doc | 4 | 0 |
| undocumented | 34 | 0 |

## What changed, by pass

**ObsSTEREO_PLASTIC_1min** (solar wind plasma) and **ObsSTEREO_MAG_1min** (the magnetic field), and their
instruments - parked: STEREO's crafts are commented out in scene 2; XuBorovskyCompare's analysis would read them.

- **Gate** (in `9bd9b80`'s plan): refactored; the defaults, copies, `+=` and cout fixed; ST2 + ST5, ST11 + ST6 and
  ST13 deferred, each group explained on two pages as asked (`averages-with-gaps.pdf`, `short-lines-and-bad-times.pdf`,
  `cut-records.pdf`, measured); the commented-out parked parts kept.
- **Tests** (`9bd9b80`), 0 -> 13: the records from lines built from the files' columns (PLASTIC with SPICE's
  kernels, skipped without), fill values, averaging, a binary record; the loaders; ids, periods, copies. The findings
  pinned; the deferred ones stay pinned.
- **Defaults, copies** (`debee18`): MAG's |B| zero by default; the instruments by the rule of zero.
- **`+=`, cout** (`716da00`): another kind throws; the dumps leave cout alone.
- **A** (`627e4d3`), **B** (`7925159`), **C** (`4cbd332`): the live records by the rule of zero, explicit, override;
  from_chars, make_unique; references, const, 67 locals const.
- **D** (`51a7a03`): the dates read by one function per file kind, shared with the records; each loader one loop,
  its regex made once; the deferred bugs marked where they act; the parked blocks marked as kept; debug prints, the
  unused milliseconds and the typedef gone.
- **E** (`18dca16`), the strict warnings (`70a3c82`), **F** (`5d9d5b1`): every class and member documented; the
  shadowing parameters renamed; the contract, 19 tests; the dumps through their parents.

## API changes and the call sites updated

- **The records' line constructors** are explicit and take `const &`; their copies are the generated ones.
- **The instruments' constructors** are explicit, their parameters renamed (dataDirectory, mount); copies generated.
- Callers (XuBorovskyCompare, interpMagField's commented-out lines) compile unchanged.

## Behaviour changes (each one deliberate)

- **The defaults, copies, `+=` and cout** as listed in BUGS.md.
- **A MAG line without a time of day** is reported through PRINTERR; the loaders skip empty lines quietly; MAG's
  record and loader accept the same times (the record's anchored pattern refused a trailing character the loader
  took).
- **The instruments' dumps** print their parents' lines.

## Deliberately left, with reason

- **ST2, ST5, ST6, ST11, ST13:** deferred at the gate as asked; explained in the PDFs, pinned by tests, marked TODO.
- **The commented-out parked parts** (UCLA's record and instrument, an older MAG reader, unpackPlasticFiles and its
  live declaration): kept as decided, each marked.
- **`clone()` returns a raw pointer** (M02): covariant; the caller owns it.
- **`numberOf` and the cout guard** repeat the other units': engine/hcTools, a next candidate.

## Verification

- full build: `make -j16`, 0 errors; the pair 0 warnings with the strict set (43 before); doxygen 0 but config.
- tests: test_instrumentsSTEREO 19 (SPICE's kernels present here), plain and under ASan/UBSan (the whole log grepped).
- `make check`: 78 of 78 binaries, 1638 tests; `make check-asan`: 78 of 78, 1627, no report (the whole log grepped) - at `5d9d5b1`.
- `tools/genmakedeps.py --check`: up to date.
- No smoke run: nothing in scene 2 uses the unit, and src/instrument did not change since instrumentsACE's run.

## Commits

`9bd9b80` tests and the PDFs, `debee18` defaults/copies, `716da00` `+=`/cout, `627e4d3` A, `7925159` B, `4cbd332` C,
`51a7a03` D, `18dca16` E, `70a3c82` strict warnings, `5d9d5b1` F, and the record.
