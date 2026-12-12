# Audit: engine/hcScene2D.h + engine/hcScene2D.cpp

Score **5** (high 0 · medium 0 · low 5 · info 0) · classes: hcScene2D · public API documented 100% (9/9) · tests: tests/test_hcScene2D.cpp:14

Project conventions: build `make` (+CUDA) · C++20 · docs `qt` · guards `ifndef` · null `mixed` · indent `mixed` · float alias `hcFloat` · errors `mixed (27 throw, 618 error returns)`

## Memory (1)
- **M08 low** `engine/hcScene2D.h:53` hcScene2D — 1 raw pointer parameter(s) in the public API (objectClicked(hcDObject2D *&objectHit)): document ownership and nullability, or use references / std::span / std::vector&.

## Const-correctness (2)
- **C05 low** `engine/hcScene2D.h:53` hcScene2D — 3 function(s) whose result is the point of calling them lack `[[nodiscard]]` (objectClicked, isOccupied, lastOccSlot) — e.g. a dropped `bool` from an I/O function is a silent failure.
- **C02 low** `engine/hcScene2D.h:75` hcScene2D — 1 class-type parameter(s) passed by value (draw(GLuint programID)): `const T&` unless the function stores/moves it (verify: enums are fine by value).

## Cleanup (1)
- **L09 low** `engine/hcScene2D.cpp:47` hcScene2D::draw — 102-line function.

## Documentation (1)
- **D02 low** `engine/hcScene2D.h:81` hcScene2D — 2 non-public member(s) undocumented.

Next: `tu.py check` (compiler warnings), `tu.py tidy` (misc-const-correctness for locals, modernize-*), `doxy_check.py` (the real Doxygen warnings), `usages.py` before any signature change.
