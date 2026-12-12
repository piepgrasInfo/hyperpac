# Audit: src/delaunayTriangulationUtils.h + src/delaunayTriangulationUtils.cpp

Score **12** (high 0 · medium 0 · low 12 · info 0) · classes: DelPoint, DelPointPr, DelPointPayload, DelPointPayloadMag · public API documented 100% (33/33) · tests: tests/test_delaunayTriangulationUtils.cpp:7, tests/support/globals.cpp:49

Project conventions: build `make` (+CUDA) · C++20 · docs `qt` · guards `ifndef` · null `nullptr` · indent `mixed` · float alias `hcFloat` · errors `mixed (30 throw, 694 error returns)`

## Structure (5)
- **S10 low** `src/delaunayTriangulationUtils.h:36` DelPoint — mutable static data (idCounter): global state that tests cannot isolate and that needs explicit init/clear calls. Prefer an instance passed in, a function-local static, or `static constexpr` for constants.
- **S09 low** `src/delaunayTriangulationUtils.h:37` DelPoint — 5 public data member(s) (id, radius, coordsSpher, coordsCart, payload) next to 7 member functions that maintain them: invariants cannot hold. Make them private with accessors — or, if this is a plain value type, say so in the class doc and keep it a struct. *(verify)*
- **S09 low** `src/delaunayTriangulationUtils.h:124` DelPointPr — 3 public data member(s) (parent, projection, planarPos) next to 1 member functions that maintain them: invariants cannot hold. Make them private with accessors — or, if this is a plain value type, say so in the class doc and keep it a struct. *(verify)*
- **S09 low** `src/delaunayTriangulationUtils.h:152` DelPointPayload — 1 public data member(s) (parent) next to 1 member functions that maintain them: invariants cannot hold. Make them private with accessors — or, if this is a plain value type, say so in the class doc and keep it a struct. *(verify)*
- **S09 low** `src/delaunayTriangulationUtils.h:181` DelPointPayloadMag — 5 public data member(s) (magVec, magline, fte, swspeed, magFieldStrength) next to 2 member functions that maintain them: invariants cannot hold. Make them private with accessors — or, if this is a plain value type, say so in the class doc and keep it a struct. *(verify)*

## Memory (1)
- **M08 low** `src/delaunayTriangulationUtils.h:93` DelPoint — 3 raw pointer parameter(s) in the public API (isOnList(DelPoint **list), sortPointsAround(DelPoint **list), dumpToFile(FILE *file)): document ownership and nullability, or use references / std::span / std::vector&.

## Cleanup (6)
- **L06 low** `src/delaunayTriangulationUtils.cpp:82` delaunayTriangulationUtils.cpp — marker: TODO: ask yourself: when should this function return false or true? Upon this it depends, if triangl
- **L05 low** `src/delaunayTriangulationUtils.cpp:85` delaunayTriangulationUtils.cpp — commented-out code L85–L87: delete it (git remembers).
- **L04 low** `src/delaunayTriangulationUtils.cpp:99` delaunayTriangulationUtils.cpp — 6 write(s) to std streams outside dump/print functions (L99, L101, L102, L103, L104, L269): route errors through one logging function or return/throw them; library code should not decide where messages go.
- **L05 low** `src/delaunayTriangulationUtils.cpp:106` delaunayTriangulationUtils.cpp — commented-out code L106–L108: delete it (git remembers).
- **L05 low** `src/delaunayTriangulationUtils.cpp:189` delaunayTriangulationUtils.cpp — commented-out code L189–L191: delete it (git remembers).
- **L05 low** `src/delaunayTriangulationUtils.cpp:264` delaunayTriangulationUtils.cpp — commented-out code L264–L267: delete it (git remembers).

Next: `tu.py check` (compiler warnings), `tu.py tidy` (misc-const-correctness for locals, modernize-*), `doxy_check.py` (the real Doxygen warnings), `usages.py` before any signature change.
