# Refactoring plan: src/solarRotation

Files: `src/solarRotation.h`, `src/solarRotation.cpp`. Classes: none — four free functions.
Snapshot `before` taken 2026-09-27T19:07:32 @ 807e20d (dirty tree: 3 files — the unit's own record under
`refactor/units/`).

| | before |
| --- | ---: |
| audit score (high / medium / low) | 1 (0 / 0 / 1) |
| public members documented | 0 / 0 |
| compiler warnings in the target files | 3 |
| clang-tidy diagnostics | 5 |
| doxygen warnings | 3 |
| tests referencing the unit | tests/test_negotiator.cpp:17, tests/test_solarRotation.cpp:13 |

Call sites (`usages.py`): 1 file outside the unit — `src/XuBorovskyCompare.cpp:1089`
(`parkerBackmapHGC_s`) — and the tests.

The unit is the solar physics split out of `engine/hcTools` (NOTES.md, 2026-09-25): it was written in the
refactored style then, documented, and tested (`tests/test_solarRotation.cpp`, eight tests, a ninth for
the HAE pair under `GUI`). Level 3 of the dependency map, and its only unit.

## Findings that decide the plan

- (no high or medium findings)
- **M05 low** `src/solarRotation.cpp:61` — confirmed: `Vec3D((hcFloat)radiusSphere, …, (hcFloat)cyclicPhi(…))`.
  Both casts convert an `hcFloat` to `hcFloat` (`radiusSphere` is one, `cyclicPhi` returns one): the three
  compiler warnings (`-Wold-style-cast` twice, `-Wuseless-cast`). Nothing to make visible; they go.
- **L01 info** `src/solarRotation.cpp:14` — `using namespace std` in a source file: the project allows it
  (NOTES.md, conventions). Kept.
- **doxygen** `src/solarRotation.h:30` — `\ref solarSiderealRotSpeed` cannot resolve in the pair-only run:
  the constant is in `engine/hcConstants.h:42`. The sentence names the file already; `\c` instead of
  `\ref`.
- **tidy** `misc-const-correctness` ×2 — inside the `PRINTERR` macro (`engine/hcTools.h:27`), as in every
  unit. `modernize-return-braced-init-list` ×2 — `return Vec3D(0.0, 0.0, 0.0)` names the sentinel the
  documentation promises ("the zero vector"); `return {}` would hide it. `google-build-using-namespace` —
  as L01. All three kept, with these reasons.
- **includes** (read, not audited) — `<iostream>` is unused (`PRINTERR` brings its own through
  `engine/hcTools.h`); `to_string` is used without `<string>`. Fixed in pass D.

## Plan

| # | Findings | Change | Behaviour | API / call sites | Pass |
| --- | --- | --- | --- | --- | --- |
| 1 | T01 | tests exist (eight, and one under `GUI`); run green plain and under ASan/UBSan first | — | — | tests |
| 2 | M05, 3 warnings | the two useless casts at `cpp:61` removed | preserved | — | C |
| 3 | includes | `<iostream>` out, `<string>` in | preserved | — | D |
| 4 | doxygen | `\ref solarSiderealRotSpeed` → `\c`, naming the file | — | — | E |

No pass A or B: no classes, no owned memory. No pass F: nothing the passes change is new contract.

## Behaviour changes proposed

- none

## Deferred, with reason

- `engine/hcConstants.h:38` says `solarDiffRotSpeed()` is "in engine/hcTools.cpp"; it has been in
  `src/solarRotation.cpp` since the split. A neighbour's comment — next candidate, not this unit's edit.

## Questions for the user

- none: no API change, no behaviour change, the tree is clean.

## Risks

- none worth naming: three lines of code, all covered by the existing tests.
