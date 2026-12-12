# Refactoring plan: engine/hcLightSource

Files: `engine/hcLightSource.h`, `engine/hcLightSource.cpp`. Classes: `hcLS` (a light's position) and
`hcDirectionalLS` on it (colour, two intensities, and the camera its shadow map is rendered from).
Snapshot `before` taken 2026-09-28 @ 44ba8a3. Level 5 (Rendering / GL), on `engine/hcCamera` (done).

| | before |
| --- | ---: |
| audit score (high / medium / low) | 20 (1 / 4 / 7) |
| public members documented | 0 / 11 |
| compiler warnings in the target files | 7 |
| clang-tidy diagnostics | 11 |
| doxygen warnings | 14 |
| tests referencing the unit | none |

Call sites: `hcDirectionalLS` in 9 files — each scene holds its lights by pointer (`hcSceneND.h:42`,
`hcScene3D::setLight(hcDirectionalLS &)`), the applications, the star system and visMagfield own one
(`testlight`), `negotiator.cpp:30` the global `stdLight`. Used: `setPos(Vec3D)`, `setColor`, `pos`,
`shadowCam.lookat`. **Never read anywhere:** `ambientIntensity`, `diffuseIntensity`; `hcLS::setPos(x, y, z)` is
hidden by the derived `setPos(Vec3D)` — which also moves the shadow camera — and unused. **Nothing copies a
light.**

## Findings

- **S01 medium** — confirmed and worse than rule-of-five incompleteness: the copy constructor and the
  assignment print "not implemented" and copy nothing (LS1).
- **S08** — `ambientIntensity`, `diffuseIntensity` without initializer (LS2).
- **D01/D04** — no documentation at all (0 of 11).
- **T01 high** — no tests; none need GL (the shadow camera is matrix arithmetic).
- **Read:** `setPos(const Vec3D &pos)` shadows the member; the include guard is `LIGHTSOURCES_H`.

| id | where | what |
| --- | --- | --- |
| LS1 | `cpp:12-25` | `hcDirectionalLS`'s copy constructor and assignment print "not implemented" and copy nothing: a copy is a default light with indeterminate intensities, an assignment leaves the target as it was. |
| LS2 | `h:18-19` | `ambientIntensity` and `diffuseIntensity` are never initialised (nothing reads them yet). |

## Plan

| # | Findings | Change | Behaviour | Pass |
| --- | --- | --- | --- | --- |
| 1 | T01 | characterization tests: the default light and its shadow camera, `setPos` moving both, `setColor`; LS1, LS2 skipped | — | tests |
| 2 | LS1, LS2 | as decided | changed | fix |
| 3 | S01 | rule of zero (LS1's fix is its first half) | preserved after LS1 | A |
| 4 | — | the setPos parameter's shadowing; casts | preserved | C |
| 5 | — | guard `HCLIGHTSOURCE_H`, includes | preserved | D |
| 6 | D01, D04 | everything | — | E |
| 7 | — | contract: trivially copyable | — | F |

## Decisions (asked 2026-09-28, answered)

1. LS1 and LS2: real copies — the compiler's, every member — and both intensities start at 0.

## Risks

- Every lit scene points at one of these: the full suite (star system, applications) must stay green.
