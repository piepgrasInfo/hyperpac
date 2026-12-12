# Audit: engine/hcSpacecraft.h + engine/hcSpacecraft.cpp

Score **39** (high 1 · medium 9 · low 16 · info 1) · classes: hcSpacecraft, hcDSpacecraft · public API documented 54% (13/24) · tests: none

Project conventions: build `make` (+CUDA) · C++20 · docs `qt` · guards `ifndef` · null `mixed` · indent `mixed` · float alias `hcFloat` · errors `mixed (24 throw, 641 error returns)`

## Structure (10)
- **S01 medium** `engine/hcSpacecraft.h:18` hcSpacecraft — rule of five incomplete: user-defined copy_assign/copy_ctor/dtor; missing move_assign/move_ctor — the class owns no resource: remove or `= default` the user-provided ones so copy and move are generated (rule of zero).
- **S02 medium** `engine/hcSpacecraft.h:25` hcSpacecraft — constructor `hcSpacecraft(std::string filename="", trajectoryFileID fileID=TRAJ_UK, spacecraftID name=SC_NONE)` is callable with one argument and not `explicit`: `hcSpacecraft x = filename;` compiles silently.
- **S01 medium** `engine/hcSpacecraft.h:47` hcDSpacecraft — rule of five incomplete: user-defined copy_assign/copy_ctor/dtor; missing move_assign/move_ctor — the class owns no resource: remove or `= default` the user-provided ones so copy and move are generated (rule of zero).
- **S07 medium** `engine/hcSpacecraft.h:60` hcDSpacecraft — two-phase initialisation (initNULL(), clear()): objects exist in a not-yet-initialised state and every path must remember to call clear(). Initialise in the constructor's initializer list / default member initializers, free in the destructor (RAII), and drop the public init/clear pair or make it private.
- **S09 low** `engine/hcSpacecraft.h:21` hcSpacecraft — 3 public data member(s) (id, trajectory, instruments) next to 4 member functions that maintain them: invariants cannot hold. Make them private with accessors — or, if this is a plain value type, say so in the class doc and keep it a struct. *(verify)*
- **S04 low** `engine/hcSpacecraft.h:27` hcSpacecraft — copy constructor delegates to operator=: the assignment must then cope with an unconstructed object. Initialise members in the initializer list instead.
- **S01 low** `engine/hcSpacecraft.h:28` hcSpacecraft — empty user-provided destructor: it suppresses implicit move operations — `= default` or remove it.
- **S09 low** `engine/hcSpacecraft.h:50` hcDSpacecraft — 1 public data member(s) (trajectory) next to 7 member functions that maintain them: invariants cannot hold. Make them private with accessors — or, if this is a plain value type, say so in the class doc and keep it a struct. *(verify)*
- **S01 low** `engine/hcSpacecraft.h:56` hcDSpacecraft — empty user-provided destructor: it suppresses implicit move operations — `= default` or remove it.
- **S06 low** `engine/hcSpacecraft.h:63` hcDSpacecraft — 5 virtual function(s) in a derived class without `override` (getPos, getOrientation, update, appendModel, plotTrajectory): verify which ones override a base member and mark them.

## Memory (4)
- **M02 medium** `engine/hcSpacecraft.cpp:158` hcSpacecraft.cpp — 4 `new` and 0 `delete` expression(s) (L158, L159, L165, L167): each is an ownership decision made by hand — std::vector / std::make_unique / std::array.
- **M04 low** `engine/hcSpacecraft.cpp:76` hcSpacecraft.cpp — 1 use(s) of NULL: `nullptr` (L76).
- **M08 low** `engine/hcSpacecraft.h:65` hcDSpacecraft — 1 raw pointer parameter(s) in the public API (update(hcCamera3D *cam=NULL)): document ownership and nullability, or use references / std::span / std::vector&.
- **M04 low** `engine/hcSpacecraft.h:65` hcSpacecraft.h — 1 use(s) of NULL: `nullptr` (L65).

## Const-correctness (3)
- **C01 medium** `engine/hcSpacecraft.h:60` hcDSpacecraft — 2 member function(s) look const-correct but are not declared const (verify each): initNULL (L60, body reads only), clear (L61, body reads only).
- **C02 low** `engine/hcSpacecraft.h:25` hcSpacecraft — 1 class-type parameter(s) passed by value (hcSpacecraft(std::string filename)): `const T&` unless the function stores/moves it (verify: enums are fine by value).
- **C02 low** `engine/hcSpacecraft.h:54` hcDSpacecraft — 1 class-type parameter(s) passed by value (hcDSpacecraft(std::string filename)): `const T&` unless the function stores/moves it (verify: enums are fine by value).

## Cleanup (4)
- **L03 low** `engine/hcSpacecraft.cpp:7` hcSpacecraft.cpp — 1 C / quoted standard header include(s) (L7): `<cstdio>`, `<cmath>` … in angle brackets.
- **L04 low** `engine/hcSpacecraft.cpp:44` hcSpacecraft.cpp — 1 write(s) to std streams outside dump/print functions (L44): route errors through one logging function or return/throw them; library code should not decide where messages go.
- **L06 low** `engine/hcSpacecraft.cpp:61` hcSpacecraft.cpp — marker: TODO does not do anything
- **L01 info** `engine/hcSpacecraft.cpp:11` hcSpacecraft.cpp — `using namespace std` at file scope in a source file (acceptable; keep it out of headers).

## Documentation (5)
- **D01 medium** `engine/hcSpacecraft.h:18` hcSpacecraft — class hcSpacecraft has no Doxygen block: say what it models, its invariants, ownership and thread-safety.
- **D01 medium** `engine/hcSpacecraft.h:47` hcDSpacecraft — class hcDSpacecraft has no Doxygen block: say what it models, its invariants, ownership and thread-safety.
- **D01 medium** `engine/hcSpacecraft.h:50` hcDSpacecraft — 11/13 public members undocumented: trajectory (L50), hcDSpacecraft (L54), ~hcDSpacecraft (L56), operator= (L58), initNULL (L60), clear (L61), getPos (L63), getOrientation (L64), update (L65), appendModel (L66), plotTrajectory (L67).
- **D04 low** `engine/hcSpacecraft.h:1` hcSpacecraft.h — no `\file` block: without it Doxygen documents none of the file's free functions.
- **D05 low** `engine/hcSpacecraft.h:25` hcSpacecraft — 1 doc comment(s) without \brief while AUTOBRIEF is off in the Doxyfile: they render with an empty summary line (hcSpacecraft).

## Tests (1)
- **T01 high** `engine/hcSpacecraft.h:1` hcSpacecraft, hcDSpacecraft — no test file references hcSpacecraft, hcDSpacecraft (project test framework: gtest; installed: gtest, gtest_main, boost).

Next: `tu.py check` (compiler warnings), `tu.py tidy` (misc-const-correctness for locals, modernize-*), `doxy_check.py` (the real Doxygen warnings), `usages.py` before any signature change.
