# Audit: engine/hcDFragment5D.h + engine/hcDFragment5D.cpp

Score **3** (high 0 · medium 1 · low 1 · info 0) · classes: hcDFragment5D, CubeSimple5D, hcDProjected5DObject · public API documented 100% (8/8) · tests: tests/test_hcDFragment5D.cpp:12

Project conventions: build `make` (+CUDA) · C++20 · docs `qt` · guards `ifndef` · null `nullptr` · indent `mixed` · float alias `hcFloat` · errors `mixed (31 throw, 726 error returns)`

## Structure (1)
- **S09 low** `engine/hcDFragment5D.h:74` hcDProjected5DObject — 2 public data member(s) (original, projection) next to 2 member functions that maintain them: invariants cannot hold. Make them private with accessors — or, if this is a plain value type, say so in the class doc and keep it a struct. *(verify)*

## Memory (1)
- **M02 medium** `engine/hcDFragment5D.cpp:75` hcDFragment5D.cpp — 3 `new` and 1 `delete` expression(s) (L75, L160, L161, L81): each is an ownership decision made by hand — std::vector / std::make_unique / std::array.

Next: `tu.py check` (compiler warnings), `tu.py tidy` (misc-const-correctness for locals, modernize-*), `doxy_check.py` (the real Doxygen warnings), `usages.py` before any signature change.
