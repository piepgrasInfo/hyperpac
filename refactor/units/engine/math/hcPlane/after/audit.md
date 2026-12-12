# Audit: engine/math/hcPlane.h + engine/math/hcPlane.cpp

Score **4** (high 0 · medium 1 · low 2 · info 0) · classes: hcPlaneND, hcPlane3D · public API documented 100% (8/8) · tests: tests/test_hcPlane.cpp:13

Project conventions: build `make` (+CUDA) · C++20 · docs `qt` · guards `ifndef` · null `NULL` · indent `mixed` · float alias `hcFloat` · errors `mixed (18 throw, 558 error returns)`

## Structure (2)
- **S07 medium** `engine/math/hcPlane.h:65` hcPlane3D — two-phase initialisation (init(), init()): objects exist in a not-yet-initialised state and every path must remember to call clear(). Initialise in the constructor's initializer list / default member initializers, free in the destructor (RAII), and drop the public init/clear pair or make it private.
- **S09 low** `engine/math/hcPlane.h:32` hcPlane3D — 2 public data member(s) (pos, normal) next to 3 member functions that maintain them: invariants cannot hold. Make them private with accessors — or, if this is a plain value type, say so in the class doc and keep it a struct. *(verify)*

## Const-correctness (1)
- **C05 low** `engine/math/hcPlane.h:65` hcPlane3D — 2 function(s) whose result is the point of calling them lack `[[nodiscard]]` (init, init) — e.g. a dropped `bool` from an I/O function is a silent failure.

Next: `tu.py check` (compiler warnings), `tu.py tidy` (misc-const-correctness for locals, modernize-*), `doxy_check.py` (the real Doxygen warnings), `usages.py` before any signature change.
