# Audit: src/pfss.h + src/pfss.cpp

Score **12** (high 0 · medium 1 · low 10 · info 1) · classes: PFSSsolution_SHC, PFSSsolution_SHC_sun, PFSSsolution_SHC_hoek, CSSS_magfield, PFSS_visualization · public API documented 100% (55/55) · tests: tests/test_pfss.cpp:8

Project conventions: build `make` (+CUDA) · C++20 · docs `qt` · guards `ifndef` · null `mixed` · indent `mixed` · float alias `hcFloat` · errors `mixed (29 throw, 667 error returns)`

## Structure (4)
- **S07 medium** `src/pfss.h:260` PFSS_visualization — two-phase initialisation (init(), clear()): objects exist in a not-yet-initialised state and every path must remember to call clear(). Initialise in the constructor's initializer list / default member initializers, free in the destructor (RAII), and drop the public init/clear pair or make it private.
- **S09 low** `src/pfss.h:66` PFSSsolution_SHC — 5 public data member(s) (assLegPoly, coeffOrder, g, h, sourceSurfaceFactor) next to 5 member functions that maintain them: invariants cannot hold. Make them private with accessors — or, if this is a plain value type, say so in the class doc and keep it a struct. *(verify)*
- **S09 low** `src/pfss.h:175` CSSS_magfield — 5 public data member(s) (assLegPoly, order, g, h, sourceSurfaceFactor) next to 5 member functions that maintain them: invariants cannot hold. Make them private with accessors — or, if this is a plain value type, say so in the class doc and keep it a struct. *(verify)*
- **S09 low** `src/pfss.h:233` PFSS_visualization — 18 public data member(s) (sun, sources, overlay, magfield, magLines, drawScale …) next to 11 member functions that maintain them: invariants cannot hold. Make them private with accessors — or, if this is a plain value type, say so in the class doc and keep it a struct. *(verify)*

## Const-correctness (2)
- **C05 low** `src/pfss.h:102` PFSSsolution_SHC — 1 function(s) whose result is the point of calling them lack `[[nodiscard]]` (importCoefficients) — e.g. a dropped `bool` from an I/O function is a silent failure.
- **C02 low** `src/pfss.h:326` PFSS_visualization — 1 class-type parameter(s) passed by value (draw(GLuint programID)): `const T&` unless the function stores/moves it (verify: enums are fine by value).

## Cleanup (6)
- **L04 low** `src/pfss.cpp:57` pfss.cpp — 2 write(s) to std streams outside dump/print functions (L57, L84): route errors through one logging function or return/throw them; library code should not decide where messages go.
- **L05 low** `src/pfss.cpp:147` pfss.cpp — commented-out code L147–L148: delete it (git remembers).
- **L05 low** `src/pfss.cpp:486` pfss.cpp — commented-out code L486–L487: delete it (git remembers).
- **L05 low** `src/pfss.cpp:854` pfss.cpp — commented-out code L854–L855: delete it (git remembers).
- **L09 low** `src/pfss.cpp:871` PFSS_visualization::loadAnimation — 106-line function.
- **L01 info** `src/pfss.cpp:22` pfss.cpp — `using namespace std` at file scope in a source file (acceptable; keep it out of headers).

Next: `tu.py check` (compiler warnings), `tu.py tidy` (misc-const-correctness for locals, modernize-*), `doxy_check.py` (the real Doxygen warnings), `usages.py` before any signature change.
