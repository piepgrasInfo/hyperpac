# Audit: engine/math/hcCylinder.h + engine/math/hcCylinder.cpp

Score **21** (high 1 · medium 5 · low 6 · info 0) · classes: hcCylinder · public API documented 28% (2/7) · tests: none

Project conventions: build `make` (+CUDA) · C++20 · docs `qt` · guards `ifndef` · null `NULL` · indent `mixed` · float alias `hcFloat` · errors `mixed (18 throw, 558 error returns)`

## Structure (6)
- **S01 medium** `engine/math/hcCylinder.h:7` hcCylinder — rule of five incomplete: user-defined copy_assign/copy_ctor; missing dtor/move_assign/move_ctor — the class owns no resource: remove or `= default` the user-provided ones so copy and move are generated (rule of zero).
- **S02 medium** `engine/math/hcCylinder.h:13` hcCylinder — constructor `hcCylinder(hcFloat radius = 1.0, hcFloat height = 1.0)` is callable with one argument and not `explicit`: `hcCylinder x = radius;` compiles silently.
- **S07 medium** `engine/math/hcCylinder.h:18` hcCylinder — two-phase initialisation (init()): objects exist in a not-yet-initialised state and every path must remember to call clear(). Initialise in the constructor's initializer list / default member initializers, free in the destructor (RAII), and drop the public init/clear pair or make it private.
- **S08 low** `engine/math/hcCylinder.h:10` hcCylinder — 2 fundamental/pointer member(s) without default member initializer (radius, height): `T x{};` / `T* p = nullptr;` makes every constructor safe by construction.
- **S09 low** `engine/math/hcCylinder.h:10` hcCylinder — 2 public data member(s) (radius, height) next to 2 member functions that maintain them: invariants cannot hold. Make them private with accessors — or, if this is a plain value type, say so in the class doc and keep it a struct. *(verify)*
- **S04 low** `engine/math/hcCylinder.h:14` hcCylinder — copy constructor delegates to operator=: the assignment must then cope with an unconstructed object. Initialise members in the initializer list instead.

## Const-correctness (1)
- **C01 medium** `engine/math/hcCylinder.h:20` hcCylinder — 1 member function(s) look const-correct but are not declared const (verify each): dump (L20, body reads only).

## Cleanup (2)
- **L03 low** `engine/math/hcCylinder.cpp:2` hcCylinder.cpp — 1 C / quoted standard header include(s) (L2): `<cstdio>`, `<cmath>` … in angle brackets.
- **L02 low** `engine/math/hcCylinder.h:1` hcCylinder.h — include guard `CYLINDERS_H` does not contain the file name `hcCylinder`: collisions are silent.

## Documentation (2)
- **D01 medium** `engine/math/hcCylinder.h:10` hcCylinder — 5/7 public members undocumented: radius (L10), height (L11), operator= (L16), init (L18), dump (L20).
- **D04 low** `engine/math/hcCylinder.h:1` hcCylinder.h — no `\file` block: without it Doxygen documents none of the file's free functions.

## Tests (1)
- **T01 high** `engine/math/hcCylinder.h:1` hcCylinder — no test file references hcCylinder (project test framework: gtest; installed: gtest, gtest_main, boost).

Next: `tu.py check` (compiler warnings), `tu.py tidy` (misc-const-correctness for locals, modernize-*), `doxy_check.py` (the real Doxygen warnings), `usages.py` before any signature change.
