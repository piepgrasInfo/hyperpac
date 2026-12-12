# Audit: engine/hcScene3D.h + engine/hcScene3D.cpp

Score **11** (high 0 · medium 3 · low 5 · info 0) · classes: hcScene3D · public API documented 100% (17/17) · tests: tests/test_hcScene3D.cpp:14

Project conventions: build `make` (+CUDA) · C++20 · docs `qt` · guards `ifndef` · null `mixed` · indent `mixed` · float alias `hcFloat` · errors `mixed (27 throw, 618 error returns)`

## Structure (3)
- **S01 medium** `engine/hcScene3D.h:31` hcScene3D — rule of five incomplete: user-defined dtor; missing move_assign/move_ctor — the class owns no resource: remove or `= default` the user-provided ones so copy and move are generated (rule of zero).
- **S07 medium** `engine/hcScene3D.h:52` hcScene3D — two-phase initialisation (init(), clear()): objects exist in a not-yet-initialised state and every path must remember to call clear(). Initialise in the constructor's initializer list / default member initializers, free in the destructor (RAII), and drop the public init/clear pair or make it private.
- **S09 low** `engine/hcScene3D.h:34` hcScene3D — 1 public data member(s) (camera) next to 13 member functions that maintain them: invariants cannot hold. Make them private with accessors — or, if this is a plain value type, say so in the class doc and keep it a struct. *(verify)*

## Const-correctness (3)
- **C01 medium** `engine/hcScene3D.h:76` hcScene3D — 1 member function(s) look const-correct but are not declared const (verify each): stepPhysicalWorld (L76, body reads only).
- **C05 low** `engine/hcScene3D.h:84` hcScene3D — 3 function(s) whose result is the point of calling them lack `[[nodiscard]]` (isAppended, isOccupied, lastOccSlot) — e.g. a dropped `bool` from an I/O function is a silent failure.
- **C02 low** `engine/hcScene3D.h:117` hcScene3D — 1 class-type parameter(s) passed by value (draw(GLuint programID)): `const T&` unless the function stores/moves it (verify: enums are fine by value).

## Cleanup (1)
- **L09 low** `engine/hcScene3D.cpp:264` hcScene3D::draw — 122-line function.

## Documentation (1)
- **D02 low** `engine/hcScene3D.h:123` hcScene3D — 10 non-public member(s) undocumented.

Next: `tu.py check` (compiler warnings), `tu.py tidy` (misc-const-correctness for locals, modernize-*), `doxy_check.py` (the real Doxygen warnings), `usages.py` before any signature change.
