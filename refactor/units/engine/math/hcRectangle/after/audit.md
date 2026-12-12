# Audit: engine/math/hcRectangle.h + engine/math/hcRectangle.cpp

Score **1** (high 0 · medium 0 · low 1 · info 0) · classes: hcRectangleFlat · public API documented 100% (5/5) · tests: tests/test_hcRectangle.cpp:11

Project conventions: build `make` (+CUDA) · C++20 · docs `qt` · guards `ifndef` · null `NULL` · indent `mixed` · float alias `hcFloat` · errors `mixed (18 throw, 558 error returns)`

## Structure (1)
- **S09 low** `engine/math/hcRectangle.h:16` hcRectangleFlat — 2 public data member(s) (width, height) next to 2 member functions that maintain them: invariants cannot hold. Make them private with accessors — or, if this is a plain value type, say so in the class doc and keep it a struct. *(verify)*

Next: `tu.py check` (compiler warnings), `tu.py tidy` (misc-const-correctness for locals, modernize-*), `doxy_check.py` (the real Doxygen warnings), `usages.py` before any signature change.
