# Refactored: engine/spice

## engine/spice — before → after

| | before | after |
| --- | ---: | ---: |
| audit score | 22 | 4 |
| high / medium / low | 0 / 8 / 6 | 0 / 0 / 4 |
| public members documented | 7 / 14 | 11 / 11 |
| compiler warnings (target files) | 2 | 0 |
| compiler warnings (other headers) | 0 | 0 |
| clang-tidy diagnostics | 180 | 175 |
| doxygen warnings | 24 | 2 |
| tests referencing the unit | 5 | 6 |

before: 2026-10-03T09:15:59 @ cd731e7
after: 2026-10-03T11:32:02 @ e79a445

### Audit findings by id

| id | before | after |
| --- | ---: | ---: |
| C01 | 1 | 0 |
| C02 | 1 | 0 |
| C04 | 3 | 0 |
| C05 | 1 | 1 |
| D01 | 2 | 0 |
| D04 | 1 | 0 |
| L01 | 1 | 1 |
| L04 | 1 | 1 |
| L09 | 1 | 1 |
| M03 | 1 | 0 |
| M05 | 1 | 1 |
| S01 | 1 | 0 |

### Compiler warnings in the target files: 2 fixed, 0 new, 0 unchanged

**fixed**
- `src/spice.cpp:18` unused parameter ‘other’ [-Wunused-parameter]
- `src/spice.cpp:10` use of old-style cast to ‘SpiceDouble’ {aka ‘double’} [-Wold-style-cast]

### clang-tidy by check

| check | before | after |
| --- | ---: | ---: |
| cppcoreguidelines-pro-bounds-array-to-pointer-decay | 54 | 54 |
| cppcoreguidelines-avoid-magic-numbers | 47 | 49 |
| modernize-avoid-c-arrays | 30 | 30 |
| cert-err33-c | 18 | 18 |
| cppcoreguidelines-init-variables | 16 | 16 |
| readability-convert-member-functions-to-static | 5 | 0 |
| cppcoreguidelines-macro-usage | 3 | 0 |
| performance-inefficient-string-concatenation | 0 | 3 |
| misc-const-correctness | 0 | 3 |
| modernize-use-equals-default | 2 | 0 |
| modernize-return-braced-init-list | 1 | 1 |
| google-build-using-namespace | 1 | 1 |
| readability-avoid-const-params-in-decls | 2 | 0 |
| cppcoreguidelines-special-member-functions | 1 | 0 |

### doxygen by category

| category | before | after |
| --- | ---: | ---: |
| config | 2 | 2 |
| incomplete | 13 | 0 |
| stale-doc | 2 | 0 |
| undocumented | 7 | 0 |

## What changed, by pass

**Spicer**, the wrapper around NASA NAIF's SPICE toolkit: kernels, positions of bodies, frame transforms. Moved
from src/ to engine/ in pass D, as decided.

- **Gate** (`e28e4d5`):
  - static members, the objects gone;
  - the move to engine/;
  - every unused part kept;
  - SP1 and SP2 deferred, to be read first. SP1 was selected but asked to be deferred, so it is deferred.
- **Tests** (`010b41a`), 8, against the real kernels:
  - the Earth an astronomical unit from the Sun in the ecliptic;
  - the heliocentric views of date and J2000, the heliographic one and `HAE2HGC`;
  - frame transforms keeping lengths and undone, a state with its velocity;
  - an unknown body, frame and kernel reported.
- **A** (`240c505`):
  - every member static, the class not instantiable;
  - the global `spicer` (main.cpp, tests/support/globals.cpp), hcCoordTransform's extern, hcTrajectory's local and
    the tests' gone;
  - the calls `Spicer::...`.
- **C** (`b0c8660`): names, vectors and states by const reference; `[[nodiscard]]` where no caller drops the result.
- **D** (`cc565bb`):
  - into engine/spice.{h,cpp}: two engine → src edges closed; ten includes, the Makefile, the map's module list and
    the record follow;
  - an unused `#define` gone, two typed;
  - PRINTERR; the tutorial's `sprintf` → `snprintf`.
- **E** (`bb78988`): the file, the class, every member. **SP2 withdrawn**: a misreading, see below.
- **F** (`e79a445`): not instantiable; a failed call takes its error once.

## API changes and the call sites updated

- **The header's path** is `engine/spice.h`: hcCoordTransform.cpp, hcTrajectory.cpp, main.cpp, five test files
  and the test support.
- **Static members:**
  - hcCoordTransform.cpp's 13 calls are `Spicer::...`, hcTrajectory.cpp's 1, main.cpp's parked block's 2;
  - the global `Spicer spicer` and its extern are gone, with negotiator.h's commented-out extern.
- **Parameters:** names by `const std::string &` (three took a mutable reference), the position and the state by
  const reference.
- **`[[nodiscard]]`** on the positions, the transforms and `checkError()`.

## Behaviour changes (each one deliberate)

- **The copy assignment** that printed "Spicer::ass op not implemented!" is gone with the objects.
- **The reports** go through PRINTERR, and "trasform" is spelled right.
- **Not a change:**
  - every position and transform;
  - SP1's buffers, deferred.

## Deliberately left, with reason

- **SP1, the names cut by fixed buffers:** deferred, as decided, to be read first (BUGS.md, the plan).
- **SP2, withdrawn:** I had read `getHGCpos` as keeping its error to itself. It is reported, by SPICE's own error
  output and `checkError()`'s message; only `getPos()`'s extra line is missing. Checked with an unknown body and
  pinned by a test.
- **The unused parts**, kept as decided: `getPosHAE_ofDate`, `getHGCpos`, `HAE2HGC`, and `testfunc()`, SPICE's
  interactive tutorial. Not run by a test: it waits for an answer on the console.
- **The kernels' path**, relative to the working directory: the program's convention (bin/).
- **clang-tidy, 175:**
  - SPICE's C interface: char buffers and arrays it fills (84), variables it writes (16);
  - the tutorial's `printf` results (18), and constants (49).

## Verification

- full build: `make -j16`, 0 errors; the pair 0 warnings with the strict set (2 before); doxygen 0 but config.
- tests:
  - test_spice 9, against the kernels;
  - test_hcCoordTransform 25, hcTrajectory 44, hcOrbit 23, hcStarSystem 11, all through Spicer;
  - `make check`: 69 of 69 binaries, 1400 tests; `make check-asan`: 69 of 69, 1390, no report.
- `tools/genmakedeps.py --check`: up to date.

## Commits

- plan and gate `e28e4d5` · tests `010b41a`
- passes: A `240c505` · C `b0c8660` · D `cc565bb` · E `bb78988` · F `e79a445`
