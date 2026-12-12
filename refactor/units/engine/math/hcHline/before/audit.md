# Audit: engine/math/hcHline.h + engine/math/hcHline.cpp

Score **18** (high 0 · medium 5 · low 8 · info 0) · classes: hcHLineFlat · public API documented 0% (0/8) · tests: tests/test_hcHline.cpp:17

Project conventions: build `make` (+CUDA) · C++20 · docs `qt` · guards `ifndef` · null `NULL` · indent `mixed` · float alias `hcFloat` · errors `mixed (18 throw, 558 error returns)`

## Structure (5)
- **S01 medium** `engine/math/hcHline.h:8` hcHLineFlat — rule of five incomplete: user-defined copy_assign/copy_ctor; missing dtor/move_assign/move_ctor — the class owns no resource: remove or `= default` the user-provided ones so copy and move are generated (rule of zero).
- **S02 medium** `engine/math/hcHline.h:14` hcHLineFlat — constructor `hcHLineFlat(const Vec2D &a = Vec2D(0.5, 0.0), const Vec2D &b = Vec2D(0.0, 0.5))` is callable with one argument and not `explicit`: `hcHLineFlat x = a;` compiles silently.
- **S07 medium** `engine/math/hcHline.h:19` hcHLineFlat — two-phase initialisation (init()): objects exist in a not-yet-initialised state and every path must remember to call clear(). Initialise in the constructor's initializer list / default member initializers, free in the destructor (RAII), and drop the public init/clear pair or make it private.
- **S08 low** `engine/math/hcHline.h:11` hcHLineFlat — 2 fundamental/pointer member(s) without default member initializer (phi_i, phi_f): `T x{};` / `T* p = nullptr;` makes every constructor safe by construction.
- **S09 low** `engine/math/hcHline.h:11` hcHLineFlat — 2 public data member(s) (phi_i, phi_f) next to 3 member functions that maintain them: invariants cannot hold. Make them private with accessors — or, if this is a plain value type, say so in the class doc and keep it a struct. *(verify)*

## Cleanup (5)
- **L03 low** `engine/math/hcHline.cpp:3` hcHline.cpp — 1 C / quoted standard header include(s) (L3): `<cstdio>`, `<cmath>` … in angle brackets.
- **L09 low** `engine/math/hcHline.cpp:39` hcHLineFlat::init — 120-line function.
- **L04 low** `engine/math/hcHline.cpp:43` hcHline.cpp — 3 write(s) to std streams outside dump/print functions (L43, L61, L93): route errors through one logging function or return/throw them; library code should not decide where messages go.
- **L02 low** `engine/math/hcHline.h:1` hcHline.h — include guard `hlines_h` does not contain the file name `hcHline`: collisions are silent.
- **L03 low** `engine/math/hcHline.h:4` hcHline.h — 1 C / quoted standard header include(s) (L4): `<cstdio>`, `<cmath>` … in angle brackets.

## Documentation (3)
- **D01 medium** `engine/math/hcHline.h:8` hcHLineFlat — class hcHLineFlat has no Doxygen block: say what it models, its invariants, ownership and thread-safety.
- **D01 medium** `engine/math/hcHline.h:11` hcHLineFlat — 8/8 public members undocumented: phi_i (L11), phi_f (L12), hcHLineFlat (L14), hcHLineFlat (L15), operator= (L17), init (L19), orderPhi (L21), dump (L23).
- **D04 low** `engine/math/hcHline.h:1` hcHline.h — no `\file` block: without it Doxygen documents none of the file's free functions.

Next: `tu.py check` (compiler warnings), `tu.py tidy` (misc-const-correctness for locals, modernize-*), `doxy_check.py` (the real Doxygen warnings), `usages.py` before any signature change.
