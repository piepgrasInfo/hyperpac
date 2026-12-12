# Audit: src/wrTriangle.h + src/wrTriangle.cpp

Score **35** (high 3 · medium 7 · low 6 · info 0) · classes: hcWrapTriangle · public API documented 0% (0/13) · tests: none

Project conventions: build `make` (+CUDA) · C++20 · docs `qt` · guards `ifndef` · null `nullptr` · indent `mixed` · float alias `hcFloat` · errors `mixed (30 throw, 697 error returns)`

## Structure (4)
- **S01 high** `src/wrTriangle.h:21` hcWrapTriangle — owning raw pointer members (delPointArray) with compiler-generated copy: copying double-frees. Use std::vector/std::unique_ptr, or declare copy/move/dtor.
- **S07 medium** `src/wrTriangle.h:32` hcWrapTriangle — two-phase initialisation (initNULL(), initNULL(), clear(), clear(), init()): objects exist in a not-yet-initialised state and every path must remember to call clear(). Initialise in the constructor's initializer list / default member initializers, free in the destructor (RAII), and drop the public init/clear pair or make it private.
- **S09 low** `src/wrTriangle.h:24` hcWrapTriangle — 4 public data member(s) (in, out, vorout, delPointArray) next to 8 member functions that maintain them: invariants cannot hold. Make them private with accessors — or, if this is a plain value type, say so in the class doc and keep it a struct. *(verify)*
- **S08 low** `src/wrTriangle.h:28` hcWrapTriangle — 1 fundamental/pointer member(s) without default member initializer (delPointArray): `T x{};` / `T* p = nullptr;` makes every constructor safe by construction.

## Memory (5)
- **M01 high** `src/wrTriangle.h:28` hcWrapTriangle — owning raw pointer member(s): delPointArray (DelPoint **). Replace with std::vector / std::array / std::unique_ptr so copy, move and destruction are generated correctly.
- **M03 medium** `src/wrTriangle.cpp:53` wrTriangle.cpp — 16 call(s) to free (L53, L56, L59, L62 … (+12)): RAII owner instead.
- **M03 medium** `src/wrTriangle.cpp:111` wrTriangle.cpp — 3 call(s) to malloc (L111, L113, L145): std::vector / std::make_unique.
- **M02 medium** `src/wrTriangle.cpp:161` wrTriangle.cpp — 1 `new` and 0 `delete` expression(s) (L161): each is an ownership decision made by hand — std::vector / std::make_unique / std::array.
- **M04 low** `src/wrTriangle.cpp:13` wrTriangle.cpp — 30 use(s) of NULL: `nullptr` (L13, L14, L15, L20 … (+26)).

## Const-correctness (2)
- **C01 medium** `src/wrTriangle.h:34` hcWrapTriangle — 3 member function(s) look const-correct but are not declared const (verify each): clear (L34, body reads only), triang (L38, body reads only), createDelVertices (L39, body reads only).
- **C03 low** `src/wrTriangle.h:32` hcWrapTriangle — 2 member function(s) use no instance state (initNULL (L32), dump (L41)): make them static or free functions (verify).

## Cleanup (1)
- **L04 low** `src/wrTriangle.cpp:134` wrTriangle.cpp — 4 write(s) to std streams outside dump/print functions (L134, L139, L147, L165): route errors through one logging function or return/throw them; library code should not decide where messages go.

## Documentation (3)
- **D01 medium** `src/wrTriangle.h:21` hcWrapTriangle — class hcWrapTriangle has no Doxygen block: say what it models, its invariants, ownership and thread-safety.
- **D01 medium** `src/wrTriangle.h:24` hcWrapTriangle — 13/13 public members undocumented: in (L24), out (L25), vorout (L26), delPointArray (L28), hcWrapTriangle (L30), initNULL (L32), initNULL (L33), clear (L34), clear (L35), init (L36), triang (L38), createDelVertices (L39) ….
- **D04 low** `src/wrTriangle.h:1` wrTriangle.h — no `\file` block: without it Doxygen documents none of the file's free functions.

## Tests (1)
- **T01 high** `src/wrTriangle.h:1` hcWrapTriangle — no test file references hcWrapTriangle (project test framework: gtest; installed: gtest, gtest_main, boost).

Next: `tu.py check` (compiler warnings), `tu.py tidy` (misc-const-correctness for locals, modernize-*), `doxy_check.py` (the real Doxygen warnings), `usages.py` before any signature change.
