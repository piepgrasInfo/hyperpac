# Audit: src/cuda_laplaceSolver.cu

Score **5** (high 0 · medium 1 · low 3 · info 0) · classes: none · public API documented 0% (0/0) · tests: tests/test_grids.cpp:1121

Project conventions: build `make` (+CUDA) · C++20 · docs `qt` · guards `ifndef` · null `mixed` · indent `mixed` · float alias `hcFloat` · errors `mixed (29 throw, 667 error returns)`

## Memory (2)
- **M02 medium** `src/cuda_laplaceSolver.cu:459` cuda_laplaceSolver.cu — 1 `new` and 0 `delete` expression(s) (L459): each is an ownership decision made by hand — std::vector / std::make_unique / std::array.
- **M04 low** `src/cuda_laplaceSolver.cu:436` cuda_laplaceSolver.cu — 5 use(s) of NULL: `nullptr` (L436, L437, L442, L443 … (+1)).

## Cleanup (2)
- **L04 low** `src/cuda_laplaceSolver.cu:418` cuda_laplaceSolver.cu — 4 write(s) to std streams outside dump/print functions (L418, L557, L558, L564): route errors through one logging function or return/throw them; library code should not decide where messages go.
- **L06 low** `src/cuda_laplaceSolver.cu:453` cuda_laplaceSolver.cu — marker: TODO test if there is enough memory available

Next: `tu.py check` (compiler warnings), `tu.py tidy` (misc-const-correctness for locals, modernize-*), `doxy_check.py` (the real Doxygen warnings), `usages.py` before any signature change.
