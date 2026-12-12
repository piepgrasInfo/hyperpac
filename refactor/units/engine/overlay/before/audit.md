# Audit: engine/overlay.h + engine/overlay.cpp

Score **22** (high 0 · medium 6 · low 10 · info 0) · classes: Overlay · public API documented 0% (0/19) · tests: tests/support/globals.cpp:16

Project conventions: build `make` (+CUDA) · C++20 · docs `qt` · guards `ifndef` · null `mixed` · indent `mixed` · float alias `hcFloat` · errors `mixed (24 throw, 639 error returns)`

## Structure (6)
- **S01 medium** `engine/overlay.h:11` Overlay — rule of five incomplete: user-defined copy_assign/copy_ctor/dtor; missing move_assign/move_ctor — the class owns no resource: remove or `= default` the user-provided ones so copy and move are generated (rule of zero).
- **S07 medium** `engine/overlay.h:26` Overlay — two-phase initialisation (init(), clear()): objects exist in a not-yet-initialised state and every path must remember to call clear(). Initialise in the constructor's initializer list / default member initializers, free in the destructor (RAII), and drop the public init/clear pair or make it private.
- **S10 low** `engine/overlay.h:14` Overlay — mutable static data (gl_programID): global state that tests cannot isolate and that needs explicit init/clear calls. Prefer an instance passed in, a function-local static, or `static constexpr` for constants.
- **S08 low** `engine/overlay.h:15` Overlay — 1 fundamental/pointer member(s) without default member initializer (visible): `T x{};` / `T* p = nullptr;` makes every constructor safe by construction.
- **S09 low** `engine/overlay.h:15` Overlay — 3 public data member(s) (visible, objects, font) next to 11 member functions that maintain them: invariants cannot hold. Make them private with accessors — or, if this is a plain value type, say so in the class doc and keep it a struct. *(verify)*
- **S06 low** `engine/overlay.h:38` Overlay — 1 virtual function(s) in a derived class without `override` (draw): verify which ones override a base member and mark them.

## Memory (2)
- **M02 medium** `engine/overlay.cpp:48` overlay.cpp — 4 `new` and 0 `delete` expression(s) (L48, L65, L159, L196): each is an ownership decision made by hand — std::vector / std::make_unique / std::array.
- **M07 low** `engine/overlay.cpp:129` overlay.cpp — 1 fixed char buffer(s) (L129): std::string / std::array<char, N>.

## Const-correctness (1)
- **C02 low** `engine/overlay.h:38` Overlay — 1 class-type parameter(s) passed by value (draw(GLuint dummy)): `const T&` unless the function stores/moves it (verify: enums are fine by value).

## Cleanup (4)
- **L13 medium** `engine/overlay.cpp:15` overlay.cpp — exit() inside library code: return an error / throw so callers (and tests) can react (2, L15, L24).
- **L04 low** `engine/overlay.cpp:14` overlay.cpp — 8 write(s) to std streams outside dump/print functions (L14, L23, L92, L94, L137, L142 … (+2)): route errors through one logging function or return/throw them; library code should not decide where messages go.
- **L05 low** `engine/overlay.cpp:98` overlay.cpp — commented-out code L98–L99: delete it (git remembers).
- **L06 low** `engine/overlay.cpp:133` overlay.cpp — marker: TODO:widthPixelScale?

## Documentation (3)
- **D01 medium** `engine/overlay.h:11` Overlay — class Overlay has no Doxygen block: say what it models, its invariants, ownership and thread-safety.
- **D01 medium** `engine/overlay.h:14` Overlay — 19/19 public members undocumented: gl_programID (L14), visible (L15), objects (L16), font (L18), Overlay (L20), Overlay (L21), ~Overlay (L22), operator= (L24), init (L26), clear (L27), createTextScreen (L28), createAnimationScreen (L29) ….
- **D04 low** `engine/overlay.h:1` overlay.h — no `\file` block: without it Doxygen documents none of the file's free functions.

Next: `tu.py check` (compiler warnings), `tu.py tidy` (misc-const-correctness for locals, modernize-*), `doxy_check.py` (the real Doxygen warnings), `usages.py` before any signature change.
