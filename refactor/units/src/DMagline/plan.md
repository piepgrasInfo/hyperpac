# Refactoring plan: src/DMagline

Files: `src/DMagline.h`, `src/DMagline.cpp`. Classes: Magline3D.
Snapshot `before` taken 2026-10-10T21:48:01 @ 9daed76.

| | before |
| --- | ---: |
| audit score (high / medium / low) | 14 (0 / 4 / 6) |
| public members documented | 9 / 11 |
| compiler warnings in the target files | 7 |
| clang-tidy diagnostics | 10 |
| doxygen warnings | 11 |
| tests referencing the unit | tests/test_delaunayTriangulationSpherical.cpp:11, tests/test_delaunayTriangulationUtils.cpp:8, tests/support/globals.cpp:20 |

Call sites (`usages.py`): 15 files. DMagMapping draws a stored map's lines through `Magline3D(const Magline &)`
(scene 2 with a solution); interpMagField copies one; fluxtube (parked) makes them from arrays and traces them;
visMagfield (parked) copies; main.cpp and tests/support/globals.cpp define the texture container.

## Findings that decide the plan

Read in full; a scratch probe (deleted) traced radial and wound fields through Magline and Magline3D.

- **DM1, the tracing's arguments** (`DMagline.cpp:101`; BUGS.md's row from magline): `(grid, pos, true, false)` -
  against `(grid, pos, debug, epsMin = 1E1, epsMax = 1E2)` the debug print on and epsMin 0, so the step never grows:
  a radial line has 671 samples, not 29; a wound field's (271 by the defaults) passes the 1000-sample limit and is
  lost; each trace prints a line. Its only caller is fluxtube (parked).
- **DM5, the arrays' constructor and init** (`:28-54`): copy `numSamples` samples into room for 1000, unchecked -
  past it for more. Only fluxtube (parked) calls them.
- **Not a bug:** the colours' indices - 0 for a line whose lowest B_r is negative (colorNegative), 1 positive, 2
  closed, 3 invalid - match initStaticMembers; the comments "rising"/"descending" contradict the container's
  "downward"/"upward" and go.
- **Parked:** initStaticMembers' commented colours (the older palette and the PRESENTATION choice), init3Dfragment's
  commented conversion and print, the commented `!polarity` test.

**Structure:** an empty default constructor and destructor; a copy constructor that rebuilds the drawing from the
copied samples (hcDLineStrip3D not copied) and an assignment that copies both bases; `new[]` for the vertices;
the static texture container defined in main.cpp and globals.cpp; the parameters shadowing Magline's members.

## Plan

| # | Findings | Change | Behaviour | API / call sites | Pass |
| --- | --- | --- | --- | --- | --- |
| 1 | T01 | characterization (HeadlessGL): a line drawn from a Magline - vertices at drawScale, the colour by kind; from arrays; copies; the texture container's four colours | - | - | tests |
| 2 | DM1 | traced with the defaults, debug off | changed | - | fix |
| 3 | DM5 | more than maxNumPointsPerMagline samples refused, reported | changed | - | fix |
| 4 | - | defaulted constructor and destructor | preserved | - | A |
| 5 | - | the vertices a vector | preserved | - | B |
| 6 | - | const, the container `inline static` | preserved | main.cpp, globals.cpp | C |
| 7 | - | the parked groups marked, the TODO, shadowing | preserved | - | D |
| 8 | - | \file, the class, every member | - | - | E |
| 9 | - | strict warnings (7), the contract | - | - | F |

## Questions for the user

- DM1 and DM5: fix (both reach only the parked fluxtube today).
- The parked comments: refactor or go.
