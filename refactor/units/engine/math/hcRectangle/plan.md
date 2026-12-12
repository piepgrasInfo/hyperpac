# Refactoring plan: engine/math/hcRectangle

Files: `engine/math/hcRectangle.h`, `engine/math/hcRectangle.cpp`. Classes: hcRectangleFlat.
Snapshot `before` taken 2026-09-27T01:51:01 @ 5e4bbb6.

| | before |
| --- | ---: |
| audit score (high / medium / low) | 20 (1 / 5 / 5) |
| public members documented | 2 / 7 |
| compiler warnings in the target files | 4 |
| clang-tidy diagnostics | 6 |
| doxygen warnings | 11 |
| tests referencing the unit | none |

Call sites (`usages.py`): `engine/hcDFragment2D.{h,cpp}` — `hcDRectangle2D` and `hcDFrame2D` derive from it and
call its copy constructor, `operator=`, `init()` and `dump()` by qualified name (cpp:337-570). 21 + 36 lines.

## What this unit is

`hcRectangleFlat`: a width and a height, nothing else — the extent the two drawables scale their unit fragment by
(`TFfrag.scaleAxis(0, width)`, cpp:397). No position, no checks.

## Findings

- **S01, S08** confirmed: the copy constructor and assignment copy the two floats by hand; no initialisers. Rule
  of zero, `= 1.0f` initialisers.
- **S02** confirmed: `hcRectangleFlat r = 2.0f;` compiles. Split into a defaulted default constructor and an
  `explicit` one for the one- and two-float forms — an explicit *default* constructor would break `= {}`.
- **S07** dismissed: `init()` is a re-setter the drawables call; kept public.
- **S09**: a value type, said in the class doc.
- 4 `-Wshadow`: the parameters are named like the members; `w`, `h` (the declaration also had a typo, `widht`).
- **L02, L03**: guard `RECTANGLES_H`, `<stdio.h>`.

No defect found; no behaviour change; no signature a caller sees changes (the copy members become the implicit
ones). No gate.

## Plan

| # | Findings | Change | Behaviour | API / call sites | Pass |
| --- | --- | --- | --- | --- | --- |
| 1 | T01 | characterization tests | — | — | tests |
| 2 | S01, S02, S08, shadow, L02, L03, D | rule of zero, initialisers, `explicit`, parameter names, guard, `<cstdio>`, docs | preserved | 0 | A + D + E |
| 3 | | `static_assert`s | — | — | F |
