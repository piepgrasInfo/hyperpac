# Audit: src/cuda_laplaceSolver.cu

Score **3** (high 0 · medium 1 · low 1 · info 0) · classes: none · public API documented 0% (0/0) · tests: tests/test_grids.cpp:1123, tests/test_laplaceSolver.cpp:87

Project conventions: build `make` (+CUDA) · C++20 · docs `qt` · guards `ifndef` · null `mixed` · indent `mixed` · float alias `hcFloat` · errors `mixed (30 throw, 675 error returns)`

## Memory (1)
- **M02 medium** `src/cuda_laplaceSolver.cu:477` cuda_laplaceSolver.cu — 1 `new` and 0 `delete` expression(s) (L477): each is an ownership decision made by hand — std::vector / std::make_unique / std::array.

## Cleanup (1)
- **L04 low** `src/cuda_laplaceSolver.cu:433` cuda_laplaceSolver.cu — 4 write(s) to std streams outside dump/print functions (L433, L569, L570, L576): route errors through one logging function or return/throw them; library code should not decide where messages go.

Next: `tu.py check` (compiler warnings), `tu.py tidy` (misc-const-correctness for locals, modernize-*), `doxy_check.py` (the real Doxygen warnings), `usages.py` before any signature change.
