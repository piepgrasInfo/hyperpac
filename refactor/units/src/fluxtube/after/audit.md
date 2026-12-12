# Audit: src/fluxtube.h + src/fluxtube.cpp

Score **7** (high 0 · medium 0 · low 7 · info 0) · classes: Fluxtube · public API documented 100% (26/26) · tests: tests/test_fluxtube.cpp:11

Project conventions: build `make` (+CUDA) · C++20 · docs `qt` · guards `ifndef` · null `nullptr` · indent `mixed` · float alias `hcFloat` · errors `mixed (30 throw, 719 error returns)`

## Structure (1)
- **S09 low** `src/fluxtube.h:52` Fluxtube — 10 public data member(s) (grid, maglineContainer, numMaxMaglines, numMaglines, delPointStorage, triangulations …) next to 13 member functions that maintain them: invariants cannot hold. Make them private with accessors — or, if this is a plain value type, say so in the class doc and keep it a struct. *(verify)*

## Const-correctness (1)
- **C05 low** `src/fluxtube.h:109` Fluxtube — 4 function(s) whose result is the point of calling them lack `[[nodiscard]]` (refineTriangulationLevel, appendMagline, expandFluxtube, checkBoundaryVertex) — e.g. a dropped `bool` from an I/O function is a silent failure.

## Cleanup (5)
- **L10 low** `src/fluxtube.cpp:39` Fluxtube::Fluxtube — 7 parameters: group them in a struct (options object).
- **L09 low** `src/fluxtube.cpp:287` Fluxtube::expandFluxtube — 107-line function.
- **L11 low** `src/fluxtube.cpp:407` Fluxtube::checkBoundaryVertex — 3 bool parameters (edge0inFT, edge1inFT, edge2inFT): call sites read `f(true, false)`; an enum class per flag.
- **L10 low** `src/fluxtube.h:79` Fluxtube::Fluxtube — 7 parameters: group them in a struct (options object).
- **L11 low** `src/fluxtube.h:140` Fluxtube::checkBoundaryVertex — 3 bool parameters (edge0inFT, edge1inFT, edge2inFT).

Next: `tu.py check` (compiler warnings), `tu.py tidy` (misc-const-correctness for locals, modernize-*), `doxy_check.py` (the real Doxygen warnings), `usages.py` before any signature change.
