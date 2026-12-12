# Audit: src/flares.h + src/flares.cpp

Score **60** (high 1 · medium 15 · low 25 · info 0) · classes: Flare, FlareScribble, FlareContainer · public API documented 63% (23/36) · tests: tests/test_flares.cpp:13

Project conventions: build `make` (+CUDA) · C++20 · docs `qt` · guards `ifndef` · null `mixed` · indent `mixed` · float alias `hcFloat` · errors `mixed (27 throw, 663 error returns)`

## Structure (14)
- **S01 medium** `src/flares.h:11` Flare — rule of five incomplete: user-defined copy_assign/copy_ctor/dtor; missing move_assign/move_ctor (no move operations: every return/insert copies the owned buffers) — prefer the rule of zero (std::vector/unique_ptr members, then `= default` or nothing); otherwise declare all five.
- **S07 medium** `src/flares.h:45` Flare — two-phase initialisation (initNULL(), clear(), init()): objects exist in a not-yet-initialised state and every path must remember to call clear(). Initialise in the constructor's initializer list / default member initializers, free in the destructor (RAII), and drop the public init/clear pair or make it private.
- **S01 medium** `src/flares.h:65` FlareScribble — rule of five incomplete: user-defined copy_ctor/dtor; missing copy_assign/move_assign/move_ctor — the class owns no resource: remove or `= default` the user-provided ones so copy and move are generated (rule of zero).
- **S02 medium** `src/flares.h:70` FlareScribble — constructor `FlareScribble(Flare &other)` is callable with one argument and not `explicit`: `FlareScribble x = other;` compiles silently.
- **S01 medium** `src/flares.h:75` FlareContainer — rule of five incomplete: user-defined copy_assign/dtor; missing move_assign/move_ctor — the class owns no resource: remove or `= default` the user-provided ones so copy and move are generated (rule of zero).
- **S07 medium** `src/flares.h:89` FlareContainer — two-phase initialisation (init()): objects exist in a not-yet-initialised state and every path must remember to call clear(). Initialise in the constructor's initializer list / default member initializers, free in the destructor (RAII), and drop the public init/clear pair or make it private.
- **S10 low** `src/flares.h:14` Flare — mutable static data (colorA, colorB, colorC, colorM, colorX): global state that tests cannot isolate and that needs explicit init/clear calls. Prefer an instance passed in, a function-local static, or `static constexpr` for constants.
- **S09 low** `src/flares.h:20` Flare — 9 public data member(s) (timeStart, timeStop, timeMax, pos, type, mag …) next to 6 member functions that maintain them: invariants cannot hold. Make them private with accessors — or, if this is a plain value type, say so in the class doc and keep it a struct. *(verify)*
- **S08 low** `src/flares.h:24` Flare — 5 fundamental/pointer member(s) without default member initializer (type, mag, posInObject, scrib, scribImg): `T x{};` / `T* p = nullptr;` makes every constructor safe by construction.
- **S04 low** `src/flares.h:33` Flare — copy constructor delegates to operator=: the assignment must then cope with an unconstructed object. Initialise members in the initializer list instead.
- **S05 low** `src/flares.h:41` Flare — virtual destructor but no other virtual member and nothing derives from Flare in the project: the class is not polymorphic; drop `virtual` (keeps the type trivially destructible-friendly) or document the intended inheritance. *(verify)*
- **S04 low** `src/flares.h:43` Flare — copy assignment is hand-written over owning pointers: copy-and-swap (or value members) gives the strong exception guarantee for free.
- **S01 low** `src/flares.h:72` FlareScribble — empty user-provided destructor: it suppresses implicit move operations — `= default` or remove it.
- **S01 low** `src/flares.h:83` FlareContainer — empty user-provided destructor: it suppresses implicit move operations — `= default` or remove it.

## Memory (7)
- **M01 high** `src/flares.h:29` Flare — owning raw pointer member(s): scrib (hcScribble *). Replace with std::vector / std::array / std::unique_ptr so copy, move and destruction are generated correctly.
- **M02 medium** `src/flares.cpp:110` flares.cpp — 5 `new` and 1 `delete` expression(s) (L110, L190, L234, L387, L404, L119): each is an ownership decision made by hand — std::vector / std::make_unique / std::array.
- **M03 medium** `src/flares.cpp:279` flares.cpp — 1 call(s) to sprintf (L279): std::format / std::ostringstream / snprintf.
- **M04 low** `src/flares.cpp:71` flares.cpp — 8 use(s) of NULL: `nullptr` (L71, L72, L126, L128 … (+4)).
- **M07 low** `src/flares.cpp:223` flares.cpp — 7 fixed char buffer(s) (L223, L224, L225, L226 … (+3)): std::string / std::array<char, N>.
- **M03 low** `src/flares.cpp:257` flares.cpp — 17 call(s) to strncpy (L257, L262, L267, L272 … (+13)): std::string.
- **M05 low** `src/flares.cpp:371` flares.cpp — 2 C-style cast(s) (L371, L402): static_cast / narrowing made visible; a cast in numeric code often hides a type choice. *(verify)*

## Const-correctness (4)
- **C01 medium** `src/flares.h:62` Flare — 1 member function(s) look const-correct but are not declared const (verify each): dump (L62, body reads only).
- **C01 medium** `src/flares.h:95` FlareContainer — 1 member function(s) look const-correct but are not declared const (verify each): determineVisibility (L95, body reads only).
- **C02 low** `src/flares.h:34` Flare — 2 class-type parameter(s) passed by value (Flare(Vec2D pos), init(Vec2D pos)): `const T&` unless the function stores/moves it (verify: enums are fine by value).
- **C02 low** `src/flares.h:92` FlareContainer — 1 class-type parameter(s) passed by value (addFlare(Vec2D pos)): `const T&` unless the function stores/moves it (verify: enums are fine by value).

## Cleanup (9)
- **L04 low** `src/flares.cpp:26` flares.cpp — 8 write(s) to std streams outside dump/print functions (L26, L118, L129, L162, L167, L203 … (+2)): route errors through one logging function or return/throw them; library code should not decide where messages go.
- **L10 low** `src/flares.cpp:40` Flare::Flare — 6 parameters: group them in a struct (options object).
- **L10 low** `src/flares.cpp:81` Flare::init — 6 parameters: group them in a struct (options object).
- **L09 low** `src/flares.cpp:213` FlareContainer::init — 165-line function.
- **L10 low** `src/flares.cpp:379` FlareContainer::addFlare — 6 parameters: group them in a struct (options object).
- **L06 low** `src/flares.cpp:431` flares.cpp — marker: TODO: uncomment this for flares to be visible
- **L10 low** `src/flares.h:34` Flare::Flare — 6 parameters: group them in a struct (options object).
- **L10 low** `src/flares.h:49` Flare::init — 6 parameters: group them in a struct (options object).
- **L10 low** `src/flares.h:92` FlareContainer::addFlare — 6 parameters: group them in a struct (options object).

## Documentation (7)
- **D01 medium** `src/flares.h:11` Flare — class Flare has no Doxygen block: say what it models, its invariants, ownership and thread-safety.
- **D01 medium** `src/flares.h:14` Flare — 8/25 public members undocumented: colorA (L14), colorB (L15), colorC (L16), colorM (L17), colorX (L18), initNULL (L45), clear (L47), dump (L62).
- **D01 medium** `src/flares.h:65` FlareScribble — class FlareScribble has no Doxygen block: say what it models, its invariants, ownership and thread-safety.
- **D01 medium** `src/flares.h:75` FlareContainer — class FlareContainer has no Doxygen block: say what it models, its invariants, ownership and thread-safety.
- **D01 medium** `src/flares.h:83` FlareContainer — 3/7 public members undocumented: ~FlareContainer (L83), operator= (L85), operator[] (L87).
- **D04 low** `src/flares.h:1` flares.h — no `\file` block: without it Doxygen documents none of the file's free functions.
- **D01 low** `src/flares.h:70` FlareScribble — 2/4 public members undocumented: FlareScribble (L70), ~FlareScribble (L72).

Next: `tu.py check` (compiler warnings), `tu.py tidy` (misc-const-correctness for locals, modernize-*), `doxy_check.py` (the real Doxygen warnings), `usages.py` before any signature change.
