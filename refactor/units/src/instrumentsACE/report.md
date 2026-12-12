# Refactored: src/instrumentsACE

## src/instrumentsACE — before → after

| | before | after |
| --- | ---: | ---: |
| audit score | 93 | 17 |
| high / medium / low | 1 / 26 / 36 | 0 / 1 / 15 |
| public members documented | 29 / 75 | 58 / 58 |
| compiler warnings (target files) | 112 | 0 |
| compiler warnings (other headers) | 0 | 0 |
| clang-tidy diagnostics | 341 | 53 |
| doxygen warnings | 69 | 2 |
| tests referencing the unit | 0 | 1 |

before: 2026-10-03T23:09:25 @ b1325ad
after: 2026-10-04T00:50:27 @ 9dc868c (dirty tree: 6 files)

### Audit findings by id

| id | before | after |
| --- | ---: | ---: |
| C02 | 3 | 0 |
| C05 | 5 | 3 |
| C08 | 0 | 2 |
| D01 | 12 | 0 |
| D04 | 1 | 0 |
| L01 | 1 | 1 |
| L04 | 1 | 1 |
| L06 | 1 | 5 |
| M02 | 1 | 1 |
| M04 | 2 | 0 |
| M05 | 1 | 0 |
| M09 | 1 | 1 |
| S01 | 12 | 1 |
| S02 | 6 | 0 |
| S04 | 6 | 0 |
| S06 | 6 | 0 |
| S08 | 2 | 0 |
| S09 | 2 | 2 |
| T01 | 1 | 0 |

### Compiler warnings in the target files: 16 fixed, 0 new, 0 unchanged

**fixed**
- `src/instrumentsACE.cpp:231` base ‘ObservationVelocity’ will be initialized after [-Wreorder]
- `src/instrumentsACE.cpp:231`   base ‘ObservationXuBorovsky’ [-Wreorder]
- `src/instrumentsACE.cpp:229`   when initialized here [-Wreorder]
- `src/instrumentsACE.cpp:474` base class ‘class Observation’ should be explicitly initialized in the copy constructor [-Wextra]
- `src/instrumentsACE.cpp:229` base class ‘class ObservationSpeed’ should be explicitly initialized in the copy constructor [-Wextra]
- `src/instrumentsACE.cpp:492` use of old-style cast to ‘double’ [-Wold-style-cast]
- `src/instrumentsACE.cpp:492` useless cast to type ‘double’ [-Wuseless-cast]
- `src/instrumentsACE.cpp:267` conversion from ‘long int’ to ‘int’ may change value [-Wconversion]
- `src/instrumentsACE.cpp:555` declaration of ‘spacecraft’ shadows a member of ‘InstACE_SWEPAM_full’ [-Wshadow]
- `src/instrumentsACE.cpp:555` declaration of ‘directory’ shadows a member of ‘InstACE_SWEPAM_full’ [-Wshadow]
- `src/instrumentsACE.cpp:821` conversion from ‘long int’ to ‘uint’ {aka ‘unsigned int’} may change value [-Wconversion]
- `src/instrumentsACE.cpp:836` declaration of ‘year’ shadows a previous local [-Wshadow]
- `src/instrumentsACE.cpp:667` declaration of ‘spacecraft’ shadows a member of ‘InstACE_SWESWI’ [-Wshadow]
- `src/instrumentsACE.cpp:667` declaration of ‘directory’ shadows a member of ‘InstACE_SWESWI’ [-Wshadow]
- `src/instrumentsACE.cpp:776` declaration of ‘spacecraft’ shadows a member of ‘InstACE_MAG_4min’ [-Wshadow]
- `src/instrumentsACE.cpp:776` declaration of ‘directory’ shadows a member of ‘InstACE_MAG_4min’ [-Wshadow]

### clang-tidy by check

| check | before | after |
| --- | ---: | ---: |
| cppcoreguidelines-avoid-magic-numbers | 148 | 41 |
| misc-const-correctness | 66 | 3 |
| bugprone-unchecked-string-to-number-conversion | 49 | 0 |
| cppcoreguidelines-explicit-virtual-functions,modernize-use-override | 15 | 0 |
| modernize-use-auto | 10 | 4 |
| cppcoreguidelines-special-member-functions | 6 | 0 |
| modernize-use-equals-default | 6 | 0 |
| modernize-use-nodiscard | 6 | 0 |
| readability-container-size-empty | 6 | 0 |
| cppcoreguidelines-owning-memory | 3 | 3 |
| google-explicit-constructor | 6 | 0 |
| modernize-use-nullptr | 5 | 0 |
| cppcoreguidelines-init-variables | 4 | 0 |
| performance-unnecessary-value-param | 3 | 0 |
| bugprone-parent-virtual-call | 3 | 0 |
| google-build-using-namespace | 1 | 1 |
| cppcoreguidelines-pro-type-member-init | 2 | 0 |
| modernize-use-using | 1 | 0 |
| performance-inefficient-string-concatenation | 0 | 1 |
| cppcoreguidelines-narrowing-conversions | 1 | 0 |

### doxygen by category

| category | before | after |
| --- | ---: | ---: |
| config | 2 | 2 |
| incomplete | 15 | 0 |
| stale-doc | 6 | 0 |
| undocumented | 46 | 0 |

## What changed, by pass

**ObsACE_SWEPAM_full, ObsACE_SWESWI** (solar wind plasma) and **ObsACE_MAG_4min** (the magnetic field), and their
instruments - parked: ACE's craft is commented out in scene 2; XuBorovskyCompare's analysis would read them.

- **Gate** (in `2ec5fba`'s plan): refactored; AC8 + defaults + AC10, AC5 + AC6 fixed; AC1 and AC4 + AC17 deferred,
  each explained on two pages as asked - `velocity-at-1977.pdf` and `epoch-and-cut-records.pdf`, both measured.
- **Tests** (`2ec5fba`), 0 -> 15: the records from lines built from the files' columns (the plasma ones with SPICE's
  kernels, skipped without), fill values, averaging, binary records; the instruments' ids and periods, the loader after
  a file's header, copies, an instrument placed by its records. The findings pinned; the deferred ones stay pinned.
- **IN15** (`38b6677`, in src/instrument.h), found by the tests under UBSan: ObservationVelocity aligned as its type
  needs when it is a second base.
- **AC8, defaults, AC10** (`f64322a`): the fields counted; default records zero; the instruments' copies.
- **AC5, AC6** (`533c75e`): `+=` of another kind throws; the dumps leave cout alone.
- **A** (`a4a348c`): the records by the rule of zero; explicit; override.
- **B** (`174489a`): from_chars for 55 atof/strtol; make_unique; nullptr.
- **C** (`550975b`): references for the lines and positions; const getPos; 68 locals const.
- **D** (`af2b426`): SWEPAM and SWESWI on shared templates over their 27 columns (parse, averaging, binary record,
  dump), the fill values through valueOf/vectorOf; one loader for the three; the deferred bugs marked where they act;
  commented code, MAG's stale first id and the typedef gone.
- **E** (`2920f5b`), the strict warnings (`57d6cde`), **F** (`d85b498`), and the dump guard's docs (`9dc868c`): every
  class and member documented - the lines field by field, the frames, SPICE's part, the binary layout, the deferred
  bugs where they act; the shadowing parameters renamed; the contract, 21 tests; the dumps through their parents.

## API changes and the call sites updated

- **The records' line constructors** are explicit and take `const &`; their copies are the generated ones.
- **The instruments' constructors** are explicit, their parameters renamed (dataDirectory, mount); copies generated;
  `getPos` `[[nodiscard]]`.
- **src/instrument.h** (`38b6677`): alignas(16) on ObservationVelocity, ObservationXuBorovsky and
  ObservationMagnetometer.
- Callers (XuBorovskyCompare, interpMagField's commented-out lines) compile unchanged.

## Behaviour changes (each one deliberate)

- **AC5, AC6, AC8, AC10, IN15** as listed in BUGS.md.
- **A line that is no record** is reported and left a record of nothing; the loaders skip empty lines quietly and say
  each file they read at PRINTMSG level 2 (MAG's said it on cout).
- **The instruments' dumps** print their parents' lines.

## Deliberately left, with reason

- **AC1, AC4, AC17:** deferred at the gate as asked; explained in the PDFs, pinned by tests, marked TODO in the code.
- **The plasma records write the speed record twice** (once in each base's record): a format compilations read; no
  bug, and changing it would make them unreadable.
- **`clone()` returns a raw pointer** (M02): covariant; the caller owns it.
- **Magic numbers** (41, clang-tidy): the files' column indices and unit factors, named by their comments.
- **`numberOf` and the cout guard** repeat src/instrument's and instrumentsUlysses': engine/hcTools, a next candidate.

## Verification

- full build: `make -j16`, 0 errors; the pair 0 warnings with the strict set (112 before); doxygen 0 but config.
- tests: test_instrumentsACE 21 (SPICE's kernels present here), plain and under ASan/UBSan (the whole log grepped);
  test_instrument and test_instrumentsUlysses again after IN15.
- `make check`: 77 of 77 binaries, 1619 tests; `make check-asan`: 77 of 77, 1608, no report (the whole log grepped) - at `d85b498`; `9dc868c` is comments only.
- `tools/genmakedeps.py --check`: up to date.
- Scene 2 smoke run (`shots.sh`, a frame 5 s in), after IN15 changed the observations' layout: byte-identical to
  level 10's end; no process left.

## Commits

`2ec5fba` tests and the PDFs, `38b6677` IN15, `f64322a` AC8/defaults/AC10, `533c75e` AC5/AC6, `a4a348c` A, `174489a`
B, `550975b` C, `af2b426` D, `2920f5b` E, `57d6cde` strict warnings, `d85b498` F, `9dc868c` docs, and the record.
