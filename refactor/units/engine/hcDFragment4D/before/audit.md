# Audit: engine/hcDFragment4D.h + engine/hcDFragment4D.cpp

Score **35** (high 1 · medium 10 · low 10 · info 1) · classes: hcDFragment4D, CubeSimple4D · public API documented 28% (4/14) · tests: none

Project conventions: build `make` (+CUDA) · C++20 · docs `qt` · guards `ifndef` · null `mixed` · indent `mixed` · float alias `hcFloat` · errors `mixed (27 throw, 608 error returns)`

## Structure (10)
- **S01 medium** `engine/hcDFragment4D.h:7` hcDFragment4D — rule of five incomplete: user-defined copy_assign/copy_ctor/dtor; missing move_assign/move_ctor — the class owns no resource: remove or `= default` the user-provided ones so copy and move are generated (rule of zero).
- **S02 medium** `engine/hcDFragment4D.h:13` hcDFragment4D — constructor `hcDFragment4D(uint numVertices = 1, uint numIndices = 1)` is callable with one argument and not `explicit`: `hcDFragment4D x = numVertices;` compiles silently.
- **S01 medium** `engine/hcDFragment4D.h:28` CubeSimple4D — rule of five incomplete: user-defined copy_assign/copy_ctor/dtor; missing move_assign/move_ctor — the class owns no resource: remove or `= default` the user-provided ones so copy and move are generated (rule of zero).
- **S02 medium** `engine/hcDFragment4D.h:32` CubeSimple4D — constructor `CubeSimple4D(hcFloat length = 1.0)` is callable with one argument and not `explicit`: `CubeSimple4D x = length;` compiles silently.
- **S07 medium** `engine/hcDFragment4D.h:39` CubeSimple4D — two-phase initialisation (init()): objects exist in a not-yet-initialised state and every path must remember to call clear(). Initialise in the constructor's initializer list / default member initializers, free in the destructor (RAII), and drop the public init/clear pair or make it private.
- **S09 low** `engine/hcDFragment4D.h:10` hcDFragment4D — 1 public data member(s) (TFfrag) next to 2 member functions that maintain them: invariants cannot hold. Make them private with accessors — or, if this is a plain value type, say so in the class doc and keep it a struct. *(verify)*
- **S01 low** `engine/hcDFragment4D.h:16` hcDFragment4D — empty user-provided destructor: it suppresses implicit move operations — `= default` or remove it.
- **S08 low** `engine/hcDFragment4D.h:30` CubeSimple4D — 1 fundamental/pointer member(s) without default member initializer (sideLength): `T x{};` / `T* p = nullptr;` makes every constructor safe by construction.
- **S09 low** `engine/hcDFragment4D.h:30` CubeSimple4D — 1 public data member(s) (sideLength) next to 2 member functions that maintain them: invariants cannot hold. Make them private with accessors — or, if this is a plain value type, say so in the class doc and keep it a struct. *(verify)*
- **S01 low** `engine/hcDFragment4D.h:35` CubeSimple4D — empty user-provided destructor: it suppresses implicit move operations — `= default` or remove it.

## Memory (1)
- **M02 medium** `engine/hcDFragment4D.cpp:101` hcDFragment4D.cpp — 1 `new` and 0 `delete` expression(s) (L101): each is an ownership decision made by hand — std::vector / std::make_unique / std::array.

## Cleanup (6)
- **L13 medium** `engine/hcDFragment4D.cpp:135` hcDFragment4D.cpp — exit() inside library code: return an error / throw so callers (and tests) can react (1, L135).
- **L04 low** `engine/hcDFragment4D.cpp:22` hcDFragment4D.cpp — 4 write(s) to std streams outside dump/print functions (L22, L95, L130, L134): route errors through one logging function or return/throw them; library code should not decide where messages go.
- **L05 low** `engine/hcDFragment4D.cpp:45` hcDFragment4D.cpp — commented-out code L45–L46: delete it (git remembers).
- **L06 low** `engine/hcDFragment4D.cpp:143` hcDFragment4D.cpp — marker: TODO : these are the vertices for the original 4D-Cube. There is some error as some faces seem to be
- **L06 low** `engine/hcDFragment4D.cpp:440` hcDFragment4D.cpp — marker: TODO: this has to be adjusted if the cube is to be textured
- **L01 info** `engine/hcDFragment4D.cpp:5` hcDFragment4D.cpp — `using namespace std` at file scope in a source file (acceptable; keep it out of headers).

## Documentation (4)
- **D01 medium** `engine/hcDFragment4D.h:7` hcDFragment4D — class hcDFragment4D has no Doxygen block: say what it models, its invariants, ownership and thread-safety.
- **D01 medium** `engine/hcDFragment4D.h:10` hcDFragment4D — 5/7 public members undocumented: TFfrag (L10), ~hcDFragment4D (L16), operator= (L18), init (L20), dump (L22).
- **D01 medium** `engine/hcDFragment4D.h:30` CubeSimple4D — 5/7 public members undocumented: sideLength (L30), ~CubeSimple4D (L35), operator= (L37), init (L39), dump (L41).
- **D04 low** `engine/hcDFragment4D.h:1` hcDFragment4D.h — no `\file` block: without it Doxygen documents none of the file's free functions.

## Tests (1)
- **T01 high** `engine/hcDFragment4D.h:1` hcDFragment4D, CubeSimple4D — no test file references hcDFragment4D, CubeSimple4D (project test framework: gtest; installed: gtest, gtest_main, boost).

Next: `tu.py check` (compiler warnings), `tu.py tidy` (misc-const-correctness for locals, modernize-*), `doxy_check.py` (the real Doxygen warnings), `usages.py` before any signature change.
