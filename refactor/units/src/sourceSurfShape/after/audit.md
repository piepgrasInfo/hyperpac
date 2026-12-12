# Audit: src/sourceSurfShape.h + src/sourceSurfShape.cpp

Score **7** (high 0 · medium 0 · low 7 · info 1) · classes: PFSS_surfaceShape, PFSS_ellipsoidShape, PFSS_sphericalShape · public API documented 100% (21/21) · tests: tests/test_sourceSurfShape.cpp:9

Project conventions: build `make` (+CUDA) · C++20 · docs `qt` · guards `ifndef` · null `mixed` · indent `mixed` · float alias `hcFloat` · errors `mixed (29 throw, 665 error returns)`

## Structure (4)
- **S09 low** `src/sourceSurfShape.h:34` PFSS_surfaceShape — 3 public data member(s) (shapeID, surfaceShapeLookup, grid) next to 5 member functions that maintain them: invariants cannot hold. Make them private with accessors — or, if this is a plain value type, say so in the class doc and keep it a struct. *(verify)*
- **S06 low** `src/sourceSurfShape.h:42` PFSS_surfaceShape — 2 virtual function(s) in a derived class without `override` (isInside, dump): verify which ones override a base member and mark them.
- **S09 low** `src/sourceSurfShape.h:88` PFSS_ellipsoidShape — 3 public data member(s) (a2, b2, c2) next to 2 member functions that maintain them: invariants cannot hold. Make them private with accessors — or, if this is a plain value type, say so in the class doc and keep it a struct. *(verify)*
- **S09 low** `src/sourceSurfShape.h:115` PFSS_sphericalShape — 1 public data member(s) (radius) next to 2 member functions that maintain them: invariants cannot hold. Make them private with accessors — or, if this is a plain value type, say so in the class doc and keep it a struct. *(verify)*

## Memory (1)
- **M08 low** `src/sourceSurfShape.h:62` PFSS_surfaceShape — 1 raw pointer parameter(s) in the public API (create3Dmodel(const uint *lu)): document ownership and nullability, or use references / std::span / std::vector&.

## Cleanup (3)
- **L09 low** `src/sourceSurfShape.cpp:377` PFSS_surfaceShape::create3Dmodel — 109-line function.
- **L06 low** `src/sourceSurfShape.cpp:492` sourceSurfShape.cpp — marker: TODO!" was all they printed
- **L01 info** `src/sourceSurfShape.cpp:10` sourceSurfShape.cpp — `using namespace std` at file scope in a source file (acceptable; keep it out of headers).

Next: `tu.py check` (compiler warnings), `tu.py tidy` (misc-const-correctness for locals, modernize-*), `doxy_check.py` (the real Doxygen warnings), `usages.py` before any signature change.
