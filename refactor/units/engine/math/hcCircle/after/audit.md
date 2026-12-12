# Audit: engine/math/hcCircle.h + engine/math/hcCircle.cpp

Score **3** (high 0 · medium 0 · low 3 · info 0) · classes: hcCircle, hcCircleFlat · public API documented 100% (13/13) · tests: tests/test_hcCircle.cpp:14

Project conventions: build `make` (+CUDA) · C++20 · docs `qt` · guards `ifndef` · null `NULL` · indent `mixed` · float alias `hcFloat` · errors `mixed (18 throw, 558 error returns)`

## Structure (2)
- **S09 low** `engine/math/hcCircle.h:31` hcCircle — 2 public data member(s) (pos, radius) next to 2 member functions that maintain them: invariants cannot hold. Make them private with accessors — or, if this is a plain value type, say so in the class doc and keep it a struct. *(verify)*
- **S09 low** `engine/math/hcCircle.h:88` hcCircleFlat — 2 public data member(s) (pos, radius) next to 5 member functions that maintain them: invariants cannot hold. Make them private with accessors — or, if this is a plain value type, say so in the class doc and keep it a struct. *(verify)*

## Const-correctness (1)
- **C05 low** `engine/math/hcCircle.h:116` hcCircleFlat — 3 function(s) whose result is the point of calling them lack `[[nodiscard]]` (intersectsL2D, intersectsC2D, getTangentVecForced) — e.g. a dropped `bool` from an I/O function is a silent failure.

Next: `tu.py check` (compiler warnings), `tu.py tidy` (misc-const-correctness for locals, modernize-*), `doxy_check.py` (the real Doxygen warnings), `usages.py` before any signature change.
