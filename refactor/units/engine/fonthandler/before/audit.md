# Audit: engine/fonthandler.h + engine/fonthandler.cpp

Score **33** (high 0 · medium 9 · low 15 · info 1) · classes: Fonthandler · public API documented 20% (3/15) · tests: tests/test_hcMenu.cpp:83, tests/support/globals.cpp:15

Project conventions: build `make` (+CUDA) · C++20 · docs `qt` · guards `ifndef` · null `NULL` · indent `mixed` · float alias `hcFloat` · errors `mixed (22 throw, 596 error returns)`

## Structure (4)
- **S01 medium** `engine/fonthandler.h:9` Fonthandler — rule of five incomplete: user-defined copy_ctor/dtor; missing copy_assign/move_assign/move_ctor — the class owns no resource: remove or `= default` the user-provided ones so copy and move are generated (rule of zero).
- **S07 medium** `engine/fonthandler.h:23` Fonthandler — two-phase initialisation (init(), clear()): objects exist in a not-yet-initialised state and every path must remember to call clear(). Initialise in the constructor's initializer list / default member initializers, free in the destructor (RAII), and drop the public init/clear pair or make it private.
- **S09 low** `engine/fonthandler.h:12` Fonthandler — 5 public data member(s) (library, face, slot, size, filename) next to 6 member functions that maintain them: invariants cannot hold. Make them private with accessors — or, if this is a plain value type, say so in the class doc and keep it a struct. *(verify)*
- **S08 low** `engine/fonthandler.h:15` Fonthandler — 1 fundamental/pointer member(s) without default member initializer (size): `T x{};` / `T* p = nullptr;` makes every constructor safe by construction.

## Memory (5)
- **M05 medium** `engine/fonthandler.cpp:121` fonthandler.cpp — 8 C-style cast(s) (L121, L122, L123, L124 … (+4)): static_cast / narrowing made visible; a cast in numeric code often hides a type choice. *(verify)*
- **M04 low** `engine/fonthandler.cpp:15` fonthandler.cpp — 8 use(s) of NULL: `nullptr` (L15, L16, L21, L22 … (+4)).
- **M07 low** `engine/fonthandler.cpp:191` fonthandler.cpp — 1 fixed char buffer(s) (L191): std::string / std::array<char, N>.
- **M03 low** `engine/fonthandler.cpp:193` fonthandler.cpp — 1 call(s) to strncpy (L193): std::string.
- **M08 low** `engine/fonthandler.h:28` Fonthandler — 1 raw pointer parameter(s) in the public API (drawBitmap(FT_Bitmap* bitmap)): document ownership and nullability, or use references / std::span / std::vector&.

## Const-correctness (4)
- **C04 medium** `engine/fonthandler.cpp:10` fonthandler.cpp — `#define WIDTH 640`: an untyped macro — `inline constexpr <type> WIDTH = 640;` (in a namespace, typed, scoped, debuggable).
- **C04 medium** `engine/fonthandler.cpp:11` fonthandler.cpp — `#define HEIGHT 480`: an untyped macro — `inline constexpr <type> HEIGHT = 480;` (in a namespace, typed, scoped, debuggable).
- **C01 medium** `engine/fonthandler.h:24` Fonthandler — 1 member function(s) look const-correct but are not declared const (verify each): clear (L24, body reads only).
- **C02 low** `engine/fonthandler.h:28` Fonthandler — 4 class-type parameter(s) passed by value (drawBitmap(FT_Int xStart), drawBitmap(FT_Int yStart), drawBitmap(FT_Int imgWidth), drawBitmap(FT_Int imgHeight)): `const T&` unless the function stores/moves it (verify: enums are fine by value).

## Cleanup (9)
- **L13 medium** `engine/fonthandler.cpp:60` fonthandler.cpp — exit() inside library code: return an error / throw so callers (and tests) can react (1, L60).
- **L03 low** `engine/fonthandler.cpp:3` fonthandler.cpp — 1 C / quoted standard header include(s) (L3): `<cstdio>`, `<cmath>` … in angle brackets.
- **L04 low** `engine/fonthandler.cpp:49` fonthandler.cpp — 5 write(s) to std streams outside dump/print functions (L49, L53, L57, L101, L136): route errors through one logging function or return/throw them; library code should not decide where messages go.
- **L10 low** `engine/fonthandler.cpp:72` Fonthandler::drawBitmap — 7 parameters: group them in a struct (options object).
- **L06 low** `engine/fonthandler.cpp:150` fonthandler.cpp — marker: TODO: +1 might be wrong, but printing an f would otherwise throw an error
- **L10 low** `engine/fonthandler.cpp:166` Fonthandler::printTextToImage — 7 parameters: group them in a struct (options object).
- **L10 low** `engine/fonthandler.h:28` Fonthandler::drawBitmap — 7 parameters: group them in a struct (options object).
- **L10 low** `engine/fonthandler.h:36` Fonthandler::printTextToImage — 7 parameters: group them in a struct (options object).
- **L01 info** `engine/fonthandler.cpp:8` fonthandler.cpp — `using namespace std` at file scope in a source file (acceptable; keep it out of headers).

## Documentation (3)
- **D01 medium** `engine/fonthandler.h:9` Fonthandler — class Fonthandler has no Doxygen block: say what it models, its invariants, ownership and thread-safety.
- **D01 medium** `engine/fonthandler.h:14` Fonthandler — 12/15 public members undocumented: slot (L14), size (L15), filename (L16), Fonthandler (L18), Fonthandler (L19), Fonthandler (L20), ~Fonthandler (L21), init (L23), clear (L24), setCharSize (L26), drawBitmap (L28), printTextToImage (L36).
- **D04 low** `engine/fonthandler.h:1` fonthandler.h — no `\file` block: without it Doxygen documents none of the file's free functions.

Next: `tu.py check` (compiler warnings), `tu.py tidy` (misc-const-correctness for locals, modernize-*), `doxy_check.py` (the real Doxygen warnings), `usages.py` before any signature change.
