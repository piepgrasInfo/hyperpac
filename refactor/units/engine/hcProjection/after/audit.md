# Audit: engine/hcProjection.h + engine/hcProjection.cpp

Score **13** (high 0 · medium 1 · low 11 · info 0) · classes: hcProjection, hcProjectionStereo, hcOrthographicProjection3D, hcPerspectiveProjection3D, hcPerspectiveProjection4D · public API documented 100% (42/42) · tests: tests/test_hcProjection.cpp:14

Project conventions: build `make` (+CUDA) · C++20 · docs `qt` · guards `ifndef` · null `NULL` · indent `mixed` · float alias `hcFloat` · errors `mixed (22 throw, 595 error returns)`

## Structure (6)
- **S07 medium** `engine/hcProjection.h:105` hcProjectionStereo — two-phase initialisation (init()): objects exist in a not-yet-initialised state and every path must remember to call clear(). Initialise in the constructor's initializer list / default member initializers, free in the destructor (RAII), and drop the public init/clear pair or make it private.
- **S09 low** `engine/hcProjection.h:49` hcProjection — 1 public data member(s) (planes) next to 1 member functions that maintain them: invariants cannot hold. Make them private with accessors — or, if this is a plain value type, say so in the class doc and keep it a struct. *(verify)*
- **S09 low** `engine/hcProjection.h:85` hcProjectionStereo — 3 public data member(s) (tangentPoint, sphereCenter, sphereRadius) next to 2 member functions that maintain them: invariants cannot hold. Make them private with accessors — or, if this is a plain value type, say so in the class doc and keep it a struct. *(verify)*
- **S09 low** `engine/hcProjection.h:133` hcOrthographicProjection3D — 6 public data member(s) (left, right, bottom, top, near, far) next to 1 member functions that maintain them: invariants cannot hold. Make them private with accessors — or, if this is a plain value type, say so in the class doc and keep it a struct. *(verify)*
- **S09 low** `engine/hcProjection.h:178` hcPerspectiveProjection3D — 7 public data member(s) (near, far, left, right, top, bottom …) next to 3 member functions that maintain them: invariants cannot hold. Make them private with accessors — or, if this is a plain value type, say so in the class doc and keep it a struct. *(verify)*
- **S09 low** `engine/hcProjection.h:234` hcPerspectiveProjection4D — 9 public data member(s) (near, far, left, right, top, bottom …) next to 3 member functions that maintain them: invariants cannot hold. Make them private with accessors — or, if this is a plain value type, say so in the class doc and keep it a struct. *(verify)*

## Cleanup (6)
- **L10 low** `engine/hcProjection.cpp:162` hcOrthographicProjection3D::hcOrthographicProjection3D — 6 parameters: group them in a struct (options object).
- **L10 low** `engine/hcProjection.cpp:223` hcPerspectiveProjection3D::hcPerspectiveProjection3D — 6 parameters: group them in a struct (options object).
- **L10 low** `engine/hcProjection.cpp:314` hcPerspectiveProjection4D::hcPerspectiveProjection4D — 9 parameters: group them in a struct (options object).
- **L10 low** `engine/hcProjection.h:150` hcOrthographicProjection3D::hcOrthographicProjection3D — 6 parameters: group them in a struct (options object).
- **L10 low** `engine/hcProjection.h:199` hcPerspectiveProjection3D::hcPerspectiveProjection3D — 6 parameters: group them in a struct (options object).
- **L10 low** `engine/hcProjection.h:262` hcPerspectiveProjection4D::hcPerspectiveProjection4D — 9 parameters: group them in a struct (options object).

Next: `tu.py check` (compiler warnings), `tu.py tidy` (misc-const-correctness for locals, modernize-*), `doxy_check.py` (the real Doxygen warnings), `usages.py` before any signature change.
