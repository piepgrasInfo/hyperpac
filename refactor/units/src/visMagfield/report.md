# Refactored: src/visMagfield

## src/visMagfield — before → after

| | before | after |
| --- | ---: | ---: |
| audit score | 59 | 12 |
| high / medium / low | 2 / 11 / 27 | 0 / 0 / 12 |
| public members documented | 11 / 62 | 53 / 53 |
| compiler warnings (target files) | 92 | 0 |
| compiler warnings (other headers) | 1 | 1 |
| clang-tidy diagnostics | 151 | 29 |
| doxygen warnings | 62 | 2 |
| tests referencing the unit | 0 | 1 |

before: 2026-10-11T20:55:55 @ f35cfcc
after: 2026-10-11T23:36:17 @ c25040b (dirty tree: 2 files)

### Audit findings by id

| id | before | after |
| --- | ---: | ---: |
| C02 | 1 | 1 |
| C05 | 1 | 1 |
| D01 | 2 | 0 |
| D04 | 1 | 0 |
| L04 | 1 | 0 |
| L05 | 11 | 8 |
| L06 | 1 | 0 |
| L09 | 3 | 0 |
| L10 | 1 | 0 |
| L13 | 1 | 0 |
| M01 | 1 | 0 |
| M02 | 1 | 0 |
| M03 | 3 | 0 |
| M04 | 1 | 0 |
| M06 | 1 | 0 |
| M07 | 2 | 0 |
| M08 | 1 | 1 |
| S01 | 1 | 0 |
| S02 | 1 | 0 |
| S04 | 1 | 0 |
| S07 | 1 | 0 |
| S08 | 1 | 0 |
| S09 | 1 | 1 |
| T01 | 1 | 0 |

### Compiler warnings in the target files: 13 fixed, 0 new, 0 unchanged

**fixed**
- `src/visMagfield.cpp:71` declaration of ‘path’ shadows a member of ‘VisMagfield’ [-Wshadow]
- `src/visMagfield.cpp:87` conversion from ‘double’ to ‘float’ changes value from ‘-1.5707963267948966e+0’ to ‘-1.57079637e+0f’ [-Wfloat-conversion]
- `src/visMagfield.cpp:588` conversion from ‘double’ to ‘float’ changes value from ‘1.0000000000000001e-1’ to ‘1.00000001e-1f’ [-Wfloat-conversion]
- `src/visMagfield.cpp:859` use of old-style cast to ‘int’ [-Wold-style-cast]
- `src/visMagfield.cpp:627` conversion to ‘uint’ {aka ‘unsigned int’} from ‘int’ may change the sign of the result [-Wsign-conversion]
- `src/visMagfield.cpp:157` use of old-style cast to ‘class Fluxtube**’ [-Wold-style-cast]
- `src/visMagfield.cpp:386` conversion to ‘int’ from ‘uint’ {aka ‘unsigned int’} may change the sign of the result [-Wsign-conversion]
- `src/visMagfield.cpp:351` variable ‘resortcounter’ set but not used [-Wunused-but-set-variable=]
- `src/visMagfield.cpp:615` unused parameter ‘timediff’ [-Wunused-parameter]
- `src/visMagfield.cpp:633` unused parameter ‘programID’ [-Wunused-parameter]
- `src/visMagfield.cpp:640` declaration of ‘speedConstant’ shadows a global declaration [-Wshadow]
- `src/visMagfield.cpp:649` conversion from ‘int128’ {aka ‘__int128’} to ‘double’ may change value [-Wconversion]
- `src/visMagfield.cpp:652` conversion from ‘double’ to ‘float’ may change value [-Wfloat-conversion]

### clang-tidy by check

| check | before | after |
| --- | ---: | ---: |
| misc-const-correctness | 36 | 17 |
| cppcoreguidelines-avoid-magic-numbers | 18 | 11 |
| modernize-use-nullptr | 17 | 0 |
| cppcoreguidelines-pro-bounds-array-to-pointer-decay | 14 | 0 |
| cppcoreguidelines-narrowing-conversions | 14 | 0 |
| cppcoreguidelines-owning-memory | 12 | 0 |
| cert-err33-c | 7 | 0 |
| readability-simplify-boolean-expr | 4 | 0 |
| clang-analyzer-security.ArrayBound | 4 | 0 |
| readability-make-member-function-const | 2 | 1 |
| cppcoreguidelines-no-malloc | 3 | 0 |
| modernize-avoid-c-arrays | 3 | 0 |
| misc-unused-parameters | 2 | 0 |
| cppcoreguidelines-explicit-virtual-functions,modernize-use-override | 2 | 0 |
| cppcoreguidelines-init-variables | 2 | 0 |
| bugprone-multi-level-implicit-pointer-conversion | 2 | 0 |
| modernize-use-auto | 2 | 0 |
| bugprone-implicit-widening-of-multiplication-result | 1 | 0 |
| cppcoreguidelines-pro-type-member-init | 1 | 0 |
| cppcoreguidelines-pro-type-cstyle-cast | 1 | 0 |
| bugprone-derived-method-shadowing-base-method | 1 | 0 |
| readability-static-accessed-through-instance | 1 | 0 |
| google-explicit-constructor | 1 | 0 |
| cppcoreguidelines-special-member-functions | 1 | 0 |

### doxygen by category

| category | before | after |
| --- | ---: | ---: |
| config | 2 | 2 |
| incomplete | 9 | 0 |
| undocumented | 51 | 0 |

## What changed, by pass

**VisMagfield** (parked: laplaceSolverApp, its holder, is commented out): the Sun's field in a 3D scene of its own
that bundles the active solution's field lines into flux tubes (Fluxtube's only maker) and debugs one.
visMagfield.h 125 -> 194 lines (documentation), visMagfield.cpp 1225 -> 595.

- **Gate** (`46a144e`'s plan): refactor; the eight members declared and never defined kept as parked. Asked after:
  VM7.
- **Tests** (`46a144e`), 0 -> 2 (9 and the contract at the end), in a headless GL context with an inverse map's
  lines made by hand: converging feet one tube, radial lines none. The merge could not be characterized: it hung.
- **Fixes**: VM2 (`f2cdfd7`) delete for new[]; VM3 (`bcf9154`) the merge punned ints through a Vec2D - double
  now, garbage, a hang - an int table; VM4 (`39bd6a2`) tube 0 never merged, -1 taken for a tube; VM5 (`24cc2fe`)
  the line asked for its neighbour's validity; VM1 (`2746cbb`) a dozen members uninitialised; VM7 (`a15b78f`) old
  tubes deleted while the scene listed them.
- **A, B** (`fffcc61`): the constructor constructs, operator= (exit(1)) deleted, the path a string, the tubes and
  IDs containers; the 17 polled keys a KeyBindings table that handle() dispatches, as scene 2's - control() keeps
  the camera. **C, D** (`0b63810`): one neighbour() for four copies of the lattice walk; PRINTERR; strings for
  sprintf; boost out; the parked code labelled and refactored. **E** (`af046de`). **Strict warnings** (`b8a1d20`)
  92 -> 0. **F** (`30c9d83`). The Makefile's dependencies regenerated (`c25040b`): engine/input.h.

## API changes and the call sites updated

- The constructor takes a `const std::string &` and is explicit; operator= and the moves deleted; `clear()`,
  `initNULL()`, `init()` gone; `deleteFluxtubes()`, `handle()`, `keyBindings()` new; the eight undefined members
  commented as parked. No caller outside (laplaceSolverApp is commented out); Fluxtube's tests name it only in
  comments.

## Behaviour changes (each one deliberate)

- **VM1-VM5, VM7**, as listed in BUGS.md.
- The keys act on the press through handle() (they were polled in control()); the messages name Y for "Z".

## Deliberately left, with reason

- **VM8**: initMaglines saves the inverse map to the scene's folder path itself, which the export refuses -
  BUGS.md, open.
- **The members nothing uses** (the animation's counters, two text IDs): documented as unused, kept with the
  parked code that would use them.
- **clang-tidy's 29**: 17 PRINTERR 'mess', 11 magic numbers (the camera's and light's placing, the overlay's
  sizes), redrawTestTube() changes the debugged tube.

## Verification

- full build (`c25040b`): `make -j` clean; `tu.py check --werror` on visMagfield.cpp 0 (1 in another header, as
  before); `genmakedeps.py --check` up to date after the regeneration.
- tests: `make check` 99/99 binaries, 2005 tests; tests/test_visMagfield.cpp 9 and the contract.
- sanitizers: `make check-asan` 99 binaries, 1977 tests, clean.
- doxy_check 0 besides the Doxyfile's two config notices.
- scene 2 at 5 s and with key I at 20 s byte-identical to the references; no hyperpac process left.

## Commits

`46a144e` tests, `f2cdfd7` VM2, `bcf9154` VM3, `39bd6a2` VM4, `24cc2fe` VM5, `2746cbb` VM1, `a15b78f` VM7, `fffcc61`
A/B, `0b63810` C/D, `af046de` E, `b8a1d20` strict warnings, `30c9d83` F, `c25040b` the dependencies.
