# Audit: src/DMagline.h + src/DMagline.cpp

Score **14** (high 0 · medium 4 · low 6 · info 0) · classes: Magline3D · public API documented 81% (9/11) · tests: tests/test_delaunayTriangulationSpherical.cpp:11, tests/test_delaunayTriangulationUtils.cpp:8, tests/support/globals.cpp:20

Project conventions: build `make` (+CUDA) · C++20 · docs `qt` · guards `ifndef` · null `nullptr` · indent `mixed` · float alias `hcFloat` · errors `mixed (30 throw, 709 error returns)`

## Structure (5)
- **S01 medium** `src/DMagline.h:24` Magline3D — rule of five incomplete: user-defined copy_assign/copy_ctor/dtor; missing move_assign/move_ctor — the class owns no resource: remove or `= default` the user-provided ones so copy and move are generated (rule of zero).
- **S02 medium** `src/DMagline.h:31` Magline3D — constructor `Magline3D(const Magline &other)` is callable with one argument and not `explicit`: `Magline3D x = other;` compiles silently.
- **S07 medium** `src/DMagline.h:38` Magline3D — two-phase initialisation (init()): objects exist in a not-yet-initialised state and every path must remember to call clear(). Initialise in the constructor's initializer list / default member initializers, free in the destructor (RAII), and drop the public init/clear pair or make it private.
- **S10 low** `src/DMagline.h:27` Magline3D — mutable static data (textureContainer): global state that tests cannot isolate and that needs explicit init/clear calls. Prefer an instance passed in, a function-local static, or `static constexpr` for constants.
- **S01 low** `src/DMagline.h:34` Magline3D — empty user-provided destructor: it suppresses implicit move operations — `= default` or remove it.

## Memory (2)
- **M02 medium** `src/DMagline.cpp:65` DMagline.cpp — 1 `new` and 1 `delete` expression(s) (L65, L92): each is an ownership decision made by hand — std::vector / std::make_unique / std::array.
- **M08 low** `src/DMagline.h:38` Magline3D — 2 raw pointer parameter(s) in the public API (init(Vec3D *magdata), init(Vec3D *posdata)): document ownership and nullability, or use references / std::span / std::vector&.

## Cleanup (1)
- **L06 low** `src/DMagline.cpp:102` DMagline.cpp — marker: TODO: valid

## Documentation (2)
- **D04 low** `src/DMagline.h:1` DMagline.h — no `\file` block: without it Doxygen documents none of the file's free functions.
- **D01 low** `src/DMagline.h:27` Magline3D — 2/11 public members undocumented: textureContainer (L27), createMaglineThroughPos (L44).

Next: `tu.py check` (compiler warnings), `tu.py tidy` (misc-const-correctness for locals, modernize-*), `doxy_check.py` (the real Doxygen warnings), `usages.py` before any signature change.
