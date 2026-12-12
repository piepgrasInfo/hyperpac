# Audit: src/helioMagfield.h + src/helioMagfield.cpp

Score **33** (high 1 · medium 8 · low 12 · info 1) · classes: HelioMagfield · public API documented 57% (12/21) · tests: none

Project conventions: build `make` (+CUDA) · C++20 · docs `qt` · guards `ifndef` · null `nullptr` · indent `mixed` · float alias `hcFloat` · errors `mixed (30 throw, 707 error returns)`

## Structure (6)
- **S01 medium** `src/helioMagfield.h:13` HelioMagfield — rule of five incomplete: user-defined copy_assign/copy_ctor/dtor; missing move_assign/move_ctor — the class owns no resource: remove or `= default` the user-provided ones so copy and move are generated (rule of zero).
- **S02 medium** `src/helioMagfield.h:26` HelioMagfield — constructor `HelioMagfield(const std::string &workDir)` is callable with one argument and not `explicit`: `HelioMagfield x = workDir;` compiles silently.
- **S07 medium** `src/helioMagfield.h:32` HelioMagfield — two-phase initialisation (initNULL(), clear(), init()): objects exist in a not-yet-initialised state and every path must remember to call clear(). Initialise in the constructor's initializer list / default member initializers, free in the destructor (RAII), and drop the public init/clear pair or make it private.
- **S09 low** `src/helioMagfield.h:17` HelioMagfield — 5 public data member(s) (workDir, crInfo, preferredObservatory, activeSolutionPtr, solutions) next to 11 member functions that maintain them: invariants cannot hold. Make them private with accessors — or, if this is a plain value type, say so in the class doc and keep it a struct. *(verify)*
- **S08 low** `src/helioMagfield.h:21` HelioMagfield — 1 fundamental/pointer member(s) without default member initializer (activeSolutionPtr): `T x{};` / `T* p = nullptr;` makes every constructor safe by construction.
- **S06 low** `src/helioMagfield.h:54` HelioMagfield — 1 virtual function(s) in a derived class without `override` (update): verify which ones override a base member and mark them.

## Memory (4)
- **M02 medium** `src/helioMagfield.cpp:99` helioMagfield.cpp — 3 `new` and 1 `delete` expression(s) (L99, L172, L173, L104): each is an ownership decision made by hand — std::vector / std::make_unique / std::array.
- **M04 low** `src/helioMagfield.cpp:61` helioMagfield.cpp — 13 use(s) of NULL: `nullptr` (L61, L136, L162, L164 … (+9)).
- **M08 low** `src/helioMagfield.h:54` HelioMagfield — 2 raw pointer parameter(s) in the public API (update(hcCamera3D *cam=NULL), control(GLFWwindow *window)): document ownership and nullability, or use references / std::span / std::vector&.
- **M04 low** `src/helioMagfield.h:54` helioMagfield.h — 1 use(s) of NULL: `nullptr` (L54).

## Const-correctness (2)
- **C01 medium** `src/helioMagfield.h:45` HelioMagfield — 2 member function(s) look const-correct but are not declared const (verify each): getRandomSolutionFromListElement (L45, body reads only), control (L56, body reads only).
- **C05 low** `src/helioMagfield.h:39` HelioMagfield — 2 function(s) whose result is the point of calling them lack `[[nodiscard]]` (loadSolutionFromConfigFile, loadSolutionsFromSuperconfig) — e.g. a dropped `bool` from an I/O function is a silent failure.

## Cleanup (6)
- **L13 medium** `src/helioMagfield.cpp:26` helioMagfield.cpp — exit() inside library code: return an error / throw so callers (and tests) can react (3, L26, L34, L54).
- **L04 low** `src/helioMagfield.cpp:25` helioMagfield.cpp — 6 write(s) to std streams outside dump/print functions (L25, L33, L53, L321, L340, L428): route errors through one logging function or return/throw them; library code should not decide where messages go.
- **L06 low** `src/helioMagfield.cpp:91` helioMagfield.cpp — marker: TODO: ugly, but I dont want to add field for one fucking texture
- **L09 low** `src/helioMagfield.cpp:263` HelioMagfield::batchRotationComputing — 167-line function.
- **L05 low** `src/helioMagfield.cpp:344` helioMagfield.cpp — commented-out code L344–L353: delete it (git remembers).
- **L01 info** `src/helioMagfield.cpp:8` helioMagfield.cpp — `using namespace std` at file scope in a source file (acceptable; keep it out of headers).

## Documentation (3)
- **D01 medium** `src/helioMagfield.h:13` HelioMagfield — class HelioMagfield has no Doxygen block: say what it models, its invariants, ownership and thread-safety.
- **D01 medium** `src/helioMagfield.h:17` HelioMagfield — 9/21 public members undocumented: workDir (L17), HelioMagfield (L26), ~HelioMagfield (L28), operator= (L30), initNULL (L32), clear (L33), init (L34), update (L54), control (L56).
- **D04 low** `src/helioMagfield.h:1` helioMagfield.h — no `\file` block: without it Doxygen documents none of the file's free functions.

## Tests (1)
- **T01 high** `src/helioMagfield.h:1` HelioMagfield — no test file references HelioMagfield (project test framework: gtest; installed: gtest, gtest_main, boost).

Next: `tu.py check` (compiler warnings), `tu.py tidy` (misc-const-correctness for locals, modernize-*), `doxy_check.py` (the real Doxygen warnings), `usages.py` before any signature change.
