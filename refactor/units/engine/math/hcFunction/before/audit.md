# Audit: engine/math/hcFunction.h + engine/math/hcFunction.cpp

Score **68** (high 2 · medium 21 · low 16 · info 0) · classes: Polynomial, LegendrePoly, AssocLegendrePoly, AssocLegendrePoly_sun · public API documented 53% (22/41) · tests: none

Project conventions: build `make` (+CUDA) · C++20 · docs `qt` · guards `ifndef` · null `NULL` · indent `mixed` · float alias `hcFloat` · errors `mixed (18 throw, 558 error returns)`

## Structure (20)
- **S01 medium** `engine/math/hcFunction.h:42` Polynomial — rule of five incomplete: user-defined copy_assign/copy_ctor/dtor; missing move_assign/move_ctor (no move operations: every return/insert copies the owned buffers) — prefer the rule of zero (std::vector/unique_ptr members, then `= default` or nothing); otherwise declare all five.
- **S02 medium** `engine/math/hcFunction.h:48` Polynomial — constructor `Polynomial(uint order=0)` is callable with one argument and not `explicit`: `Polynomial x = order;` compiles silently.
- **S07 medium** `engine/math/hcFunction.h:55` Polynomial — two-phase initialisation (initNULL(), clear(), init()): objects exist in a not-yet-initialised state and every path must remember to call clear(). Initialise in the constructor's initializer list / default member initializers, free in the destructor (RAII), and drop the public init/clear pair or make it private.
- **S01 medium** `engine/math/hcFunction.h:65` LegendrePoly — rule of five incomplete: user-defined copy_assign/copy_ctor/dtor; missing move_assign/move_ctor — the class owns no resource: remove or `= default` the user-provided ones so copy and move are generated (rule of zero).
- **S02 medium** `engine/math/hcFunction.h:68` LegendrePoly — constructor `LegendrePoly(uint order = 0)` is callable with one argument and not `explicit`: `LegendrePoly x = order;` compiles silently.
- **S07 medium** `engine/math/hcFunction.h:74` LegendrePoly — two-phase initialisation (initNULL(), clear(), init()): objects exist in a not-yet-initialised state and every path must remember to call clear(). Initialise in the constructor's initializer list / default member initializers, free in the destructor (RAII), and drop the public init/clear pair or make it private.
- **S01 medium** `engine/math/hcFunction.h:82` AssocLegendrePoly — rule of five incomplete: user-defined copy_assign/copy_ctor/dtor; missing move_assign/move_ctor — the class owns no resource: remove or `= default` the user-provided ones so copy and move are generated (rule of zero).
- **S02 medium** `engine/math/hcFunction.h:90` AssocLegendrePoly — constructor `AssocLegendrePoly(uint l=0, uint m=0)` is callable with one argument and not `explicit`: `AssocLegendrePoly x = l;` compiles silently.
- **S07 medium** `engine/math/hcFunction.h:97` AssocLegendrePoly — two-phase initialisation (initNULL(), clear(), init()): objects exist in a not-yet-initialised state and every path must remember to call clear(). Initialise in the constructor's initializer list / default member initializers, free in the destructor (RAII), and drop the public init/clear pair or make it private.
- **S01 medium** `engine/math/hcFunction.h:108` AssocLegendrePoly_sun — rule of five incomplete: user-defined copy_assign/copy_ctor/dtor; missing move_assign/move_ctor — the class owns no resource: remove or `= default` the user-provided ones so copy and move are generated (rule of zero).
- **S02 medium** `engine/math/hcFunction.h:111` AssocLegendrePoly_sun — constructor `AssocLegendrePoly_sun(uint l=0, uint m=0)` is callable with one argument and not `explicit`: `AssocLegendrePoly_sun x = l;` compiles silently.
- **S08 low** `engine/math/hcFunction.h:45` Polynomial — 2 fundamental/pointer member(s) without default member initializer (factor, n): `T x{};` / `T* p = nullptr;` makes every constructor safe by construction.
- **S09 low** `engine/math/hcFunction.h:45` Polynomial — 2 public data member(s) (factor, n) next to 6 member functions that maintain them: invariants cannot hold. Make them private with accessors — or, if this is a plain value type, say so in the class doc and keep it a struct. *(verify)*
- **S04 low** `engine/math/hcFunction.h:49` Polynomial — copy constructor delegates to operator=: the assignment must then cope with an unconstructed object. Initialise members in the initializer list instead.
- **S05 low** `engine/math/hcFunction.h:51` Polynomial — 1 class(es) derive from Polynomial but nothing is virtual: fine for value-type inheritance as long as nothing is deleted through a base pointer — say so in the class doc, or make the destructor protected. *(verify)*
- **S04 low** `engine/math/hcFunction.h:53` Polynomial — copy assignment is hand-written over owning pointers: copy-and-swap (or value members) gives the strong exception guarantee for free.
- **S08 low** `engine/math/hcFunction.h:85` AssocLegendrePoly — 2 fundamental/pointer member(s) without default member initializer (l, m): `T x{};` / `T* p = nullptr;` makes every constructor safe by construction.
- **S09 low** `engine/math/hcFunction.h:85` AssocLegendrePoly — 4 public data member(s) (l, m, dmPl, dm_1Pl) next to 5 member functions that maintain them: invariants cannot hold. Make them private with accessors — or, if this is a plain value type, say so in the class doc and keep it a struct. *(verify)*
- **S04 low** `engine/math/hcFunction.h:112` AssocLegendrePoly_sun — copy constructor delegates to operator=: the assignment must then cope with an unconstructed object. Initialise members in the initializer list instead.
- **S06 low** `engine/math/hcFunction.h:116` AssocLegendrePoly_sun — 2 virtual function(s) in a derived class without `override` (operator(), getDeriv): verify which ones override a base member and mark them.

## Memory (4)
- **M01 high** `engine/math/hcFunction.h:45` Polynomial — owning raw pointer member(s): factor (double *). Replace with std::vector / std::array / std::unique_ptr so copy, move and destruction are generated correctly.
- **M05 medium** `engine/math/hcFunction.cpp:317` hcFunction.cpp — 7 C-style cast(s) (L317, L320, L537, L591 … (+3)): static_cast / narrowing made visible; a cast in numeric code often hides a type choice. *(verify)*
- **M02 medium** `engine/math/hcFunction.cpp:342` hcFunction.cpp — 2 `new` and 2 `delete` expression(s) (L342, L362, L334, L372): each is an ownership decision made by hand — std::vector / std::make_unique / std::array.
- **M04 low** `engine/math/hcFunction.cpp:329` hcFunction.cpp — 1 use(s) of NULL: `nullptr` (L329).

## Const-correctness (3)
- **C01 medium** `engine/math/hcFunction.h:59` Polynomial — 2 member function(s) look const-correct but are not declared const (verify each): operator() (L59, body reads only), dump (L62, body reads only).
- **C01 medium** `engine/math/hcFunction.h:103` AssocLegendrePoly — 1 member function(s) look const-correct but are not declared const (verify each): dump (L103, body reads only).
- **C03 low** `engine/math/hcFunction.h:74` LegendrePoly — 1 member function(s) use no instance state (initNULL (L74)): make them static or free functions (verify).

## Cleanup (5)
- **L13 medium** `engine/math/hcFunction.cpp:60` hcFunction.cpp — exit() inside library code: return an error / throw so callers (and tests) can react (2, L60, L318).
- **L03 low** `engine/math/hcFunction.cpp:4` hcFunction.cpp — 3 C / quoted standard header include(s) (L4, L5, L6): `<cstdio>`, `<cmath>` … in angle brackets.
- **L06 low** `engine/math/hcFunction.cpp:50` hcFunction.cpp — marker: TODO: make more accurate
- **L04 low** `engine/math/hcFunction.cpp:54` hcFunction.cpp — 11 write(s) to std streams outside dump/print functions (L54, L55, L57, L59, L105, L106 … (+5)): route errors through one logging function or return/throw them; library code should not decide where messages go.
- **L02 low** `engine/math/hcFunction.h:1` hcFunction.h — include guard `FUNCTIONS_H` does not contain the file name `hcFunction`: collisions are silent.

## Documentation (6)
- **D04 medium** `engine/math/hcFunction.h:1` hcFunction.h — no `\file` block although the header declares 11 free function(s) (max, min, max, min, distOnSphere): without it Doxygen documents none of the file's free functions.
- **D01 medium** `engine/math/hcFunction.h:45` Polynomial — 9/14 public members undocumented: factor (L45), n (L46), initNULL (L55), clear (L56), init (L57), operator() (L59), derivative (L60), scale (L61), dump (L62).
- **D01 medium** `engine/math/hcFunction.h:65` LegendrePoly — class LegendrePoly has no Doxygen block: say what it models, its invariants, ownership and thread-safety.
- **D01 medium** `engine/math/hcFunction.h:74` LegendrePoly — 3/7 public members undocumented: initNULL (L74), clear (L75), init (L76).
- **D01 medium** `engine/math/hcFunction.h:85` AssocLegendrePoly — 5/14 public members undocumented: l (L85), initNULL (L97), clear (L98), init (L99), dump (L103).
- **D01 low** `engine/math/hcFunction.h:116` AssocLegendrePoly_sun — 2/6 public members undocumented: operator() (L116), getDeriv (L118).

## Tests (1)
- **T01 high** `engine/math/hcFunction.h:1` Polynomial, LegendrePoly, AssocLegendrePoly, AssocLegendrePoly_sun — no test file references Polynomial, LegendrePoly, AssocLegendrePoly, AssocLegendrePoly_sun (project test framework: gtest; installed: gtest, gtest_main, boost).

Next: `tu.py check` (compiler warnings), `tu.py tidy` (misc-const-correctness for locals, modernize-*), `doxy_check.py` (the real Doxygen warnings), `usages.py` before any signature change.
