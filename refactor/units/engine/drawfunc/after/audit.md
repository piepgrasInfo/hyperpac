# Audit: engine/drawfunc.h + engine/drawfunc.cpp

Score **3** (high 0 · medium 1 · low 1 · info 0) · classes: KeyLatch, MenuKeys · public API documented 100% (10/10) · tests: tests/test_drawfunc.cpp:11

Project conventions: build `make` (+CUDA) · C++20 · docs `qt` · guards `ifndef` · null `NULL` · indent `mixed` · float alias `hcFloat` · errors `mixed (18 throw, 559 error returns)`

## Memory (2)
- **M02 medium** `engine/drawfunc.cpp:119` drawfunc.cpp — 1 `new` and 0 `delete` expression(s) (L119): each is an ownership decision made by hand — std::vector / std::make_unique / std::array.
- **M08 low** `engine/drawfunc.cpp:26` KeyLatch — 2 raw pointer parameter(s) in the public API (pressed(GLFWwindow *window), released(GLFWwindow *window)): document ownership and nullability, or use references / std::span / std::vector&.

Next: `tu.py check` (compiler warnings), `tu.py tidy` (misc-const-correctness for locals, modernize-*), `doxy_check.py` (the real Doxygen warnings), `usages.py` before any signature change.
