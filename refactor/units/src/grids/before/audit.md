# Audit: src/grids.h + src/grids.cpp

Score **53** (high 2 · medium 7 · low 29 · info 1) · classes: SphericalGrid · public API documented 52% (58/111) · tests: none

Project conventions: build `make` (+CUDA) · C++20 · docs `qt` · guards `ifndef` · null `mixed` · indent `mixed` · float alias `hcFloat` · errors `mixed (27 throw, 648 error returns)`

## Structure (6)
- **S01 medium** `src/grids.h:26` SphericalGrid — rule of five incomplete: user-defined copy_assign/copy_ctor/dtor; missing move_assign/move_ctor (no move operations: every return/insert copies the owned buffers) — prefer the rule of zero (std::vector/unique_ptr members, then `= default` or nothing); otherwise declare all five.
- **S07 medium** `src/grids.h:51` SphericalGrid — two-phase initialisation (initNULL(), clear(), init()): objects exist in a not-yet-initialised state and every path must remember to call clear(). Initialise in the constructor's initializer list / default member initializers, free in the destructor (RAII), and drop the public init/clear pair or make it private.
- **S08 low** `src/grids.h:29` SphericalGrid — 54 fundamental/pointer member(s) without default member initializer (sizeofFloat, numR, numTheta, numPhi, numGridPoints, sinLatGrid, maxSinLat, minSinLat …): `T x{};` / `T* p = nullptr;` makes every constructor safe by construction.
- **S09 low** `src/grids.h:29` SphericalGrid — 54 public data member(s) (sizeofFloat, numR, numTheta, numPhi, numGridPoints, sinLatGrid …) next to 53 member functions that maintain them: invariants cannot hold. Make them private with accessors — or, if this is a plain value type, say so in the class doc and keep it a struct. *(verify)*
- **S04 low** `src/grids.h:46` SphericalGrid — copy constructor delegates to operator=: the assignment must then cope with an unconstructed object. Initialise members in the initializer list instead.
- **S04 low** `src/grids.h:49` SphericalGrid — copy assignment is hand-written over owning pointers: copy-and-swap (or value members) gives the strong exception guarantee for free.

## Memory (8)
- **M01 high** `src/grids.h:176` SphericalGrid — owning raw pointer member(s): pos (Vec3D *), B (Vec3D *), psi (hcFloat *), relError (hcFloat *), temp (hcFloat *), g (Matrix3x3 *), h (Matrix3x3 *), p (Matrix3x3 *), p_r (Matrix3x3 *), p_t (Matrix3x3 *), p_p (Matrix3x3 *), s_ijk (hcFloat *), s_imjk (hcFloat *), s_ipjk (hcFloat *), s_ijmk (hcFloat *), s_ijpk (hcFloat *), s_ijkm (hcFloat *), s_ijkp (hcFloat *), s_imjmk (hcFloat *), s_imjpk (hcFloat *), s_ipjmk (hcFloat *), s_ipjpk (hcFloat *), s_imjkm (hcFloat *), s_imjkp (hcFloat *), s_ipjkm (hcFloat *), s_ipjkp (hcFloat *), s_ijmkm (hcFloat *), s_ijmkp (hcFloat *), s_ijpkm (hcFloat *), s_ijpkp (hcFloat *). Replace with std::vector / std::array / std::unique_ptr so copy, move and destruction are generated correctly.
- **M02 medium** `src/grids.cpp:49` grids.cpp — 41 `new` and 36 `delete` expression(s) (L49, L50, L51, L52, L53, L256 … (+71)): each is an ownership decision made by hand — std::vector / std::make_unique / std::array.
- **M05 medium** `src/grids.h:476` grids.h — 4 C-style cast(s) (L476, L525, L526, L655): static_cast / narrowing made visible; a cast in numeric code often hides a type choice. *(verify)*
- **M03 low** `src/grids.cpp:55` grids.cpp — 5 call(s) to memcpy (L55, L56, L57, L58 … (+1)): std::copy / assignment (memcpy on non-trivial types is UB).
- **M04 low** `src/grids.cpp:75` grids.cpp — 32 use(s) of NULL: `nullptr` (L75, L76, L77, L78 … (+28)).
- **M09 low** `src/grids.cpp:604` grids.cpp — 12 byte-reinterpreting cast(s) for binary I/O (L604, L605, L606, L622 … (+8)): static_assert(std::is_trivially_copyable_v<T>), document the on-disk format and endianness, and version it.
- **M08 low** `src/grids.h:157` SphericalGrid — 7 raw pointer parameter(s) in the public API (computeLowerBoundaryPsi(float *image), compDerivR(Matrix3x3 *arr), compDerivR(Matrix3x3 *deriv), compDerivT(Matrix3x3 *arr), compDerivT(Matrix3x3 *deriv) …): document ownership and nullability, or use references / std::span / std::vector&.
- **M04 low** `src/grids.h:581` grids.h — 2 use(s) of NULL: `nullptr` (L581, L649).

## Const-correctness (3)
- **C01 medium** `src/grids.h:98` SphericalGrid — 6 member function(s) look const-correct but are not declared const (verify each): maxSpacingR (L98, body reads only), maxSpacingTheta (L100, body reads only), maxSpacingPhi (L102, body reads only), getBFromPsi (L163, by name; no body found), exportEntireGrid (L169, body reads only), evaluateCSSS (L172, body reads only).
- **C05 low** `src/grids.h:82` SphericalGrid — 21 function(s) whose result is the point of calling them lack `[[nodiscard]]` (allocateGPUmem, pushToGPU, pullFromGPU, isElliptical, getPos, getB, getPsi, getTemp …) — e.g. a dropped `bool` from an I/O function is a silent failure.
- **C02 low** `src/grids.h:110` SphericalGrid — 1 class-type parameter(s) passed by value (setB(Vec3D value)): `const T&` unless the function stores/moves it (verify: enums are fine by value).

## Cleanup (19)
- **L09 medium** `src/grids.h:442` SphericalGrid::getInterpolatedB — 218-line function: extract the phases into named helpers (only with the characterization tests green).
- **L03 low** `src/grids.cpp:6` grids.cpp — 1 C / quoted standard header include(s) (L6): `<cstdio>`, `<cmath>` … in angle brackets.
- **L10 low** `src/grids.cpp:175` SphericalGrid::init — 8 parameters: group them in a struct (options object).
- **L11 low** `src/grids.cpp:175` SphericalGrid::init — 2 bool parameters (sinLatGrid, clearGPU): call sites read `f(true, false)`; an enum class per flag.
- **L06 low** `src/grids.cpp:178` grids.cpp — marker: TODO: ifdef
- **L10 low** `src/grids.cpp:243` SphericalGrid::initMembers — 8 parameters: group them in a struct (options object).
- **L04 low** `src/grids.cpp:248` grids.cpp — 11 write(s) to std streams outside dump/print functions (L248, L507, L517, L541, L555, L565 … (+5)): route errors through one logging function or return/throw them; library code should not decide where messages go.
- **L09 low** `src/grids.cpp:298` SphericalGrid::getScalingFactors — 139-line function.
- **L10 low** `src/grids.cpp:927` SphericalGrid::getOptimalGridParameters — 7 parameters: group them in a struct (options object).
- **L10 low** `src/grids.h:57` SphericalGrid::init — 8 parameters: group them in a struct (options object).
- **L11 low** `src/grids.h:57` SphericalGrid::init — 2 bool parameters (sinLatGrid, clearGPU).
- **L10 low** `src/grids.h:61` SphericalGrid::getOptimalGridParameters — 7 parameters: group them in a struct (options object).
- **L10 low** `src/grids.h:64` SphericalGrid::initMembers — 8 parameters: group them in a struct (options object).
- **L04 low** `src/grids.h:252` grids.h — 43 write(s) to std streams outside dump/print functions (L252, L408, L409, L410, L411, L412 … (+37)): route errors through one logging function or return/throw them; library code should not decide where messages go.
- **L09 low** `src/grids.h:295` SphericalGrid::getNearestNeighbors — 129-line function.
- **L06 low** `src/grids.h:335` grids.h — marker: TODO: should always be true, regardless of ellipticgrid or sphericalgrid
- **L06 low** `src/grids.h:581` grids.h — marker: TODO: ugly,away with this
- **L06 low** `src/grids.h:649` grids.h — marker: TODO: ugly,away with this
- **L01 info** `src/grids.cpp:8` grids.cpp — `using namespace std` at file scope in a source file (acceptable; keep it out of headers).

## Documentation (2)
- **D01 medium** `src/grids.h:51` SphericalGrid — 53/111 public members undocumented: initNULL (L51), initNULL_CPU (L52), clear (L54), clear_CPU (L55), d_memStruct (L76), getPos (L106), getB (L108), setB (L110), dumpCoords (L112), getPsi (L117), setPsi (L119), setRelError (L121) ….
- **D04 low** `src/grids.h:1` grids.h — no `\file` block: without it Doxygen documents none of the file's free functions.

## Tests (1)
- **T01 high** `src/grids.h:1` SphericalGrid — no test file references SphericalGrid (project test framework: gtest; installed: gtest, gtest_main, boost).

Next: `tu.py check` (compiler warnings), `tu.py tidy` (misc-const-correctness for locals, modernize-*), `doxy_check.py` (the real Doxygen warnings), `usages.py` before any signature change.
