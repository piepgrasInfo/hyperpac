# Audit: src/delaunayTriangulationSpherical.h + src/delaunayTriangulationSpherical.cpp

Score **31** (high 0 · medium 6 · low 19 · info 0) · classes: SphericalDelaunyTriangulation, MaglineTriangulation, LogCloser · public API documented 100% (41/41) · tests: tests/test_delaunayTriangulationSpherical.cpp:10

Project conventions: build `make` (+CUDA) · C++20 · docs `qt` · guards `ifndef` · null `nullptr` · indent `mixed` · float alias `hcFloat` · errors `mixed (30 throw, 703 error returns)`

## Structure (4)
- **S01 medium** `src/delaunayTriangulationSpherical.h:71` SphericalDelaunyTriangulation — rule of five incomplete: user-defined dtor; missing move_assign/move_ctor — the class owns no resource: remove or `= default` the user-provided ones so copy and move are generated (rule of zero).
- **S07 medium** `src/delaunayTriangulationSpherical.h:104` SphericalDelaunyTriangulation — two-phase initialisation (init(), clear()): objects exist in a not-yet-initialised state and every path must remember to call clear(). Initialise in the constructor's initializer list / default member initializers, free in the destructor (RAII), and drop the public init/clear pair or make it private.
- **S09 low** `src/delaunayTriangulationSpherical.h:74` SphericalDelaunyTriangulation — 15 public data member(s) (classID, area, numBoundaryVertices, boundaryVertices, numBoundaryPoints, boundaryPoints …) next to 17 member functions that maintain them: invariants cannot hold. Make them private with accessors — or, if this is a plain value type, say so in the class doc and keep it a struct. *(verify)*
- **S09 low** `src/delaunayTriangulationSpherical.h:226` MaglineTriangulation — 1 public data member(s) (flux) next to 4 member functions that maintain them: invariants cannot hold. Make them private with accessors — or, if this is a plain value type, say so in the class doc and keep it a struct. *(verify)*

## Memory (3)
- **M02 medium** `src/delaunayTriangulationSpherical.cpp:131` delaunayTriangulationSpherical.cpp — 2 `new` and 7 `delete` expression(s) (L131, L322, L165, L332, L334, L349 … (+3)): each is an ownership decision made by hand — std::vector / std::make_unique / std::array.
- **M08 low** `src/delaunayTriangulationSpherical.cpp:17` LogCloser — 1 raw pointer parameter(s) in the public API (operator()(FILE *file)): document ownership and nullability, or use references / std::span / std::vector&.
- **M08 low** `src/delaunayTriangulationSpherical.h:113` SphericalDelaunyTriangulation — 13 raw pointer parameter(s) in the public API (numOfVerticesContainingLine(DelVert **list), numOfVerticesContainingLine(DelPoint *p1), numOfVerticesContainingLine(DelPoint *p2), createNewConvexHullTriangle(DelVert *vertex), createNewConvexHullTriangle(DelVert *neighborVertex) …): document ownership and nullability, or use references / std::span / std::vector&.

## Const-correctness (2)
- **C01 medium** `src/delaunayTriangulationSpherical.h:238` MaglineTriangulation — 1 member function(s) look const-correct but are not declared const (verify each): detPointCharacteristics (L238, body reads only).
- **C05 low** `src/delaunayTriangulationSpherical.h:130` SphericalDelaunyTriangulation — 5 function(s) whose result is the point of calling them lack `[[nodiscard]]` (createNewConvexHullTriangle, insertDataPoint, createTriangulation_proj, createTriangulation, insertDataPointsFromStorage) — e.g. a dropped `bool` from an I/O function is a silent failure.

## Cleanup (16)
- **L09 medium** `src/delaunayTriangulationSpherical.cpp:188` SphericalDelaunyTriangulation::insertDataPoint — 390-line function: extract the phases into named helpers (only with the characterization tests green).
- **L09 medium** `src/delaunayTriangulationSpherical.cpp:1202` MaglineTriangulation::exportTriangulation — 275-line function: extract the phases into named helpers (only with the characterization tests green).
- **L04 low** `src/delaunayTriangulationSpherical.cpp:71` delaunayTriangulationSpherical.cpp — 58 write(s) to std streams outside dump/print functions (L71, L80, L85, L133, L140, L146 … (+52)): route errors through one logging function or return/throw them; library code should not decide where messages go.
- **L10 low** `src/delaunayTriangulationSpherical.cpp:115` SphericalDelaunyTriangulation::createNewConvexHullTriangle — 11 parameters: group them in a struct (options object).
- **L09 low** `src/delaunayTriangulationSpherical.cpp:580` SphericalDelaunyTriangulation::exportTriangulation — 161-line function.
- **L05 low** `src/delaunayTriangulationSpherical.cpp:638` delaunayTriangulationSpherical.cpp — commented-out code L638–L639: delete it (git remembers).
- **L05 low** `src/delaunayTriangulationSpherical.cpp:643` delaunayTriangulationSpherical.cpp — commented-out code L643–L644: delete it (git remembers).
- **L05 low** `src/delaunayTriangulationSpherical.cpp:663` delaunayTriangulationSpherical.cpp — commented-out code L663–L664: delete it (git remembers).
- **L05 low** `src/delaunayTriangulationSpherical.cpp:679` delaunayTriangulationSpherical.cpp — commented-out code L679–L680: delete it (git remembers).
- **L05 low** `src/delaunayTriangulationSpherical.cpp:692` delaunayTriangulationSpherical.cpp — commented-out code L692–L693: delete it (git remembers).
- **L09 low** `src/delaunayTriangulationSpherical.cpp:912` SphericalDelaunyTriangulation::subdivideTriangulation — 101-line function.
- **L05 low** `src/delaunayTriangulationSpherical.cpp:1139` delaunayTriangulationSpherical.cpp — commented-out code L1139–L1140: delete it (git remembers).
- **L07 low** `src/delaunayTriangulationSpherical.h:27` delaunayTriangulationSpherical.h — unscoped enum: enumerators leak into the enclosing scope and convert to int silently; `enum class`.
- **L07 low** `src/delaunayTriangulationSpherical.h:36` delaunayTriangulationSpherical.h — unscoped enum: enumerators leak into the enclosing scope and convert to int silently; `enum class`.
- **L07 low** `src/delaunayTriangulationSpherical.h:44` delaunayTriangulationSpherical.h — unscoped enum: enumerators leak into the enclosing scope and convert to int silently; `enum class`.
- **L10 low** `src/delaunayTriangulationSpherical.h:130` SphericalDelaunyTriangulation::createNewConvexHullTriangle — 11 parameters: group them in a struct (options object).

Next: `tu.py check` (compiler warnings), `tu.py tidy` (misc-const-correctness for locals, modernize-*), `doxy_check.py` (the real Doxygen warnings), `usages.py` before any signature change.
