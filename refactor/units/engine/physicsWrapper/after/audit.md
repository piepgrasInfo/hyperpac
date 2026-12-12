# Audit: engine/physicsWrapper.h + engine/physicsWrapper.cpp

Score **10** (high 0 · medium 4 · low 2 · info 0) · classes: ThreeUints, PhysicalObject, PhysicalWorld, Body · public API documented 88% (24/27) · tests: tests/test_physicsWrapper.cpp:15

Project conventions: build `make` (+CUDA) · C++20 · docs `qt` · guards `ifndef` · null `mixed` · indent `mixed` · float alias `hcFloat` · errors `mixed (24 throw, 616 error returns)`

## Structure (3)
- **S07 medium** `engine/physicsWrapper.h:88` PhysicalObject — two-phase initialisation (init(), clear()): objects exist in a not-yet-initialised state and every path must remember to call clear(). Initialise in the constructor's initializer list / default member initializers, free in the destructor (RAII), and drop the public init/clear pair or make it private.
- **S07 medium** `engine/physicsWrapper.h:128` PhysicalWorld — two-phase initialisation (init(), clear()): objects exist in a not-yet-initialised state and every path must remember to call clear(). Initialise in the constructor's initializer list / default member initializers, free in the destructor (RAII), and drop the public init/clear pair or make it private.
- **S09 low** `engine/physicsWrapper.h:53` PhysicalObject — 6 public data member(s) (collisionShapes, mass, restitution, friction, linDamping, angDamping) next to 4 member functions that maintain them: invariants cannot hold. Make them private with accessors — or, if this is a plain value type, say so in the class doc and keep it a struct. *(verify)*

## Documentation (3)
- **D01 medium** `engine/physicsWrapper.h:175` Body — class Body has no Doxygen block: say what it models, its invariants, ownership and thread-safety.
- **D01 medium** `engine/physicsWrapper.h:176` Body — 3/3 public members undocumented: motionState (L176), rigidBody (L177), indices (L178).
- **D02 low** `engine/physicsWrapper.h:181` PhysicalWorld — 6 non-public member(s) undocumented.

Next: `tu.py check` (compiler warnings), `tu.py tidy` (misc-const-correctness for locals, modernize-*), `doxy_check.py` (the real Doxygen warnings), `usages.py` before any signature change.
