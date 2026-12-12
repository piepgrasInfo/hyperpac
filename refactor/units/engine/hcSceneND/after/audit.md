# Audit: engine/hcSceneND.h

Score **16** (high 1 · medium 3 · low 5 · info 0) · classes: hcSceneND · public API documented 100% (18/18) · tests: tests/test_hcDObjectND.cpp:81, tests/test_hcSceneND.cpp:13

Project conventions: build `make` (+CUDA) · C++20 · docs `qt` · guards `ifndef` · null `mixed` · indent `mixed` · float alias `hcFloat` · errors `mixed (27 throw, 616 error returns)`

## Structure (4)
- **S01 medium** `engine/hcSceneND.h:32` hcSceneND — rule of five incomplete: user-defined dtor; missing move_assign/move_ctor (no move operations: every return/insert copies the owned buffers) — prefer the rule of zero (std::vector/unique_ptr members, then `= default` or nothing); otherwise declare all five.
- **S07 medium** `engine/hcSceneND.h:58` hcSceneND — two-phase initialisation (init(), clear()): objects exist in a not-yet-initialised state and every path must remember to call clear(). Initialise in the constructor's initializer list / default member initializers, free in the destructor (RAII), and drop the public init/clear pair or make it private.
- **S09 low** `engine/hcSceneND.h:36` hcSceneND — 7 public data member(s) (instanceTransformation, instanceOccupied, numInstances, firstFreeInstance, numFreeInstances, numLightsources …) next to 8 member functions that maintain them: invariants cannot hold. Make them private with accessors — or, if this is a plain value type, say so in the class doc and keep it a struct. *(verify)*
- **S06 low** `engine/hcSceneND.h:84` hcSceneND — 1 virtual function(s) in a derived class without `override` (dump): verify which ones override a base member and mark them.

## Memory (2)
- **M01 high** `engine/hcSceneND.h:36` hcSceneND — owning raw pointer member(s): instanceTransformation (MatrixNxN<dim+1, float> **), instanceOccupied (bool **), numInstances (uint *), firstFreeInstance (uint *), numFreeInstances (uint *), lightsources (hcDirectionalLS **). Replace with std::vector / std::array / std::unique_ptr so copy, move and destruction are generated correctly.
- **M02 medium** `engine/hcSceneND.h:170` hcSceneND.h — 11 `new` and 13 `delete` expression(s) (L170, L172, L173, L174, L175, L176 … (+18)): each is an ownership decision made by hand — std::vector / std::make_unique / std::array.

## Const-correctness (2)
- **C05 low** `engine/hcSceneND.h:71` hcSceneND — 1 function(s) whose result is the point of calling them lack `[[nodiscard]]` (isAppended) — e.g. a dropped `bool` from an I/O function is a silent failure.
- **C02 low** `engine/hcSceneND.h:82` hcSceneND — 1 class-type parameter(s) passed by value (draw(GLuint programID)): `const T&` unless the function stores/moves it (verify: enums are fine by value).

## Documentation (1)
- **D02 low** `engine/hcSceneND.h:101` hcSceneND — 6 non-public member(s) undocumented.

Next: `tu.py check` (compiler warnings), `tu.py tidy` (misc-const-correctness for locals, modernize-*), `doxy_check.py` (the real Doxygen warnings), `usages.py` before any signature change.
