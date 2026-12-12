# Audit: engine/hcDObject2D.h + engine/hcDObject2D.cpp

Score **17** (high 1 · medium 4 · low 4 · info 0) · classes: hcDObject2D · public API documented 22% (2/9) · tests: none

Project conventions: build `make` (+CUDA) · C++20 · docs `qt` · guards `ifndef` · null `mixed` · indent `mixed` · float alias `hcFloat` · errors `mixed (27 throw, 609 error returns)`

## Structure (6)
- **S01 medium** `engine/hcDObject2D.h:11` hcDObject2D — rule of five incomplete: user-defined copy_assign/copy_ctor/dtor; missing move_assign/move_ctor — the class owns no resource: remove or `= default` the user-provided ones so copy and move are generated (rule of zero).
- **S02 medium** `engine/hcDObject2D.h:19` hcDObject2D — constructor `hcDObject2D(hcDFragment2D &fragment)` is callable with one argument and not `explicit`: `hcDObject2D x = fragment;` compiles silently.
- **S07 medium** `engine/hcDObject2D.h:25` hcDObject2D — two-phase initialisation (init(), init()): objects exist in a not-yet-initialised state and every path must remember to call clear(). Initialise in the constructor's initializer list / default member initializers, free in the destructor (RAII), and drop the public init/clear pair or make it private.
- **S09 low** `engine/hcDObject2D.h:15` hcDObject2D — 1 public data member(s) (modelTransformation) next to 3 member functions that maintain them: invariants cannot hold. Make them private with accessors — or, if this is a plain value type, say so in the class doc and keep it a struct. *(verify)*
- **S01 low** `engine/hcDObject2D.h:21` hcDObject2D — empty user-provided destructor: it suppresses implicit move operations — `= default` or remove it.
- **S06 low** `engine/hcDObject2D.h:28` hcDObject2D — 1 virtual function(s) in a derived class without `override` (dump): verify which ones override a base member and mark them.

## Documentation (2)
- **D01 medium** `engine/hcDObject2D.h:15` hcDObject2D — 7/9 public members undocumented: modelTransformation (L15), hcDObject2D (L19), ~hcDObject2D (L21), operator= (L23), init (L25), init (L26), dump (L28).
- **D04 low** `engine/hcDObject2D.h:1` hcDObject2D.h — no `\file` block: without it Doxygen documents none of the file's free functions.

## Tests (1)
- **T01 high** `engine/hcDObject2D.h:1` hcDObject2D — no test file references hcDObject2D (project test framework: gtest; installed: gtest, gtest_main, boost).

Next: `tu.py check` (compiler warnings), `tu.py tidy` (misc-const-correctness for locals, modernize-*), `doxy_check.py` (the real Doxygen warnings), `usages.py` before any signature change.
