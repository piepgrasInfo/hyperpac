# Refactored: src/enum

## src/enum — before → after

| | before | after |
| --- | ---: | ---: |
| audit score | 21 | 7 |
| high / medium / low | 1 / 0 / 16 | 0 / 0 / 7 |
| public members documented | 0 / 0 | 0 / 0 |
| compiler warnings (target files) | 0 | 0 |
| compiler warnings (other headers) | 0 | 0 |
| clang-tidy diagnostics | 15 | 7 |
| doxygen warnings | 2 | 2 |
| tests referencing the unit | 0 | 1 |

before: 2026-10-03T01:48:40 @ 357752e (dirty tree: 4 files)
after: 2026-10-03T02:26:08 @ c3d61c1 (dirty tree: 3 files)

### Audit findings by id

| id | before | after |
| --- | ---: | ---: |
| D04 | 1 | 0 |
| L06 | 1 | 0 |
| L07 | 14 | 7 |
| T01 | 1 | 0 |

### Compiler warnings in the target files: 0 fixed, 0 new, 0 unchanged

### clang-tidy by check

| check | before | after |
| --- | ---: | ---: |
| performance-enum-size | 7 | 7 |
| modernize-use-using | 7 | 0 |
| bugprone-branch-clone | 1 | 0 |

### doxygen by category

| category | before | after |
| --- | ---: | ---: |
| config | 2 | 2 |

## What changed, by pass

The identifiers of the observations and solutions - wavelengths, methods, models, groups, spacecraft, instruments,
magnetogram origins - and their names, which src/filenames builds and parses the data files' names from. A header
of 181 lines and 14 functions; 239 lines now, more than half of them documentation.

- **Gate** (`9bdfdf5`):
  - EN1 and EN2 explained and deferred: the names stay as written;
  - `getSpacecrraftIDFromString` renamed;
  - the enums stay unscoped.
- **Tests** (`1ce6764`), 16: every name both ways, spelled out; the method's older names; the unknown. They found
  EN4, kept with the deferred two. Each deferred bug's correct behaviour is skipped by id, failing un-skipped.
- **B** (`7d9a004`): the fourteen nested ternaries, 3 to 16 deep, became seven tables and two templates. An
  identifier's name is its first entry, every entry reads back, so a name on one side only can't happen again. The
  deferred names are explicit, marked exceptions.
- **C** (`f6c3557`): `[[nodiscard]]`, names compared as `string_view`s.
- **D** (`6b95b07`):
  - `enum euvID {...}` for the typedef idiom;
  - `getSpacecraftIDFromString`;
  - `<iostream>` out; the TODO resolved as documentation.
- **E** (`96a72eb`): the file, every identifier and enumerator, the tables, the templates, the fourteen conversions.
- **F** (`ba3affb`, `c3d61c1`):
  - a `static_assert` that every identifier but the unknown has a name: one added without it doesn't compile
    (checked with a wavelength added to a copy);
  - another that each identifier has an int's size, as the solution files store them;
  - no table names twice; the tables `std::array`.

## API changes and the call sites updated

- `getSpacecrraftIDFromString` → `getSpacecraftIDFromString`, as decided: no caller but the test.
- The `euvIdentifier` … `originIdentifier` enum names are gone: nothing used them; the `euvID` … `originID` names
  are the enums now.
- New: the tables (`euvIDNames` …) and the templates `enumName`, `enumFromName`, `EnumName`.

## Behaviour changes (each one deliberate)

- None. Every name is written and read as before, the deferred bugs included.

## Deliberately left, with reason

- **EN1, EN2, EN4**, deferred as decided (BUGS.md):
  - Voyager 2 written "UnknownSpacecraft";
  - "UnkownOrigin", which data file names carry;
  - "OWN" read back unknown.
- **L07, the unscoped enums**, as decided: the prefixes scope them; `enum class` would qualify about 150 uses in 16
  files.
- **performance-enum-size (7):** a smaller underlying type would change the solution files' format.
  pfssSolutionInfo.cpp, instrument.cpp and synPhotMagfield.cpp write them as four bytes read from the object;
  pinned by a `static_assert`.
- **engine/hcSpacecraft includes this header** for `spacecraftID`, one of the engine → src edges. Moving the
  identifier is for hcSpacecraft or the observations' detachment.

## Verification

- full build: `make -j16`, 0 errors; the 16 includers recompiled, none drops a result now `[[nodiscard]]`.
- the header: 0 warnings with the strict set; doxygen 0 but the two config notices.
- tests:
  - test_enum 15, 3 skipped by id;
  - `make check`: 67 of 67 binaries, 1382 tests;
  - `make check-asan`: 67 of 67, 1372, no report.

## Commits

- plan and gate `9bdfdf5` · tests `1ce6764`
- passes: B `7d9a004` · C `f6c3557` · D `6b95b07` · E `96a72eb` · F `ba3affb`, `c3d61c1`
