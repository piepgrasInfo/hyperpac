# Refactoring plan: engine/hcDObject2D

Files: `engine/hcDObject2D.h`, `engine/hcDObject2D.cpp`. Classes: hcDObject2D.
Snapshot `before` taken 2026-09-29T18:30:18 @ 156420f.

| | before |
| --- | ---: |
| audit score (high / medium / low) | 17 (1 / 4 / 4) |
| public members documented | 2 / 9 |
| compiler warnings in the target files | 0 |
| clang-tidy diagnostics | 16 |
| doxygen warnings | 9 |
| tests referencing the unit | none |

Call sites (`usages.py`): 4 files outside the unit. `engine/application.h` holds 11 objects of scene 0 (`test2Dapp`)
as members, `application.cpp` fills them with `init(fragment)`; `engine/overlay.cpp` makes 4 from a rectangle or a
frame (`new hcDObject2D(*(new hcDRectangle2D(...)))`) and keeps them in a `hcSetStorage<hcDObject2D>`; `hcScene2D`
takes them by reference and hands them out by a `static_cast` from its base elements (the scene unit's).

## Findings that decide the plan

- [x] **T01 high** — no test: characterization tests in the headless GL context (objects make textures).
- [x] **S01 medium** — the forwarding copy constructor, assignment and empty destructor exist because of
  `modelTransformation`, a public reference member aliasing the base's `TFmodel`: a reference makes the implicit
  assignment deleted. Nobody outside reads it (`application.cpp:867-868` use hcDObject3D's). Gone, and the rule of
  zero follows.
- [x] **S02 medium** — `hcDObject2D(hcDFragment2D &)` not `explicit`: every call site constructs directly
  (overlay.cpp ×4). The base's constructor, inherited, is `explicit`.
- [x] **S07 medium** — `init()` and `init(hcDFragment2D &)` forward to the base's identical `init()` and
  `init(hcDFragmentND<2, 5> &)`: gone; `application.cpp`'s `init(*(new hcDPoint2D(...)))` calls resolve to the
  base's, unchanged.
- [x] **D01 medium**, **D04** — docs.

## Plan

| # | Findings | Change | Behaviour | API / call sites | Pass |
| --- | --- | --- | --- | --- | --- |
| 1 | T01 | characterization tests: an object from a fragment owns it and its texture; `init(fragment)`; copies; dump | — | — | tests |
| 2 | S01, S02, S07, S09 | the alias gone; the base's constructors inherited (`explicit`), its `init`s used; rule of zero | preserved | `modelTransformation` removed (no user); 0 call sites change | A |
| 3 | D01, D04 | `\file`, class and member docs | — | — | E |
| 4 | — | contract: `explicit`, copies, no data of its own (hcScene2D's downcast) | — | — | F |

Passes B, C, D: nothing — no memory, no warnings, no dead code in the pair beyond what A removes.

## Behaviour changes proposed

- none. No gate: the one removal, `modelTransformation`, has no user outside the pair.

## Deferred, with reason

- `hcScene2D`'s `static_cast<hcDObject2D *>` of its base elements — the scene unit's. After pass A hcDObject2D has
  no data of its own, so the cast reads nothing a base element lacks.

## Questions for the user

- none.

## Risks

- `overlay.h`'s `hcSetStorage<hcDObject2D>` owns its objects by address and deletes them as hcDObject2D: the
  destructor, now the implicit one, is still virtual through the base.
