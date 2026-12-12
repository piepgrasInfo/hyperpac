# Audit: engine/math/hcLine.h + engine/math/hcLine.cpp

Score **8** (high 0 · medium 0 · low 8 · info 0) · classes: hcLine, hcLine2D, hcLine3D · public API documented 100% (19/19) · tests: tests/test_hcLine.cpp:13

Project conventions: build `make` (+CUDA) · C++20 · docs `qt` · guards `ifndef` · null `NULL` · indent `mixed` · float alias `hcFloat` · errors `mixed (18 throw, 558 error returns)`

## Structure (1)
- **S09 low** `engine/math/hcLine.h:34` hcLine — 2 public data member(s) (pos, dir) next to 9 member functions that maintain them: invariants cannot hold. Make them private with accessors — or, if this is a plain value type, say so in the class doc and keep it a struct. *(verify)*

## Const-correctness (2)
- **C05 low** `engine/math/hcLine.h:53` hcLine — 2 function(s) whose result is the point of calling them lack `[[nodiscard]]` (intersectsL, intersectsP) — e.g. a dropped `bool` from an I/O function is a silent failure.
- **C05 low** `engine/math/hcLine.h:327` hcLine3D — 2 function(s) whose result is the point of calling them lack `[[nodiscard]]` (intersectsSphere3D, getIntersectionsWithSphere) — e.g. a dropped `bool` from an I/O function is a silent failure.

## Cleanup (5)
- **L06 low** `engine/math/hcLine.cpp:50` hcLine.cpp — marker: TODO H4, left open by decision: the arithmetic is float, which from 1 AU loses about 0.3% of the
- **L04 low** `engine/math/hcLine.cpp:85` hcLine.cpp — 6 write(s) to std streams outside dump/print functions (L85, L175, L181, L190, L196, L214): route errors through one logging function or return/throw them; library code should not decide where messages go.
- **L06 low** `engine/math/hcLine.cpp:207` hcLine.cpp — marker: TODO: has to be amended in accordance with getInsidePos parameter
- **L06 low** `engine/math/hcLine.h:200` hcLine.h — marker: TODO: actually, we don't need the entire result-vector, the first entry would suffice -> make more e
- **L04 low** `engine/math/hcLine.h:233` hcLine.h — 1 write(s) to std streams outside dump/print functions (L233): route errors through one logging function or return/throw them; library code should not decide where messages go.

Next: `tu.py check` (compiler warnings), `tu.py tidy` (misc-const-correctness for locals, modernize-*), `doxy_check.py` (the real Doxygen warnings), `usages.py` before any signature change.
