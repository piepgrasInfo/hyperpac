# Refactored: src/DMagMapping

## src/DMagMapping — before → after

| | before | after |
| --- | ---: | ---: |
| audit score | 31 | 16 |
| high / medium / low | 1 / 5 / 16 | 0 / 1 / 14 |
| public members documented | 1 / 11 | 6 / 6 |
| compiler warnings (target files) | 20 | 0 |
| compiler warnings (other headers) | 1 | 0 |
| clang-tidy diagnostics | 13 | 1 |
| doxygen warnings | 17 | 2 |
| tests referencing the unit | 0 | 1 |

before: 2026-10-11T14:49:44 @ 162ba6b
after: 2026-10-11T16:08:46 @ 2a1d313 (dirty tree: 2 files)

### Audit findings by id

| id | before | after |
| --- | ---: | ---: |
| C05 | 1 | 1 |
| D01 | 2 | 0 |
| D04 | 1 | 0 |
| L05 | 0 | 1 |
| L10 | 6 | 6 |
| L11 | 6 | 6 |
| M02 | 1 | 0 |
| S01 | 1 | 0 |
| S04 | 1 | 0 |
| S06 | 1 | 0 |
| S07 | 1 | 1 |
| T01 | 1 | 0 |

### Compiler warnings in the target files: 10 fixed, 0 new, 0 unchanged

**fixed**
- `src/DMagMapping.cpp:9` base class ‘class hcDObject3D’ should be explicitly initialized in the copy constructor [-Wextra]
- `src/DMagMapping.cpp:9` base class ‘class MagMapping’ should be explicitly initialized in the copy constructor [-Wextra]
- `src/DMagMapping.cpp:67` declaration of ‘height’ shadows a member of ‘DMagMapping’ [-Wshadow]
- `src/DMagMapping.cpp:50` declaration of ‘numPhi’ shadows a member of ‘DMagMapping’ [-Wshadow]
- `src/DMagMapping.cpp:50` declaration of ‘numTheta’ shadows a member of ‘DMagMapping’ [-Wshadow]
- `src/DMagMapping.cpp:50` declaration of ‘maxSinLat’ shadows a member of ‘DMagMapping’ [-Wshadow]
- `src/DMagMapping.cpp:68` declaration of ‘compCoords’ shadows a member of ‘DMagMapping’ [-Wshadow]
- `src/DMagMapping.cpp:50` declaration of ‘sinLatFormat’ shadows a member of ‘DMagMapping’ [-Wshadow]
- `src/DMagMapping.cpp:67` declaration of ‘info’ shadows a member of ‘DMagMapping’ [-Wshadow]
- `src/DMagMapping.cpp:108` use of old-style cast to ‘class hcDObjectND<3, 9>*’ [-Wold-style-cast]

### clang-tidy by check

| check | before | after |
| --- | ---: | ---: |
| bugprone-derived-method-shadowing-base-method | 3 | 1 |
| cppcoreguidelines-avoid-magic-numbers | 3 | 0 |
| misc-const-correctness | 2 | 0 |
| modernize-use-auto | 1 | 0 |
| cppcoreguidelines-special-member-functions | 1 | 0 |
| cppcoreguidelines-owning-memory | 1 | 0 |
| cppcoreguidelines-explicit-virtual-functions,modernize-use-override | 1 | 0 |
| bugprone-copy-constructor-init | 1 | 0 |

### doxygen by category

| category | before | after |
| --- | ---: | ---: |
| config | 2 | 2 |
| incomplete | 1 | 0 |
| param-mismatch | 6 | 0 |
| undocumented | 8 | 0 |

## What changed, by pass

**DMagMapping** (DMagMapping.h/.cpp): a magnetic mapping drawn - a 3D object whose fragments are its lines as
Magline3D, coloured by their kinds; the PFSS solutions' inverse and forward maps in scene 2, and the lines mapped to
an EUV map's height. DMagMapping.h 39 -> 97 lines (most of it documentation), DMagMapping.cpp 111 -> 63.

- **Gate** (`1fc0abe`'s plan): DMM1 an hcFloat override; DMM3 copies deleted; the parked comments refactored.
- **Tests** (`1fc0abe`), 0 -> 8 (7 and the contract at the end), in a headless GL context on a radial solution: a
  Magline3D fragment a line, coloured as open and positive; hidden when new, visible once drawn; the visibility
  reaching every line; a read mapping drawn when asked; nothing drawn without lines; a lattice made untraced; the
  height through the float; a copy's plain fragments.
- **DMM1** (`136f5e1`): createAtHeight overrides MagMapping's in hcFloat - through a MagMapping& the lines were
  traced and not drawn, the floats moved the map 48 m below the grid's top; the callers' casts dropped.
  **DMM3** (`f38c395`): copies deleted - a copy's fragments were plain, where interpMagField casts them to Magline3D.
- **A-D** (`ee90342`): initNULL/clear gone (the default constructor hides the mapping, the lattice constructor and
  init() leave it visible as hcDObject3D::init() does - pinned); the destructor gone, one initial slot count;
  create3Dobject's visibility dance gone (DMM2: it saved the visibility after init() had reset it, so a mapping is
  visible once drawn - kept, said); the Magline3Ds made by make_unique and released into the set; the C cast to the
  base's lastOccSlot member replaced; the parked comments refactored. **E** (`9186349`): \file, the class (the
  fragments' order, drawing, visibility, not copied, GL), every member. **F** (`2a1d313`): the moves deleted and the
  destructor said; the contract asserted. The strict warnings went with A-D and DMM3 (20 -> 0: the shadowing
  parameters, the copy constructor's base).

## API changes and the call sites updated

- `createAtHeight(…, hcFloat height, …, hcFloat maxSinLatIn, …) override`: DPFSSsolution's two calls and euv's one
  drop their float casts; test_DPFSSsolution's pin reads the exact heights.
- Copy constructor and assignment deleted (no caller); moves deleted.
- `initNULL()`, `clear()` removed (no caller outside); the destructor implicit.

## Behaviour changes (each one deliberate)

- **DMM1, DMM3**, as listed in BUGS.md.

## Deliberately left, with reason

- **init() hides MagMapping::init()** (clang-tidy, the audit's S07): it extends the base's with the object's reset;
  importBinary keeps the base's, so a read mapping is drawn only when asked (documented).
- **create3Dobject leaves the mapping in no scene** (hcDObject3D::init()): the holders append it to the Sun after.
- **euv's second create3Dobject**: euv's call site - BUGS.md, for euv.

## Verification

- full build (`2a1d313`): `make -j` clean; `tu.py check --werror` on DMagMapping.cpp 0, other headers 0;
  `genmakedeps.py --check` up to date.
- tests: `make check` 96/96 binaries, 1973 tests; tests/test_DMagMapping.cpp 7 and its static_asserts.
- sanitizers: `make check-asan` 96 binaries, 1946 tests, clean.
- doxy_check 0 besides the Doxyfile's two config notices.
- scene 2's frame at 5 s byte-identical to level 11's reference; with the superconfig's solution (key I) - its maps
  drawn by DMagMapping - byte-identical to level 13's; no hyperpac process left.

## Commits

`1fc0abe` tests, `136f5e1` DMM1, `f38c395` DMM3, `ee90342` A-D, `9186349` E, `2a1d313` F.
