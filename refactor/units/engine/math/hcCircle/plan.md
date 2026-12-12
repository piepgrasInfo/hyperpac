# Refactoring plan: engine/math/hcCircle

Files: `engine/math/hcCircle.h`, `engine/math/hcCircle.cpp`. Classes: hcCircle, hcCircleFlat.
Snapshot `before` taken 2026-09-27T00:35:19 @ 023f137.

| | before |
| --- | ---: |
| audit score (high / medium / low) | 31 (1 / 7 / 12) |
| public members documented | 7 / 19 |
| compiler warnings in the target files | 11 |
| clang-tidy diagnostics | 20 |
| doxygen warnings | 22 |
| tests referencing the unit | none |

Call sites: `engine/math/hcSphere` (derives from `hcCircle`), `engine/math/hcHline` and `engine/hcDFragment2D`
(derive from `hcCircleFlat<2>`; `hcHline` uses the line and circle intersections). 263 lines, all in the header; no tests.

## What this unit is

`hcCircle<dim>`: a centre and a radius, the base of `hcSphere`. `hcCircleFlat<dim>`: a circle in the plane
— its interface takes `Vec2D`, so only `dim == 2` compiles — with line and circle intersections and the
tangent vector, for hcHline's hyperbolic lines in the Poincaré disc.

## Findings

- **S01** ×2 — hand-written copy, assignment, destructor over members that own nothing: rule of zero.
- **S02** — `hcCircleFlat(const Vec2D &pos = …, float radius = 1.0)` converts a `Vec2D` silently: `explicit`
  if the build agrees.
- **the radius is `float`** whatever `hcFloat` is — part of H4 (open by decision): kept, narrowing explicit,
  documented.
- **tangency by exact float equality** (`test == 0`, `dist == r1 + r2`) — a design choice: documented, kept.
- **`abs` on a float** in `intersectsC2D` — checked by a test: it resolves to the float overload through
  libstdc++'s `<stdlib.h>`. `std::abs`, so it no longer depends on that include.
- `set()` duplicates `init()`; commented-out code; guard `circle_h`; C headers.

## Defect

| id | where | what |
| --- | --- | --- |
| **C2** | `h:231-237` | when this circle touches the **inside** of a larger one, the touching point is placed on the wrong side of its centre — towards the other centre, where the larger circle's surface is on the far side. Needs exact float equality to trigger. |

## Decided, 2026-09-27

C2 is fixed, in its own commit. Nothing else changes behaviour.
