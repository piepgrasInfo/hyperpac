# Refactored: src/interpMagField

## src/interpMagField — before → after

| | before | after |
| --- | ---: | ---: |
| audit score | 61 | 35 |
| high / medium / low | 2 / 12 / 27 | 1 / 2 / 26 |
| public members documented | 29 / 77 | 71 / 71 |
| compiler warnings (target files) | 95 | 0 |
| compiler warnings (other headers) | 4 | 4 |
| clang-tidy diagnostics | 511 | 163 |
| doxygen warnings | 60 | 2 |
| tests referencing the unit | 1 | 2 |

before: 2026-10-11T17:15:42 @ 8eead00
after: 2026-10-11T20:53:48 @ d72687e (dirty tree: 2 files)

### Audit findings by id

| id | before | after |
| --- | ---: | ---: |
| C01 | 1 | 0 |
| C02 | 1 | 1 |
| C05 | 2 | 2 |
| D01 | 4 | 0 |
| D04 | 1 | 0 |
| D05 | 1 | 0 |
| L01 | 3 | 1 |
| L04 | 1 | 0 |
| L05 | 8 | 17 |
| L06 | 2 | 0 |
| L09 | 4 | 3 |
| L13 | 1 | 0 |
| M01 | 2 | 1 |
| M02 | 1 | 1 |
| M04 | 1 | 0 |
| M05 | 1 | 0 |
| M08 | 2 | 1 |
| S01 | 1 | 0 |
| S06 | 1 | 0 |
| S07 | 2 | 1 |
| S08 | 2 | 0 |
| S09 | 2 | 2 |

### Compiler warnings in the target files: 13 fixed, 0 new, 0 unchanged

**fixed**
- `src/interpMagField.cpp:71` declaration of ‘solution’ shadows a member of ‘TrackedMagline’ [-Wshadow]
- `src/interpMagField.cpp:71` declaration of ‘magfield’ shadows a member of ‘TrackedMagline’ [-Wshadow]
- `src/interpMagField.cpp:760` conversion from ‘double’ to ‘float’ changes value from ‘6.2831853071795862e+0’ to ‘6.28318548e+0f’ [-Wfloat-conversion]
- `src/interpMagField.cpp:760` conversion from ‘double’ to ‘float’ may change value [-Wfloat-conversion]
- `src/interpMagField.cpp:89` declaration of ‘ssScribble’ shadows a member of ‘TrackedMagline’ [-Wshadow]
- `src/interpMagField.cpp:90` declaration of ‘photScribble’ shadows a member of ‘TrackedMagline’ [-Wshadow]
- `src/interpMagField.cpp:193` use of old-style cast to ‘long unsigned int’ [-Wold-style-cast]
- `src/interpMagField.cpp:944` conversion to ‘uint’ {aka ‘unsigned int’} from ‘int’ may change the sign of the result [-Wsign-conversion]
- `src/interpMagField.cpp:874` conversion to ‘int’ from ‘uint’ {aka ‘unsigned int’} may change the sign of the result [-Wsign-conversion]
- `src/interpMagField.cpp:932` use of old-style cast to ‘double’ [-Wold-style-cast]
- `src/interpMagField.cpp:932` useless cast to type ‘double’ [-Wuseless-cast]
- `src/interpMagField.cpp:968` conversion to ‘GLsizei’ {aka ‘int’} from ‘uint’ {aka ‘unsigned int’} may change the sign of the result [-Wsign-conversion]
- `src/interpMagField.cpp:1420` conversion from ‘double’ to ‘float’ changes value from ‘2.3000000000000001e-1’ to ‘2.30000004e-1f’ [-Wfloat-conversion]

### clang-tidy by check

| check | before | after |
| --- | ---: | ---: |
| cppcoreguidelines-avoid-magic-numbers | 193 | 131 |
| misc-const-correctness | 98 | 20 |
| modernize-use-nullptr | 101 | 0 |
| cppcoreguidelines-narrowing-conversions | 29 | 0 |
| cppcoreguidelines-owning-memory | 25 | 0 |
| modernize-use-auto | 18 | 6 |
| bugprone-unused-local-non-trivial-variable | 11 | 0 |
| bugprone-throwing-static-initialization | 4 | 4 |
| cppcoreguidelines-pro-type-cstyle-cast | 8 | 0 |
| cppcoreguidelines-explicit-virtual-functions,modernize-use-override | 5 | 0 |
| google-build-using-namespace | 3 | 1 |
| cppcoreguidelines-avoid-non-const-global-variables | 4 | 0 |
| cppcoreguidelines-pro-type-member-init | 2 | 0 |
| cert-err33-c | 2 | 0 |
| readability-convert-member-functions-to-static | 1 | 1 |
| cppcoreguidelines-special-member-functions | 2 | 0 |
| readability-make-member-function-const | 1 | 0 |
| readability-static-accessed-through-instance | 1 | 0 |
| bugprone-implicit-widening-of-multiplication-result | 1 | 0 |
| bugprone-derived-method-shadowing-base-method | 1 | 0 |
| cppcoreguidelines-init-variables | 1 | 0 |

### doxygen by category

| category | before | after |
| --- | ---: | ---: |
| config | 2 | 2 |
| incomplete | 8 | 0 |
| other | 1 | 0 |
| undocumented | 49 | 0 |

## What changed, by pass

**InterplanetaryMagField** (scene 2): the solar system with the Sun as HelioMagfield and its PFSS solutions, Ulysses
and its instruments, the flares, an overlay of the active solution's polarity maps with backmapped points and
labels, and 22 keys. **TrackedMagline**: a field line traced from a point through a solution, drawn in its inverse
map and marked on the overlay's maps. interpMagField.h 195 -> 262 lines (documentation), interpMagField.cpp
1463 -> 1218.

- **Gate** (`616c53d`'s plan): IM1-IM3 fixed; the parked code refactored; keys X and Y end the program cleanly.
  Asked after: IM4 and IM5 fixed.
- **Tests** (`616c53d`), 3 -> 7 and the contract, in a headless GL context with the program's data: the field made
  as the program makes it (a static, after initGlobals()), its labels with no solution, a bundle of tracked lines
  on a small radial solution. The field takes 20 s to make, 157 s under the sanitizers.
- **Fixes**: IM1 (`9fb553c`) four members never set - a field made in used memory segfaulted; IM3 (`1f165b9`)
  clearing tracked lines left the inverse map out of its sun; IM2 (`53a7bc4`) a remade map's tracked lines leaked
  their marks; IM4 (`04815e1`) a destroyed tracked line leaked its marks; IM5 (`901bff7`) Y without a solution
  crashed. X and Y (`48ba371`) ask the window to close for exit(1) - the main loop (engine/drawfunc.cpp) did not
  ask the window at all, so it does now, and the window's close button ends the program too; the commit first
  claimed the loop asked, which was wrong - amended before going on.
- **A, B** (`e13d2bd`): default member initialisers (initNULL, clear gone), init() private; TrackedMagline's
  initNULL/init/clear gone for its constructor; every object handed to an owner that takes it over made by
  handedOver<>(); the screenshot's pixels a vector. **C, D** (`cf6842b`): PRINTERR, nullptr, no C casts, boost and
  its using-directives out, the colours and the font file-local; the parked code refactored and labelled where it
  stands - the other spacecraft and instruments, ACE's dump (its exit(1) a return), the EIT container, the Parker
  spiral, the debug prints, the marks moved over a new image, the ID label, screenshotCompilation's views (one
  table), X's analyses after its return (kept compiled: vectors for new[], a return for exit(1)), Y's cover image.
  **E** (`57a267c`): both classes and every member, the ownership of everything made. **Strict warnings**
  (`2d004aa`) 95 -> 0: overlayPos() for the float posTransform(), unsigned descending loops. **Remainder and F**
  (`d72687e`): the unused trajectory names into their parked lines, the moves deleted, the contract.

## API changes and the call sites updated

- `initNULL()`, `clear()` gone, `init()` private (no caller outside); `TrackedMagline::init()`, `initNULL()`,
  `clear()` gone; TrackedMagline has a destructor; both classes' moves deleted; `dump()` const.
- `computeRotationsAndExit(GLFWwindow *)` (private; its key passes the window).
- engine/drawfunc.cpp: the loop ends when the window should close as well as on Escape.
- tests/test_hcStarSystem.cpp: its comment about zeroed storage, now untrue, removed.

## Behaviour changes (each one deliberate)

- **IM1-IM5**, X and Y, as listed in BUGS.md; the window's close button ends the program.
- The parked spacecraft's progress messages ("Stereo-A..." and the others), printed though nothing was made, are
  gone.

## Deliberately left, with reason

- **TrackedMagline's raw line and marks** (the audit's M01, M02): their ownership moves to the inverse map and the
  overlay's images, which take raw pointers - documented per member and in the class; the deletes free only what
  is still its own.
- **init() private but two-phase** (S07): the constructor's body, kept apart for its length.
- **The 4 warnings in other headers**: -Woverloaded-virtual - draw(float, GLuint) and update() hide the bases'
  overloads, the engine's design.
- **clang-tidy's 163**: 131 magic numbers (the overlay's layout, colours, dates, the parked periods), 20 PRINTERR
  'mess', static initialisers that may throw (as the program has them), `using namespace std`, screenshot() an
  instance's act.

## Verification

- full build (`d72687e`): `make -j` clean; `tu.py check --werror` on interpMagField.cpp 0; `genmakedeps.py --check`
  up to date.
- tests: `make check` 98/98 binaries, 1996 tests; tests/test_interpMagField.cpp 7 and the contract,
  test_hcStarSystem 11.
- sanitizers: `make check-asan` 98 binaries, 1968 tests, clean (IM1's test skipped there: the plain run shows it).
- doxy_check 0 besides the Doxyfile's two config notices.
- scene 2 - this unit - byte-identical at 5 s to level 11's reference, and with the superconfig's solution (key I)
  at 20 s to level 13's; no hyperpac process left.

## Commits

`616c53d` tests, `9fb553c` IM1, `1f165b9` IM3, `53a7bc4` IM2, `48ba371` X and Y, `04815e1` IM4, `901bff7` IM5,
`e13d2bd` A/B, `cf6842b` C/D, `57a267c` E, `2d004aa` strict warnings, `d72687e` the remainder and F.
