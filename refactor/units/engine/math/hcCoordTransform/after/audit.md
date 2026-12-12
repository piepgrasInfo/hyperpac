# Audit: engine/math/hcCoordTransform.h + engine/math/hcCoordTransform.cpp

Score **0** (high 0 · medium 0 · low 0 · info 1) · classes: none · public API documented 0% (0/0) · tests: tests/test_hcCoordTransform.cpp:20

Project conventions: build `make` (+CUDA) · C++20 · docs `qt` · guards `ifndef` · null `NULL` · indent `mixed` · float alias `hcFloat` · errors `mixed (18 throw, 553 error returns)`

## Cleanup (1)
- **L01 info** `engine/math/hcCoordTransform.cpp:14` hcCoordTransform.cpp — `using namespace std` at file scope in a source file (acceptable; keep it out of headers).

Next: `tu.py check` (compiler warnings), `tu.py tidy` (misc-const-correctness for locals, modernize-*), `doxy_check.py` (the real Doxygen warnings), `usages.py` before any signature change.
