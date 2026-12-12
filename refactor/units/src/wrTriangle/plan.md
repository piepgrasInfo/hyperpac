# Refactoring plan: src/wrTriangle

Files: `src/wrTriangle.h`, `src/wrTriangle.cpp`. Classes: hcWrapTriangle.
Snapshot `before` taken 2026-10-09T20:51:33 @ 20b5e04 (dirty tree: 2 files).

| | before |
| --- | ---: |
| audit score (high / medium / low) | 35 (3 / 7 / 6) |
| public members documented | 0 / 13 |
| compiler warnings in the target files | 10 |
| clang-tidy diagnostics | 92 |
| doxygen warnings | 15 |
| tests referencing the unit | none |

Call sites (`usages.py`): **one** - the spherical triangulation holds a wrapper (`delaunayTriangulationSpherical.h:42`)
and createTriangulation_proj runs it: init from the stereographic projections, triang(), createDelVertices()
(`delaunayTriangulationSpherical.cpp:817-819`). That is the Delaunay application's first frame, just before its trap
(createTriangulation_proj falls off its end - the triangulation's unit). Nothing copies a wrapper (the build compiles
with the copies deleted, probe).

## Findings that decide the plan

From reading and a scratch probe (`tests/test_probeWT.cpp`, deleted), six points through Triangle:

- **WT1, everything leaks** (`wrTriangle.h:21-40`): there is no destructor; clear() runs only at the start of init().
  Triangle's output lists (malloc'd by Triangle, its points, triangles, neighbours, the Voronoi lists) and the
  wrapper's own input list and point array are never freed - LeakSanitizer, every triangulation (probe).
- **WT2, the switch string has no end** (`.cpp:127-130`): `char switches[] = {'z','n'}` - two bytes, no NUL - and
  Triangle's parsecommandline reads its switches until a NUL (`extern/triangle/triangle.c:3330`): it reads past the
  array into the stack and takes what it finds for switches. Undefined, and not observable on demand - Triangle is
  built without the sanitizers (a bundled C library) and what follows the array depends on the frame.
- **WT3, every triangle carries a field-line payload** (`.cpp:162`): createDelVertices makes each DelVert with
  triangulation id 1, whatever the triangulation is - the Delaunay application's is 0 (plain points, no field-line
  payloads); a field-line payload's getMeanVec would read the points' payloads as field-line ones.
- **WT4, the copies are the compiler's**: shallow copies of the malloc'd pointers - with WT1's destructor, two frees.
  Nothing copies a wrapper.
- **Not findings:** the neighbours are linked one way per triangle (`setNeighbor(.., false)`) - each triangle links its
  own from Triangle's list, so both ways end up linked (pinned); `vorout` filled without the v switch - Triangle copies
  the point count in any case (probe: a terminated "zn" gives the same).

**Structure:** `#define REAL double` and `#define VOID void` in the header, for triangle.h, leaking into every includer
(nothing else uses them); an initNULL/clear/init triad; the wrapper's own arrays by malloc; printf progress lines;
Triangle prints its own progress (no Q switch) - left, it is Triangle's; commented-out debug prints. 10 warnings, 92
tidy, 15 doxygen.

## Decided at the gate (2026-10-09)

- **Fixed, each its own commit:** WT1 and WT4 (a destructor that frees; the copies deleted), WT2 (a terminated switch
  string - its test checks the constant), WT3 (createDelVertices takes the triangulation's class; its call site
  passes the triangulation's own).
- **The parked prints kept, refactored.**

## Plan

| # | Findings | Change | Behaviour | API / call sites | Pass |
| --- | --- | --- | --- | --- | --- |
| 1 | T01 | characterization: a new wrapper; the points in; Triangle's triangles and neighbours; the DelVerts made and linked; nothing without triangles; the dump | - | - | tests |
| 2 | asked | the fixes chosen at the gate, each its own commit | changed | per fix | fix |
| 3 | S01, S07 | constructor and destructor that construct and free (WT1, WT4 if chosen), the triad private or gone | preserved | - | A |
| 4 | M02 | the point and vertex arrays std::vector; the triangulateio lists stay malloc/free - Triangle's contract | preserved | - | B |
| 5 | C | const where reading only, [[nodiscard]] | preserved | - | C |
| 6 | L04, L05 | REAL and VOID defined around the include only; PRINTMSG for the progress, PRINTERR for the error; the parked prints per the gate | messages | - | D |
| 7 | D | the wrapper, its lists' ownership | - | - | E |
| 8 | T | the contract | - | - | F |

## Questions for the user

Which of WT1-WT4 to fix; the parked prints.

## Risks

- WT2 cannot be shown failing: its fix is a constant and a test of the constant.
