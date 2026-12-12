# Audit: src/ellipticalGrid.h + src/ellipticalGrid.cpp

Score **41** (high 2 · medium 6 · low 19 · info 1) · classes: EllipticalGrid · public API documented 57% (16/28) · tests: none

Project conventions: build `make` (+CUDA) · C++20 · docs `qt` · guards `ifndef` · null `mixed` · indent `mixed` · float alias `hcFloat` · errors `mixed (27 throw, 648 error returns)`

## Structure (7)
- **S01 medium** `src/ellipticalGrid.h:12` EllipticalGrid — rule of five incomplete: user-defined copy_assign/copy_ctor/dtor; missing move_assign/move_ctor (no move operations: every return/insert copies the owned buffers) — prefer the rule of zero (std::vector/unique_ptr members, then `= default` or nothing); otherwise declare all five.
- **S07 medium** `src/ellipticalGrid.h:40` EllipticalGrid — two-phase initialisation (initNULL(), clear(), init()): objects exist in a not-yet-initialised state and every path must remember to call clear(). Initialise in the constructor's initializer list / default member initializers, free in the destructor (RAII), and drop the public init/clear pair or make it private.
- **S08 low** `src/ellipticalGrid.h:15` EllipticalGrid — 2 fundamental/pointer member(s) without default member initializer (prolate, a): `T x{};` / `T* p = nullptr;` makes every constructor safe by construction.
- **S09 low** `src/ellipticalGrid.h:15` EllipticalGrid — 1 public data member(s) (prolate) next to 22 member functions that maintain them: invariants cannot hold. Make them private with accessors — or, if this is a plain value type, say so in the class doc and keep it a struct. *(verify)*
- **S06 low** `src/ellipticalGrid.h:17` EllipticalGrid — 10 virtual function(s) in a derived class without `override` (isElliptical, getPos, getB, setB, init, allocateGPUmem): verify which ones override a base member and mark them.
- **S04 low** `src/ellipticalGrid.h:32` EllipticalGrid — copy constructor delegates to operator=: the assignment must then cope with an unconstructed object. Initialise members in the initializer list instead.
- **S04 low** `src/ellipticalGrid.h:35` EllipticalGrid — copy assignment is hand-written over owning pointers: copy-and-swap (or value members) gives the strong exception guarantee for free.

## Memory (5)
- **M01 high** `src/ellipticalGrid.h:76` EllipticalGrid — owning raw pointer member(s): a (hcFloat *). Replace with std::vector / std::array / std::unique_ptr so copy, move and destruction are generated correctly.
- **M02 medium** `src/ellipticalGrid.cpp:46` ellipticalGrid.cpp — 13 `new` and 1 `delete` expression(s) (L46, L58, L59, L60, L61, L62 … (+8)): each is an ownership decision made by hand — std::vector / std::make_unique / std::array.
- **M03 low** `src/ellipticalGrid.cpp:64` ellipticalGrid.cpp — 11 call(s) to memcpy (L64, L65, L66, L67 … (+7)): std::copy / assignment (memcpy on non-trivial types is UB).
- **M04 low** `src/ellipticalGrid.cpp:87` ellipticalGrid.cpp — 2 use(s) of NULL: `nullptr` (L87, L131).
- **M05 low** `src/ellipticalGrid.cpp:656` ellipticalGrid.cpp — 1 C-style cast(s) (L656): static_cast / narrowing made visible; a cast in numeric code often hides a type choice. *(verify)*

## Const-correctness (3)
- **C01 medium** `src/ellipticalGrid.h:25` EllipticalGrid — 2 member function(s) look const-correct but are not declared const (verify each): getSphericalPos (L25, body reads only), convertMagMapping (L51, body reads only).
- **C05 low** `src/ellipticalGrid.h:17` EllipticalGrid — 11 function(s) whose result is the point of calling them lack `[[nodiscard]]` (isElliptical, getPos, getB, getEllAArray, getEllA, getEllParamsFromPos, getGradientVectors, getTangentVectors …) — e.g. a dropped `bool` from an I/O function is a silent failure.
- **C02 low** `src/ellipticalGrid.h:23` EllipticalGrid — 4 class-type parameter(s) passed by value (setB(Vec3D value), getEllParamsFromPos(Vec3D pos), getGradientVectors(Vec3D cartPos), getTangentVectors(Vec3D cartPos)): `const T&` unless the function stores/moves it (verify: enums are fine by value).

## Cleanup (10)
- **L13 medium** `src/ellipticalGrid.cpp:257` ellipticalGrid.cpp — exit() inside library code: return an error / throw so callers (and tests) can react (1, L257).
- **L09 low** `src/ellipticalGrid.cpp:154` EllipticalGrid::init — 110-line function.
- **L10 low** `src/ellipticalGrid.cpp:154` EllipticalGrid::init — 8 parameters: group them in a struct (options object).
- **L11 low** `src/ellipticalGrid.cpp:154` EllipticalGrid::init — 2 bool parameters (sinLatGrid, clearGPU): call sites read `f(true, false)`; an enum class per flag.
- **L04 low** `src/ellipticalGrid.cpp:169` ellipticalGrid.cpp — 6 write(s) to std streams outside dump/print functions (L169, L255, L288, L308, L328, L349): route errors through one logging function or return/throw them; library code should not decide where messages go.
- **L06 low** `src/ellipticalGrid.cpp:813` ellipticalGrid.cpp — marker: TODO: this method is inefficient because I didn't have time to find
- **L06 low** `src/ellipticalGrid.cpp:853` ellipticalGrid.cpp — marker: TODO: what happens if you call this twice?
- **L10 low** `src/ellipticalGrid.h:53` EllipticalGrid::init — 8 parameters: group them in a struct (options object).
- **L11 low** `src/ellipticalGrid.h:53` EllipticalGrid::init — 2 bool parameters (sinLatGrid, clearGPU).
- **L01 info** `src/ellipticalGrid.cpp:5` ellipticalGrid.cpp — `using namespace std` at file scope in a source file (acceptable; keep it out of headers).

## Documentation (2)
- **D01 medium** `src/ellipticalGrid.h:15` EllipticalGrid — 12/28 public members undocumented: prolate (L15), getPos (L19), getB (L21), setB (L23), getEllA (L29), initNULL_CPU (L38), initNULL (L40), clear_CPU (L42), clear (L44), dump (L46), convertMagMapping (L51), init (L53).
- **D04 low** `src/ellipticalGrid.h:1` ellipticalGrid.h — no `\file` block: without it Doxygen documents none of the file's free functions.

## Tests (1)
- **T01 high** `src/ellipticalGrid.h:1` EllipticalGrid — no test file references EllipticalGrid (project test framework: gtest; installed: gtest, gtest_main, boost).

Next: `tu.py check` (compiler warnings), `tu.py tidy` (misc-const-correctness for locals, modernize-*), `doxy_check.py` (the real Doxygen warnings), `usages.py` before any signature change.
