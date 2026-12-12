# Audit: engine/math/hcRectangle.h + engine/math/hcRectangle.cpp

Score **20** (high 1 · medium 5 · low 5 · info 0) · classes: hcRectangleFlat · public API documented 28% (2/7) · tests: none

Project conventions: build `make` (+CUDA) · C++20 · docs `qt` · guards `ifndef` · null `NULL` · indent `mixed` · float alias `hcFloat` · errors `mixed (18 throw, 558 error returns)`

## Structure (5)
- **S01 medium** `engine/math/hcRectangle.h:4` hcRectangleFlat — rule of five incomplete: user-defined copy_assign/copy_ctor; missing dtor/move_assign/move_ctor — the class owns no resource: remove or `= default` the user-provided ones so copy and move are generated (rule of zero).
- **S02 medium** `engine/math/hcRectangle.h:10` hcRectangleFlat — constructor `hcRectangleFlat(float width = 1.0, float height = 1.0)` is callable with one argument and not `explicit`: `hcRectangleFlat x = width;` compiles silently.
- **S07 medium** `engine/math/hcRectangle.h:16` hcRectangleFlat — two-phase initialisation (init()): objects exist in a not-yet-initialised state and every path must remember to call clear(). Initialise in the constructor's initializer list / default member initializers, free in the destructor (RAII), and drop the public init/clear pair or make it private.
- **S08 low** `engine/math/hcRectangle.h:7` hcRectangleFlat — 2 fundamental/pointer member(s) without default member initializer (width, height): `T x{};` / `T* p = nullptr;` makes every constructor safe by construction.
- **S09 low** `engine/math/hcRectangle.h:7` hcRectangleFlat — 2 public data member(s) (width, height) next to 2 member functions that maintain them: invariants cannot hold. Make them private with accessors — or, if this is a plain value type, say so in the class doc and keep it a struct. *(verify)*

## Cleanup (2)
- **L03 low** `engine/math/hcRectangle.cpp:2` hcRectangle.cpp — 1 C / quoted standard header include(s) (L2): `<cstdio>`, `<cmath>` … in angle brackets.
- **L02 low** `engine/math/hcRectangle.h:1` hcRectangle.h — include guard `RECTANGLES_H` does not contain the file name `hcRectangle`: collisions are silent.

## Documentation (3)
- **D01 medium** `engine/math/hcRectangle.h:4` hcRectangleFlat — class hcRectangleFlat has no Doxygen block: say what it models, its invariants, ownership and thread-safety.
- **D01 medium** `engine/math/hcRectangle.h:7` hcRectangleFlat — 5/7 public members undocumented: width (L7), height (L8), operator= (L14), init (L16), dump (L18).
- **D04 low** `engine/math/hcRectangle.h:1` hcRectangle.h — no `\file` block: without it Doxygen documents none of the file's free functions.

## Tests (1)
- **T01 high** `engine/math/hcRectangle.h:1` hcRectangleFlat — no test file references hcRectangleFlat (project test framework: gtest; installed: gtest, gtest_main, boost).

Next: `tu.py check` (compiler warnings), `tu.py tidy` (misc-const-correctness for locals, modernize-*), `doxy_check.py` (the real Doxygen warnings), `usages.py` before any signature change.
