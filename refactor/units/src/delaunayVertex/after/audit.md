# Audit: src/delaunayVertex.h + src/delaunayVertex.cpp

Score **11** (high 0 · medium 0 · low 11 · info 0) · classes: DelVert, DelVertPayload, DelVertPayloadMag · public API documented 100% (51/51) · tests: tests/test_delaunayVertex.cpp:7, tests/support/globals.cpp:21

Project conventions: build `make` (+CUDA) · C++20 · docs `qt` · guards `ifndef` · null `nullptr` · indent `mixed` · float alias `hcFloat` · errors `mixed (30 throw, 697 error returns)`

## Structure (4)
- **S10 low** `src/delaunayVertex.h:35` DelVert — mutable static data (idCounter): global state that tests cannot isolate and that needs explicit init/clear calls. Prefer an instance passed in, a function-local static, or `static constexpr` for constants.
- **S09 low** `src/delaunayVertex.h:36` DelVert — 16 public data member(s) (id, radius, circumRadius, flatness, area, point0 …) next to 22 member functions that maintain them: invariants cannot hold. Make them private with accessors — or, if this is a plain value type, say so in the class doc and keep it a struct. *(verify)*
- **S09 low** `src/delaunayVertex.h:209` DelVertPayload — 1 public data member(s) (parent) next to 1 member functions that maintain them: invariants cannot hold. Make them private with accessors — or, if this is a plain value type, say so in the class doc and keep it a struct. *(verify)*
- **S09 low** `src/delaunayVertex.h:237` DelVertPayloadMag — 3 public data member(s) (isPartOfFluxube, meanMagVec, flux) next to 4 member functions that maintain them: invariants cannot hold. Make them private with accessors — or, if this is a plain value type, say so in the class doc and keep it a struct. *(verify)*

## Memory (1)
- **M08 low** `src/delaunayVertex.h:98` DelVert — 13 raw pointer parameter(s) in the public API (setNeighbor(DelVert *other), createDeletionList(DelVert **list), isOnList(DelVert **list), getPointsToTriangulate(DelPoint **list), getPointsToTriangulate(DelPoint *&first) …): document ownership and nullability, or use references / std::span / std::vector&.

## Const-correctness (1)
- **C05 low** `src/delaunayVertex.h:98` DelVert — 4 function(s) whose result is the point of calling them lack `[[nodiscard]]` (setNeighbor, getPointsToTriangulate, getMaxSideLength, getMinSideLength) — e.g. a dropped `bool` from an I/O function is a silent failure.

## Cleanup (5)
- **L05 low** `src/delaunayVertex.cpp:44` delaunayVertex.cpp — commented-out code L44–L47: delete it (git remembers).
- **L04 low** `src/delaunayVertex.cpp:64` delaunayVertex.cpp — 8 write(s) to std streams outside dump/print functions (L64, L65, L66, L128, L129, L130 … (+2)): route errors through one logging function or return/throw them; library code should not decide where messages go.
- **L05 low** `src/delaunayVertex.cpp:541` delaunayVertex.cpp — commented-out code L541–L543: delete it (git remembers).
- **L05 low** `src/delaunayVertex.cpp:596` delaunayVertex.cpp — commented-out code L596–L598: delete it (git remembers).
- **L05 low** `src/delaunayVertex.cpp:607` delaunayVertex.cpp — commented-out code L607–L608: delete it (git remembers).

Next: `tu.py check` (compiler warnings), `tu.py tidy` (misc-const-correctness for locals, modernize-*), `doxy_check.py` (the real Doxygen warnings), `usages.py` before any signature change.
