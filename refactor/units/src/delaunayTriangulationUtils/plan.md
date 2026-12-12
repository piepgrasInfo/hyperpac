# Refactoring plan: src/delaunayTriangulationUtils

Files: `src/delaunayTriangulationUtils.h`, `src/delaunayTriangulationUtils.cpp`. Classes: DelPoint, DelPointPr, DelPointPayload, DelPointPayloadMag.
Snapshot `before` taken 2026-10-09T17:25:55 @ 06500d6.

| | before |
| --- | ---: |
| audit score (high / medium / low) | 64 (2 / 16 / 22) |
| public members documented | 15 / 45 |
| compiler warnings in the target files | 26 |
| clang-tidy diagnostics | 84 |
| doxygen warnings | 37 |
| tests referencing the unit | tests/support/globals.cpp:49 |

Call sites (`usages.py`): **reached only through parked or broken code.** The Delaunay application (scene 3) makes
its seed points from positions (`application.cpp:586`, `:606`, `:667`) and the triangulation adds class-0 points
(`delaunayTriangulationSpherical.cpp:955-965`) - but the application traps on its first frame (BUGS.md: the
triangulation's `createTriangulation_proj` falls off its end, the next units'). Fluxtube makes field-line points
(`fluxtube.cpp:199`, `:337`, `:370`) and reads their payloads (12 lines), but only VisMagfield makes a Fluxtube, and
nothing makes a VisMagfield. delaunayVertex and the triangulation use `dist`, `isLeftOf`, `isOnList`,
`sortPointsAround`, the triangulation `DelPointPr` (`:807`) and the payloads' characteristics (`:1221`, `:1258-1267`).
`DelPoint::idCounter` is defined in main.cpp and tests/support/globals.cpp. 13 files outside the unit.

## Findings that decide the plan

From reading and a scratch probe (`tests/test_probeDTU.cpp`, deleted), under ASan and plain:

- **DU1, a field-line payload is deleted through its base** (`delaunayTriangulationUtils.h:82`, `.cpp:70`):
  DelPointPayload has a virtual clone() but no virtual destructor, and DelPoint deletes its payload through the base
  pointer - for every DelPointPayloadMag (class 1, and fluxtube's points) undefined behaviour; ASan:
  new-delete-type-mismatch at `:70` (probe).
- **DU2, a class other than 0 or 1 leaves the payload uninitialised** (`.cpp:32-45`): the destructor then frees a
  pointer never allocated - ASan: bad-free (probe, class 2). The callers pass 0 or the triangulation's own class.
- **DU3, a copy is not a copy** (`.cpp:25-30`, `:90-100`): the copied payload's parent is still the original point
  (probe: the copy's payload names the original) and DelPointPayloadMag's copy leaves fte, swspeed and
  magFieldStrength indeterminate (probe: 803571, 5.09e7, 1.98e-13). There is no copy assignment, so the implicit one
  shares the payload and the two destructors free it twice (probe: "double free detected", exit 134). **Nothing
  copies or assigns a DelPoint** - the whole build compiles with both deleted (probe).
- **DU4, sorting around no points reads past the list** (`.cpp:201`): `numElem - 1` wraps for 0 - ASan:
  stack-buffer-overflow (probe). The triangulation passes the points it gathered from the triangles it deletes
  (`delaunayTriangulationSpherical.cpp:295`) - zero only if there are none, not shown to happen.
- **DU5, DelPointPr's default constructor, copy and assignment** (`.cpp:250-278`): print "not implemented", the
  default leaves both pointers and the planar position indeterminate, the assignment does nothing. Nothing default-
  constructs, copies or assigns one (the build compiles with copy and assignment deleted; the default is used
  nowhere).
- **DU6, a field-line payload's characteristics are indeterminate** until determineCharacteristics() (`.h:100-102`).
- **DU7, a field line that ends below the point leaves the field vector as it was** (`.cpp:327`): getValuesAtHeight's
  false is not looked at, so magVec, the field strength, the expansion factor and the wind speed come from the vector
  the payload was made with. The triangulation reads `fte == 0` as "no value" (`delaunayTriangulationSpherical.cpp:
  1263-1267`), as without a line.
- **Not findings:** `operator==` is identity - meant (isOnList and the triangulation compare addresses); the radius
  kept apart from the unit-sphere position - the triangulation works on the sphere; the sort is by azimuth about the
  centre (pinned: south, east, north, west around a point on the equator).

**Structure:** an initNULL/clear/init triad; the payload an owning raw pointer read by ~20 lines in fluxtube, the
triangulation and delaunayVertex; `DelPoint(Vec3D *pos)` takes a pointer (the application's three calls pass `&pos`);
a header guard named for another file (DELAUNYTRIANGULATION_H); `rotmat` built and never used in the sort; printf
and a debug flag (`debugTriang`, global) in isLeftOf; commented-out code in isLeftOf, the sort, the dump, the payload
and determineCharacteristics (a `/* ... /*/ ... //*/` toggle). 26 warnings, 84 tidy, 37 doxygen.

## Decided at the gate (2026-10-09)

- **Fixed, each its own commit, its test failing first:** DU1 and DU6 (the payload's virtual destructor; the
  characteristics start at 0), DU2 and DU4 (no payload for another class, reported; fewer than two points left as they
  are), DU3 and DU5 (DelPoint's copy and assignment, DelPointPr's default constructor, copy and assignment deleted),
  DU7 (a line that does not reach the point gives the "none" characteristics, 0).
- **The payload a std::unique_ptr** (pass B): the ~20 lines in fluxtube, the triangulation and delaunayVertex take
  `.get()`.
- **`explicit DelPoint(const Vec3D &pos)`** (pass B): the application's three calls drop the `&`.
- **The parked parts kept, all of them, refactored.**

## Plan

| # | Findings | Change | Behaviour | API / call sites | Pass |
| --- | --- | --- | --- | --- | --- |
| 1 | T01 | characterization: the points, their ids, payloads, distance, side of an arc, list, sort, dumps; the projection; the characteristics with and without a line; DU3 and DU5 pinned | - | - | tests |
| 2 | asked | the fixes chosen at the gate, each its own commit, test first | changed | per fix | fix |
| 3 | S01, S05, S07 | the payload's virtual destructor (DU1's fix if chosen), default member initialisers, the triad out, copies per the gate | preserved | - | A |
| 4 | M01, M02 | the payload's ownership per the gate; the position by reference (asked) | preserved | asked | B |
| 5 | C01, C05 | const where the body reads only (isOnList; the sort writes the list and the points' scratch coordinates), [[nodiscard]] | preserved | - | C |
| 6 | L04, L05, L06 | the debug trace behind debugTriang kept as the triangulation's (printf); the unused rotmat; the parked code per the gate; the guard's name | preserved | - | D |
| 7 | D | the points, the payloads, the projection; every member | - | - | E |
| 8 | T | the contract | - | - | F |

## Behaviour changes proposed

The fixes (asked).

## Deferred, with reason

- `DelPoint::idCounter`'s definitions in main.cpp and globals.cpp (an inline static would remove both): the
  project-wide row on static members defined in main.cpp.
- The lists as (pointer, count) in isOnList and sortPointsAround: the triangulation's arrays are what they are given;
  a span is the triangulation's unit's change.

## Questions for the user

Which of DU1-DU7 to fix and how (DU3: delete the copies or make them real); the payload as a unique_ptr (~20 call
sites take `.get()`) or a documented raw owner; `DelPoint(Vec3D *)` by reference (3 call sites); the parked parts.

## Risks

- The unit is reached only through parked code and an application that traps: the tests are the only check.
