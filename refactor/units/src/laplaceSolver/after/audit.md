# Audit: src/laplaceSolver.h + src/laplaceSolver.cpp

Score **15** (high 1 · medium 3 · low 4 · info 1) · classes: LaplaceSolver · public API documented 100% (24/24) · tests: tests/test_grids.cpp:20, tests/test_laplaceSolver.cpp:12

Project conventions: build `make` (+CUDA) · C++20 · docs `qt` · guards `ifndef` · null `mixed` · indent `mixed` · float alias `hcFloat` · errors `mixed (30 throw, 675 error returns)`

## Structure (2)
- **S07 medium** `src/laplaceSolver.h:74` LaplaceSolver — two-phase initialisation (init(), clear()): objects exist in a not-yet-initialised state and every path must remember to call clear(). Initialise in the constructor's initializer list / default member initializers, free in the destructor (RAII), and drop the public init/clear pair or make it private.
- **S09 low** `src/laplaceSolver.h:44` LaplaceSolver — 7 public data member(s) (grid, solutionComputed, d_solver, d_grid, d_image, d_surfaceShapeLookup …) next to 14 member functions that maintain them: invariants cannot hold. Make them private with accessors — or, if this is a plain value type, say so in the class doc and keep it a struct. *(verify)*

## Memory (2)
- **M01 high** `src/laplaceSolver.h:44` LaplaceSolver — owning raw pointer member(s): grid (SphericalGrid *). Replace with std::vector / std::array / std::unique_ptr so copy, move and destruction are generated correctly.
- **M02 medium** `src/laplaceSolver.cpp:93` laplaceSolver.cpp — 1 `new` and 1 `delete` expression(s) (L93, L77): each is an ownership decision made by hand — std::vector / std::make_unique / std::array.

## Const-correctness (2)
- **C01 medium** `src/laplaceSolver.h:89` LaplaceSolver — 2 member function(s) look const-correct but are not declared const (verify each): iterateElliptic_ST (L89, body reads only), computeLowerBoundary_CPU (L158, body reads only).
- **C05 low** `src/laplaceSolver.h:74` LaplaceSolver — 1 function(s) whose result is the point of calling them lack `[[nodiscard]]` (init) — e.g. a dropped `bool` from an I/O function is a silent failure.

## Cleanup (3)
- **L09 low** `src/laplaceSolver.cpp:97` SphericalGrid::iterateElliptic_gridPoint — 129-line function.
- **L04 low** `src/laplaceSolver.cpp:496` laplaceSolver.cpp — 3 write(s) to std streams outside dump/print functions (L496, L497, L503): route errors through one logging function or return/throw them; library code should not decide where messages go.
- **L01 info** `src/laplaceSolver.cpp:18` laplaceSolver.cpp — `using namespace std` at file scope in a source file (acceptable; keep it out of headers).

Next: `tu.py check` (compiler warnings), `tu.py tidy` (misc-const-correctness for locals, modernize-*), `doxy_check.py` (the real Doxygen warnings), `usages.py` before any signature change.
