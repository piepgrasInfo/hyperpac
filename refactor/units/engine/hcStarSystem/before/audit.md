# Audit: engine/hcStarSystem.h + engine/hcStarSystem.cpp

Score **44** (high 0 · medium 12 · low 20 · info 1) · classes: hcStarSystem, hcSolarSystem · public API documented 26% (11/42) · tests: tests/test_hcStarSystem.cpp:13

Project conventions: build `make` (+CUDA) · C++20 · docs `qt` · guards `ifndef` · null `mixed` · indent `mixed` · float alias `hcFloat` · errors `mixed (24 throw, 641 error returns)`

## Structure (13)
- **S01 medium** `engine/hcStarSystem.h:17` hcStarSystem — rule of five incomplete: user-defined copy_assign/copy_ctor/dtor; missing move_assign/move_ctor — the class owns no resource: remove or `= default` the user-provided ones so copy and move are generated (rule of zero).
- **S02 medium** `engine/hcStarSystem.h:36` hcStarSystem — constructor `hcStarSystem(const char *path)` is callable with one argument and not `explicit`: `hcStarSystem x = path;` compiles silently.
- **S07 medium** `engine/hcStarSystem.h:42` hcStarSystem — two-phase initialisation (clear(), initNULL(), init()): objects exist in a not-yet-initialised state and every path must remember to call clear(). Initialise in the constructor's initializer list / default member initializers, free in the destructor (RAII), and drop the public init/clear pair or make it private.
- **S01 medium** `engine/hcStarSystem.h:74` hcSolarSystem — rule of five incomplete: user-defined copy_assign/copy_ctor/dtor; missing move_assign/move_ctor — the class owns no resource: remove or `= default` the user-provided ones so copy and move are generated (rule of zero).
- **S02 medium** `engine/hcStarSystem.h:91` hcSolarSystem — constructor `hcSolarSystem(const char *path)` is callable with one argument and not `explicit`: `hcSolarSystem x = path;` compiles silently.
- **S07 medium** `engine/hcStarSystem.h:97` hcSolarSystem — two-phase initialisation (initNULL(), clear(), init()): objects exist in a not-yet-initialised state and every path must remember to call clear(). Initialise in the constructor's initializer list / default member initializers, free in the destructor (RAII), and drop the public init/clear pair or make it private.
- **S08 low** `engine/hcStarSystem.h:20` hcStarSystem — 3 fundamental/pointer member(s) without default member initializer (animationPlaying, animationSpeed, drawScale): `T x{};` / `T* p = nullptr;` makes every constructor safe by construction.
- **S09 low** `engine/hcStarSystem.h:29` hcStarSystem — 4 public data member(s) (date, testlight, path, ssObjects) next to 13 member functions that maintain them: invariants cannot hold. Make them private with accessors — or, if this is a plain value type, say so in the class doc and keep it a struct. *(verify)*
- **S06 low** `engine/hcStarSystem.h:50` hcStarSystem — 4 virtual function(s) in a derived class without `override` (update, draw, control, dump): verify which ones override a base member and mark them.
- **S08 low** `engine/hcStarSystem.h:77` hcSolarSystem — 11 fundamental/pointer member(s) without default member initializer (sun, sun_h, mercury, venus, earth, mars, jupiter, saturn …): `T x{};` / `T* p = nullptr;` makes every constructor safe by construction.
- **S09 low** `engine/hcStarSystem.h:77` hcSolarSystem — 11 public data member(s) (sun, sun_h, mercury, venus, earth, mars …) next to 4 member functions that maintain them: invariants cannot hold. Make them private with accessors — or, if this is a plain value type, say so in the class doc and keep it a struct. *(verify)*
- **S01 low** `engine/hcStarSystem.h:93` hcSolarSystem — empty user-provided destructor: it suppresses implicit move operations — `= default` or remove it.
- **S06 low** `engine/hcStarSystem.h:101` hcSolarSystem — 1 virtual function(s) in a derived class without `override` (dump): verify which ones override a base member and mark them.

## Memory (3)
- **M02 medium** `engine/hcStarSystem.cpp:357` hcStarSystem.cpp — 10 `new` and 0 `delete` expression(s) (L357, L358, L359, L360, L361, L362 … (+4)): each is an ownership decision made by hand — std::vector / std::make_unique / std::array.
- **M04 low** `engine/hcStarSystem.cpp:265` hcStarSystem.cpp — 10 use(s) of NULL: `nullptr` (L265, L266, L267, L268 … (+6)).
- **M08 low** `engine/hcStarSystem.h:54` hcStarSystem — 1 raw pointer parameter(s) in the public API (control(GLFWwindow *window)): document ownership and nullability, or use references / std::span / std::vector&.

## Const-correctness (4)
- **C01 medium** `engine/hcStarSystem.h:48` hcStarSystem — 1 member function(s) look const-correct but are not declared const (verify each): removeElement (L48, body reads only).
- **C05 low** `engine/hcStarSystem.h:44` hcStarSystem — 2 function(s) whose result is the point of calling them lack `[[nodiscard]]` (init, handle) — e.g. a dropped `bool` from an I/O function is a silent failure.
- **C02 low** `engine/hcStarSystem.h:52` hcStarSystem — 2 class-type parameter(s) passed by value (draw(GLuint programID), draw(GLuint programID)): `const T&` unless the function stores/moves it (verify: enums are fine by value).
- **C05 low** `engine/hcStarSystem.h:99` hcSolarSystem — 1 function(s) whose result is the point of calling them lack `[[nodiscard]]` (init) — e.g. a dropped `bool` from an I/O function is a silent failure.

## Cleanup (6)
- **L13 medium** `engine/hcStarSystem.cpp:20` hcStarSystem.cpp — exit() inside library code: return an error / throw so callers (and tests) can react (5, L20, L48, L233, L240 … (+1)).
- **L04 low** `engine/hcStarSystem.cpp:19` hcStarSystem.cpp — 11 write(s) to std streams outside dump/print functions (L19, L47, L61, L84, L121, L139 … (+5)): route errors through one logging function or return/throw them; library code should not decide where messages go.
- **L05 low** `engine/hcStarSystem.cpp:90` hcStarSystem.cpp — commented-out code L90–L91: delete it (git remembers).
- **L06 low** `engine/hcStarSystem.cpp:101` hcStarSystem.cpp — marker: TODO: This has to be remedied
- **L09 low** `engine/hcStarSystem.cpp:282` hcSolarSystem::init — 130-line function.
- **L01 info** `engine/hcStarSystem.cpp:4` hcStarSystem.cpp — `using namespace std` at file scope in a source file (acceptable; keep it out of headers).

## Documentation (7)
- **D01 medium** `engine/hcStarSystem.h:29` hcStarSystem — 13/22 public members undocumented: date (L29), ssObjects (L32), hcStarSystem (L36), ~hcStarSystem (L38), operator= (L40), clear (L42), initNULL (L43), init (L44), removeElement (L48), update (L50), draw (L53), control (L54) ….
- **D01 medium** `engine/hcStarSystem.h:74` hcSolarSystem — class hcSolarSystem has no Doxygen block: say what it models, its invariants, ownership and thread-safety.
- **D01 medium** `engine/hcStarSystem.h:77` hcSolarSystem — 18/20 public members undocumented: sun (L77), sun_h (L78), mercury (L79), venus (L80), earth (L81), mars (L82), jupiter (L83), saturn (L84), uranus (L85), neptune (L86), pluto (L87), hcSolarSystem (L91) ….
- **D04 low** `engine/hcStarSystem.h:1` hcStarSystem.h — no `\file` block: without it Doxygen documents none of the file's free functions.
- **D05 low** `engine/hcStarSystem.h:17` hcStarSystem — identical brief on several members ('disabled' ×3): say what each one does differently.
- **D02 low** `engine/hcStarSystem.h:25` hcStarSystem — 1 non-public member(s) undocumented.
- **D05 low** `engine/hcStarSystem.h:46` hcStarSystem — 3 doc comment(s) without \brief while AUTOBRIEF is off in the Doxyfile: they render with an empty summary line (appendObject, removeElement, draw).

Next: `tu.py check` (compiler warnings), `tu.py tidy` (misc-const-correctness for locals, modernize-*), `doxy_check.py` (the real Doxygen warnings), `usages.py` before any signature change.
