# Refactoring plan: src/delaunayTriangulationSpherical

Files: `src/delaunayTriangulationSpherical.h`, `src/delaunayTriangulationSpherical.cpp`. Classes: SphericalDelaunyTriangulation, MaglineTriangulation.
Snapshot `before` taken 2026-10-09T21:46:22 @ ac3843c.

| | before |
| --- | ---: |
| audit score (high / medium / low) | 83 (3 / 18 / 32) |
| public members documented | 18 / 46 |
| compiler warnings in the target files | 48 |
| clang-tidy diagnostics | 374 |
| doxygen warnings | 38 |
| tests referencing the unit | none |

Call sites (`usages.py`): **the Delaunay application (scene 3) and the parked field-line tubes.** The application
makes a triangulation of class 0 (`application.h:483`): its first frame runs createTriangulation_proj and the export
(`application.cpp:669-671`), Page Up and Down rebuild by insertion and subdivide (`:588-593`, `:607-612`). Fluxtube
makes a MaglineTriangulation per height (`fluxtube.cpp:204-207`), but only VisMagfield makes a Fluxtube, and nothing
makes a VisMagfield. Nothing copies a triangulation (the build compiles with the copies deleted, probe).

## Findings that decide the plan

From reading, GCC's warnings and a scratch probe (`tests/test_probeTS.cpp`, deleted), plain and under ASan/UBSan. The
insertion itself is sound: 36 points give 59 triangles, 2n - 2 - h for the 11 boundary points, no point inside a
circumcircle (probe, and the characterization).

- **TS1, createTriangulation_proj falls off its end** (`delaunayTriangulationSpherical.cpp:776-824`): declared bool,
  no return - GCC's -Wreturn-type; the program traps (SIGILL, exit 132, probe). The Delaunay application's first
  frame - it has never shown (BUGS.md, the application unit's row; test_application's Delaunay test skipped).
- **TS2, every subdivision truncates "../delTriLog"** (`:919-920`), debugging or not: an empty file next to the
  working folder - from bin/, the repository's root (probe) - and fclose(NULL) if it cannot be made.
- **TS3, subdivision leaks the points it cannot insert** (`:955-966`): made by new, appended to the caller's storage
  only when inserted - LeakSanitizer, 80 bytes (probe).
- **TS4, insertDataPoint writes its 100 new triangles before checking the count** (`:206`, `:327`, `:145`): the
  retriangulation and the convex hull write `newVertices[numNewVertices]`, the bound is checked after. Not shown - a
  cavity of a hundred triangles - but a write past the array if it happens.
- **TS5, insertDataPoint leaks its deletion list** on the early returns inside the cavity branch (`:348`, `:387`,
  `:431`): verticesToDelete is freed only at the end; the debug log is left open on several returns.
- **TS6, the field-line export colours the first vertex of each triangle only** (`:1392`, `:1425`): the second and
  third vertices' texture coordinate is set on the first - it ends with the third's, the others keep 0 (pinned).
- **TS7, exits in library code**: subdivideTriangulation ends the program when no largest triangle is found (`:946`);
  insertDataPoint and createNewConvexHullTriangle end it under debugTriang (`:140`, `:170`, `:422`, `:568`).
- **TS8, debug output always printed**: createTriangulation_proj dumps the centre and every projected point
  (`:797-814`), the export prints "Marked!" per marked triangle (`:679`), getRadiusOfSphere prints per call (`:1065`).
- **TS9, subdivision uses the largest triangle before asking whether there is one** (`:931-935`): null when every
  area is 0 - a crash, not the exit below it.
- **TS10, the copies are the compiler's**: shallow copies of the malloc'd boundary arrays - two frees. Nothing copies
  one.
- **TS11, dumpVerticesAndPointsToFile** (`:93-108`): writes "../delTriVertices" and "../delTriPoints" without
  checking that they opened (debug only).
- **TS12, the centre of mass** (`:1134-1160`): with no points it divides by zero; its radius goes through a float
  (2 r_sol reads 1391000064 - pinned).
- **TS13, the field-line export's colour scale** (`:1347-1355`, found writing the characterization): value / (max -
  min), not (value - min) / (max - min) - values beyond 1, and texValue * 255 overflows the red channel's unsigned
  char (UBSan: float-cast-overflow at `:1355`).

**Structure:** two initNULL/clear/init triads (MaglineTriangulation's init ignores its size, its clear hides the
base's); raw malloc'd arrays throughout (boundary lists, insertion's lists, the export's buffers); `new` without
owners; C casts; printf, exit; a macro (`numMaxPointsInStorage`, unused); commented-out code; the debug log. 48 warnings,
374 tidy, 38 doxygen; the audit's 83 the project's second highest.

## Decided at the gate (2026-10-09)

- **Fixed, all thirteen, each its own commit, its test failing first where a test can show it:** TS1 (the trap),
  TS2 and TS11 (the stray files), TS3, TS4 and TS5 (memory), TS6 and TS13 (the field-line colours), TS7 (the exits),
  TS9 and TS12 (the empty cases), TS10 (the copies deleted), TS8 (the debug output behind debugTriang).
- **The parked code kept, refactored.**

## Plan

| # | Findings | Change | Behaviour | API / call sites | Pass |
| --- | --- | --- | --- | --- | --- |
| 1 | T01 | characterization: an empty triangulation; insertion - all points, Euler, Delaunay, orientation, links; too few points; an interior insertion; subdivision (in a scratch folder); area, largest, radius, boundary, centre of mass; the export's fragments; the field-line characteristics and export (TS6 pinned) | - | - | tests |
| 2 | asked | the fixes chosen at the gate, each its own commit, test first | changed | per fix | fix |
| 3 | S01, S07 | constructors and destructor, the triads private or gone, copies per the gate | preserved | - | A |
| 4 | M01-M03 | the malloc'd lists std::vector, the export's buffers too; the new points and triangles owned until handed over | preserved | - | B |
| 5 | C | const, [[nodiscard]] | preserved | - | C |
| 6 | L | PRINTERR/PRINTMSG, named casts, the macro out, the parked code per the gate | messages | - | D |
| 7 | D | both classes, the algorithm, every member | - | - | E |
| 8 | T | the contract | - | - | F |

## Questions for the user

Which of TS1-TS13 to fix; the parked code.

## Risks

- The largest unit of the level: the passes go in smaller steps, the insertion's checks (Euler, Delaunay) after each.
- Fixing TS1 makes the Delaunay application's first frame run for the first time - the screenshots at the level's end
  will show scene 3 where it trapped.
