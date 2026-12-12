# Audit: engine/math/hcFunction.h + engine/math/hcFunction.cpp

Score **6** (high 0 · medium 2 · low 2 · info 0) · classes: Polynomial, LegendrePoly, AssocLegendrePoly, AssocLegendrePoly_sun · public API documented 100% (24/24) · tests: tests/test_hcFunction.cpp:22

Project conventions: build `make` (+CUDA) · C++20 · docs `qt` · guards `ifndef` · null `NULL` · indent `mixed` · float alias `hcFloat` · errors `mixed (18 throw, 555 error returns)`

## Structure (4)
- **S07 medium** `engine/math/hcFunction.h:186` LegendrePoly — two-phase initialisation (init()): objects exist in a not-yet-initialised state and every path must remember to call clear(). Initialise in the constructor's initializer list / default member initializers, free in the destructor (RAII), and drop the public init/clear pair or make it private.
- **S07 medium** `engine/math/hcFunction.h:253` AssocLegendrePoly — two-phase initialisation (init()): objects exist in a not-yet-initialised state and every path must remember to call clear(). Initialise in the constructor's initializer list / default member initializers, free in the destructor (RAII), and drop the public init/clear pair or make it private.
- **S09 low** `engine/math/hcFunction.h:122` Polynomial — 1 public data member(s) (factor) next to 5 member functions that maintain them: invariants cannot hold. Make them private with accessors — or, if this is a plain value type, say so in the class doc and keep it a struct. *(verify)*
- **S09 low** `engine/math/hcFunction.h:206` AssocLegendrePoly — 4 public data member(s) (l, m, dmPl, dm_1Pl) next to 3 member functions that maintain them: invariants cannot hold. Make them private with accessors — or, if this is a plain value type, say so in the class doc and keep it a struct. *(verify)*

Next: `tu.py check` (compiler warnings), `tu.py tidy` (misc-const-correctness for locals, modernize-*), `doxy_check.py` (the real Doxygen warnings), `usages.py` before any signature change.
