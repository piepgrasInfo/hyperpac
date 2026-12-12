# Audit: engine/math/hcHline.h + engine/math/hcHline.cpp

Score **4** (high 0 · medium 1 · low 2 · info 0) · classes: hcHLineFlat · public API documented 100% (6/6) · tests: tests/test_hcHline.cpp:20

Project conventions: build `make` (+CUDA) · C++20 · docs `qt` · guards `ifndef` · null `NULL` · indent `mixed` · float alias `hcFloat` · errors `mixed (18 throw, 558 error returns)`

## Structure (2)
- **S07 medium** `engine/math/hcHline.h:47` hcHLineFlat — two-phase initialisation (init()): objects exist in a not-yet-initialised state and every path must remember to call clear(). Initialise in the constructor's initializer list / default member initializers, free in the destructor (RAII), and drop the public init/clear pair or make it private.
- **S09 low** `engine/math/hcHline.h:31` hcHLineFlat — 2 public data member(s) (phi_i, phi_f) next to 3 member functions that maintain them: invariants cannot hold. Make them private with accessors — or, if this is a plain value type, say so in the class doc and keep it a struct. *(verify)*

## Cleanup (1)
- **L09 low** `engine/math/hcHline.cpp:15` hcHLineFlat::init — 114-line function.

Next: `tu.py check` (compiler warnings), `tu.py tidy` (misc-const-correctness for locals, modernize-*), `doxy_check.py` (the real Doxygen warnings), `usages.py` before any signature change.
