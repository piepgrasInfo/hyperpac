# Audit: engine/hcDObject3D.h + engine/hcDObject3D.cpp

Score **31** (high 1 · medium 7 · low 12 · info 0) · classes: hcDObject3D, hcDCompoundFragment3D, hcDCompoundObject3D · public API documented 100% (55/55) · tests: tests/test_flares.cpp:14, tests/test_hcDObject3D.cpp:17

Project conventions: build `make` (+CUDA) · C++20 · docs `qt` · guards `ifndef` · null `mixed` · indent `mixed` · float alias `hcFloat` · errors `mixed (27 throw, 615 error returns)`

## Structure (12)
- **S01 medium** `engine/hcDObject3D.h:45` hcDObject3D — rule of five incomplete: user-defined copy_assign/copy_ctor; missing dtor/move_assign/move_ctor — the class owns no resource: remove or `= default` the user-provided ones so copy and move are generated (rule of zero).
- **S01 medium** `engine/hcDObject3D.h:160` hcDCompoundFragment3D — rule of five incomplete: user-defined copy_assign/copy_ctor/dtor; missing move_assign/move_ctor (no move operations: every return/insert copies the owned buffers) — prefer the rule of zero (std::vector/unique_ptr members, then `= default` or nothing); otherwise declare all five.
- **S07 medium** `engine/hcDObject3D.h:191` hcDCompoundFragment3D — two-phase initialisation (clear(), init()): objects exist in a not-yet-initialised state and every path must remember to call clear(). Initialise in the constructor's initializer list / default member initializers, free in the destructor (RAII), and drop the public init/clear pair or make it private.
- **S01 medium** `engine/hcDObject3D.h:237` hcDCompoundObject3D — rule of five incomplete: user-defined copy_assign/copy_ctor/dtor; missing move_assign/move_ctor — the class owns no resource: remove or `= default` the user-provided ones so copy and move are generated (rule of zero).
- **S07 medium** `engine/hcDObject3D.h:304` hcDCompoundObject3D — two-phase initialisation (clear(), init()): objects exist in a not-yet-initialised state and every path must remember to call clear(). Initialise in the constructor's initializer list / default member initializers, free in the destructor (RAII), and drop the public init/clear pair or make it private.
- **S09 low** `engine/hcDObject3D.h:48` hcDObject3D — 8 public data member(s) (physObj, globalInverseTransformation, rootNode, skeleton, numBones, boneStorage …) next to 7 member functions that maintain them: invariants cannot hold. Make them private with accessors — or, if this is a plain value type, say so in the class doc and keep it a struct. *(verify)*
- **S09 low** `engine/hcDObject3D.h:163` hcDCompoundFragment3D — 7 public data member(s) (object, compound, numFragments, mapping, TFfrag_bu, isAppended …) next to 9 member functions that maintain them: invariants cannot hold. Make them private with accessors — or, if this is a plain value type, say so in the class doc and keep it a struct. *(verify)*
- **S04 low** `engine/hcDObject3D.h:175` hcDCompoundFragment3D — copy constructor delegates to operator=: the assignment must then cope with an unconstructed object. Initialise members in the initializer list instead.
- **S05 low** `engine/hcDObject3D.h:183` hcDCompoundFragment3D — virtual destructor but no other virtual member and nothing derives from hcDCompoundFragment3D in the project: the class is not polymorphic; drop `virtual` (keeps the type trivially destructible-friendly) or document the intended inheritance. *(verify)*
- **S04 low** `engine/hcDObject3D.h:189` hcDCompoundFragment3D — copy assignment is hand-written over owning pointers: copy-and-swap (or value members) gives the strong exception guarantee for free.
- **S09 low** `engine/hcDObject3D.h:240` hcDCompoundObject3D — 1 public data member(s) (compoundFragments) next to 11 member functions that maintain them: invariants cannot hold. Make them private with accessors — or, if this is a plain value type, say so in the class doc and keep it a struct. *(verify)*
- **S04 low** `engine/hcDObject3D.h:247` hcDCompoundObject3D — copy constructor delegates to operator=: the assignment must then cope with an unconstructed object. Initialise members in the initializer list instead.

## Memory (3)
- **M01 high** `engine/hcDObject3D.h:163` hcDCompoundFragment3D — owning raw pointer member(s): object (hcDObject3D *). Replace with std::vector / std::array / std::unique_ptr so copy, move and destruction are generated correctly.
- **M02 medium** `engine/hcDObject3D.cpp:104` hcDObject3D.cpp — 3 `new` and 5 `delete` expression(s) (L104, L105, L357, L145, L146, L375 … (+2)): each is an ownership decision made by hand — std::vector / std::make_unique / std::array.
- **M08 low** `engine/hcDObject3D.h:89` hcDObject3D — 1 raw pointer parameter(s) in the public API (initFromScene(const aiScene *scene)): document ownership and nullability, or use references / std::span / std::vector&.

## Const-correctness (4)
- **C01 medium** `engine/hcDObject3D.h:199` hcDCompoundFragment3D — 2 member function(s) look const-correct but are not declared const (verify each): restoreTFfrag (L199, body reads only), bakeTF (L201, body reads only).
- **C05 low** `engine/hcDObject3D.h:82` hcDObject3D — 4 function(s) whose result is the point of calling them lack `[[nodiscard]]` (loadMesh, initFromScene, lastOccSlot, isOccupied) — e.g. a dropped `bool` from an I/O function is a silent failure.
- **C05 low** `engine/hcDObject3D.h:211` hcDCompoundFragment3D — 3 function(s) whose result is the point of calling them lack `[[nodiscard]]` (isVisible, appendToCompound, removeFromCompound) — e.g. a dropped `bool` from an I/O function is a silent failure.
- **C05 low** `engine/hcDObject3D.h:270` hcDCompoundObject3D — 5 function(s) whose result is the point of calling them lack `[[nodiscard]]` (removeCompoundFrag, extractCompoundFrag, appendCompoundFragAtPos, appendCompoundFragAtPos, removeCompoundFragFromPos) — e.g. a dropped `bool` from an I/O function is a silent failure.

## Cleanup (1)
- **L04 low** `engine/hcDObject3D.cpp:240` hcDObject3D.cpp — 9 write(s) to std streams outside dump/print functions (L240, L250, L258, L272, L282, L289 … (+3)): route errors through one logging function or return/throw them; library code should not decide where messages go.

Next: `tu.py check` (compiler warnings), `tu.py tidy` (misc-const-correctness for locals, modernize-*), `doxy_check.py` (the real Doxygen warnings), `usages.py` before any signature change.
