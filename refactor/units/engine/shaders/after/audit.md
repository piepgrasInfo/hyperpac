# Audit: engine/shaders.h + engine/shaders.cpp

Score **1** (high 0 · medium 0 · low 1 · info 0) · classes: none · public API documented 0% (0/0) · tests: tests/test_shaders.cpp:14

Project conventions: build `make` (+CUDA) · C++20 · docs `qt` · guards `ifndef` · null `NULL` · indent `mixed` · float alias `hcFloat` · errors `mixed (22 throw, 596 error returns)`

## Cleanup (1)
- **L04 low** `engine/shaders.cpp:42` shaders.cpp — 3 write(s) to std streams outside dump/print functions (L42, L71, L73): route errors through one logging function or return/throw them; library code should not decide where messages go.

Next: `tu.py check` (compiler warnings), `tu.py tidy` (misc-const-correctness for locals, modernize-*), `doxy_check.py` (the real Doxygen warnings), `usages.py` before any signature change.
