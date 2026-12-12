# Refactoring plan: src/delaunayVertex

Files: `src/delaunayVertex.h`, `src/delaunayVertex.cpp`. Classes: DelVert, DelVertPayload, DelVertPayloadMag.
Snapshot `before` taken 2026-10-09T18:21:00 @ a1050e4.

| | before |
| --- | ---: |
| audit score (high / medium / low) | 58 (1 / 17 / 19) |
| public members documented | 29 / 59 |
| compiler warnings in the target files | 35 |
| clang-tidy diagnostics | 121 |
| doxygen warnings | 57 |
| tests referencing the unit | tests/support/globals.cpp:21 |

Call sites (`usages.py`): **reached only through parked or broken code**, as delaunayTriangulationUtils: the
triangulation (delaunayTriangulationSpherical) makes the vertices - the triangles - and links them
(`isEdgeLeftOfPoint`, `setNeighbor`, `isNeighborOf`, `marked`, the side lengths, the areas, the payloads'
fluxes); wrTriangle links Triangle's output (`setNeighbor`, `wrTriangle.cpp:183-189`); fluxtube marks and sums the
field-line payloads (`fluxtube.cpp:608-772`). The Delaunay application traps on its first frame (the triangulation's
unit) and fluxtube is parked. `DelVert::idCounter` is defined in main.cpp and the tests' globals.

## Findings that decide the plan

From reading, GCC's warnings and a scratch probe (`tests/test_probeDV.cpp`, deleted), plain and under ASan/UBSan:

- **DV1, a field-line payload is deleted through its base** (`delaunayVertex.h:122`, `.cpp:104`): DelVertPayload has a
  virtual clone() and no virtual destructor - ASan: new-delete-type-mismatch for every class-1 vertex (probe). As
  delaunayTriangulationUtils' DU1.
- **DV2, the default and copy constructors and the assignment** (`.cpp:15-23`, `:89-99`): print "not implemented"
  and leave every member - the payload pointer too - indeterminate; the destructor then frees it (plain: abort, exit
  134, probe). The assignment does nothing. Nothing default-constructs, copies or assigns a vertex (the build compiles
  with all three deleted, probe).
- **DV3, isNeighborOf falls off its end** (`.cpp:232-246`): when the other vertex does not list this one, no value is
  returned - GCC's -Wreturn-type; plain the program traps (SIGILL, exit 132), UBSan names it (probe). The
  triangulation calls it for vertices that need not be neighbours (`delaunayTriangulationSpherical.cpp:406`) - a
  second trap on the Delaunay application's path, besides createTriangulation_proj's.
- **DV4, a field-line payload's copy names a garbage vertex** (`.cpp:617-623`): `DelVertPayload(parent)` passes its own
  uninitialised member, not `other.parent` - GCC's -Wuninitialized; the probe's copy named 0x8000000000000006. It also
  drops isPartOfFluxube. Only clone() copies one, and nothing calls clone().
- **DV5, the flux is indeterminate** until getFlux() (`.h:138`); the triangulation and fluxtube sum it.
- **DV6, two exits in library code** (`.cpp:226-227`, `:240-241`): setNeighbor ends the program when the vertices
  share an edge by position but not by point - two points at one position (probe: "this function is corrupt",
  exit 1); isNeighborOf ends it under debugTriang when the neighbourship is one-sided. The callers check setNeighbor's
  result.
- **DV7, the mean field is converted at the wrong positions** (`.cpp:632-660`, found writing the characterization):
  getMeanVec converts the points' fields to cartesian and the mean back at their unit-sphere directions, but the
  conversions use hcVec's gradient basis, which in this RSCALE build reads a position as r / r_sol - 1 m becomes
  1.4e-9, below num_eps, and getSphericGradientVectors gives x and y for e_theta and e_phi there, as at the origin.
  Solving in that basis gives B_r = B_z / cos theta at the circumcentre: radial fields of 2, 4 and 6 G average to B_r
  4.74 instead of 3.93 (the triangle in the tests). The flux (area x B_r) is wrong with it; fluxtube sums it (parked).
  The fix converts at the real positions (the points' radius, the triangle's), where the basis is the gradient basis
  it is meant to be.
- **Not findings:** getBarycenter scales by 0.333 - the sum is made spherical and its radius replaced, so the scale
  does not matter; a triangulation id other than 0 or 1 gives no payload (null first).

**Structure:** a vertex *is* a Vec3D (its circumcentre's direction), cast with `(Vec3D*)this`; the payload an owning raw
pointer read by six lines (fluxtube 4, the triangulation 2); the side lengths' four near-copies; printf and exit for
errors; commented-out code (the float computeArea, debug prints, older calls). 35 warnings, 121 tidy, 57 doxygen.

## Decided at the gate (2026-10-09)

- **Fixed, each its own commit, its test failing first:** DV1 and DV5 (the payload's virtual destructor; the flux
  starts at 0), DV2 and DV4 (DelVert's default constructor, copy and assignment deleted; the field-line payload's copy
  defaulted), DV3 and DV6 (isNeighborOf returns false for a one-sided or no neighbourship; the exits reported, false),
  DV7 (the mean field converted at the real positions).
- **The payload a std::unique_ptr** (pass B): the six call sites take `.get()`.
- **The parked parts kept, all of them, refactored.**

## Plan

| # | Findings | Change | Behaviour | API / call sites | Pass |
| --- | --- | --- | --- | --- | --- |
| 1 | T01 | characterization: a triangle's points in order, circumcentre, circumradius, area, flatness; membership, side lengths, edges, neighbours, the deletion list, the points to triangulate, the barycentre; the field-line payload's mean vector and flux; DV2, DV4 pinned | - | - | tests |
| 2 | asked | the fixes chosen at the gate, each its own commit, test first | changed | per fix | fix |
| 3 | S01, S05, S07 | the payload's virtual destructor (DV1 if chosen), default member initialisers, the triad out, copies per the gate | preserved | - | A |
| 4 | M01, M02 | the payload's ownership per the gate | preserved | asked | B |
| 5 | C01, C05 | const where the body reads only, [[nodiscard]] | preserved | - | C |
| 6 | L04, L05 | PRINTERR for the errors, named casts for `(Vec3D*)this`, the parked code per the gate | messages | - | D |
| 7 | D | the triangle, its neighbours, the payloads; every member | - | - | E |
| 8 | T | the contract | - | - | F |

## Deferred, with reason

- The lists as (pointer, count) and the `DelPoint **` out-parameters: the triangulation's arrays, its unit's.
- `DelVert::idCounter`'s definitions: the project-wide row on static members.

## Questions for the user

Which of DV1-DV7 to fix; the payload a unique_ptr (6 call sites) or raw; the parked parts.

## Risks

- As for delaunayTriangulationUtils: reached only through parked code and a trapping application - the tests are
  the check.
