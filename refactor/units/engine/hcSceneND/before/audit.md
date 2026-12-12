# Audit: engine/hcSceneND.h

Score **35** (high 1 · medium 7 · low 16 · info 0) · classes: hcSceneND · public API documented 76% (13/17) · tests: tests/test_hcDObjectND.cpp:81

Project conventions: build `make` (+CUDA) · C++20 · docs `qt` · guards `ifndef` · null `mixed` · indent `mixed` · float alias `hcFloat` · errors `mixed (27 throw, 615 error returns)`

## Structure (5)
- **S01 medium** `engine/hcSceneND.h:29` hcSceneND — rule of five incomplete: user-defined dtor; missing move_assign/move_ctor (no move operations: every return/insert copies the owned buffers) — prefer the rule of zero (std::vector/unique_ptr members, then `= default` or nothing); otherwise declare all five.
- **S07 medium** `engine/hcSceneND.h:58` hcSceneND — two-phase initialisation (init(), clear(), initNULL()): objects exist in a not-yet-initialised state and every path must remember to call clear(). Initialise in the constructor's initializer list / default member initializers, free in the destructor (RAII), and drop the public init/clear pair or make it private.
- **S08 low** `engine/hcSceneND.h:34` hcSceneND — 7 fundamental/pointer member(s) without default member initializer (instanceTransformation, instanceOccupied, numInstances, firstFreeInstance, numFreeInstances, numLightsources, lightsources): `T x{};` / `T* p = nullptr;` makes every constructor safe by construction.
- **S09 low** `engine/hcSceneND.h:34` hcSceneND — 7 public data member(s) (instanceTransformation, instanceOccupied, numInstances, firstFreeInstance, numFreeInstances, numLightsources …) next to 7 member functions that maintain them: invariants cannot hold. Make them private with accessors — or, if this is a plain value type, say so in the class doc and keep it a struct. *(verify)*
- **S06 low** `engine/hcSceneND.h:70` hcSceneND — 1 virtual function(s) in a derived class without `override` (dump): verify which ones override a base member and mark them.

## Memory (5)
- **M01 high** `engine/hcSceneND.h:34` hcSceneND — owning raw pointer member(s): instanceTransformation (MatrixNxN<dim+1, float> **), instanceOccupied (bool **), numInstances (uint *), firstFreeInstance (uint *), numFreeInstances (uint *), lightsources (hcDirectionalLS **). Replace with std::vector / std::array / std::unique_ptr so copy, move and destruction are generated correctly.
- **M03 medium** `engine/hcSceneND.h:118` hcSceneND.h — 9 call(s) to free (L118, L120, L121, L122 … (+5)): RAII owner instead.
- **M03 medium** `engine/hcSceneND.h:153` hcSceneND.h — 9 call(s) to malloc (L153, L155, L156, L157 … (+5)): std::vector / std::make_unique.
- **M02 medium** `engine/hcSceneND.h:165` hcSceneND.h — 3 `new` and 3 `delete` expression(s) (L165, L182, L197, L117, L194, L215): each is an ownership decision made by hand — std::vector / std::make_unique / std::array.
- **M04 low** `engine/hcSceneND.h:94` hcSceneND.h — 9 use(s) of NULL: `nullptr` (L94, L113, L127, L136 … (+5)).

## Const-correctness (3)
- **C04 medium** `engine/hcSceneND.h:227` hcSceneND.h — `#define numberOfNewlyCreatedInstances 10`: an untyped macro — `inline constexpr <type> numberOfNewlyCreatedInstances = 10;` (in a namespace, typed, scoped, debuggable).
- **C05 low** `engine/hcSceneND.h:64` hcSceneND — 1 function(s) whose result is the point of calling them lack `[[nodiscard]]` (isAppended) — e.g. a dropped `bool` from an I/O function is a silent failure.
- **C02 low** `engine/hcSceneND.h:67` hcSceneND — 1 class-type parameter(s) passed by value (draw(GLuint programID)): `const T&` unless the function stores/moves it (verify: enums are fine by value).

## Cleanup (8)
- **L03 low** `engine/hcSceneND.h:11` hcSceneND.h — 2 C / quoted standard header include(s) (L11, L12): `<cstdio>`, `<cmath>` … in angle brackets.
- **L06 low** `engine/hcSceneND.h:14` hcSceneND.h — marker: TODO  !!!!:   take care of the instances, this implementation is just working
- **L06 low** `engine/hcSceneND.h:33` hcSceneND.h — marker: TODO: do something with that! --------------
- **L06 low** `engine/hcSceneND.h:39` hcSceneND.h — marker: TODO ----------------------------------------
- **L06 low** `engine/hcSceneND.h:73` hcSceneND.h — marker: TODO: get rid of those two guys --------------------------------
- **L06 low** `engine/hcSceneND.h:155` hcSceneND.h — marker: TODO
- **L06 low** `engine/hcSceneND.h:198` hcSceneND.h — marker: TODO
- **L04 low** `engine/hcSceneND.h:251` hcSceneND.h — 1 write(s) to std streams outside dump/print functions (L251): route errors through one logging function or return/throw them; library code should not decide where messages go.

## Documentation (3)
- **D01 medium** `engine/hcSceneND.h:37` hcSceneND — 4/17 public members undocumented: firstFreeInstance (L37), numFreeInstances (L38), numLightsources (L41), lightsources (L42).
- **D04 low** `engine/hcSceneND.h:1` hcSceneND.h — no `\file` block: without it Doxygen documents none of the file's free functions.
- **D02 low** `engine/hcSceneND.h:83` hcSceneND — 3 non-public member(s) undocumented.

Next: `tu.py check` (compiler warnings), `tu.py tidy` (misc-const-correctness for locals, modernize-*), `doxy_check.py` (the real Doxygen warnings), `usages.py` before any signature change.
