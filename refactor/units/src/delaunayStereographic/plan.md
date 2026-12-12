# Refactoring plan: src/delaunayStereographic

Files: `src/delaunayStereographic.h`, `src/delaunayStereographic.cpp`. Classes: none.
Snapshot `before` taken 2026-10-10T13:26:49 @ ae5ad39.

| | before |
| --- | ---: |
| audit score (high / medium / low) | 6 (1 / 0 / 1) |
| public members documented | 0 / 0 |
| compiler warnings in the target files | 0 |
| clang-tidy diagnostics | 19 |
| doxygen warnings | 2 |
| tests referencing the unit | none |

Call sites (`usages.py`): 0 files outside the unit - nothing includes the header but its own one-line .cpp.

## What it is

An umbrella header (11 lines): delaunayTriangulationSpherical.h, delaunayTriangulationUtils.h and
delaunayVertex.h, and a plain `/* */` comment saying so; the .cpp includes it and nothing else. The .cpp is not in
the Makefile's `OBJECTS` (refactor/README.md, "Known problems": not built since pass 1), so the header compiles
nowhere. Parked: kept, never proposed for deletion.

## Findings that decide the plan

- [x] **T01 high** - no test references it. Confirmed: nothing compiles it at all.
- [x] **D04 low** - no `\file` block: the comment is plain `/*`, which Doxygen does not read.
- [ ] **The snapshot's 19 tidy errors and 1 compile error** - dismissed: no build rule exists for the .cpp, so the
  tools fall back to flags without `-DhcFloat=double` and Bullet's include path (`hcFloat` unknown, `LinearMath/`
  not found). Not the file's.

## Plan (if refactored)

| # | Findings | Change | Behaviour | API / call sites | Pass |
| --- | --- | --- | --- | --- | --- |
| 1 | T01 | tests/test_delaunayStereographic.cpp: the header included alone, first - it compiles self-contained and gives the three units' types (static_asserts) | - | - | tests |
| 2 | D04 | the comment a `\file` block | preserved | - | E |

The .cpp stays out of `OBJECTS`: the test compiles the header in the build; wiring an empty translation unit in is a
build-system change (deferred with the other Makefile items).

## Behaviour changes proposed

- none.

## Deferred, with reason

- Building the .cpp: an empty object; HANDOFF item 10's Makefile step.

## Questions for the user

- Refactor or go: the unit is parked (nothing uses it). Refactor = a compile test and the `\file` doc; go = left as it
  is, recorded as parked.

## Risks

- none: no code changes, no call sites.
