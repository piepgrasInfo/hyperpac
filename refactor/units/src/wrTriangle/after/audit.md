# Audit: src/wrTriangle.h + src/wrTriangle.cpp

Score **12** (high 0 · medium 5 · low 2 · info 0) · classes: hcWrapTriangle · public API documented 100% (11/11) · tests: tests/test_wrTriangle.cpp:7

Project conventions: build `make` (+CUDA) · C++20 · docs `qt` · guards `ifndef` · null `nullptr` · indent `mixed` · float alias `hcFloat` · errors `mixed (30 throw, 697 error returns)`

## Structure (3)
- **S01 medium** `src/wrTriangle.h:43` hcWrapTriangle — rule of five incomplete: user-defined dtor; missing move_assign/move_ctor — the class owns no resource: remove or `= default` the user-provided ones so copy and move are generated (rule of zero).
- **S07 medium** `src/wrTriangle.h:62` hcWrapTriangle — two-phase initialisation (init(), initNULL(), clear()): objects exist in a not-yet-initialised state and every path must remember to call clear(). Initialise in the constructor's initializer list / default member initializers, free in the destructor (RAII), and drop the public init/clear pair or make it private.
- **S09 low** `src/wrTriangle.h:46` hcWrapTriangle — 4 public data member(s) (in, out, vorout, delPointArray) next to 4 member functions that maintain them: invariants cannot hold. Make them private with accessors — or, if this is a plain value type, say so in the class doc and keep it a struct. *(verify)*

## Memory (2)
- **M03 medium** `src/wrTriangle.cpp:66` wrTriangle.cpp — 14 call(s) to free (L66, L69, L72, L75 … (+10)): RAII owner instead.
- **M03 medium** `src/wrTriangle.cpp:121` wrTriangle.cpp — 1 call(s) to malloc (L121): std::vector / std::make_unique.

## Const-correctness (1)
- **C01 medium** `src/wrTriangle.h:64` hcWrapTriangle — 1 member function(s) look const-correct but are not declared const (verify each): triang (L64, body reads only).

## Cleanup (1)
- **L05 low** `src/wrTriangle.cpp:184` wrTriangle.cpp — commented-out code L184–L191: delete it (git remembers).

Next: `tu.py check` (compiler warnings), `tu.py tidy` (misc-const-correctness for locals, modernize-*), `doxy_check.py` (the real Doxygen warnings), `usages.py` before any signature change.
