# Audit: engine/cuda_testEnv.cu

Score **2** (high 0 · medium 0 · low 2 · info 0) · classes: none · public API documented 0% (0/0) · tests: tests/test_testEnv.cpp:137

Project conventions: build `make` (+CUDA) · C++20 · docs `qt` · guards `ifndef` · null `nullptr` · indent `mixed` · float alias `hcFloat` · errors `mixed (31 throw, 726 error returns)`

## Cleanup (2)
- **L03 low** `engine/cuda_testEnv.cu:5` cuda_testEnv.cu — 1 C / quoted standard header include(s) (L5): `<cstdio>`, `<cmath>` … in angle brackets.
- **L04 low** `engine/cuda_testEnv.cu:25` cuda_testEnv.cu — 5 write(s) to std streams outside dump/print functions (L25, L40, L77, L116, L127): route errors through one logging function or return/throw them; library code should not decide where messages go.

Next: `tu.py check` (compiler warnings), `tu.py tidy` (misc-const-correctness for locals, modernize-*), `doxy_check.py` (the real Doxygen warnings), `usages.py` before any signature change.
