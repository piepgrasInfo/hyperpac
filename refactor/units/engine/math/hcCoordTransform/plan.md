# Refactoring plan: engine/math/hcCoordTransform

Files: `engine/math/hcCoordTransform.h`, `engine/math/hcCoordTransform.cpp`. Classes: none.
Snapshot `before` taken 2026-09-27T11:22:48 @ 29d631d.

| | before |
| --- | ---: |
| audit score (high / medium / low) | 5 (0 / 2 / 1) |
| public members documented | 0 / 0 |
| compiler warnings in the target files | 62 |
| clang-tidy diagnostics | 399 |
| doxygen warnings | 3 |
| tests referencing the unit | tests/test_hcCoordTransform.cpp:20 |

Call sites: `engine/hcOrbit.cpp` (`equ2Eclip_s`, `hcTFcelEQU2ECL`), `engine/hcTrajectory.cpp` (`GSE2HAE`,
`HAED2HAE`, `HGC2HAE_c`, `HEEQ2HAE`, `HEEQ2HAE2`), `src/instruments{ACE,STEREO,Ulysses}.cpp` (`GSE2HAE`,
`HAE2HGC_c`, `HGRTN2HAE`, `HEEQ2HAE`), `src/interpMagField.cpp`, `src/magMapping.cpp`, `src/solarRotation.cpp`,
`src/XuBorovskyCompare.cpp`, `main.cpp` (`HAE2HGC_c`, `HGC2HAE_c`, `hcTFcelECL2HGC`/`HGC2ECL`,
`Vec3D::convVecHAE2SW`). About two thirds of the 35 functions have no caller outside the pair: parked, kept.

## What this unit is

Free functions between the celestial and heliospheric coordinate systems: 2D celestial (longitude, latitude)
through `hcTFcelCoords` (Smith 1969), 3D cartesian analytically (Fränz & Harper 2002, Hapgood 1991) or through
SPICE (`extern Spicer spicer`, GUI builds only). Also the definitions of three `Vec3D` members declared in
`hcVec.h` (`convVecHAE2GSE`, `convVecGSE2HAE`, `convVecHAE2SW`) — here because they need SPICE and hcTime.

## Defects (confirmed by the characterization tests)

| id | where | what |
| --- | --- | --- |
| **K1** | `cpp:747-778` | `HAE2HEEQ2` takes the day from the Modified Julian Date (UTC) and the hour from the date's own clock (TT by default); its inverse `HEEQ2HAE2` converts to UTC first. Just after midnight TT, UTC is still the previous day: the round trip is off by a day's worth of the Earth's motion, ~1° (`HapgoodHEEQRoundTripJustAfterMidnight`); elsewhere by 66 s. Both also ignore the seconds (≤ 0.0007°). `HAE2HEEQ2` has no caller; `HEEQ2HAE2` is `hcTrajectory`'s. |
| **K4** | `cpp:141-162` | `hcTFcelECL2GAL`/`GAL2ECL` are named and documented for ecliptic coordinates, but their pole and origin are the galactic pole's and centre's **equatorial** coordinates, rounded to 0.01°. No caller. |
| **K5** | `cpp:374-392` | `HGC2GEI_c` rotates with `GEI2HGC_c`'s matrix (the IAU pole and prime meridian) but translates by the Earth's heliographic position from the *other* model (`HAE2HGC_c`, Fränz & Harper): not the inverse, off by ~3E8 m (0.2% of an AU). `HGC2HAE_c2` inherits it. No caller. |
| **K6** | `cpp:48-78`, with K4's constants | `hcTFcelCoords` assumes the new system's origin lies on its equator and takes the longitude as 2 atan((1 - cos)/sin): with an origin 1E-4 off it — the galactic constants' rounding — longitudes near the origin are lost: 0.07° wrong at 1 rad from the galactic centre, 7° at 0.1, 26° at 0.01, 158° at 0.001. With the other transforms' origins, which lie exactly on both equators, the error stays below 1E-8 rad. |
| **K2** | `cpp:388, 555, 606, 627, 667, 774` | `*static_cast<Matrix3x3*>(&trans)` — a `Matrix<3,3>` object read through a pointer to the derived `Matrix3x3`: undefined behaviour that happens to work. `rotMat.transpose() * v` says the same thing. |
| **H1** | `h:62` | `HAE2Car_s` is declared and defined nowhere (hcMatrix's M7 shape). |
| **D** | `h:9` | the header's table gives GEI's z axis as "solar rotation axis"; it is the Earth's. |

Also: dead code (`Vec3D test;` after a `return`, unused `rotMat2`, `mjd_epoch`, `ex, ey, ez`), commented-out
alternatives in `HCI2HAE`/`HAE2HCI`/`HAE2HAED`/`HAED2HAE` and debug output in `HEEQ2HAE2`, `HAE2HGRTN`'s
parameter named `posHGRTN` in the header, twelve GUI-only functions declared unconditionally, `Vec3D` taken by
value in six, 62 warnings (30 float-conversion, 19 old-style casts, 9 useless casts), `long double` math
narrowed silently.

## Plan

| # | Findings | Change | Behaviour | API / call sites | Pass |
| --- | --- | --- | --- | --- | --- |
| 1 | T01 | characterization tests (`29d631d`) | — | — | tests |
| 2 | K1, K4/K6, K5, H1 | as decided | per decision | per decision | fixes |
| 3 | K2 | `rotMat.transpose() * v` | preserved (checked bit for bit) | — | C |
| 4 | casts, const, by-value | named casts that keep every `long double` computation, `const` locals, `const Vec3D &` | preserved, bit for bit | 0 call-site edits | C |
| 5 | dead code, comments, guard, GUI | the dead locals and commented-out alternatives, the GUI-only declarations under `#ifdef GUI`, `cycPhi` file-local, guard `HCCOORDTRANSFORM_H` | preserved | — | D |
| 6 | D04, D | `\file` with the corrected table, every function: frames, epochs, units, sources | — | — | E |
| 7 | | tests for the fixes' contracts | — | — | F |

There are no classes: pass A has nothing to do.

## Questions for the user

K1, K4/K6, K5, H1.

## Decided, 2026-09-27

- **K1: both fixed, with the seconds** — `HAE2HEEQ2` reads the clock in UTC like its inverse, and both count
  the seconds (hcTrajectory's HEEQ results move by up to 0.0007°).
- **K4/K6: the exact rotation** — ecliptic to equatorial, then the J2000 equatorial-to-galactic matrix.
- **K5: fixed** — `HGC2GEI_c` translates by the Sun's position `GEI2HGC_c` subtracts.
- **H1 (`HAE2Car_s`): kept**, documented as not implemented, recorded open (as M7).
