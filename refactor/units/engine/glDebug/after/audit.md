# Audit: engine/glDebug.h + engine/glDebug.cpp

Score **1** (high 0 · medium 0 · low 1 · info 0) · classes: glsl_type_set · public API documented 100% (2/2) · tests: tests/test_glDebug.cpp:8

Project conventions: build `make` (+CUDA) · C++20 · docs `qt` · guards `ifndef` · null `nullptr` · indent `mixed` · float alias `hcFloat` · errors `mixed (31 throw, 726 error returns)`

## Cleanup (1)
- **L04 low** `engine/glDebug.cpp:119` glDebug.cpp — 3 write(s) to std streams outside dump/print functions (L119, L121, L128): route errors through one logging function or return/throw them; library code should not decide where messages go.

Next: `tu.py check` (compiler warnings), `tu.py tidy` (misc-const-correctness for locals, modernize-*), `doxy_check.py` (the real Doxygen warnings), `usages.py` before any signature change.
