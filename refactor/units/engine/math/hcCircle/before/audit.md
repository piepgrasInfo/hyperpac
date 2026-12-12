# Audit: engine/math/hcCircle.h + engine/math/hcCircle.cpp

Score **31** (high 1 · medium 7 · low 12 · info 0) · classes: hcCircle, hcCircleFlat · public API documented 36% (7/19) · tests: none

Project conventions: build `make` (+CUDA) · C++20 · docs `qt` · guards `ifndef` · null `NULL` · indent `mixed` · float alias `hcFloat` · errors `mixed (18 throw, 558 error returns)`

## Structure (11)
- **S01 medium** `engine/math/hcCircle.h:13` hcCircle — rule of five incomplete: user-defined copy_assign/copy_ctor/dtor; missing move_assign/move_ctor — the class owns no resource: remove or `= default` the user-provided ones so copy and move are generated (rule of zero).
- **S07 medium** `engine/math/hcCircle.h:30` hcCircle — two-phase initialisation (init()): objects exist in a not-yet-initialised state and every path must remember to call clear(). Initialise in the constructor's initializer list / default member initializers, free in the destructor (RAII), and drop the public init/clear pair or make it private.
- **S01 medium** `engine/math/hcCircle.h:93` hcCircleFlat — rule of five incomplete: user-defined copy_assign/copy_ctor; missing dtor/move_assign/move_ctor — the class owns no resource: remove or `= default` the user-provided ones so copy and move are generated (rule of zero).
- **S02 medium** `engine/math/hcCircle.h:100` hcCircleFlat — constructor `hcCircleFlat(const Vec2D &pos = Vec2D(0.0, 0.0), float radius = 1.0)` is callable with one argument and not `explicit`: `hcCircleFlat x = pos;` compiles silently.
- **S07 medium** `engine/math/hcCircle.h:108` hcCircleFlat — two-phase initialisation (init()): objects exist in a not-yet-initialised state and every path must remember to call clear(). Initialise in the constructor's initializer list / default member initializers, free in the destructor (RAII), and drop the public init/clear pair or make it private.
- **S09 low** `engine/math/hcCircle.h:17` hcCircle — 2 public data member(s) (pos, radius) next to 2 member functions that maintain them: invariants cannot hold. Make them private with accessors — or, if this is a plain value type, say so in the class doc and keep it a struct. *(verify)*
- **S08 low** `engine/math/hcCircle.h:18` hcCircle — 1 fundamental/pointer member(s) without default member initializer (radius): `T x{};` / `T* p = nullptr;` makes every constructor safe by construction.
- **S05 low** `engine/math/hcCircle.h:26` hcCircle — 1 class(es) derive from hcCircle but nothing is virtual: fine for value-type inheritance as long as nothing is deleted through a base pointer — say so in the class doc, or make the destructor protected. *(verify)*
- **S01 low** `engine/math/hcCircle.h:26` hcCircle — empty user-provided destructor: it suppresses implicit move operations — `= default` or remove it.
- **S09 low** `engine/math/hcCircle.h:97` hcCircleFlat — 2 public data member(s) (pos, radius) next to 5 member functions that maintain them: invariants cannot hold. Make them private with accessors — or, if this is a plain value type, say so in the class doc and keep it a struct. *(verify)*
- **S08 low** `engine/math/hcCircle.h:98` hcCircleFlat — 1 fundamental/pointer member(s) without default member initializer (radius): `T x{};` / `T* p = nullptr;` makes every constructor safe by construction.

## Memory (1)
- **M05 low** `engine/math/hcCircle.h:224` hcCircle.h — 1 C-style cast(s) (L224): static_cast / narrowing made visible; a cast in numeric code often hides a type choice. *(verify)*

## Const-correctness (1)
- **C05 low** `engine/math/hcCircle.h:110` hcCircleFlat — 3 function(s) whose result is the point of calling them lack `[[nodiscard]]` (intersectsL2D, intersectsC2D, getTangentVecForced) — e.g. a dropped `bool` from an I/O function is a silent failure.

## Cleanup (3)
- **L02 low** `engine/math/hcCircle.h:1` hcCircle.h — include guard `circle_h` does not contain the file name `hcCircle`: collisions are silent.
- **L03 low** `engine/math/hcCircle.h:4` hcCircle.h — 2 C / quoted standard header include(s) (L4, L5): `<cstdio>`, `<cmath>` … in angle brackets.
- **L05 low** `engine/math/hcCircle.h:253` hcCircle.h — commented-out code L253–L254: delete it (git remembers).

## Documentation (3)
- **D01 medium** `engine/math/hcCircle.h:17` hcCircle — 4/9 public members undocumented: pos (L17), radius (L18), init (L30), dump (L32).
- **D01 medium** `engine/math/hcCircle.h:97` hcCircleFlat — 8/10 public members undocumented: pos (L97), radius (L98), operator= (L106), init (L108), set (L109), intersectsL2D (L110), intersectsC2D (L111), getTangentVecForced (L112).
- **D04 low** `engine/math/hcCircle.h:1` hcCircle.h — no `\file` block: without it Doxygen documents none of the file's free functions.

## Tests (1)
- **T01 high** `engine/math/hcCircle.h:1` hcCircle, hcCircleFlat — no test file references hcCircle, hcCircleFlat (project test framework: gtest; installed: gtest, gtest_main, boost).

Next: `tu.py check` (compiler warnings), `tu.py tidy` (misc-const-correctness for locals, modernize-*), `doxy_check.py` (the real Doxygen warnings), `usages.py` before any signature change.
