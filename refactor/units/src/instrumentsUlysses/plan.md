# Refactoring plan: src/instrumentsUlysses

Files: `src/instrumentsUlysses.h`, `src/instrumentsUlysses.cpp`. Classes: ObsULYSSES_SWICS, ObsULYSSES_SWOOPS, ObsULYSSES_VHMFGM, InstULYSSES_SWICS, InstULYSSES_SWOOPS, InstULYSSES_VHMFGM.
Snapshot `before` taken 2026-10-03T22:27:59 @ 4ebb262.

| | before |
| --- | ---: |
| audit score (high / medium / low) | 99 (1 / 27 / 40) |
| public members documented | 32 / 80 |
| compiler warnings in the target files | 60 |
| clang-tidy diagnostics | 332 |
| doxygen warnings | 65 |
| tests referencing the unit | tests/test_instrument.cpp:10 |

Call sites: live - scene 2 makes the three instruments (`interpMagField.cpp:337-339`) with directories that are not in
the repository, so they hold no observations, and asks SWICS's speed every frame (`:601-602`, 450 km/s without one).
instrument's compilations read their records through `newObservation()`. `unpackSWOOPS` has no caller: parked.
The audit's mediums are the structure (S01 hand-written copies, S02 implicit constructors, C01) and the docs (D01).

## Findings that decide the plan

Each run in a scratch probe before the gate (the values below are its output).

- **UL13, the magnetometer is SWOOPS** (`cpp:682-685`): the most-derived class initialises the virtual base
  `Instrument`, and InstULYSSES_VHMFGM's does so with `INST_ULYSSES_SWOOPS` - its id is 10, not 9.
  `getInstrument(INST_ULYSSES_VHMFGM)` finds nothing; its compilations are stamped SWOOPS.
- **UL4, SWOOPS's speed is 0** (`cpp:257-259`): computed from the velocity before the velocity is set.
  `getSpeed()` (the velocity's length) is right; the `speed` member, the compilation and averaging see 0.
- **UL5, SWOOPS's velocity is turned by a wrong frame** (`cpp:255-259`): the RTN frame is built from
  `Vec3D(r, PI/2 - hlat, hlon)` - spherical, the file's latitude and longitude in degrees - passed to `HGRTN2HAE`
  as an HAE cartesian position. Probe: a radial 400 km/s at longitude 0 and at 180 gives the same velocity, along
  HAE x. The magnetometer does it right: the trajectory's HAE position (`getPos(date)`).
- **UL3, SWOOPS's densities are 10^12 off** (`cpp:245-246`): `n/cc * 1E-6`, where m^-3 is `* 1E6`; `toString` undoes
  it. Nothing outside the unit reads them.
- **UL12, the records' times read as TT** (all three, and the loaders' date filters): Ulysses' files give UT -
  12:00:00 becomes 11:58:58Z, as IN13 was.
- **UL1, default records uninitialised** (BUGS.md): an empty line returns before setting the records' own fields;
  `condition`, a bool, is indeterminate and copying it undefined. The compilation reader makes such records.
- **UL2, the records are not kept whole** (BUGS.md): no binary I/O overrides - a compilation keeps the bases' fields
  only (SWICS's 24 ion values, SWOOPS's position, densities, temperatures and condition, VHM/FGM's magnitude and
  count are lost on the second load). Old compilations: their records are shorter, so with whole records they are
  refused (the read runs out, IN4's checks report it) - and loadObservations then loads nothing.
- **UL14, the instruments' copies:** the copy constructor calls an assignment that prints "ass operator not
  implemented" (the base copies), the assignment copies nothing - as SW1 and EU's were. SWICS's `toString` returns
  "ObservationUSWICS::toString not implemented".
- **Parked, `unpackSWOOPS`:** unzips the archive's files through `std::system` with names from the directory
  listing (a search, not a match - IN11's injection), hard-coded directories, `new` into a list.

**Structure:** hand-written copies everywhere (rule of zero), constructors without `explicit` that take a whole
line, `atoi`/`atof`/`strtol`, raw `new` into the lists, a regex per file, the three loaders one loop three times,
commented-out code (the old return values, `spacecraft->getPos`), `virtual` without `override`. 60 warnings,
65 doxygen. **Unverified and left:** SWICS's `densAlpha / 1E6` against a field documented as a ratio (no data
file to check), its speed being the alpha particles' ("TODO: this is not really sw speed" - what scene 2 uses),
the instruments' sample period 0 ("TODO") - the getters then accept six hours.

## Decided at the gate (2026-10-03)

- **Fixed**, each its own commit with its test failing first: UL13 (the magnetometer's id), UL4 + UL5 (SWOOPS's speed
  and velocity, the trajectory's HAE position for the frame), UL3 + UL12 (densities in m^-3, the files' times UT),
  UL1 + UL14 (default records initialised, the instruments' copies, SWICS's text).
- **UL2, whole records and a fallback:** the records write and read their own fields; Instrument::loadObservations
  loads the data and rewrites the compilation when one cannot be read (a change in src/instrument).
- **unpackSWOOPS refactored:** unzip without a shell, the directories parameters.
- **Found after the gate, to fix as its own item and tell - UL15:** the records' line check asks
  `strParser(...).length() == 0`, which is never true (strParser gives "\n" past the last field, IN9's lesson): a
  short line - a file's header - becomes a record of zeros. The loaders drop it by its date; the constructors and
  unpackSWOOPS do not.
- **Found while fixing, each its own commit and told:** UL16 (UL5's round trip: SWOOPS's text zero-filled before the
  sign, negatives read back as 0); UL17 (the parked unpackSWOOPS's shell injection, given an id; fixed by its
  refactoring); UL18 (pass F: the records' `+=` dereferenced a null pointer for another kind of record).

## Plan

| # | Findings | Change | Behaviour | API / call sites | Pass |
| --- | --- | --- | --- | --- | --- |
| 1 | T01 | characterization tests: parsing, averaging, copies, the instruments | - | - | tests |
| 2 | asked | the fixes chosen at the gate, each its own commit, test first | changed | - | fix |
| 3 | S01, S02 | rule of zero, explicit constructors, default member initialisers | preserved | - | A |
| 4 | M | make_unique, from_chars, one loader for the three | preserved | - | B |
| 5 | C01 | const, nodiscard | preserved | getPos const | C |
| 6 | L | commented code, regexes once, PRINTERR | preserved | - | D |
| 7 | D01 | every class and member: units, frames, the files' columns | - | - | E |
| 8 | T | the contract | - | - | F |

## Deferred, with reason

- SWICS's alpha density scaling and its speed being the alpha particles': physics to decide with the data.
- The sample periods (0): the instruments' cadences are the data's, not known here.

## Questions for the user

- Which fixes (UL13; UL4 + UL5; UL3 + UL12; UL1 + UL14) - asked.
- UL2: whole records, and what happens to an old compilation - asked.
- `unpackSWOOPS`: refactor or go - asked.

## Risks

- No Ulysses data in the repository: the tests build their lines from the files' documented columns.
