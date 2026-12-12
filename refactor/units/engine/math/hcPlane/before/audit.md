# Audit: engine/math/hcPlane.h + engine/math/hcPlane.cpp

Score **29** (high 1 · medium 9 · low 6 · info 0) · classes: hcPlaneND, hcPlane3D · public API documented 41% (5/12) · tests: none

Project conventions: build `make` (+CUDA) · C++20 · docs `qt` · guards `ifndef` · null `NULL` · indent `mixed` · float alias `hcFloat` · errors `mixed (18 throw, 555 error returns)`

## Structure (6)
- **S01 medium** `engine/math/hcPlane.h:11` hcPlane3D — rule of five incomplete: user-defined copy_assign/copy_ctor; missing dtor/move_assign/move_ctor — the class owns no resource: remove or `= default` the user-provided ones so copy and move are generated (rule of zero).
- **S02 medium** `engine/math/hcPlane.h:17` hcPlane3D — constructor `hcPlane3D(const Vec3D &pos = Vec3D(0.0, 0.0, 0.0), const Vec3D &normal = Vec3D(0.0, 0.0, 1.0))` is callable with one argument and not `explicit`: `hcPlane3D x = pos;` compiles silently.
- **S03 medium** `engine/math/hcPlane.h:26` hcPlane3D — operator== is a non-const member: cannot compare const objects; with C++20 consider `bool operator==(const hcPlane3D&) const = default;` / `auto operator<=>(...) const = default;`.
- **S07 medium** `engine/math/hcPlane.h:29` hcPlane3D — two-phase initialisation (clear(), initNULL(), init(), init()): objects exist in a not-yet-initialised state and every path must remember to call clear(). Initialise in the constructor's initializer list / default member initializers, free in the destructor (RAII), and drop the public init/clear pair or make it private.
- **S09 low** `engine/math/hcPlane.h:14` hcPlane3D — 2 public data member(s) (pos, normal) next to 5 member functions that maintain them: invariants cannot hold. Make them private with accessors — or, if this is a plain value type, say so in the class doc and keep it a struct. *(verify)*
- **S04 low** `engine/math/hcPlane.h:20` hcPlane3D — copy constructor delegates to operator=: the assignment must then cope with an unconstructed object. Initialise members in the initializer list instead.

## Const-correctness (2)
- **C01 medium** `engine/math/hcPlane.h:26` hcPlane3D — 1 member function(s) look const-correct but are not declared const (verify each): operator== (L26, body reads only).
- **C05 low** `engine/math/hcPlane.h:32` hcPlane3D — 2 function(s) whose result is the point of calling them lack `[[nodiscard]]` (init, init) — e.g. a dropped `bool` from an I/O function is a silent failure.

## Cleanup (3)
- **L13 medium** `engine/math/hcPlane.cpp:84` hcPlane.cpp — exit() inside library code: return an error / throw so callers (and tests) can react (1, L84).
- **L04 low** `engine/math/hcPlane.cpp:45` hcPlane.cpp — 11 write(s) to std streams outside dump/print functions (L45, L56, L75, L77, L79, L81 … (+5)): route errors through one logging function or return/throw them; library code should not decide where messages go.
- **L02 low** `engine/math/hcPlane.h:1` hcPlane.h — include guard `PLANES_H` does not contain the file name `hcPlane`: collisions are silent.

## Documentation (4)
- **D01 medium** `engine/math/hcPlane.h:6` hcPlaneND — class hcPlaneND has no Doxygen block: say what it models, its invariants, ownership and thread-safety.
- **D01 medium** `engine/math/hcPlane.h:11` hcPlane3D — class hcPlane3D has no Doxygen block: say what it models, its invariants, ownership and thread-safety.
- **D01 medium** `engine/math/hcPlane.h:14` hcPlane3D — 7/12 public members undocumented: pos (L14), normal (L15), hcPlane3D (L22), operator= (L24), clear (L29), initNULL (L30), dump (L38).
- **D04 low** `engine/math/hcPlane.h:1` hcPlane.h — no `\file` block: without it Doxygen documents none of the file's free functions.

## Tests (1)
- **T01 high** `engine/math/hcPlane.h:1` hcPlaneND, hcPlane3D — no test file references hcPlaneND, hcPlane3D (project test framework: gtest; installed: gtest, gtest_main, boost).

Next: `tu.py check` (compiler warnings), `tu.py tidy` (misc-const-correctness for locals, modernize-*), `doxy_check.py` (the real Doxygen warnings), `usages.py` before any signature change.
