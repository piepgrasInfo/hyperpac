# Audit: engine/hcDFragment3D.h + engine/hcDFragment3D.cpp

Score **15** (high 0 · medium 3 · low 9 · info 0) · classes: hcDFragment3D, hcDCubeSimple3D, hcDSphere3D, hcDCube3D, hcDCylinder3D, hcDVector3D, hcDLineSeg3D, hcDLineStrip3D, hcDPointCloud3D, hcDOrthotope3D, hcDPlane3D, hcDProjected4DObject, CubeVertex · public API documented 100% (45/45) · tests: tests/test_hcDFragment3D.cpp:14, tests/test_hcDFragment5D.cpp:13

Project conventions: build `make` (+CUDA) · C++20 · docs `qt` · guards `ifndef` · null `mixed` · indent `mixed` · float alias `hcFloat` · errors `mixed (27 throw, 609 error returns)`

## Structure (9)
- **S07 medium** `engine/hcDFragment3D.h:251` hcDLineStrip3D — two-phase initialisation (init()): objects exist in a not-yet-initialised state and every path must remember to call clear(). Initialise in the constructor's initializer list / default member initializers, free in the destructor (RAII), and drop the public init/clear pair or make it private.
- **S07 medium** `engine/hcDFragment3D.h:276` hcDPointCloud3D — two-phase initialisation (init()): objects exist in a not-yet-initialised state and every path must remember to call clear(). Initialise in the constructor's initializer list / default member initializers, free in the destructor (RAII), and drop the public init/clear pair or make it private.
- **S06 low** `engine/hcDFragment3D.h:43` hcDFragment3D — 1 virtual function(s) in a derived class without `override` (dump): verify which ones override a base member and mark them.
- **S09 low** `engine/hcDFragment3D.h:56` hcDCubeSimple3D — 1 public data member(s) (sideLength) next to 2 member functions that maintain them: invariants cannot hold. Make them private with accessors — or, if this is a plain value type, say so in the class doc and keep it a struct. *(verify)*
- **S09 low** `engine/hcDFragment3D.h:89` hcDSphere3D — 1 public data member(s) (los) next to 2 member functions that maintain them: invariants cannot hold. Make them private with accessors — or, if this is a plain value type, say so in the class doc and keep it a struct. *(verify)*
- **S09 low** `engine/hcDFragment3D.h:120` hcDCube3D — 1 public data member(s) (sideLength) next to 1 member functions that maintain them: invariants cannot hold. Make them private with accessors — or, if this is a plain value type, say so in the class doc and keep it a struct. *(verify)*
- **S09 low** `engine/hcDFragment3D.h:144` hcDCylinder3D — 1 public data member(s) (los) next to 2 member functions that maintain them: invariants cannot hold. Make them private with accessors — or, if this is a plain value type, say so in the class doc and keep it a struct. *(verify)*
- **S09 low** `engine/hcDFragment3D.h:290` hcDOrthotope3D — 3 public data member(s) (width, height, depth) next to 2 member functions that maintain them: invariants cannot hold. Make them private with accessors — or, if this is a plain value type, say so in the class doc and keep it a struct. *(verify)*
- **S09 low** `engine/hcDFragment3D.h:349` hcDProjected4DObject — 2 public data member(s) (original, camera) next to 3 member functions that maintain them: invariants cannot hold. Make them private with accessors — or, if this is a plain value type, say so in the class doc and keep it a struct. *(verify)*

## Memory (3)
- **M02 medium** `engine/hcDFragment3D.cpp:85` hcDFragment3D.cpp — 18 `new` and 0 `delete` expression(s) (L85, L86, L140, L141, L253, L254 … (+12)): each is an ownership decision made by hand — std::vector / std::make_unique / std::array.
- **M08 low** `engine/hcDFragment3D.h:251` hcDLineStrip3D — 1 raw pointer parameter(s) in the public API (init(const Vec3D *posData)): document ownership and nullability, or use references / std::span / std::vector&.
- **M08 low** `engine/hcDFragment3D.h:276` hcDPointCloud3D — 1 raw pointer parameter(s) in the public API (init(const Vec3D *posData)): document ownership and nullability, or use references / std::span / std::vector&.

Next: `tu.py check` (compiler warnings), `tu.py tidy` (misc-const-correctness for locals, modernize-*), `doxy_check.py` (the real Doxygen warnings), `usages.py` before any signature change.
