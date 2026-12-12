# Refactored: src/helioMagfield

## src/helioMagfield — before → after

| | before | after |
| --- | ---: | ---: |
| audit score | 33 | 6 |
| high / medium / low | 1 / 8 / 12 | 0 / 0 / 6 |
| public members documented | 12 / 21 | 14 / 14 |
| compiler warnings (target files) | 21 | 2 |
| compiler warnings (other headers) | 9 | 9 |
| clang-tidy diagnostics | 72 | 30 |
| doxygen warnings | 21 | 2 |
| tests referencing the unit | 0 | 1 |

before: 2026-10-10T20:54:46 @ d6da312
after: 2026-10-10T21:27:33 @ 91141a2 (dirty tree: 3 files)

### Audit findings by id

| id | before | after |
| --- | ---: | ---: |
| C01 | 1 | 0 |
| C05 | 1 | 1 |
| D01 | 2 | 0 |
| D04 | 1 | 0 |
| L01 | 1 | 1 |
| L04 | 1 | 1 |
| L05 | 1 | 1 |
| L06 | 1 | 0 |
| L09 | 1 | 1 |
| L13 | 1 | 0 |
| M02 | 1 | 0 |
| M04 | 2 | 0 |
| M08 | 1 | 1 |
| S01 | 1 | 0 |
| S02 | 1 | 0 |
| S06 | 1 | 0 |
| S07 | 1 | 0 |
| S08 | 1 | 0 |
| S09 | 1 | 1 |
| T01 | 1 | 0 |

### Compiler warnings in the target files: 5 fixed, 0 new, 1 unchanged

**fixed**
- `src/helioMagfield.cpp:30` base class ‘class hcPlanet’ should be explicitly initialized in the copy constructor [-Wextra]
- `src/helioMagfield.cpp:30` unused parameter ‘other’ [-Wunused-parameter]
- `src/helioMagfield.cpp:70` declaration of ‘workDir’ shadows a member of ‘HelioMagfield’ [-Wshadow]
- `src/helioMagfield.cpp:253` conversion to ‘uint’ {aka ‘unsigned int’} from ‘int’ may change the sign of the result [-Wsign-conversion]
- `src/helioMagfield.cpp:451` unused parameter ‘window’ [-Wunused-parameter]

### clang-tidy by check

| check | before | after |
| --- | ---: | ---: |
| misc-const-correctness | 21 | 11 |
| cppcoreguidelines-avoid-magic-numbers | 17 | 14 |
| modernize-use-nullptr | 14 | 0 |
| cppcoreguidelines-owning-memory | 4 | 0 |
| cert-err33-c | 2 | 2 |
| cppcoreguidelines-pro-type-member-init | 3 | 0 |
| bugprone-derived-method-shadowing-base-method | 2 | 0 |
| cppcoreguidelines-special-member-functions | 1 | 1 |
| cppcoreguidelines-explicit-virtual-functions,modernize-use-override | 2 | 0 |
| google-build-using-namespace | 1 | 1 |
| misc-unused-parameters | 1 | 0 |
| bugprone-copy-constructor-init | 1 | 0 |
| readability-convert-member-functions-to-static | 1 | 0 |
| google-explicit-constructor | 1 | 0 |
| modernize-pass-by-value | 0 | 1 |
| modernize-use-auto | 1 | 0 |

### doxygen by category

| category | before | after |
| --- | ---: | ---: |
| config | 2 | 2 |
| incomplete | 9 | 0 |
| stale-doc | 1 | 0 |
| undocumented | 9 | 0 |

## What changed, by pass

**HelioMagfield** (helioMagfield.h/.cpp): the Sun of the star-system scene - a planet with its mass, radius and axis -
carrying PFSS solutions: loaded from the superconfig, filed by Carrington rotation and observatory, one shown for the
scene's date and turned with the Sun. helioMagfield.h 59 -> 106 lines, helioMagfield.cpp 454 -> 418.

- **Gate** (`61b48a5`'s plan): HM1, HM2, HM4, HM5 fixed; the parked batch code kept.
- **Tests** (`61b48a5`), 0 -> 9 (11 at the end), in a headless GL context: the work folder made; the Sun with no
  solution; the superconfig's entries tried, its absence reported; CR 2066's real solution loaded and filed (when the
  data is there); a failed load not filed; the active solution by date and preference, the fallback, none for an
  empty rotation; toggling both ways. Solutions filed by hand where the filing is what is tested.
- **HM1** (`0d83eac`): the constructors and assignment that ended the program deleted - with VisMagfield's two
  (parked), their one user. **HM2** (`7d60ebd`): the toggle's two lists std::arrays (72 bytes leaked a toggle).
  **HM4** (`1b0fb93`): the fallback asks MDI's daily maps and the program's own too, and gives none rather than the
  first slot's - CR 2065's solution was shown for CR 2066. **HM5** (`7d41b6d`): the superconfig's last entry loaded
  without a final newline.
- **A** (`d640ec4`): the two fields initialised where declared; initNULL/clear/init gone into the constructor (its
  only caller); the destructor gone (hcPlanet's is virtual); the constructor explicit. **B** (`091cb27`): the loaded
  solution by make_unique, released to the storage; nullptr. **C** (`5aa3666`): const list elements and locals - none
  in the parked code. **D** (`818cf3d`): the texture's TODO (and its profanity) a `\todo`, the shadowing parameter
  renamed, boost::filesystem gone, the parked code marked. **E** (`dd051dc`): the file, the class, every member;
  update `override`. **Strict warnings** (`3b565ef`) 21 -> 2 - the slot lookups through one helper; the two left are
  in the parked code. **F** (`4139f53`): explicit, virtual, not moved. **Remainder** (`91141a2`): the work folder in
  the initializer list, batchRotationComputing static, control const.

## API changes and the call sites updated

- The default constructor, the copy constructor and the assignment deleted (HM1) - `src/visMagfield.h/.cpp`'s
  default and copy constructors, their only user (parked, exiting too), deleted with them.
- `initNULL()`, `clear()`, `init()` and the destructor gone (nothing outside called them); the work-folder
  constructor `explicit`; `update` `override`; `batchRotationComputing` static; `control` const;
  `getRandomSolutionFromListElement` takes a const list element.

## Behaviour changes (each one deliberate)

- **HM1, HM2, HM4, HM5**, as listed in BUGS.md.

## Deliberately left, with reason

- **The parked batch code** after batchRotationComputing's return and its commented blocks (the gate) - two
  strict-warning conversions and tidy's const and fflush items are in it.
- **activeSolutionPtr raw**: a view into the solutions, which own; documented.
- **The toggle skips the program's own maps**: found writing the docs, not shown in use - a BUGS row.
- **clang-tidy's remainder**: filed()'s storage parameter (it hands out non-const solutions), magic numbers (the
  Sun's mass, the batch's radii), PRINTERR's `mess`, the source's using-namespace.

## Verification

- full build (`91141a2`): `make -j` clean; `tu.py check --werror` on helioMagfield.cpp: the 2 in the parked code;
  `genmakedeps.py --check` up to date.
- tests: `make check` 93/93 binaries, 1917 tests; tests/test_helioMagfield.cpp 11 (10 under the sanitizers - the real
  load skips for the open sphericalPadding).
- sanitizers: `make check-asan` 93 binaries, 1891 tests, clean.
- doxy_check 0 besides the Doxyfile's two config notices.
- scene 2's frame at 5 s byte-identical to level 11's reference; with the superconfig's solution (key I) byte-identical
  to level 13's - the Sun it is drawn on is this class; no hyperpac process left.

## Commits

`61b48a5` tests, `0d83eac` HM1, `7d60ebd` HM2, `1b0fb93` HM4, `7d41b6d` HM5, `d640ec4` A, `091cb27` B, `5aa3666` C,
`818cf3d` D, `dd051dc` E, `3b565ef` strict warnings, `4139f53` F, `91141a2` the tidy remainder.
