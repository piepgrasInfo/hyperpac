# Refactored: engine/hcOrbit

## engine/hcOrbit — before → after

| | before | after |
| --- | ---: | ---: |
| audit score | 35 | 4 |
| high / medium / low | 1 / 8 / 14 | 0 / 0 / 4 |
| public members documented | 18 / 40 | 31 / 31 |
| compiler warnings (target files) | 37 | 0 |
| compiler warnings (other headers) | 0 | 0 |
| clang-tidy diagnostics | 106 | 11 |
| doxygen warnings | 27 | 2 |
| tests referencing the unit | 0 | 1 |

before: 2026-10-01T22:04:27 @ e1f7d2e (dirty tree: 3 files)
after: 2026-10-01T23:53:13 @ 1e4c830 (dirty tree: 4 files)

### Audit findings by id

| id | before | after |
| --- | ---: | ---: |
| C01 | 2 | 0 |
| C05 | 1 | 0 |
| D01 | 2 | 0 |
| D04 | 1 | 0 |
| L06 | 1 | 0 |
| L10 | 2 | 2 |
| M05 | 1 | 0 |
| S01 | 3 | 0 |
| S04 | 2 | 0 |
| S05 | 1 | 0 |
| S07 | 2 | 0 |
| S08 | 2 | 0 |
| S09 | 2 | 2 |
| T01 | 1 | 0 |

### Compiler warnings in the target files: 26 fixed, 0 new, 0 unchanged

**fixed**
- `engine/hcOrbit.cpp:28` declaration of ‘epoch’ shadows a member of ‘hcOrbit’ [-Wshadow]
- `engine/hcOrbit.cpp:28` declaration of ‘d_asc’ shadows a member of ‘hcOrbit’ [-Wshadow]
- `engine/hcOrbit.cpp:28` declaration of ‘d_w’ shadows a member of ‘hcOrbit’ [-Wshadow]
- `engine/hcOrbit.cpp:28` declaration of ‘d_mlong’ shadows a member of ‘hcOrbit’ [-Wshadow]
- `engine/hcOrbit.cpp:28` declaration of ‘d_inc’ shadows a member of ‘hcOrbit’ [-Wshadow]
- `engine/hcOrbit.cpp:28` declaration of ‘d_ecc’ shadows a member of ‘hcOrbit’ [-Wshadow]
- `engine/hcOrbit.cpp:28` declaration of ‘d_sma’ shadows a member of ‘hcOrbit’ [-Wshadow]
- `engine/hcOrbit.cpp:27` declaration of ‘asc0’ shadows a member of ‘hcOrbit’ [-Wshadow]
- `engine/hcOrbit.cpp:27` declaration of ‘w0’ shadows a member of ‘hcOrbit’ [-Wshadow]
- `engine/hcOrbit.cpp:27` declaration of ‘mlong0’ shadows a member of ‘hcOrbit’ [-Wshadow]
- `engine/hcOrbit.cpp:27` declaration of ‘inc0’ shadows a member of ‘hcOrbit’ [-Wshadow]
- `engine/hcOrbit.cpp:27` declaration of ‘ecc0’ shadows a member of ‘hcOrbit’ [-Wshadow]
- `engine/hcOrbit.cpp:27` declaration of ‘sma0’ shadows a member of ‘hcOrbit’ [-Wshadow]
- `engine/hcOrbit.cpp:101` conversion from ‘double’ to ‘int128’ {aka ‘__int128’} may change value [-Wfloat-conversion]
- `engine/hcOrbit.cpp:261` conversion from ‘long double’ to ‘double’ may change value [-Wfloat-conversion]
- `engine/hcOrbit.cpp:163` use of old-style cast to ‘long long int’ [-Wold-style-cast]
- `engine/hcOrbit.cpp:194` declaration of ‘phi0’ shadows a member of ‘hcObliquity’ [-Wshadow]
- `engine/hcOrbit.cpp:194` declaration of ‘decl’ shadows a member of ‘hcObliquity’ [-Wshadow]
- `engine/hcOrbit.cpp:194` declaration of ‘rasc’ shadows a member of ‘hcObliquity’ [-Wshadow]
- `engine/hcOrbit.cpp:194` declaration of ‘angle’ shadows a member of ‘hcObliquity’ [-Wshadow]
- `engine/hcOrbit.cpp:231` use of old-style cast to ‘double’ [-Wold-style-cast]
- `engine/hcOrbit.cpp:231` useless cast to type ‘double’ [-Wuseless-cast]
- `engine/hcOrbit.cpp:238` use of old-style cast to ‘long int’ [-Wold-style-cast]
- `engine/hcOrbit.cpp:239` use of old-style cast to ‘float’ [-Wold-style-cast]
- `engine/hcOrbit.cpp:239` conversion from ‘__int128’ to ‘float’ may change value [-Wconversion]
- `engine/hcOrbit.cpp:255` unused variable ‘deltaEQU’ [-Wunused-variable]

### clang-tidy by check

| check | before | after |
| --- | ---: | ---: |
| misc-const-correctness | 31 | 0 |
| cppcoreguidelines-avoid-magic-numbers | 19 | 7 |
| cppcoreguidelines-prefer-member-initializer | 18 | 0 |
| cppcoreguidelines-narrowing-conversions | 12 | 0 |
| readability-make-member-function-const | 6 | 0 |
| bugprone-integer-division | 3 | 3 |
| cppcoreguidelines-init-variables | 5 | 0 |
| cppcoreguidelines-pro-type-member-init | 4 | 0 |
| modernize-use-equals-default | 2 | 0 |
| modernize-use-nodiscard | 2 | 0 |
| cppcoreguidelines-special-member-functions | 2 | 0 |
| modernize-use-auto | 1 | 0 |
| bugprone-implicit-widening-of-multiplication-result | 1 | 0 |
| modernize-return-braced-init-list | 0 | 1 |

### doxygen by category

| category | before | after |
| --- | ---: | ---: |
| config | 2 | 2 |
| incomplete | 6 | 0 |
| undocumented | 19 | 0 |

## What changed, by pass

Two classes. **hcOrbit** places a body by JPL's approximate Keplerian elements; **hcObliquity** turns it about its
pole. Both are live every frame of the star system (hcSSObjects' hcPlanet). 283 + 86 lines became 201 + 170, the
header mostly documentation.

- **Gate** (`cc6e04e`):
  - OR4 fixed;
  - `createDrawableOrbit` defined;
  - OR1/OR2, OR3/OR6 and OR5 **deferred**, each explained on one page as asked (`julian-centuries.pdf`,
    `no-motion-and-hyperbolic.pdf`, `ecliptic-obliquity.pdf`).

  Measured before writing the pages, two of my gate claims were corrected: the bodies lag rather than run fast,
  and Kepler's iteration ends for e ≥ 1, while the position is what turns NaN.
- **Tests** (`763ac03`): positions against Kepler's equation solved independently in the test; the deferred
  findings pinned as they are, naming their pages.
- **Fix** OR4 (`a630548`): the rotation period was truncated to whole seconds. Uranus' 17.24 h lost one a turn,
  1.012 rad (58°) after 10 000 turns; it is now kept to the nanosecond.
- **A** (`fde12b1`): plain values. Default member initializers, the rule of zero, no virtual destructor, and
  constructor parameters named for what they are.
- **B**: nothing to do; the pair owns no memory.
- **C** (`992e3e0`): every evaluation const and `[[nodiscard]]`; 31 locals const.
- **Feature** (`a5c5636`): `createDrawableOrbit` returns a closed line strip over one period as a
  `std::unique_ptr` (the declaration returned a reference to a heap object), and null for an orbit without
  motion.
- **D** (`5285e89`):
  - the century a named constant pointing to its page, `secondsPerDay` for 86400 (hcConstants' todo), each
    deferred computation commented with its page;
  - `std::remainder` for the mean anomaly, double math, `static_cast`s.
- **E** (`d6d4b41`): the file, both classes and every member. The epoch was documented as "TT seconds" but is in
  nanoseconds.
- **F** (`1e4c830`): epochs, the rotation angle before J2000, the orientation a rotation, plain values. 19 tests.

## API changes and the call sites updated

- The constructors' parameter names; no signature change. `initNULL()` and the hand-written copies are gone, with
  no caller outside the pair.
- The const and `[[nodiscard]]` getters break no caller: every caller uses the results.
- `createDrawableOrbit(time, scale, numPoints, colour)` is defined, returning `std::unique_ptr<hcDLineStrip3D>`.
  It was never callable before.
- `engine/hcConstants.h`'s doc of `secondsPerDay` is updated (hcOrbit's reference and its todo list).

## Behaviour changes (each one deliberate)

- OR4: Uranus' rotation no longer drifts. The other bodies were exact already.
- The rotation's fraction of a turn is computed in double, not float: changes below 1e-7 rad. Positions now use
  double math instead of long double: changes below a metre, within the tests' tolerance.

## Deliberately left, with reason

- **OR1/OR2, OR3/OR6, OR5**: deferred by decision, explained on their pages, and open in BUGS.md.
- **S09 public data**: the elements are the orbit; a plain value.
- **L10, 13 parameters**: JPL's six elements, six rates and an epoch. A struct of them would be a call-site change
  in hcStarSystem (ten orbits), left to that unit.
- **Magic numbers (7)**: the line's default colour and points, Kepler's tolerance.

## Verification

- full build: `make -j16`, 0 errors; the pair at 0 warnings with the strict set; doxygen 0.
- tests: `make check` — 59 of 59 binaries; `test_hcOrbit` 19.
- sanitizers: `make check-asan` — 59 of 59, no report.
- frame time: at level 8's end; the star system's places and turns are per-frame work.

## Commits

- plan and the three pages `cc6e04e` · tests `763ac03` · OR4 `a630548`
- passes: A `fde12b1` · C `992e3e0` · feature `a5c5636` · D `5285e89` · E `d6d4b41` · F `1e4c830`

## Addendum (2026-10-02): the deferred findings fixed

At hcSSObjects' gate the user had the four deferred findings fixed as their pages propose, each in its own commit with
its test failing first:
- OR1/OR2 `b27b05d`: Julian centuries, counted to the second by one function.
- OR3 `176b2a2`: 0 for no period. check-asan gained `float-cast-overflow`, which found two more, both fixed:
  `5ce39ab` (hcMenu) and `4e4168c` (test_hcStarSystem).
- OR6 `9100119`: an eccentricity outside [0, 1) is reported, and the body placed at the focus.
- OR5 `90d861c`: the IAU's frame in the ecliptic. The sign check the page asked for failed for half the poles
  (Jupiter 40.9°, Pluto 35.0°).
- `3f0d74e`: the ecliptic constants named in hcConstants and shared.

The test file has 23 tests now; its `near()` no longer lets NaN pass. The pages' status sections say what was done.
