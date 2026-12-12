# Refactored: src/DMagline

## src/DMagline — before → after

| | before | after |
| --- | ---: | ---: |
| audit score | 14 | 7 |
| high / medium / low | 0 / 4 / 6 | 0 / 2 / 3 |
| public members documented | 9 / 11 | 9 / 9 |
| compiler warnings (target files) | 7 | 0 |
| compiler warnings (other headers) | 0 | 0 |
| clang-tidy diagnostics | 10 | 4 |
| doxygen warnings | 11 | 2 |
| tests referencing the unit | 3 | 4 |

before: 2026-10-10T21:48:01 @ 9daed76
after: 2026-10-10T22:12:45 @ ebde2ac (dirty tree: 3 files)

### Audit findings by id

| id | before | after |
| --- | ---: | ---: |
| D01 | 1 | 0 |
| D04 | 1 | 0 |
| L05 | 0 | 1 |
| L06 | 1 | 0 |
| M02 | 1 | 0 |
| M08 | 1 | 1 |
| S01 | 2 | 1 |
| S02 | 1 | 0 |
| S07 | 1 | 1 |
| S10 | 1 | 1 |

### Compiler warnings in the target files: 4 fixed, 0 new, 0 unchanged

**fixed**
- `src/DMagline.cpp:18` base class ‘class hcDLineStrip3D’ should be explicitly initialized in the copy constructor [-Wextra]
- `src/DMagline.cpp:44` declaration of ‘posdata’ shadows a member of ‘Magline3D’ [-Wshadow]
- `src/DMagline.cpp:44` declaration of ‘magdata’ shadows a member of ‘Magline3D’ [-Wshadow]
- `src/DMagline.cpp:44` declaration of ‘numSamples’ shadows a member of ‘Magline3D’ [-Wshadow]

### clang-tidy by check

| check | before | after |
| --- | ---: | ---: |
| modernize-use-equals-default | 2 | 0 |
| cppcoreguidelines-owning-memory | 2 | 0 |
| cppcoreguidelines-special-member-functions | 1 | 1 |
| bugprone-copy-constructor-init | 1 | 1 |
| misc-const-correctness | 1 | 1 |
| bugprone-throwing-static-initialization | 0 | 1 |
| google-explicit-constructor | 1 | 0 |
| modernize-use-auto | 1 | 0 |
| cppcoreguidelines-explicit-virtual-functions,modernize-use-override | 1 | 0 |

### doxygen by category

| category | before | after |
| --- | ---: | ---: |
| config | 2 | 2 |
| incomplete | 7 | 0 |
| undocumented | 2 | 0 |

## What changed, by pass

**Magline3D** (DMagline.h/.cpp): a magnetic field line drawn - a line strip through its samples, scaled by drawScale,
coloured by its kind from a shared texture container. The stored maps' lines on screen (DMagMapping), the
interpolated field's, the flux tubes' (parked). DMagline.h 50 -> 76 lines, DMagline.cpp 129 -> 126.

- **Gate** (`2febe4e`'s plan): DM1 and DM5 fixed; the parked comments refactored - kept commented.
- **Tests** (`2febe4e`), 0 -> 7 (9 at the end), in a headless GL context: the strip's vertices at drawScale, the
  colour slot by kind, a line from arrays, copies and assignment, a new line, the container's four colours, a traced
  line drawn.
- **DM1** (`9eb9b75`): traced with Magline's default tolerances and no debug print - `(true, false)` had meant epsMin
  0 (671 samples for a radial line, not 29; long lines lost) and a print per trace. **DM5** (`8ae9ab9`): arrays of more
  samples than a line holds refused - 1001 wrote past the room for 1000.
- **A** (`ea88ed7`): the empty constructor defaulted, the empty destructor gone. **B** (`a0418a6`): the vertices a
  vector. **C** (`2e32616`): the arrays as pointers to const, the grid const, the texture container `inline static`
  (main.cpp and globals.cpp lose its definition), the copies' base named. **D** (`3e2940a`): the parked comments
  refactored as chosen at the gate - the older palette against today's colours, the vertex print as a PRINTMSG
  (the old one printed y twice), the polarity flag's test beside the one it would replace; the older vector API's
  conversion merged into the live line it duplicates; the colours named by what decides them; the TODO a `\todo`.
  **E** (`a31ba44`): the file, the class, every member; the constructor from a Magline explicit. **Strict warnings**
  (`947fcda`) 7 -> 0: the shadowing parameters. **F** (`3072b26`): copied, explicit, virtual. **Remainder**
  (`ebde2ac`): the container made with `{}`.

## API changes and the call sites updated

- `textureContainer` `inline static`: its definitions in `main.cpp` and `tests/support/globals.cpp` removed.
- `Magline3D(const Magline &)` explicit (every caller constructs directly); the arrays taken as `const Vec3D *`;
  `createMaglineThroughPos` takes a const grid; the arrays parameters renamed `numSamplesIn`, `magdataIn`,
  `posdataIn`; the default constructor defaulted, the destructor gone.

## Behaviour changes (each one deliberate)

- **DM1, DM5**, as listed in BUGS.md.

## Deliberately left, with reason

- **The written copies** (tidy's special-member and copy-constructor-init, the audit's S01): the strip is rebuilt
  from the copied samples, not copied - so no moves are declared.
- **init(arrays) public** (S07): the arrays constructor's counterpart, as Magline's init() is.
- **Drawing by code, not by valid** - a `\todo`: a valid line with an empty upper half (code 4) is not drawn.
- **The container's static construction may throw** (tidy): it did where main.cpp defined it.

## Verification

- full build (`ebde2ac`): `make -j` clean; `tu.py check --werror` on DMagline.cpp 0; `genmakedeps.py --check` up to
  date.
- tests: `make check` 94/94 binaries, 1926 tests; tests/test_DMagline.cpp 9, all under the sanitizers too.
- sanitizers: `make check-asan` 94 binaries, 1900 tests, clean.
- doxy_check 0 besides the Doxyfile's two config notices.
- scene 2's frame at 5 s byte-identical to level 11's reference; with the superconfig's solution (key I) - its map's
  lines drawn as Magline3Ds - byte-identical to level 13's; no hyperpac process left.

## Commits

`2febe4e` tests, `9eb9b75` DM1, `8ae9ab9` DM5, `ea88ed7` A, `a0418a6` B, `2e32616` C, `3e2940a` D, `a31ba44` E,
`947fcda` strict warnings, `3072b26` F, `ebde2ac` the tidy remainder.
