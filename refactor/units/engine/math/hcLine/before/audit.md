# Audit: engine/math/hcLine.h + engine/math/hcLine.cpp

Score **40** (high 1 · medium 10 · low 15 · info 0) · classes: hcLine, hcLine2D, hcLine3D · public API documented 60% (17/28) · tests: none

Project conventions: build `make` (+CUDA) · C++20 · docs `qt` · guards `ifndef` · null `NULL` · indent `mixed` · float alias `hcFloat` · errors `mixed (18 throw, 558 error returns)`

## Structure (11)
- **S01 medium** `engine/math/hcLine.h:19` hcLine — rule of five incomplete: user-defined copy_assign/copy_ctor/dtor; missing move_assign/move_ctor — the class owns no resource: remove or `= default` the user-provided ones so copy and move are generated (rule of zero).
- **S01 medium** `engine/math/hcLine.h:261` hcLine2D — rule of five incomplete: user-defined copy_assign/copy_ctor; missing dtor/move_assign/move_ctor — the class owns no resource: remove or `= default` the user-provided ones so copy and move are generated (rule of zero).
- **S02 medium** `engine/math/hcLine.h:264` hcLine2D — constructor `hcLine2D(const Vec2D &pos = Vec2D(0.0, 0.0), const Vec2D &dir = Vec2D(1.0, 1.0))` is callable with one argument and not `explicit`: `hcLine2D x = pos;` compiles silently.
- **S01 medium** `engine/math/hcLine.h:272` hcLine3D — rule of five incomplete: user-defined copy_assign/copy_ctor/dtor; missing move_assign/move_ctor — the class owns no resource: remove or `= default` the user-provided ones so copy and move are generated (rule of zero).
- **S02 medium** `engine/math/hcLine.h:275` hcLine3D — constructor `hcLine3D(const Vec3D &pos0 = Vec3D(0.0, 0.0, 0.0), const Vec3D &pos1 = Vec3D(1.0, 1.0, 1.0))` is callable with one argument and not `explicit`: `hcLine3D x = pos0;` compiles silently.
- **S07 medium** `engine/math/hcLine.h:284` hcLine3D — two-phase initialisation (init()): objects exist in a not-yet-initialised state and every path must remember to call clear(). Initialise in the constructor's initializer list / default member initializers, free in the destructor (RAII), and drop the public init/clear pair or make it private.
- **S09 low** `engine/math/hcLine.h:23` hcLine — 2 public data member(s) (pos, dir) next to 9 member functions that maintain them: invariants cannot hold. Make them private with accessors — or, if this is a plain value type, say so in the class doc and keep it a struct. *(verify)*
- **S05 low** `engine/math/hcLine.h:32` hcLine — 4 class(es) derive from hcLine but nothing is virtual: fine for value-type inheritance as long as nothing is deleted through a base pointer — say so in the class doc, or make the destructor protected. *(verify)*
- **S01 low** `engine/math/hcLine.h:32` hcLine — empty user-provided destructor: it suppresses implicit move operations — `= default` or remove it.
- **S04 low** `engine/math/hcLine.h:266` hcLine2D — copy constructor delegates to operator=: the assignment must then cope with an unconstructed object. Initialise members in the initializer list instead.
- **S01 low** `engine/math/hcLine.h:280` hcLine3D — empty user-provided destructor: it suppresses implicit move operations — `= default` or remove it.

## Const-correctness (2)
- **C01 medium** `engine/math/hcLine.h:286` hcLine3D — 2 member function(s) look const-correct but are not declared const (verify each): intersectsSphere3D (L286, body reads only), intersectsPlane3D (L289, body reads only).
- **C05 low** `engine/math/hcLine.h:36` hcLine — 4 function(s) whose result is the point of calling them lack `[[nodiscard]]` (intersectsL, intersectsP, pointProjection, getPos) — e.g. a dropped `bool` from an I/O function is a silent failure.

## Cleanup (6)
- **L04 low** `engine/math/hcLine.cpp:132` hcLine.cpp — 6 write(s) to std streams outside dump/print functions (L132, L236, L242, L251, L257, L275): route errors through one logging function or return/throw them; library code should not decide where messages go.
- **L06 low** `engine/math/hcLine.cpp:268` hcLine.cpp — marker: TODO: has to be amended in accordance with getInsidePos parameter
- **L02 low** `engine/math/hcLine.h:1` hcLine.h — include guard `lines_h` does not contain the file name `hcLine`: collisions are silent.
- **L03 low** `engine/math/hcLine.h:9` hcLine.h — 2 C / quoted standard header include(s) (L9, L10): `<cstdio>`, `<cmath>` … in angle brackets.
- **L04 low** `engine/math/hcLine.h:71` hcLine.h — 2 write(s) to std streams outside dump/print functions (L71, L211): route errors through one logging function or return/throw them; library code should not decide where messages go.
- **L06 low** `engine/math/hcLine.h:174` hcLine.h — marker: TODO: actually, we don't need the entire result-vector, the first entry would suffice -> make more e

## Documentation (6)
- **D01 medium** `engine/math/hcLine.h:23` hcLine — 8/16 public members undocumented: pos (L23), dir (L24), pointProjection (L45), set (L47), setV1 (L49), setV2 (L51), getPos (L53), dump (L55).
- **D01 medium** `engine/math/hcLine.h:261` hcLine2D — class hcLine2D has no Doxygen block: say what it models, its invariants, ownership and thread-safety.
- **D01 medium** `engine/math/hcLine.h:272` hcLine3D — class hcLine3D has no Doxygen block: say what it models, its invariants, ownership and thread-safety.
- **D04 low** `engine/math/hcLine.h:1` hcLine.h — no `\file` block: without it Doxygen documents none of the file's free functions.
- **D01 low** `engine/math/hcLine.h:267` hcLine2D — 2/4 public members undocumented: hcLine2D (L267), operator= (L269).
- **D01 low** `engine/math/hcLine.h:284` hcLine3D — 1/8 public members undocumented: init (L284).

## Tests (1)
- **T01 high** `engine/math/hcLine.h:1` hcLine, hcLine2D, hcLine3D — no test file references hcLine, hcLine2D, hcLine3D (project test framework: gtest; installed: gtest, gtest_main, boost).

Next: `tu.py check` (compiler warnings), `tu.py tidy` (misc-const-correctness for locals, modernize-*), `doxy_check.py` (the real Doxygen warnings), `usages.py` before any signature change.
