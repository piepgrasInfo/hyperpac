# Refactoring plan: engine/math/hcCylinder

Files: `engine/math/hcCylinder.h`, `engine/math/hcCylinder.cpp`. Classes: hcCylinder.
Snapshot `before` taken 2026-09-27T01:55:54 @ 93a9f37.

| | before |
| --- | ---: |
| audit score (high / medium / low) | 21 (1 / 5 / 6) |
| public members documented | 2 / 7 |
| compiler warnings in the target files | 4 |
| clang-tidy diagnostics | 6 |
| doxygen warnings | 9 |
| tests referencing the unit | none |

Call sites (`usages.py`): `engine/hcDFragment3D.{h,cpp}` — `hcDCylinder3D` derives from it, constructs it
(cpp:681), copies it (cpp:688), assigns it (cpp:698), re-sets it through `init()` (cpp:712, 743) and dumps it
(cpp:829). The program creates one `hcDCylinder3D`, with `new` (`engine/application.cpp:135`), and never copies it.

## What this unit is

`hcCylinder`: a radius and a height — the extent the drawable cylinder scales its unit fragment by
(`TFfrag.scaleAxis`, cpp:733-735). No position or axis; nothing checked. hcRectangle's twin in 3D.

## Defect

| id | where | what |
| --- | --- | --- |
| **Z1** | `cpp:14-22` | `operator=` calls `init(radius, height)` — **its own members**, not `other`'s: assignment assigns nothing (`AssignmentAssignsNothing`). The copy constructor is `*this = other`, so a copy's members are never written: indeterminate. Both reach `hcDCylinder3D`'s copy and assignment (cpp:688, 698); latent, since the program never copies one. |

## Findings

- **S01, S04, S08** confirmed — and S04 (the copy constructor delegating to `operator=`) is how Z1 reaches the
  copy. Rule of zero, `= 1.0` initialisers; the implicit members copy correctly, which is Z1's fix.
- **S02** confirmed: `hcCylinder c = 2.0;` compiles. As in hcRectangle: a defaulted default constructor and an
  `explicit` one for the one- and two-number forms.
- **S07** dismissed: `init()` is a re-setter `hcDCylinder3D::init`/`scale` call. **S09**: a value type, in the doc.
- **C01** confirmed: `dump()` const.
- 4 `-Wshadow` (parameters named like the members): `r`, `h`. **L02, L03**: guard, `<cstdio>`.
- The header uses `hcFloat` without including anything: it is a macro from the compile line (`-DhcFloat=double`),
  like everywhere in the project. Kept.

## Plan

| # | Findings | Change | Behaviour | API / call sites | Pass |
| --- | --- | --- | --- | --- | --- |
| 1 | T01 | characterization tests | — | — | tests |
| 2 | Z1, S01, S04, S08, S02 | rule of zero (Z1's fix), initialisers, `explicit` | **changed: Z1** | 0 | A |
| 3 | C01, shadow, L02, L03, D | `dump()` const, parameter names, guard, `<cstdio>`, docs | preserved | 0 | C + D + E |
| 4 | | `static_assert`s, Z1's tests | — | — | F |

## Questions for the user

Z1.

## Decided, 2026-09-27

**Z1: fixed**, through the rule of zero in pass A.
