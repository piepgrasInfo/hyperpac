# Audit: src/ellipticalGrid.h + src/ellipticalGrid.cpp

Score **7** (high 0 · medium 1 · low 5 · info 1) · classes: EllipticalGrid · public API documented 100% (14/14) · tests: tests/test_grids.cpp:19

Project conventions: build `make` (+CUDA) · C++20 · docs `qt` · guards `ifndef` · null `mixed` · indent `mixed` · float alias `hcFloat` · errors `mixed (27 throw, 662 error returns)`

## Structure (2)
- **S07 medium** `src/ellipticalGrid.h:108` EllipticalGrid — two-phase initialisation (init(), release()): objects exist in a not-yet-initialised state and every path must remember to call clear(). Initialise in the constructor's initializer list / default member initializers, free in the destructor (RAII), and drop the public init/clear pair or make it private.
- **S09 low** `src/ellipticalGrid.h:36` EllipticalGrid — 1 public data member(s) (prolate) next to 13 member functions that maintain them: invariants cannot hold. Make them private with accessors — or, if this is a plain value type, say so in the class doc and keep it a struct. *(verify)*

## Const-correctness (1)
- **C05 low** `src/ellipticalGrid.h:119` EllipticalGrid — 2 function(s) whose result is the point of calling them lack `[[nodiscard]]` (getGradientVectors, getTangentVectors) — e.g. a dropped `bool` from an I/O function is a silent failure.

## Cleanup (4)
- **L09 low** `src/ellipticalGrid.cpp:30` EllipticalGrid::init — 114-line function.
- **L10 low** `src/ellipticalGrid.cpp:30` EllipticalGrid::init — 7 parameters: group them in a struct (options object).
- **L10 low** `src/ellipticalGrid.h:108` EllipticalGrid::init — 7 parameters: group them in a struct (options object).
- **L01 info** `src/ellipticalGrid.cpp:11` ellipticalGrid.cpp — `using namespace std` at file scope in a source file (acceptable; keep it out of headers).

Next: `tu.py check` (compiler warnings), `tu.py tidy` (misc-const-correctness for locals, modernize-*), `doxy_check.py` (the real Doxygen warnings), `usages.py` before any signature change.
