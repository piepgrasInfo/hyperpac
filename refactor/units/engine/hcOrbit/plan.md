# Refactoring plan: engine/hcOrbit

Files: `engine/hcOrbit.h`, `engine/hcOrbit.cpp`. Classes: hcOrbit, hcObliquity.
Snapshot `before` taken 2026-10-01T22:04:27 @ e1f7d2e (dirty tree: 3 files).

| | before |
| --- | ---: |
| audit score (high / medium / low) | 35 (1 / 8 / 14) |
| public members documented | 18 / 40 |
| compiler warnings in the target files | 37 |
| clang-tidy diagnostics | 106 |
| doxygen warnings | 27 |
| tests referencing the unit | none |

Call sites (`usages.py`): live. hcStarSystem builds the planets' orbits (JPL's elements and rates,
`hcStarSystem.cpp:286-315`) and rotations (`:343-353`); hcSSObjects' hcPlanet places each body by
`evaluateAt()`, plots its orbit (`plotTrajectory`, the green circles) with `getOrbitalPeriod()`, and turns it by
`hcObliquity::getOrientation()` every frame. Also helioMagfield, euv, pfssSolution and magMapping (the Sun's axis);
testEnv's demos.

## Findings that decide the plan

- **OR1** the time in centuries divides by 36525.24 days; JPL's elements ("Keplerian elements for approximate
  positions of the major planets", which the class doc cites) count Julian centuries of 36525 days. Every
  element's change is scaled by 1 - 6.6e-6: the bodies lag behind, the Earth 0.06°, Mercury 0.26° at 2026.
- **OR2** `getSemiMajorAxis` cuts the time to whole days (integer division), `evaluateAt` does not: the two
  disagree on what "now" is.
- **OR3** `getOrbitalPeriod` is 2π / the mean longitude's rate. For a body that does not move — the Sun, the EUV
  spheres: an hcOrbit by default — that is infinity, converted to int128: undefined behaviour, at every start of
  the star system (`hcPlanet::init` → `plotTrajectory`). GCC's `-fsanitize=undefined` leaves float-cast-overflow
  out, so check-asan never saw it.
- **OR4** `hcObliquity` keeps the rotation period in whole seconds, truncated: Uranus's 17.24 h are
  62063.99999999999 s as a double, so 62063 s. The rotation runs one second fast a turn — 58° off after 20 years.
  Nine of ten bodies are exact by luck (their hours times 3600 are whole in binary too).
- **OR5** `getOrientation` uses 23.4° for the obliquity of the ecliptic; the engine's `eclipObliquity` (23.4393°,
  hcConstants) is what `hcTFcelEQU2ECL`, which the same function calls, uses.
- **OR6** an eccentricity of 1 or more gives NaN positions: `sqrt(1 - e²)` of a negative number. **Corrected
  before the PDF:** the gate's question said Kepler's iteration then never ends; a sweep (e 0.2–3) shows it ends in
  2–103 steps.
- `createDrawableOrbit` (under `GUI`) is declared and never defined; hcPlanet::plotTrajectory draws the orbits.
- `hcObliquity::angle` is set and printed, never used: the axis is computed from the pole (rasc, decl). Documented,
  kept.
- The mean anomaly's reduction to (-π, π] misses some ranges, harmlessly: the solution is periodic. Simplified in
  pass D (`std::remainder`), results bit for bit or within the iteration's tolerance.
- The rest (`before/audit.md`, 37 warnings): `initNULL()`, hand-written copies of plain values, `virtual` without a
  derived class, a heavy `GUI` include for the undefined function, docs 18/40, no tests.

## Decided at the gate (2026-10-01)

- **OR4, the rotation period: fixed** — its own commit, a test failing first.
- **OR1/OR2, OR3/OR6, OR5: deferred**, each explained on one page as asked: `julian-centuries.pdf`,
  `no-motion-and-hyperbolic.pdf`, `ecliptic-obliquity.pdf` (sources `.tex`) in this directory. The refactoring
  keeps those computations as they are; BUGS.md keeps them open.
- **createDrawableOrbit: defined** — an orbit's line strip over one period, made by hcOrbit.
