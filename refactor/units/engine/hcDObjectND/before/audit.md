# Audit: engine/hcDObjectND.h + engine/hcDObjectND.cpp

Score **32** (high 1 · medium 7 · low 13 · info 0) · classes: hcDObjectND · public API documented 69% (16/23) · tests: none

Project conventions: build `make` (+CUDA) · C++20 · docs `qt` · guards `ifndef` · null `mixed` · indent `mixed` · float alias `hcFloat` · errors `mixed (26 throw, 607 error returns)`

## Structure (6)
- **S01 medium** `engine/hcDObjectND.h:120` hcDObjectND — rule of five incomplete: user-defined copy_assign/copy_ctor/dtor; missing move_assign/move_ctor — the class owns no resource: remove or `= default` the user-provided ones so copy and move are generated (rule of zero).
- **S02 medium** `engine/hcDObjectND.h:136` hcDObjectND — constructor `hcDObjectND(hcDFragmentND<dim, vboDim> &fragment)` is callable with one argument and not `explicit`: `hcDObjectND x = fragment;` compiles silently.
- **S07 medium** `engine/hcDObjectND.h:141` hcDObjectND — two-phase initialisation (init(), init(), init(), initNULL(), clear()): objects exist in a not-yet-initialised state and every path must remember to call clear(). Initialise in the constructor's initializer list / default member initializers, free in the destructor (RAII), and drop the public init/clear pair or make it private.
- **S08 low** `engine/hcDObjectND.h:125` hcDObjectND — 4 fundamental/pointer member(s) without default member initializer (myIDInScene, containingScene, actual, visible): `T x{};` / `T* p = nullptr;` makes every constructor safe by construction.
- **S09 low** `engine/hcDObjectND.h:125` hcDObjectND — 6 public data member(s) (myIDInScene, containingScene, actual, visible, texContainer, TFmodel) next to 12 member functions that maintain them: invariants cannot hold. Make them private with accessors — or, if this is a plain value type, say so in the class doc and keep it a struct. *(verify)*
- **S06 low** `engine/hcDObjectND.h:145` hcDObjectND — 2 virtual function(s) in a derived class without `override` (update, dump): verify which ones override a base member and mark them.

## Memory (4)
- **M02 medium** `engine/hcDObjectND.h:46` hcDObjectND.h — 6 `new` and 1 `delete` expression(s) (L46, L47, L91, L271, L287, L328 … (+1)): each is an ownership decision made by hand — std::vector / std::make_unique / std::array.
- **M05 low** `engine/hcDObjectND.h:91` hcDObjectND.h — 3 C-style cast(s) (L91, L103, L106): static_cast / narrowing made visible; a cast in numeric code often hides a type choice. *(verify)*
- **M08 low** `engine/hcDObjectND.h:147` hcDObjectND — 2 raw pointer parameter(s) in the public API (appendFragment(typename hcDFragmentND<dim, vboDim>::Vertex *vbo_data), appendFragment(uint *ibo_data)): document ownership and nullability, or use references / std::span / std::vector&.
- **M04 low** `engine/hcDObjectND.h:188` hcDObjectND.h — 2 use(s) of NULL: `nullptr` (L188, L226).

## Const-correctness (2)
- **C01 medium** `engine/hcDObjectND.h:147` hcDObjectND — 4 member function(s) look const-correct but are not declared const (verify each): appendFragment (L147, body reads only), appendFragment (L153, body reads only), appendFragmentWithoutTexture (L156, body reads only), removeFragment (L159, body reads only).
- **C05 low** `engine/hcDObjectND.h:165` hcDObjectND — 1 function(s) whose result is the point of calling them lack `[[nodiscard]]` (isVisible) — e.g. a dropped `bool` from an I/O function is a silent failure.

## Cleanup (5)
- **L03 low** `engine/hcDObjectND.cpp:4` hcDObjectND.cpp — 1 C / quoted standard header include(s) (L4): `<cstdio>`, `<cmath>` … in angle brackets.
- **L08 low** `engine/hcDObjectND.h:13` hcDObjectND.h — 1 typedef(s): `using X = ...;` (L13).
- **L06 low** `engine/hcDObjectND.h:247` hcDObjectND.h — marker: TODO: initNULL
- **L04 low** `engine/hcDObjectND.h:281` hcDObjectND.h — 3 write(s) to std streams outside dump/print functions (L281, L294, L324): route errors through one logging function or return/throw them; library code should not decide where messages go.
- **L06 low** `engine/hcDObjectND.h:285` hcDObjectND.h — marker: TODO: this is not very sophisticated...

## Documentation (3)
- **D04 medium** `engine/hcDObjectND.h:1` hcDObjectND.h — no `\file` block although the header declares 1 free function(s) (numberOf1sEven): without it Doxygen documents none of the file's free functions.
- **D01 medium** `engine/hcDObjectND.h:137` hcDObjectND — 7/23 public members undocumented: ~hcDObjectND (L137), operator= (L139), init (L141), init (L142), init (L143), update (L145), dump (L168).
- **D02 low** `engine/hcDObjectND.h:172` hcDObjectND — 2 non-public member(s) undocumented.

## Tests (1)
- **T01 high** `engine/hcDObjectND.h:1` hcDObjectND — no test file references hcDObjectND (project test framework: gtest; installed: gtest, gtest_main, boost).

Next: `tu.py check` (compiler warnings), `tu.py tidy` (misc-const-correctness for locals, modernize-*), `doxy_check.py` (the real Doxygen warnings), `usages.py` before any signature change.
