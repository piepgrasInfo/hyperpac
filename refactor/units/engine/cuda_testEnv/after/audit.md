# Audit: engine/cuda_testEnv.cu

Score **1** (high 0 · medium 0 · low 1 · info 0) · classes: none · public API documented 0% (0/0) · tests: tests/test_testEnv.cpp:137

Project conventions: build `make` (+CUDA) · C++20 · docs `qt` · guards `ifndef` · null `nullptr` · indent `mixed` · float alias `hcFloat` · errors `mixed (31 throw, 726 error returns)`

## Cleanup (1)
- **L04 low** `engine/cuda_testEnv.cu:28` cuda_testEnv.cu — 1 write(s) to std streams outside dump/print functions (L28): route errors through one logging function or return/throw them; library code should not decide where messages go.

Next: `tu.py check` (compiler warnings), `tu.py tidy` (misc-const-correctness for locals, modernize-*), `doxy_check.py` (the real Doxygen warnings), `usages.py` before any signature change.
