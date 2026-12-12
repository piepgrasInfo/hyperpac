# Refactoring plan: engine/hcStarSystem

Files: `engine/hcStarSystem.h`, `engine/hcStarSystem.cpp`. Classes: hcStarSystem, hcSolarSystem.
Snapshot `before` taken 2026-10-02T12:33:16 @ 62811cc.

| | before |
| --- | ---: |
| audit score (high / medium / low) | 44 (0 / 12 / 20) |
| public members documented | 11 / 42 |
| compiler warnings in the target files | 31 |
| clang-tidy diagnostics | 291 |
| doxygen warnings | 41 |
| tests referencing the unit | tests/test_hcStarSystem.cpp:13 |

Call sites: InterplanetaryMagField derives from hcSolarSystem: scene 2, the program's star system. It replaces the Sun
by HelioMagfield, adds the spacecraft, and reads `earth`, `sun`, `ssObjects`, `date`, `drawScale`, `camera`.

## Findings that decide the plan

- **SS1, the planets' rotation (OR5's follow-up):** their elements are not the IAU's that SPICE uses (pck00010):
  - Venus and Uranus are given by their south poles with forward spin. That is the same rotation, but their frames
    are upside down against the IAU's, and so are their maps;
  - Pluto's pole is an older value, 3° off;
  - every planet's W at J2000 is 0, so the maps turn from no meridian in particular;
  - the periods are rounded to 0.01 h. The Earth turns 0.075°/day too fast (about 270° in a decade), Jupiter 0.45°
    too slow, Mars 0.06 and Saturn 0.29 off.
- **SS2, the planets' pointers** come from the scene's slot numbers but index `ssObjects`. They are right only
  while both sets fill in step, as they do today, InterplanetaryMagField's replacement of the Sun included. The
  planets' own pointers serve; no behaviour change.
- **SS3:** the default constructors, the copies and hcSolarSystem's assignment print and call `exit(1)`;
  hcStarSystem's assignment prints "not implemented" and copies nothing. Nothing uses them.
- **On the rare failure path:** `hcSolarSystem::init`'s failure clears only its pointers, leaving the planets
  already appended in the scene. Reported as it is, and documented.
- The rest (`before/audit.md`, 31 warnings): `initNULL`/`clear`/`init`, magic numbers (0.03, the animation's
  speeds), the testlight's TODO, docs 11/42.

## Decided at the gate (2026-10-02)

- **SS1: the IAU's elements.** All nine planets get the poles, W at J2000 and rates of pck00010, retrograde as
  negative periods. Each planet's frame is then SPICE's IAU frame, which a test checks. The textures turn to their IAU
  meridians.
- **SS3: deleted:** the default constructors, the copies and the assignments of both classes.
- Without a question: the planets' own pointers (SS2), and the passes.
