# Refactoring plan: engine/hcDObject4D

Files: `engine/hcDObject4D.h`, `engine/hcDObject4D.cpp`. Classes: hcDObject4D.
Snapshot `before` taken 2026-10-01T10:08:26 @ 76bc6e0.

| | before |
| --- | ---: |
| audit score (high / medium / low) | 15 (1 / 3 / 4) |
| public members documented | 2 / 7 |
| compiler warnings in the target files | 0 |
| clang-tidy diagnostics | 13 |
| doxygen warnings | 7 |
| tests referencing the unit | none |

Call sites: none — parked (only the Makefile names it). Decided at hcDObject3D's gate (2026-09-29): **refactor it**,
as hcDObject2D.

## Findings that decide the plan

- [x] **T01 high** — no test: characterization tests in the headless GL context (an object makes a texture).
- [x] **S01** — the forwarding copy constructor, assignment and empty destructor: rule of zero.
- [x] **S07** — `init()` and `init(hcDFragment4D &)` repeat the base's: gone, the base's serve.
- [x] **default constructor** — `TFmodel.loadIdentity()` on the base's identity: gone with it.
- [x] **D01, D04** — docs.

## Plan

| # | Findings | Change | Behaviour | API / call sites | Pass |
| --- | --- | --- | --- | --- | --- |
| 1 | T01 | characterization tests | — | — | tests |
| 2 | S01, S07 | the base's constructors inherited (an explicit fragment constructor added), its `init`s used; rule of zero; `<cstdio>` | preserved | none outside | A |
| 3 | D01, D04 | docs | — | — | E |
| 4 | — | contract | — | — | F |

## Behaviour changes proposed

- none. No gate beyond the one that decided to refactor it.

## Risks

- none: no user.
