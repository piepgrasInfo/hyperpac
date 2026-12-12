# Audit: engine/hcEngine.h + engine/hcEngine.cpp

Score **33** (high 1 · medium 7 · low 14 · info 0) · classes: hcEngine · public API documented 0% (0/15) · tests: none

Project conventions: build `make` (+CUDA) · C++20 · docs `qt` · guards `ifndef` · null `mixed` · indent `mixed` · float alias `hcFloat` · errors `mixed (24 throw, 645 error returns)`

## Structure (5)
- **S01 medium** `engine/hcEngine.h:9` hcEngine — rule of five incomplete: user-defined copy_assign/copy_ctor/dtor; missing move_assign/move_ctor — the class owns no resource: remove or `= default` the user-provided ones so copy and move are generated (rule of zero).
- **S07 medium** `engine/hcEngine.h:24` hcEngine — two-phase initialisation (initNULL(), clear()): objects exist in a not-yet-initialised state and every path must remember to call clear(). Initialise in the constructor's initializer list / default member initializers, free in the destructor (RAII), and drop the public init/clear pair or make it private.
- **S08 low** `engine/hcEngine.h:12` hcEngine — 5 fundamental/pointer member(s) without default member initializer (path, window, windowWidth, windowHeight, aspectRatio): `T x{};` / `T* p = nullptr;` makes every constructor safe by construction.
- **S09 low** `engine/hcEngine.h:12` hcEngine — 5 public data member(s) (path, window, windowWidth, windowHeight, aspectRatio) next to 5 member functions that maintain them: invariants cannot hold. Make them private with accessors — or, if this is a plain value type, say so in the class doc and keep it a struct. *(verify)*
- **S01 low** `engine/hcEngine.h:22` hcEngine — empty user-provided destructor: it suppresses implicit move operations — `= default` or remove it.

## Memory (5)
- **M03 medium** `engine/hcEngine.cpp:64` hcEngine.cpp — 1 call(s) to sprintf (L64): std::format / std::ostringstream / snprintf.
- **M04 low** `engine/hcEngine.cpp:42` hcEngine.cpp — 5 use(s) of NULL: `nullptr` (L42, L102, L119, L178 … (+1)).
- **M05 low** `engine/hcEngine.cpp:117` hcEngine.cpp — 1 C-style cast(s) (L117): static_cast / narrowing made visible; a cast in numeric code often hides a type choice. *(verify)*
- **M06 low** `engine/hcEngine.h:12` hcEngine — raw fixed-size array member(s) (path[1000]): std::array<T, N> gives value semantics, bounds-checked at(), and iterators.
- **M07 low** `engine/hcEngine.h:12` hcEngine.h — 1 fixed char buffer(s) (L12): std::string / std::array<char, N>.

## Const-correctness (2)
- **C01 medium** `engine/hcEngine.h:27` hcEngine — 2 member function(s) look const-correct but are not declared const (verify each): shutOff (L27, body reads only), dump (L31, body reads only).
- **C05 low** `engine/hcEngine.h:26` hcEngine — 1 function(s) whose result is the point of calling them lack `[[nodiscard]]` (ignite) — e.g. a dropped `bool` from an I/O function is a silent failure.

## Cleanup (6)
- **L13 medium** `engine/hcEngine.cpp:9` hcEngine.cpp — exit() inside library code: return an error / throw so callers (and tests) can react (4, L9, L17, L35, L170).
- **L04 low** `engine/hcEngine.cpp:7` hcEngine.cpp — 15 write(s) to std streams outside dump/print functions (L7, L15, L33, L59, L68, L108 … (+9)): route errors through one logging function or return/throw them; library code should not decide where messages go.
- **L09 low** `engine/hcEngine.cpp:52` hcEngine::ignite — 123-line function.
- **L06 low** `engine/hcEngine.cpp:106` hcEngine.cpp — marker: TODO this is an ugly hack
- **L02 low** `engine/hcEngine.h:1` hcEngine.h — include guard `ENGINE_H` does not contain the file name `hcEngine`: collisions are silent.
- **L03 low** `engine/hcEngine.h:4` hcEngine.h — 1 C / quoted standard header include(s) (L4): `<cstdio>`, `<cmath>` … in angle brackets.

## Documentation (3)
- **D01 medium** `engine/hcEngine.h:9` hcEngine — class hcEngine has no Doxygen block: say what it models, its invariants, ownership and thread-safety.
- **D01 medium** `engine/hcEngine.h:12` hcEngine — 15/15 public members undocumented: path (L12), window (L13), windowWidth (L14), windowHeight (L15), aspectRatio (L16), hcEngine (L18), hcEngine (L19), hcEngine (L20), ~hcEngine (L22), initNULL (L24), clear (L25), ignite (L26) ….
- **D04 low** `engine/hcEngine.h:1` hcEngine.h — no `\file` block: without it Doxygen documents none of the file's free functions.

## Tests (1)
- **T01 high** `engine/hcEngine.h:1` hcEngine — no test file references hcEngine (project test framework: gtest; installed: gtest, gtest_main, boost).

Next: `tu.py check` (compiler warnings), `tu.py tidy` (misc-const-correctness for locals, modernize-*), `doxy_check.py` (the real Doxygen warnings), `usages.py` before any signature change.
