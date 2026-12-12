# Audit: src/DMagline.h + src/DMagline.cpp

Score **7** (high 0 · medium 2 · low 3 · info 0) · classes: Magline3D · public API documented 100% (9/9) · tests: tests/test_DMagline.cpp:9, tests/test_delaunayTriangulationSpherical.cpp:11, tests/test_delaunayTriangulationUtils.cpp:8, tests/support/globals.cpp:20

Project conventions: build `make` (+CUDA) · C++20 · docs `qt` · guards `ifndef` · null `nullptr` · indent `mixed` · float alias `hcFloat` · errors `mixed (30 throw, 709 error returns)`

## Structure (3)
- **S01 medium** `src/DMagline.h:26` Magline3D — rule of five incomplete: user-defined copy_assign/copy_ctor; missing dtor/move_assign/move_ctor — the class owns no resource: remove or `= default` the user-provided ones so copy and move are generated (rule of zero).
- **S07 medium** `src/DMagline.h:61` Magline3D — two-phase initialisation (init()): objects exist in a not-yet-initialised state and every path must remember to call clear(). Initialise in the constructor's initializer list / default member initializers, free in the destructor (RAII), and drop the public init/clear pair or make it private.
- **S10 low** `src/DMagline.h:29` Magline3D — mutable static data (textureContainer): global state that tests cannot isolate and that needs explicit init/clear calls. Prefer an instance passed in, a function-local static, or `static constexpr` for constants.

## Memory (1)
- **M08 low** `src/DMagline.h:61` Magline3D — 2 raw pointer parameter(s) in the public API (init(const Vec3D *magdataIn), init(const Vec3D *posdataIn)): document ownership and nullability, or use references / std::span / std::vector&.

## Cleanup (1)
- **L05 low** `src/DMagline.cpp:93` DMagline.cpp — commented-out code L93–L94: delete it (git remembers).

Next: `tu.py check` (compiler warnings), `tu.py tidy` (misc-const-correctness for locals, modernize-*), `doxy_check.py` (the real Doxygen warnings), `usages.py` before any signature change.
