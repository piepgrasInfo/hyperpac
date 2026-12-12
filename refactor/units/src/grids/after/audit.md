# Audit: src/grids.h + src/grids.cpp

Score **19** (high 0 · medium 3 · low 13 · info 1) · classes: SphericalGrid · public API documented 100% (96/96) · tests: tests/test_grids.cpp:18

Project conventions: build `make` (+CUDA) · C++20 · docs `qt` · guards `ifndef` · null `mixed` · indent `mixed` · float alias `hcFloat` · errors `mixed (27 throw, 662 error returns)`

## Structure (2)
- **S07 medium** `src/grids.h:96` SphericalGrid — two-phase initialisation (init(), release()): objects exist in a not-yet-initialised state and every path must remember to call clear(). Initialise in the constructor's initializer list / default member initializers, free in the destructor (RAII), and drop the public init/clear pair or make it private.
- **S09 low** `src/grids.h:63` SphericalGrid — 54 public data member(s) (sizeofFloat, numR, numTheta, numPhi, numGridPoints, sinLatGrid …) next to 41 member functions that maintain them: invariants cannot hold. Make them private with accessors — or, if this is a plain value type, say so in the class doc and keep it a struct. *(verify)*

## Memory (2)
- **M09 low** `src/grids.cpp:609` grids.cpp — 5 byte-reinterpreting cast(s) for binary I/O (L609, L610, L631, L645 … (+1)): static_assert(std::is_trivially_copyable_v<T>), document the on-disk format and endianness, and version it.
- **M08 low** `src/grids.h:290` SphericalGrid — 1 raw pointer parameter(s) in the public API (computeLowerBoundaryPsi(float *image)): document ownership and nullability, or use references / std::span / std::vector&.

## Const-correctness (2)
- **C01 medium** `src/grids.h:344` SphericalGrid — 5 member function(s) look const-correct but are not declared const (verify each): evaluateCSSS (L344, body reads only), bindViews (L409, body reads only), compDerivR (L432, body reads only), compDerivT (L438, body reads only), compDerivP (L444, body reads only).
- **C05 low** `src/grids.h:126` SphericalGrid — 5 function(s) whose result is the point of calling them lack `[[nodiscard]]` (pushToGPU, pullFromGPU, getInterpolatedB, exportEntireGrid, evaluateCSSS) — e.g. a dropped `bool` from an I/O function is a silent failure.

## Cleanup (11)
- **L09 medium** `src/grids.cpp:1027` SphericalGrid::getInterpolatedB — 222-line function: extract the phases into named helpers (only with the characterization tests green).
- **L10 low** `src/grids.cpp:80` SphericalGrid::init — 7 parameters: group them in a struct (options object).
- **L10 low** `src/grids.cpp:146` SphericalGrid::initMembers — 8 parameters: group them in a struct (options object).
- **L10 low** `src/grids.cpp:901` SphericalGrid::getOptimalGridParameters — 7 parameters: group them in a struct (options object).
- **L09 low** `src/grids.cpp:908` SphericalGrid::getNearestNeighbors — 118-line function.
- **L04 low** `src/grids.cpp:1010` grids.cpp — 41 write(s) to std streams outside dump/print functions (L1010, L1011, L1012, L1013, L1014, L1015 … (+35)): route errors through one logging function or return/throw them; library code should not decide where messages go.
- **L10 low** `src/grids.h:96` SphericalGrid::init — 7 parameters: group them in a struct (options object).
- **L10 low** `src/grids.h:110` SphericalGrid::getOptimalGridParameters — 7 parameters: group them in a struct (options object).
- **L10 low** `src/grids.h:423` SphericalGrid::initMembers — 8 parameters: group them in a struct (options object).
- **L04 low** `src/grids.h:475` grids.h — 6 write(s) to std streams outside dump/print functions (L475, L504, L513, L521, L529, L538): route errors through one logging function or return/throw them; library code should not decide where messages go.
- **L01 info** `src/grids.cpp:18` grids.cpp — `using namespace std` at file scope in a source file (acceptable; keep it out of headers).

Next: `tu.py check` (compiler warnings), `tu.py tidy` (misc-const-correctness for locals, modernize-*), `doxy_check.py` (the real Doxygen warnings), `usages.py` before any signature change.
