# Audit: engine/math/hcSphere.h + engine/math/hcSphere.cpp

Score **11** (high 0 · medium 3 · low 5 · info 0) · classes: hcSphere · public API documented 71% (5/7) · tests: tests/test_hcLine.cpp:15

Project conventions: build `make` (+CUDA) · C++20 · docs `qt` · guards `ifndef` · null `NULL` · indent `mixed` · float alias `hcFloat` · errors `mixed (18 throw, 558 error returns)`

## Structure (4)
- **S01 medium** `engine/math/hcSphere.h:9` hcSphere — rule of five incomplete: user-defined copy_assign/copy_ctor/dtor; missing move_assign/move_ctor — the class owns no resource: remove or `= default` the user-provided ones so copy and move are generated (rule of zero).
- **S07 medium** `engine/math/hcSphere.h:23` hcSphere — two-phase initialisation (init()): objects exist in a not-yet-initialised state and every path must remember to call clear(). Initialise in the constructor's initializer list / default member initializers, free in the destructor (RAII), and drop the public init/clear pair or make it private.
- **S05 low** `engine/math/hcSphere.h:19` hcSphere — 1 class(es) derive from hcSphere but nothing is virtual: fine for value-type inheritance as long as nothing is deleted through a base pointer — say so in the class doc, or make the destructor protected. *(verify)*
- **S01 low** `engine/math/hcSphere.h:19` hcSphere — empty user-provided destructor: it suppresses implicit move operations — `= default` or remove it.

## Const-correctness (1)
- **C01 medium** `engine/math/hcSphere.h:23` hcSphere — 1 member function(s) look const-correct but are not declared const (verify each): init (L23, body reads only).

## Cleanup (1)
- **L02 low** `engine/math/hcSphere.h:1` hcSphere.h — include guard `SPHERES_H` does not contain the file name `hcSphere`: collisions are silent.

## Documentation (2)
- **D04 low** `engine/math/hcSphere.h:1` hcSphere.h — no `\file` block: without it Doxygen documents none of the file's free functions.
- **D01 low** `engine/math/hcSphere.h:23` hcSphere — 2/7 public members undocumented: init (L23), dump (L25).

Next: `tu.py check` (compiler warnings), `tu.py tidy` (misc-const-correctness for locals, modernize-*), `doxy_check.py` (the real Doxygen warnings), `usages.py` before any signature change.
