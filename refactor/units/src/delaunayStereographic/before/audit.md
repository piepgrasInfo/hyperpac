# Audit: src/delaunayStereographic.h + src/delaunayStereographic.cpp

Score **6** (high 1 · medium 0 · low 1 · info 0) · classes: none · public API documented 0% (0/0) · tests: none

Project conventions: build `make` (+CUDA) · C++20 · docs `qt` · guards `ifndef` · null `nullptr` · indent `mixed` · float alias `hcFloat` · errors `mixed (30 throw, 703 error returns)`

## Documentation (1)
- **D04 low** `src/delaunayStereographic.h:1` delaunayStereographic.h — no `\file` block: without it Doxygen documents none of the file's free functions.

## Tests (1)
- **T01 high** `src/delaunayStereographic.h:1` src/delaunayStereographic.h — no test file references this file (project test framework: gtest; installed: gtest, gtest_main, boost).

Next: `tu.py check` (compiler warnings), `tu.py tidy` (misc-const-correctness for locals, modernize-*), `doxy_check.py` (the real Doxygen warnings), `usages.py` before any signature change.
