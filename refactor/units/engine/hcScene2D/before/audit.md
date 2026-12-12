# Audit: engine/hcScene2D.h + engine/hcScene2D.cpp

Score **23** (high 1 · medium 3 · low 12 · info 0) · classes: hcScene2D · public API documented 100% (11/11) · tests: none

Project conventions: build `make` (+CUDA) · C++20 · docs `qt` · guards `ifndef` · null `mixed` · indent `mixed` · float alias `hcFloat` · errors `mixed (27 throw, 615 error returns)`

## Structure (4)
- **S01 medium** `engine/hcScene2D.h:14` hcScene2D — rule of five incomplete: user-defined dtor; missing move_assign/move_ctor — the class owns no resource: remove or `= default` the user-provided ones so copy and move are generated (rule of zero).
- **S07 medium** `engine/hcScene2D.h:32` hcScene2D — two-phase initialisation (init(), clear()): objects exist in a not-yet-initialised state and every path must remember to call clear(). Initialise in the constructor's initializer list / default member initializers, free in the destructor (RAII), and drop the public init/clear pair or make it private.
- **S01 low** `engine/hcScene2D.h:23` hcScene2D — empty user-provided destructor: it suppresses implicit move operations — `= default` or remove it.
- **S06 low** `engine/hcScene2D.h:50` hcScene2D — 3 virtual function(s) in a derived class without `override` (draw, dump, prepareDraw): verify which ones override a base member and mark them.

## Memory (1)
- **M08 low** `engine/hcScene2D.h:38` hcScene2D — 1 raw pointer parameter(s) in the public API (objectClicked(hcDObject2D *objectHit)): document ownership and nullability, or use references / std::span / std::vector&.

## Const-correctness (3)
- **C01 medium** `engine/hcScene2D.h:44` hcScene2D — 2 member function(s) look const-correct but are not declared const (verify each): lastOccSlot (L44, body reads only), clear (L58, body reads only).
- **C05 low** `engine/hcScene2D.h:38` hcScene2D — 2 function(s) whose result is the point of calling them lack `[[nodiscard]]` (objectClicked, isOccupied) — e.g. a dropped `bool` from an I/O function is a silent failure.
- **C02 low** `engine/hcScene2D.h:50` hcScene2D — 1 class-type parameter(s) passed by value (draw(GLuint programID)): `const T&` unless the function stores/moves it (verify: enums are fine by value).

## Cleanup (6)
- **L03 low** `engine/hcScene2D.cpp:7` hcScene2D.cpp — 1 C / quoted standard header include(s) (L7): `<cstdio>`, `<cmath>` … in angle brackets.
- **L06 low** `engine/hcScene2D.cpp:20` hcScene2D.cpp — marker: TODO
- **L04 low** `engine/hcScene2D.cpp:48` hcScene2D.cpp — 2 write(s) to std streams outside dump/print functions (L48, L193): route errors through one logging function or return/throw them; library code should not decide where messages go.
- **L09 low** `engine/hcScene2D.cpp:67` hcScene2D::draw — 104-line function.
- **L06 low** `engine/hcScene2D.cpp:73` hcScene2D.cpp — marker: TODO: belongs to the init procedure
- **L06 low** `engine/hcScene2D.h:35` hcScene2D.h — marker: TODO

## Documentation (1)
- **D04 low** `engine/hcScene2D.h:1` hcScene2D.h — no `\file` block: without it Doxygen documents none of the file's free functions.

## Tests (1)
- **T01 high** `engine/hcScene2D.h:1` hcScene2D — no test file references hcScene2D (project test framework: gtest; installed: gtest, gtest_main, boost).

Next: `tu.py check` (compiler warnings), `tu.py tidy` (misc-const-correctness for locals, modernize-*), `doxy_check.py` (the real Doxygen warnings), `usages.py` before any signature change.
