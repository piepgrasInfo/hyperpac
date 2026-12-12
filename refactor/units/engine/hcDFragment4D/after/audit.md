# Audit: engine/hcDFragment4D.h + engine/hcDFragment4D.cpp

Score **2** (high 0 · medium 1 · low 0 · info 0) · classes: hcDFragment4D, CubeSimple4D · public API documented 100% (3/3) · tests: tests/test_hcDFragment4D.cpp:14

Project conventions: build `make` (+CUDA) · C++20 · docs `qt` · guards `ifndef` · null `mixed` · indent `mixed` · float alias `hcFloat` · errors `mixed (27 throw, 608 error returns)`

## Memory (1)
- **M02 medium** `engine/hcDFragment4D.cpp:61` hcDFragment4D.cpp — 1 `new` and 1 `delete` expression(s) (L61, L67): each is an ownership decision made by hand — std::vector / std::make_unique / std::array.

Next: `tu.py check` (compiler warnings), `tu.py tidy` (misc-const-correctness for locals, modernize-*), `doxy_check.py` (the real Doxygen warnings), `usages.py` before any signature change.
