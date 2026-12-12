# Audit: src/DPFSSsolution.h + src/DPFSSsolution.cpp

Score **53** (high 1 · medium 16 · low 16 · info 1) · classes: DGrid, DPFSSsolution · public API documented 64% (24/37) · tests: tests/test_euv.cpp:200

Project conventions: build `make` (+CUDA) · C++20 · docs `qt` · guards `ifndef` · null `mixed` · indent `mixed` · float alias `hcFloat` · errors `mixed (30 throw, 691 error returns)`

## Structure (11)
- **S01 medium** `src/DPFSSsolution.h:12` DGrid — rule of five incomplete: user-defined dtor; missing move_assign/move_ctor — the class owns no resource: remove or `= default` the user-provided ones so copy and move are generated (rule of zero).
- **S02 medium** `src/DPFSSsolution.h:23` DGrid — constructor `DGrid(LaplaceSolver &solverIn)` is callable with one argument and not `explicit`: `DGrid x = solverIn;` compiles silently.
- **S07 medium** `src/DPFSSsolution.h:32` DGrid — two-phase initialisation (initNULL(), clear(), init()): objects exist in a not-yet-initialised state and every path must remember to call clear(). Initialise in the constructor's initializer list / default member initializers, free in the destructor (RAII), and drop the public init/clear pair or make it private.
- **S01 medium** `src/DPFSSsolution.h:66` DPFSSsolution — rule of five incomplete: user-defined copy_ctor/dtor; missing move_assign/move_ctor (no move operations: every return/insert copies the owned buffers) — prefer the rule of zero (std::vector/unique_ptr members, then `= default` or nothing); otherwise declare all five.
- **S02 medium** `src/DPFSSsolution.h:86` DPFSSsolution — constructor `DPFSSsolution(hcPlanet &sun_new_in)` is callable with one argument and not `explicit`: `DPFSSsolution x = sun_new_in;` compiles silently.
- **S07 medium** `src/DPFSSsolution.h:122` DPFSSsolution — two-phase initialisation (initNULL(), clear(), init()): objects exist in a not-yet-initialised state and every path must remember to call clear(). Initialise in the constructor's initializer list / default member initializers, free in the destructor (RAII), and drop the public init/clear pair or make it private.
- **S09 low** `src/DPFSSsolution.h:15` DGrid — 1 public data member(s) (solver) next to 8 member functions that maintain them: invariants cannot hold. Make them private with accessors — or, if this is a plain value type, say so in the class doc and keep it a struct. *(verify)*
- **S01 low** `src/DPFSSsolution.h:26` DGrid — empty user-provided destructor: it suppresses implicit move operations — `= default` or remove it.
- **S08 low** `src/DPFSSsolution.h:55` DGrid — 2 fundamental/pointer member(s) without default member initializer (radial, slice): `T x{};` / `T* p = nullptr;` makes every constructor safe by construction.
- **S09 low** `src/DPFSSsolution.h:69` DPFSSsolution — 6 public data member(s) (sun, dGrid, dSurfaceShape, sunTexPtr, invMap, forwMap) next to 17 member functions that maintain them: invariants cannot hold. Make them private with accessors — or, if this is a plain value type, say so in the class doc and keep it a struct. *(verify)*
- **S08 low** `src/DPFSSsolution.h:72` DPFSSsolution — 4 fundamental/pointer member(s) without default member initializer (dGrid, sunTexPtr, invMap, forwMap): `T x{};` / `T* p = nullptr;` makes every constructor safe by construction.

## Memory (3)
- **M01 high** `src/DPFSSsolution.h:72` DPFSSsolution — owning raw pointer member(s): dGrid (DGrid *), invMap (DMagMapping *), forwMap (DMagMapping *). Replace with std::vector / std::array / std::unique_ptr so copy, move and destruction are generated correctly.
- **M02 medium** `src/DPFSSsolution.cpp:73` DPFSSsolution.cpp — 10 `new` and 5 `delete` expression(s) (L73, L85, L102, L117, L215, L216 … (+9)): each is an ownership decision made by hand — std::vector / std::make_unique / std::array.
- **M04 low** `src/DPFSSsolution.cpp:197` DPFSSsolution.cpp — 6 use(s) of NULL: `nullptr` (L197, L198, L199, L268 … (+2)).

## Const-correctness (7)
- **C04 medium** `src/DPFSSsolution.cpp:225` DPFSSsolution.cpp — `#define visMagLinesNumTheta 15`: an untyped macro — `inline constexpr <type> visMagLinesNumTheta = 15;` (in a namespace, typed, scoped, debuggable).
- **C04 medium** `src/DPFSSsolution.cpp:226` DPFSSsolution.cpp — `#define visMagLinesNumPhi 30`: an untyped macro — `inline constexpr <type> visMagLinesNumPhi = 30;` (in a namespace, typed, scoped, debuggable).
- **C04 medium** `src/DPFSSsolution.cpp:227` DPFSSsolution.cpp — `#define visMagMaxSinLat 14.5/15.5`: an untyped macro — `inline constexpr <type> visMagMaxSinLat = 14.5/15.5;` (in a namespace, typed, scoped, debuggable).
- **C01 medium** `src/DPFSSsolution.h:40` DGrid — 3 member function(s) look const-correct but are not declared const (verify each): isVisible (L40, body reads only), getRadial (L43, body reads only), getSlice (L46, body reads only).
- **C01 medium** `src/DPFSSsolution.h:95` DPFSSsolution — 1 member function(s) look const-correct but are not declared const (verify each): solutionComputed (L95, body reads only).
- **C05 low** `src/DPFSSsolution.h:40` DGrid — 2 function(s) whose result is the point of calling them lack `[[nodiscard]]` (isVisible, getRadial) — e.g. a dropped `bool` from an I/O function is a silent failure.
- **C05 low** `src/DPFSSsolution.h:95` DPFSSsolution — 5 function(s) whose result is the point of calling them lack `[[nodiscard]]` (solutionComputed, loadPhotBoundary, loadPrecomputed, createInvMapping, createForwMapping) — e.g. a dropped `bool` from an I/O function is a silent failure.

## Cleanup (7)
- **L04 low** `src/DPFSSsolution.cpp:68` DPFSSsolution.cpp — 8 write(s) to std streams outside dump/print functions (L68, L96, L299, L331, L351, L367 … (+2)): route errors through one logging function or return/throw them; library code should not decide where messages go.
- **L05 low** `src/DPFSSsolution.cpp:160` DPFSSsolution.cpp — commented-out code L160–L161: delete it (git remembers).
- **L06 low** `src/DPFSSsolution.cpp:238` DPFSSsolution.cpp — marker: TODO: the following makes problems if maps have been stored using hcFloat=float and now it is double
- **L06 low** `src/DPFSSsolution.cpp:317` DPFSSsolution.cpp — marker: TODO
- **L06 low** `src/DPFSSsolution.cpp:392` DPFSSsolution.cpp — marker: TODO: for float image data, set this true
- **L05 low** `src/DPFSSsolution.cpp:401` DPFSSsolution.cpp — commented-out code L401–L402: delete it (git remembers).
- **L01 info** `src/DPFSSsolution.cpp:6` DPFSSsolution.cpp — `using namespace std` at file scope in a source file (acceptable; keep it out of headers).

## Documentation (6)
- **D01 medium** `src/DPFSSsolution.h:12` DGrid — class DGrid has no Doxygen block: say what it models, its invariants, ownership and thread-safety.
- **D01 medium** `src/DPFSSsolution.h:15` DGrid — 3/11 public members undocumented: solver (L15), initNULL (L32), clear (L33).
- **D01 medium** `src/DPFSSsolution.h:66` DPFSSsolution — class DPFSSsolution has no Doxygen block: say what it models, its invariants, ownership and thread-safety.
- **D01 medium** `src/DPFSSsolution.h:116` DPFSSsolution — 10/26 public members undocumented: appendObjectsToScene (L116), initDrawables (L118), dump (L120), initNULL (L122), clear (L123), init (L124), removeObjectsFromScene (L127), extractObjectsFromScene (L128), appendPhotosphereTexture (L129), removeTextureFromSun (L130).
- **D04 low** `src/DPFSSsolution.h:1` DPFSSsolution.h — no `\file` block: without it Doxygen documents none of the file's free functions.
- **D02 low** `src/DPFSSsolution.h:58` DGrid — 3 non-public member(s) undocumented.

Next: `tu.py check` (compiler warnings), `tu.py tidy` (misc-const-correctness for locals, modernize-*), `doxy_check.py` (the real Doxygen warnings), `usages.py` before any signature change.
