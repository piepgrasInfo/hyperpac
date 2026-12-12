# Refactoring plan: engine/hcDFragment2D

Files: `engine/hcDFragment2D.h`, `engine/hcDFragment2D.cpp`. Classes: hcDFragment2D, hcDPoint2D, hcDLineSeg2D, hcDCircle2D, hcDRectangle2D, hcDFrame2D, hcDHypLineSeg2D.
Snapshot `before` taken 2026-09-29T00:54:13 @ 14c20fe.

| | before |
| --- | ---: |
| audit score (high / medium / low) | 95 (1 / 32 / 26) |
| public members documented | 14 / 51 |
| compiler warnings in the target files | 114 |
| clang-tidy diagnostics | 457 |
| doxygen warnings | 53 |
| tests referencing the unit | none |

Call sites (`usages.py`): `engine/application.{h,cpp}` (scene 0, `test2Dapp`: three circles, two line segments,
two points, a rectangle and a frame at start-up, and per frame one point and two hyperbolic segments),
`engine/overlay.cpp` (rectangles and a frame for every overlay and menu), `engine/hcDObject2D.{h,cpp}` (takes an
`hcDFragment2D`). Every class is live. The makers' `init()`, the hyperbolic helpers and the public fields
`lambda_i`, `lambda_f`, `borderWidth` are used inside the pair only.

## Findings that decide the plan

- **T01 high** — confirmed: no tests. The makers make GL objects: the tests run in the headless context of
  hcDFragmentND's and read the buffers back.
- **S01/S07/S02** — confirmed for all seven classes: copy constructors, assignments and empty destructors that only
  forward (rule of zero does it: the bases copy and move themselves since hcDFragmentND's pass A); two-phase
  `init()`, which every constructor calls and nobody else — the constructors construct, the mesh-building goes
  private; the one-argument constructors not `explicit` (every caller constructs directly: compatible).
  `hcDPoint2D`'s copy constructor is declared and **never defined** (a link error for the first copy).
- **S08/S09** — `lambda_i`, `lambda_f`, `borderWidth`: public, uninitialised by default, read by nobody outside;
  changing them never rebuilt the mesh. Private.
- **`hcDFragment2D`'s default** — one zero vertex and one index (`= 1, = 1`), allocated by every maker and freed
  unused a line later by `createFragmentByArrayTF`; each maker's `hcDFragment2D::init(n, m)` is a second such
  allocation. The default becomes empty, the extra `init` calls go (no behaviour a caller can see: every maker
  replaces the arrays).
- **C01** — `detNumberOfSegments` reads only: const (private).
- **M02 medium** — 14 `new[]`: the makers' arrays, adopted by `createFragmentByArrayTF`. **Deferred by decision** —
  the storage is open for a later pass (hcDFragmentND, BUGS.md, `storage-proposal.pdf`); the raw arrays stay.
- **M08** — `getHypLine2DArrays(VecVertexData2D **, uint **, uint &, uint &)`: out-parameters for the arrays, used
  once. Private; kept in shape until the storage pass.
- **L13/L04** — six `printf` + `exit(1)` when `createFragmentByArrayTF` fails, which it does only without vertices:
  unreachable for the four fixed-size makers; reachable for the circle and the hyperbolic arc only through F2D2.
- **L06** — "TODO: create LineSeg2D in order to stay consistent with other MyObject2D": there is no MyObject2D any
  more (hcDObject2D). Obsolete.
- **L09** — `hcDFrame2D::init`, 126 lines: 16 vertices written one by one — four quads; a loop over the four
  borders' corners.
- **Wasted work per frame in scene 0** — `getHypLine2DArrays`' straight case constructs a whole `hcDLineSeg2D` —
  a fragment with a vertex array and two buffers, uploaded and deleted — to evaluate two points of a line; the
  line gives them itself.
- **Warnings** — 53 `-Wfloat-conversion` (double literals and `hcFloat` into `float` setters), 22 `-Wshadow`
  (parameters named like the members), 6 `-Wreorder` (initializer lists out of base order), 2 old-style casts.

### Bugs found while reading

- **F2D1** `engine/hcDFragment2D.cpp:262-310` — **`hcDCircle2D` ignores its centre and radius.** Its vertices are
  the unit circle at the origin and `TFfrag` stays the identity; the radius only chooses the number of segments.
  Its siblings put their geometry in `TFfrag` (`hcDRectangle2D`: `scaleAxis`, `hcDHypLineSeg2D`: `scale` and
  `translate`). Scene 0 draws three circles: the Poincaré disc (origin, 1) is right by coincidence; `testkreis`
  ((1, 1), 0.5) and `testkreis2` ((2.125, −1.625), 2.48 — a circle orthogonal to the unit circle, i.e. a
  hyperbolic line: 2.125² + 1.625² = 2.48² + 1) are drawn on top of it as the unit circle.
- **F2D2** `:266`, `:772-774` — **the segment count is NaN when r · windowHeight < 2**: `asin(2 / (r · h))` of an
  argument above 1 — a circle or arc under two pixels, radius 0, or a window not yet sized (`hcEngine.cpp:44` sets
  the height 0). NaN converted to `uint` is undefined; on x86 it gives 0. The circle then writes its first vertex into an
  array of none and loops `0 − 1` = 4 294 967 295 times past it (`:284-296`); the arc asks `new` for
  2 · 0 − 1 = 4 294 967 295 indices (16 GB) and loops as far.
- **F2D3** `:609-667`, `:713-714` — **`hcDHypLineSeg2D`**: (a) `init()` scales and translates the `TFfrag` it
  has, so a second `init()` compounds the arc's transform, and a straight segment made after an arc keeps it;
  (b) points outside the disc (`hcHLineFlat::init` returns 0) leave `lambda_i`, `lambda_f` unset: the vertices are
  computed from indeterminate floats.
- **F2D4** `:430-438` — **`hcDFrame2D`'s assignment rebuilds instead of copying**: from the other's size and
  border, so its draw options, texture slot and transformation are not copied (the copy constructor copies them).
  No caller assigns a frame. And `hcDFragment2D::dump()` announces itself as "hcDFragment3D" (`:42`).

## Decided at the gate (2026-09-29)

All four fixed, each its own commit and test: **F2D1** the circle's centre and radius into its transformation;
**F2D2** `asin`'s argument capped at 1 — a quarter turn at most, so a circle gets at least 2π / (π/2) = 4 segments
(the call is C's `double asin(double)` and `PI` a `double`: exactly 4), every other count unchanged, and the
`exit(1)` branches, unreachable then, go; **F2D3** the arc's transformation built from the identity, the ends 0 by
default; **F2D4** a frame's assignment a copy (the rule of zero), and `dump()`'s label.

## Plan

| # | Findings | Change | Behaviour | API / call sites | Pass |
| --- | --- | --- | --- | --- | --- |
| 1 | T01 | characterization tests: every maker's vertices, indices, draw options, transformation; GPU readback; copies | — | — | tests |
| 2 | F2D1–4 | as decided at the gate, each its own commit and test | changed, as decided | — | fixes |
| 3 | S01, S02, S07, S08, S09 | rule of zero; constructors construct, mesh-building private; `explicit`; default member initializers; the fields private; the default fragment empty | preserved | init/fields: none outside; `explicit`: all 16 callers construct directly | A |
| 4 | — | the straight hyperbolic segment from its line, not a temporary fragment; no allocation before `createFragmentByArrayTF` | preserved (no temporary GL objects) | — | B |
| 5 | C01, warnings | const helpers; `float` literals and explicit narrowing; parameters not shadowing | preserved | — | C |
| 6 | L13, L04, L06, L09 | the unreachable `exit(1)` branches gone (with F2D2), the frame's quads in a loop, the TODO out | preserved | — | D |
| 7 | D01, D04 | `\file`, every class (what it draws, where its geometry lives: vertices or `TFfrag`), every member | — | — | E |
| 8 | — | the contract: `explicit`, copies, moves | — | — | F |

Deferred: M02/M08 (the storage decision); `glLineWidth` in `initGL<2, 5>` (the scenes).

Frame time: scene 2 (overlays: a rectangle and a frame per overlay, made at start-up) **and scene 0**, which makes
three of these fragments per frame — measured before and after (`<perf>/work.sh <label> 0`).
