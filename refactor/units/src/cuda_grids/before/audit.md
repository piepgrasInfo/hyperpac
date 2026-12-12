# Audit: src/cuda_grids.cu

Score **16** (high 1 · medium 1 · low 9 · info 0) · classes: none · public API documented 0% (0/0) · tests: none

Project conventions: build `make` (+CUDA) · C++20 · docs `qt` · guards `ifndef` · null `mixed` · indent `mixed` · float alias `hcFloat` · errors `mixed (27 throw, 649 error returns)`

## Memory (2)
- **M02 medium** `src/cuda_grids.cu:341` cuda_grids.cu — 4 `new` and 4 `delete` expression(s) (L341, L370, L692, L721, L361, L375 … (+2)): each is an ownership decision made by hand — std::vector / std::make_unique / std::array.
- **M04 low** `src/cuda_grids.cu:21` cuda_grids.cu — 2 use(s) of NULL: `nullptr` (L21, L29).

## Cleanup (8)
- **L04 low** `src/cuda_grids.cu:15` cuda_grids.cu — 3 write(s) to std streams outside dump/print functions (L15, L193, L540): route errors through one logging function or return/throw them; library code should not decide where messages go.
- **L09 low** `src/cuda_grids.cu:41` SphericalGrid::initGPUmemStruct — 127-line function.
- **L06 low** `src/cuda_grids.cu:182` cuda_grids.cu — marker: TODO: unnecessary due to pushToGPU?
- **L09 low** `src/cuda_grids.cu:189` SphericalGrid::pushToGPU — 144-line function.
- **L06 low** `src/cuda_grids.cu:382` cuda_grids.cu — marker: TODO: so much code duplication
- **L09 low** `src/cuda_grids.cu:384` EllipticalGrid::initGPUmemStruct — 131-line function.
- **L06 low** `src/cuda_grids.cu:391` cuda_grids.cu — marker: TODO Vec3D* ?
- **L09 low** `src/cuda_grids.cu:536` EllipticalGrid::pushToGPU — 148-line function.

## Tests (1)
- **T01 high** `src/cuda_grids.cu:1` src/cuda_grids.cu — no test file references this file (project test framework: gtest; installed: gtest, gtest_main, boost).

Next: `tu.py check` (compiler warnings), `tu.py tidy` (misc-const-correctness for locals, modernize-*), `doxy_check.py` (the real Doxygen warnings), `usages.py` before any signature change.
