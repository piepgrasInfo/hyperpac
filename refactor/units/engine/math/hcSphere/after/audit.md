# Audit: engine/math/hcSphere.h + engine/math/hcSphere.cpp

Score **2** (high 0 · medium 1 · low 0 · info 0) · classes: hcSphere · public API documented 100% (3/3) · tests: tests/test_hcLine.cpp:15, tests/test_hcSphere.cpp:9

Project conventions: build `make` (+CUDA) · C++20 · docs `qt` · guards `ifndef` · null `NULL` · indent `mixed` · float alias `hcFloat` · errors `mixed (18 throw, 558 error returns)`

## Const-correctness (1)
- **C01 medium** `engine/math/hcSphere.h:37` hcSphere — 1 member function(s) look const-correct but are not declared const (verify each): init (L37, body reads only).

Next: `tu.py check` (compiler warnings), `tu.py tidy` (misc-const-correctness for locals, modernize-*), `doxy_check.py` (the real Doxygen warnings), `usages.py` before any signature change.
