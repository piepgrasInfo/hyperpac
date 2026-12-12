# Audit: engine/hcDObjectND.h + engine/hcDObjectND.cpp

Score **11** (high 0 · medium 4 · low 3 · info 0) · classes: hcDObjectND · public API documented 100% (22/22) · tests: tests/test_hcDObjectND.cpp:15

Project conventions: build `make` (+CUDA) · C++20 · docs `qt` · guards `ifndef` · null `mixed` · indent `mixed` · float alias `hcFloat` · errors `mixed (27 throw, 608 error returns)`

## Structure (4)
- **S01 medium** `engine/hcDObjectND.h:120` hcDObjectND — rule of five incomplete: user-defined copy_assign/copy_ctor; missing dtor/move_assign/move_ctor — the class owns no resource: remove or `= default` the user-provided ones so copy and move are generated (rule of zero).
- **S07 medium** `engine/hcDObjectND.h:157` hcDObjectND — two-phase initialisation (init(), init(), init(), clear()): objects exist in a not-yet-initialised state and every path must remember to call clear(). Initialise in the constructor's initializer list / default member initializers, free in the destructor (RAII), and drop the public init/clear pair or make it private.
- **S09 low** `engine/hcDObjectND.h:125` hcDObjectND — 5 public data member(s) (myIDInScene, containingScene, actual, visible, texContainer) next to 13 member functions that maintain them: invariants cannot hold. Make them private with accessors — or, if this is a plain value type, say so in the class doc and keep it a struct. *(verify)*
- **S06 low** `engine/hcDObjectND.h:170` hcDObjectND — 2 virtual function(s) in a derived class without `override` (update, dump): verify which ones override a base member and mark them.

## Memory (2)
- **M02 medium** `engine/hcDObjectND.h:92` hcDObjectND.h — 2 `new` and 0 `delete` expression(s) (L92, L93): each is an ownership decision made by hand — std::vector / std::make_unique / std::array.
- **M08 low** `engine/hcDObjectND.h:181` hcDObjectND — 2 raw pointer parameter(s) in the public API (appendFragment(typename hcDFragmentND<dim, vboDim>::Vertex *vbo_data), appendFragment(uint *ibo_data)): document ownership and nullability, or use references / std::span / std::vector&.

## Const-correctness (1)
- **C01 medium** `engine/hcDObjectND.h:181` hcDObjectND — 3 member function(s) look const-correct but are not declared const (verify each): appendFragment (L181, body reads only), appendFragment (L195, body reads only), removeFragment (L210, body reads only).

Next: `tu.py check` (compiler warnings), `tu.py tidy` (misc-const-correctness for locals, modernize-*), `doxy_check.py` (the real Doxygen warnings), `usages.py` before any signature change.
