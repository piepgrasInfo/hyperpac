# Refactored: engine/math/hcCoordTransform

## engine/math/hcCoordTransform — before → after

| | before | after |
| --- | ---: | ---: |
| audit score | 5 | 0 |
| high / medium / low | 0 / 2 / 1 | 0 / 0 / 0 |
| public members documented | 0 / 0 | 0 / 0 |
| compiler warnings (target files) | 62 | 0 |
| compiler warnings (other headers) | 0 | 0 |
| clang-tidy diagnostics | 399 | 62 |
| doxygen warnings | 3 | 3 |
| tests referencing the unit | 1 | 1 |

before: 2026-09-27T11:22:48 @ 29d631d
after: 2026-09-27T11:41:29 @ e925dc2 (dirty tree: 2 files)

### Audit findings by id

| id | before | after |
| --- | ---: | ---: |
| D04 | 1 | 0 |
| L01 | 1 | 1 |
| L02 | 1 | 0 |
| M05 | 1 | 0 |

### Compiler warnings in the target files: 4 fixed, 0 new, 0 unchanged

**fixed**
- `engine/math/hcCoordTransform.cpp:760` conversion from ‘long double’ to ‘double’ may change value [-Wfloat-conversion]
- `engine/math/hcCoordTransform.cpp:802` use of old-style cast to ‘double’ [-Wold-style-cast]
- `engine/math/hcCoordTransform.cpp:802` useless cast to type ‘double’ [-Wuseless-cast]
- `engine/math/hcCoordTransform.cpp:757` conversion from ‘long int’ to ‘double’ may change value [-Wconversion]

### clang-tidy by check

| check | before | after |
| --- | ---: | ---: |
| cppcoreguidelines-avoid-magic-numbers | 203 | 45 |
| misc-const-correctness | 153 | 0 |
| cppcoreguidelines-narrowing-conversions | 34 | 0 |
| modernize-use-auto | 0 | 12 |
| readability-inconsistent-declaration-parameter-name | 5 | 0 |
| modernize-return-braced-init-list | 0 | 3 |
| google-build-using-namespace | 1 | 1 |
| readability-avoid-const-params-in-decls | 2 | 0 |
| cppcoreguidelines-avoid-non-const-global-variables | 1 | 1 |

### doxygen by category

| category | before | after |
| --- | ---: | ---: |
| config | 2 | 2 |
| stale-doc | 1 | 1 |

The documentation row reads 0/0 because the audit counts class members, and this unit is 35 free
functions: all 35 are documented now, which `doxy_check.py` checks (its three remaining lines are the
Doxyfile's two config notices and `Vec3D::convVecHAE2SW`, defined here but declared in hcVec.h, outside a
pair-only run).

## What changed, by pass

- **Tests first** (`29d631d`) — 23 tests against independent values (the ecliptic pole at RA 18h, the solstice,
  5029.0966"/century of precession, the solar axis at ecliptic (Ω - 90°, 82.75°), the Carrington period, the
  galactic pole), inverse pairs, the SPICE functions in a fixture that loads `../data/kernels` and skips
  without them. They found K4, K5 and K6; K1 was found reading.
- **K1** (`7c5fe65`) — Hapgood's HEEQ pair reads one UTC clock, seconds included (decided: both functions).
- **K4/K6** (`6fe7fd3`) — the galactic pair is the exact J2000 rotation (Hipparcos) after the ecliptic one.
- **K5** (`9e07e71`) — `HGC2GEI_c` is `GEI2HGC_c`'s inverse; the Sun's geocentric position and the IAU rotation
  are one helper each.
- **A** — no classes.
- **C + D** (`a261221`) — K2's six UB downcasts; every `long double` narrowing named; 101 const locals;
  by-reference parameters; matching parameter names; `cycPhi` file-local; dead code and commented-out
  alternatives out; the SPICE functions declared under `#ifdef GUI`; guard. Bit for bit the same as before
  (a hash of every function over 81 directions and 4 dates, SPICE included, `6fee8e01dc4fe7f2`). Warnings
  62 → 0.
- **E** (`7d445e9`) — `\file` with the systems table (GEI's z axis corrected), conventions and sources; all 35
  functions.
- **F** (`e925dc2`) — Hapgood's HAE is of date; the two heliographic models agree to 2E-3 rad. 25 tests.

## API changes and the call sites updated

- By-value `Vec2D`/`Vec3D` parameters became `const &` (`hcTFcelCoords`, `GSE2HAE`, `HAE2GSE`, `HAE2HEEQ`,
  `HEEQ2HAE`, `HAE2HEEQ2`, `HEEQ2HAE2`); `convDeg2HMS`'s angle by value. Call sites compile unchanged.
- The twelve SPICE functions are declared only in GUI builds, as they were only defined in them: a non-GUI
  caller gets a compile error instead of a link error. Every caller builds with GUI.

## Behaviour changes (each one deliberate)

- **K1** — `HAE2HEEQ2` reads the clock in UTC; both Hapgood functions count seconds. `hcTrajectory`'s
  `HEEQ2HAE2` results move by up to 0.0007°.
- **K4/K6** — `hcTFcelECL2GAL`/`GAL2ECL` are exact and take ecliptic coordinates. No caller.
- **K5** — `HGC2GEI_c` and `HGC2HAE_c2` invert their partners. No caller.

## Deliberately left, with reason

- `HAE2Car_s` — declared, not implemented; kept by decision, documented, in BUGS.md.
- `hcTFcelCoords` keeps Smith's half-angle formula: exact to 1E-8 rad for the origins the unit uses (all on
  both equators), documented with its condition.
- tidy's 62: 45 magic numbers (the models' published constants), 12 `use-auto`, 3 braced returns, the
  `extern Spicer spicer` global, `using namespace std` in the .cpp (the project allows it).
- Two thirds of the functions have no caller: parked, kept, now documented and tested.

## Verification

- full build `make -k -j16 all`: 0 errors. tests: 24 suites green, plain and under ASan/UBSan; 25 in this
  unit, 7 of them through SPICE (skipped without the kernels).
- `tu.py check --werror` 0; `doxy_check.py` as above.
- One slip on the way: the first pass-E commit was made while the build failed (a regex took the `/*!`
  openers with the `\param` lines); the test run had used an older binary. Found at once, fixed and amended
  before anything else.

## Commits

`29d631d` tests · `74d0891` plan · `7c5fe65` K1 · `6fe7fd3` K4/K6 · `9e07e71` K5 · `a261221` C + D · `7d445e9` E ·
`e925dc2` F
