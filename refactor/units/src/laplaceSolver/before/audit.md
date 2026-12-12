# Audit: src/laplaceSolver.h + src/laplaceSolver.cpp

Score **52** (high 3 · medium 10 · low 17 · info 1) · classes: threadParameterLaplace, LaplaceSolver · public API documented 52% (19/36) · tests: tests/test_grids.cpp:20

Project conventions: build `make` (+CUDA) · C++20 · docs `qt` · guards `ifndef` · null `mixed` · indent `mixed` · float alias `hcFloat` · errors `mixed (29 throw, 667 error returns)`

## Structure (8)
- **S01 high** `src/laplaceSolver.h:13` threadParameterLaplace — owning raw pointer members (grid) with compiler-generated copy: copying double-frees. Use std::vector/std::unique_ptr, or declare copy/move/dtor.
- **S07 medium** `src/laplaceSolver.h:26` threadParameterLaplace — two-phase initialisation (init()): objects exist in a not-yet-initialised state and every path must remember to call clear(). Initialise in the constructor's initializer list / default member initializers, free in the destructor (RAII), and drop the public init/clear pair or make it private.
- **S01 medium** `src/laplaceSolver.h:46` LaplaceSolver — rule of five incomplete: user-defined copy_assign/copy_ctor/dtor; missing move_assign/move_ctor (no move operations: every return/insert copies the owned buffers) — prefer the rule of zero (std::vector/unique_ptr members, then `= default` or nothing); otherwise declare all five.
- **S07 medium** `src/laplaceSolver.h:57` LaplaceSolver — two-phase initialisation (init(), initNULL(), clear()): objects exist in a not-yet-initialised state and every path must remember to call clear(). Initialise in the constructor's initializer list / default member initializers, free in the destructor (RAII), and drop the public init/clear pair or make it private.
- **S08 low** `src/laplaceSolver.h:15` threadParameterLaplace — 7 fundamental/pointer member(s) without default member initializer (threadID, runningMutex, grid, numRunningThreads, threadRunning, idx, gppt): `T x{};` / `T* p = nullptr;` makes every constructor safe by construction.
- **S08 low** `src/laplaceSolver.h:48` LaplaceSolver — 7 fundamental/pointer member(s) without default member initializer (grid, solutionComputed, d_solver, d_grid, d_image, d_surfaceShapeLookup, onDevice): `T x{};` / `T* p = nullptr;` makes every constructor safe by construction.
- **S09 low** `src/laplaceSolver.h:48` LaplaceSolver — 7 public data member(s) (grid, solutionComputed, d_solver, d_grid, d_image, d_surfaceShapeLookup …) next to 15 member functions that maintain them: invariants cannot hold. Make them private with accessors — or, if this is a plain value type, say so in the class doc and keep it a struct. *(verify)*
- **S04 low** `src/laplaceSolver.h:55` LaplaceSolver — copy assignment is hand-written over owning pointers: copy-and-swap (or value members) gives the strong exception guarantee for free.

## Memory (8)
- **M01 high** `src/laplaceSolver.h:17` threadParameterLaplace — owning raw pointer member(s): grid (SphericalGrid *). Replace with std::vector / std::array / std::unique_ptr so copy, move and destruction are generated correctly.
- **M01 high** `src/laplaceSolver.h:48` LaplaceSolver — owning raw pointer member(s): grid (SphericalGrid *). Replace with std::vector / std::array / std::unique_ptr so copy, move and destruction are generated correctly.
- **M02 medium** `src/laplaceSolver.cpp:98` laplaceSolver.cpp — 2 `new` and 2 `delete` expression(s) (L98, L287, L84, L369): each is an ownership decision made by hand — std::vector / std::make_unique / std::array.
- **M04 low** `src/laplaceSolver.cpp:79` laplaceSolver.cpp — 3 use(s) of NULL: `nullptr` (L79, L273, L331).
- **M05 low** `src/laplaceSolver.cpp:500` laplaceSolver.cpp — 1 C-style cast(s) (L500): static_cast / narrowing made visible; a cast in numeric code often hides a type choice. *(verify)*
- **M08 low** `src/laplaceSolver.h:26` threadParameterLaplace — 4 raw pointer parameter(s) in the public API (init(volatile _Atomic_word *numRunningThreads=NULL), init(pthread_mutex_t *runningMutex=NULL), init(volatile _Atomic_word *threadRunning=NULL), init(SphericalGrid *grid=NULL)): document ownership and nullability, or use references / std::span / std::vector&.
- **M04 low** `src/laplaceSolver.h:26` laplaceSolver.h — 2 use(s) of NULL: `nullptr` (L26, L27).
- **M08 low** `src/laplaceSolver.h:62` LaplaceSolver — 1 raw pointer parameter(s) in the public API (iterateElliptic_threadEntry(void *parameter)): document ownership and nullability, or use references / std::span / std::vector&.

## Const-correctness (2)
- **C01 medium** `src/laplaceSolver.h:65` LaplaceSolver — 3 member function(s) look const-correct but are not declared const (verify each): iterateElliptic_MT (L65, body reads only), iterateElliptic_ST (L68, body reads only), computeLowerBoundary_CPU (L116, body reads only).
- **C05 low** `src/laplaceSolver.h:57` LaplaceSolver — 2 function(s) whose result is the point of calling them lack `[[nodiscard]]` (init, pushToDevice) — e.g. a dropped `bool` from an I/O function is a silent failure.

## Cleanup (6)
- **L13 medium** `src/laplaceSolver.cpp:40` laplaceSolver.cpp — exit() inside library code: return an error / throw so callers (and tests) can react (5, L40, L55, L229, L336 … (+1)).
- **L03 low** `src/laplaceSolver.cpp:12` laplaceSolver.cpp — 2 C / quoted standard header include(s) (L12, L13): `<cstdio>`, `<cmath>` … in angle brackets.
- **L04 low** `src/laplaceSolver.cpp:39` laplaceSolver.cpp — 11 write(s) to std streams outside dump/print functions (L39, L54, L245, L246, L247, L346 … (+5)): route errors through one logging function or return/throw them; library code should not decide where messages go.
- **L06 low** `src/laplaceSolver.cpp:54` laplaceSolver.cpp — marker: TODO!");
- **L09 low** `src/laplaceSolver.cpp:102` SphericalGrid::iterateElliptic_gridPoint — 131-line function.
- **L01 info** `src/laplaceSolver.cpp:19` laplaceSolver.cpp — `using namespace std` at file scope in a source file (acceptable; keep it out of headers).

## Documentation (7)
- **D01 medium** `src/laplaceSolver.h:13` threadParameterLaplace — class threadParameterLaplace has no Doxygen block: say what it models, its invariants, ownership and thread-safety.
- **D01 medium** `src/laplaceSolver.h:15` threadParameterLaplace — 8/10 public members undocumented: threadID (L15), runningMutex (L16), grid (L17), numRunningThreads (L18), threadRunning (L19), threadParameterLaplace (L24), init (L26), set (L38).
- **D01 medium** `src/laplaceSolver.h:46` LaplaceSolver — class LaplaceSolver has no Doxygen block: say what it models, its invariants, ownership and thread-safety.
- **D01 medium** `src/laplaceSolver.h:48` LaplaceSolver — 9/26 public members undocumented: grid (L48), ~LaplaceSolver (L53), operator= (L55), init (L57), d_solver (L81), d_grid (L82), initNULL_GPU (L87), clear_GPU (L88), dump (L103).
- **D04 low** `src/laplaceSolver.h:1` laplaceSolver.h — no `\file` block: without it Doxygen documents none of the file's free functions.
- **D05 low** `src/laplaceSolver.h:59` LaplaceSolver — 5 doc comment(s) without \brief while AUTOBRIEF is off in the Doxyfile: they render with an empty summary line (iterateSpheric, iterateElliptic_MT, iterateElliptic_ST, iterateElliptic, iterate_CPU).
- **D02 low** `src/laplaceSolver.h:107` LaplaceSolver — 5 non-public member(s) undocumented.

Next: `tu.py check` (compiler warnings), `tu.py tidy` (misc-const-correctness for locals, modernize-*), `doxy_check.py` (the real Doxygen warnings), `usages.py` before any signature change.
