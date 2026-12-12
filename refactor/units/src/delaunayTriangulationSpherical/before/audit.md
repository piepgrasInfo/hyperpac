# Audit: src/delaunayTriangulationSpherical.h + src/delaunayTriangulationSpherical.cpp

Score **83** (high 3 · medium 18 · low 32 · info 0) · classes: SphericalDelaunyTriangulation, MaglineTriangulation · public API documented 39% (18/46) · tests: none

Project conventions: build `make` (+CUDA) · C++20 · docs `qt` · guards `ifndef` · null `nullptr` · indent `mixed` · float alias `hcFloat` · errors `mixed (30 throw, 697 error returns)`

## Structure (10)
- **S01 high** `src/delaunayTriangulationSpherical.h:24` SphericalDelaunyTriangulation — rule of five incomplete: user-defined dtor; missing copy_assign/copy_ctor/move_assign/move_ctor (no move operations: every return/insert copies the owned buffers) — prefer the rule of zero (std::vector/unique_ptr members, then `= default` or nothing); otherwise declare all five.
- **S07 medium** `src/delaunayTriangulationSpherical.h:48` SphericalDelaunyTriangulation — two-phase initialisation (clear(), initNULL(), init()): objects exist in a not-yet-initialised state and every path must remember to call clear(). Initialise in the constructor's initializer list / default member initializers, free in the destructor (RAII), and drop the public init/clear pair or make it private.
- **S01 medium** `src/delaunayTriangulationSpherical.h:97` MaglineTriangulation — rule of five incomplete: user-defined dtor; missing copy_assign/copy_ctor/move_assign/move_ctor — the class owns no resource: remove or `= default` the user-provided ones so copy and move are generated (rule of zero).
- **S02 medium** `src/delaunayTriangulationSpherical.h:102` MaglineTriangulation — constructor `MaglineTriangulation(uint numMaxVerts)` is callable with one argument and not `explicit`: `MaglineTriangulation x = numMaxVerts;` compiles silently.
- **S07 medium** `src/delaunayTriangulationSpherical.h:105` MaglineTriangulation — two-phase initialisation (clear(), initNULL(), init()): objects exist in a not-yet-initialised state and every path must remember to call clear(). Initialise in the constructor's initializer list / default member initializers, free in the destructor (RAII), and drop the public init/clear pair or make it private.
- **S08 low** `src/delaunayTriangulationSpherical.h:27` SphericalDelaunyTriangulation — 7 fundamental/pointer member(s) without default member initializer (classID, area, numBoundaryVertices, boundaryVertices, numBoundaryPoints, boundaryPoints, numTooFlat): `T x{};` / `T* p = nullptr;` makes every constructor safe by construction.
- **S09 low** `src/delaunayTriangulationSpherical.h:27` SphericalDelaunyTriangulation — 15 public data member(s) (classID, area, numBoundaryVertices, boundaryVertices, numBoundaryPoints, boundaryPoints …) next to 19 member functions that maintain them: invariants cannot hold. Make them private with accessors — or, if this is a plain value type, say so in the class doc and keep it a struct. *(verify)*
- **S05 low** `src/delaunayTriangulationSpherical.h:46` SphericalDelaunyTriangulation — 1 class(es) derive from SphericalDelaunyTriangulation but nothing is virtual: fine for value-type inheritance as long as nothing is deleted through a base pointer — say so in the class doc, or make the destructor protected. *(verify)*
- **S08 low** `src/delaunayTriangulationSpherical.h:100` MaglineTriangulation — 1 fundamental/pointer member(s) without default member initializer (flux): `T x{};` / `T* p = nullptr;` makes every constructor safe by construction.
- **S09 low** `src/delaunayTriangulationSpherical.h:100` MaglineTriangulation — 1 public data member(s) (flux) next to 7 member functions that maintain them: invariants cannot hold. Make them private with accessors — or, if this is a plain value type, say so in the class doc and keep it a struct. *(verify)*

## Memory (7)
- **M01 high** `src/delaunayTriangulationSpherical.h:30` SphericalDelaunyTriangulation — owning raw pointer member(s): boundaryVertices (DelVert **), boundaryPoints (DelPoint **). Replace with std::vector / std::array / std::unique_ptr so copy, move and destruction are generated correctly.
- **M03 medium** `src/delaunayTriangulationSpherical.cpp:41` delaunayTriangulationSpherical.cpp — 27 call(s) to free (L41, L47, L345, L346 … (+23)): RAII owner instead.
- **M02 medium** `src/delaunayTriangulationSpherical.cpp:121` delaunayTriangulationSpherical.cpp — 12 `new` and 10 `delete` expression(s) (L121, L321, L605, L606, L807, L869 … (+16)): each is an ownership decision made by hand — std::vector / std::make_unique / std::array.
- **M03 medium** `src/delaunayTriangulationSpherical.cpp:207` delaunayTriangulationSpherical.cpp — 12 call(s) to malloc (L207, L208, L241, L242 … (+8)): std::vector / std::make_unique.
- **M05 medium** `src/delaunayTriangulationSpherical.cpp:264` delaunayTriangulationSpherical.cpp — 7 C-style cast(s) (L264, L266, L268, L295 … (+3)): static_cast / narrowing made visible; a cast in numeric code often hides a type choice. *(verify)*
- **M04 low** `src/delaunayTriangulationSpherical.cpp:39` delaunayTriangulationSpherical.cpp — 33 use(s) of NULL: `nullptr` (L39, L45, L57, L58 … (+29)).
- **M08 low** `src/delaunayTriangulationSpherical.h:52` SphericalDelaunyTriangulation — 13 raw pointer parameter(s) in the public API (numOfVerticesContainingLine(DelVert **list), numOfVerticesContainingLine(DelPoint *p1), numOfVerticesContainingLine(DelPoint *p2), createNewConvexHullTriangle(DelVert *vertex), createNewConvexHullTriangle(DelVert *neighborVertex) …): document ownership and nullability, or use references / std::span / std::vector&.

## Const-correctness (6)
- **C04 medium** `src/delaunayTriangulationSpherical.cpp:17` delaunayTriangulationSpherical.cpp — `#define numMaxPointsInStorage 1000`: an untyped macro — `inline constexpr <type> numMaxPointsInStorage = 1000;` (in a namespace, typed, scoped, debuggable).
- **C01 medium** `src/delaunayTriangulationSpherical.h:72` SphericalDelaunyTriangulation — 3 member function(s) look const-correct but are not declared const (verify each): exportTriangulation (L72, body reads only), getLargestTriangleArea (L79, body reads only), getRadiusOfSphere (L81, body reads only).
- **C01 medium** `src/delaunayTriangulationSpherical.h:111` MaglineTriangulation — 1 member function(s) look const-correct but are not declared const (verify each): detPointCharacteristics (L111, body reads only).
- **C03 low** `src/delaunayTriangulationSpherical.h:52` SphericalDelaunyTriangulation — 1 member function(s) use no instance state (numOfVerticesContainingLine (L52)): make them static or free functions (verify).
- **C05 low** `src/delaunayTriangulationSpherical.h:54` SphericalDelaunyTriangulation — 5 function(s) whose result is the point of calling them lack `[[nodiscard]]` (createNewConvexHullTriangle, insertDataPoint, createTriangulation_proj, createTriangulation, insertDataPointsFromStorage) — e.g. a dropped `bool` from an I/O function is a silent failure.
- **C03 low** `src/delaunayTriangulationSpherical.h:106` MaglineTriangulation — 1 member function(s) use no instance state (initNULL (L106)): make them static or free functions (verify).

## Cleanup (24)
- **L13 medium** `src/delaunayTriangulationSpherical.cpp:140` delaunayTriangulationSpherical.cpp — exit() inside library code: return an error / throw so callers (and tests) can react (5, L140, L170, L422, L568 … (+1)).
- **L09 medium** `src/delaunayTriangulationSpherical.cpp:180` SphericalDelaunyTriangulation::insertDataPoint — 413-line function: extract the phases into named helpers (only with the characterization tests green).
- **L09 medium** `src/delaunayTriangulationSpherical.cpp:1231` MaglineTriangulation::exportTriangulation — 273-line function: extract the phases into named helpers (only with the characterization tests green).
- **L04 low** `src/delaunayTriangulationSpherical.cpp:75` delaunayTriangulationSpherical.cpp — 78 write(s) to std streams outside dump/print functions (L75, L84, L89, L123, L129, L135 … (+72)): route errors through one logging function or return/throw them; library code should not decide where messages go.
- **L10 low** `src/delaunayTriangulationSpherical.cpp:110` SphericalDelaunyTriangulation::createNewConvexHullTriangle — 11 parameters: group them in a struct (options object).
- **L06 low** `src/delaunayTriangulationSpherical.cpp:156` delaunayTriangulationSpherical.cpp — marker: TODO: here is the error
- **L06 low** `src/delaunayTriangulationSpherical.cpp:319` delaunayTriangulationSpherical.cpp — marker: TODO: keep this isLeftOf in mind
- **L09 low** `src/delaunayTriangulationSpherical.cpp:595` SphericalDelaunyTriangulation::exportTriangulation — 162-line function.
- **L05 low** `src/delaunayTriangulationSpherical.cpp:651` delaunayTriangulationSpherical.cpp — commented-out code L651–L652: delete it (git remembers).
- **L05 low** `src/delaunayTriangulationSpherical.cpp:656` delaunayTriangulationSpherical.cpp — commented-out code L656–L657: delete it (git remembers).
- **L05 low** `src/delaunayTriangulationSpherical.cpp:675` delaunayTriangulationSpherical.cpp — commented-out code L675–L676: delete it (git remembers).
- **L05 low** `src/delaunayTriangulationSpherical.cpp:690` delaunayTriangulationSpherical.cpp — commented-out code L690–L691: delete it (git remembers).
- **L05 low** `src/delaunayTriangulationSpherical.cpp:703` delaunayTriangulationSpherical.cpp — commented-out code L703–L704: delete it (git remembers).
- **L06 low** `src/delaunayTriangulationSpherical.cpp:851` delaunayTriangulationSpherical.cpp — marker: TODO:check colinearity
- **L06 low** `src/delaunayTriangulationSpherical.cpp:882` delaunayTriangulationSpherical.cpp — marker: TODO: remove offending point from dataPointStorage and retry)
- **L05 low** `src/delaunayTriangulationSpherical.cpp:1143` delaunayTriangulationSpherical.cpp — commented-out code L1143–L1144: delete it (git remembers).
- **L06 low** `src/delaunayTriangulationSpherical.cpp:1172` delaunayTriangulationSpherical.cpp — marker: TODO: hcSetStorage<DelVert> is getting expanded automatically, partOfFluxtube not!
- **L07 low** `src/delaunayTriangulationSpherical.h:13` delaunayTriangulationSpherical.h — unscoped enum: enumerators leak into the enclosing scope and convert to int silently; `enum class`.
- **L07 low** `src/delaunayTriangulationSpherical.h:14` delaunayTriangulationSpherical.h — unscoped enum: enumerators leak into the enclosing scope and convert to int silently; `enum class`.
- **L07 low** `src/delaunayTriangulationSpherical.h:16` delaunayTriangulationSpherical.h — unscoped enum: enumerators leak into the enclosing scope and convert to int silently; `enum class`.
- **L07 low** `src/delaunayTriangulationSpherical.h:17` delaunayTriangulationSpherical.h — unscoped enum: enumerators leak into the enclosing scope and convert to int silently; `enum class`.
- **L07 low** `src/delaunayTriangulationSpherical.h:19` delaunayTriangulationSpherical.h — unscoped enum: enumerators leak into the enclosing scope and convert to int silently; `enum class`.
- **L07 low** `src/delaunayTriangulationSpherical.h:20` delaunayTriangulationSpherical.h — unscoped enum: enumerators leak into the enclosing scope and convert to int silently; `enum class`.
- **L10 low** `src/delaunayTriangulationSpherical.h:54` SphericalDelaunyTriangulation::createNewConvexHullTriangle — 11 parameters: group them in a struct (options object).

## Documentation (5)
- **D01 medium** `src/delaunayTriangulationSpherical.h:24` SphericalDelaunyTriangulation — class SphericalDelaunyTriangulation has no Doxygen block: say what it models, its invariants, ownership and thread-safety.
- **D01 medium** `src/delaunayTriangulationSpherical.h:36` SphericalDelaunyTriangulation — 19/36 public members undocumented: numTooFlat (L36), centerOfPoints (L41), triangleStruct (L42), SphericalDelaunyTriangulation (L45), ~SphericalDelaunyTriangulation (L46), clear (L48), initNULL (L49), init (L50), numOfVerticesContainingLine (L52), createNewConvexHullTriangle (L54), insertDataPointsFromStorage (L67), computeArea (L75) ….
- **D01 medium** `src/delaunayTriangulationSpherical.h:97` MaglineTriangulation — class MaglineTriangulation has no Doxygen block: say what it models, its invariants, ownership and thread-safety.
- **D01 medium** `src/delaunayTriangulationSpherical.h:102` MaglineTriangulation — 9/10 public members undocumented: MaglineTriangulation (L102), ~MaglineTriangulation (L103), clear (L105), initNULL (L106), init (L107), detVertexCharacteristics (L109), detPointCharacteristics (L111), determineCharacteristics (L113), exportTriangulation (L115).
- **D04 low** `src/delaunayTriangulationSpherical.h:1` delaunayTriangulationSpherical.h — no `\file` block: without it Doxygen documents none of the file's free functions.

## Tests (1)
- **T01 high** `src/delaunayTriangulationSpherical.h:1` SphericalDelaunyTriangulation, MaglineTriangulation — no test file references SphericalDelaunyTriangulation, MaglineTriangulation (project test framework: gtest; installed: gtest, gtest_main, boost).

Next: `tu.py check` (compiler warnings), `tu.py tidy` (misc-const-correctness for locals, modernize-*), `doxy_check.py` (the real Doxygen warnings), `usages.py` before any signature change.
