# Audit: src/fluxtube.h + src/fluxtube.cpp

Score **64** (high 3 · medium 11 · low 27 · info 0) · classes: threadParameter, Fluxtube · public API documented 39% (17/43) · tests: none

Project conventions: build `make` (+CUDA) · C++20 · docs `qt` · guards `ifndef` · null `nullptr` · indent `mixed` · float alias `hcFloat` · errors `mixed (30 throw, 717 error returns)`

## Structure (6)
- **S01 high** `src/fluxtube.h:42` Fluxtube — rule of five incomplete: user-defined dtor; missing copy_assign/copy_ctor/move_assign/move_ctor (no move operations: every return/insert copies the owned buffers) — prefer the rule of zero (std::vector/unique_ptr members, then `= default` or nothing); otherwise declare all five.
- **S02 medium** `src/fluxtube.h:64` Fluxtube — constructor `Fluxtube(SphericalGrid &grid)` is callable with one argument and not `explicit`: `Fluxtube x = grid;` compiles silently.
- **S07 medium** `src/fluxtube.h:69` Fluxtube — two-phase initialisation (clear(), initNULL(), init(), init()): objects exist in a not-yet-initialised state and every path must remember to call clear(). Initialise in the constructor's initializer list / default member initializers, free in the destructor (RAII), and drop the public init/clear pair or make it private.
- **S08 low** `src/fluxtube.h:18` threadParameter — 4 fundamental/pointer member(s) without default member initializer (threadID, workID, fluxtube, threadRunning): `T x{};` / `T* p = nullptr;` makes every constructor safe by construction.
- **S09 low** `src/fluxtube.h:45` Fluxtube — 15 public data member(s) (numHeightLevels, numMaxMaglines, numMaglines, grid, maglineContainer, delPointStorage …) next to 18 member functions that maintain them: invariants cannot hold. Make them private with accessors — or, if this is a plain value type, say so in the class doc and keep it a struct. *(verify)*
- **S08 low** `src/fluxtube.h:51` Fluxtube — 9 fundamental/pointer member(s) without default member initializer (delPointStorage, triangulations, triangulationsValid, triangulationsVisible, area, flux, numMaxVisVertices, numMaxVisIndices …): `T x{};` / `T* p = nullptr;` makes every constructor safe by construction.

## Memory (8)
- **M01 high** `src/fluxtube.h:51` Fluxtube — owning raw pointer member(s): delPointStorage (hcSetStorage<DelPoint> *), triangulations (MaglineTriangulation **), triangulationsValid (bool *), triangulationsVisible (bool *), area (float *), flux (float *). Replace with std::vector / std::array / std::unique_ptr so copy, move and destruction are generated correctly.
- **M03 medium** `src/fluxtube.cpp:69` fluxtube.cpp — 10 call(s) to free (L69, L70, L77, L78 … (+6)): RAII owner instead.
- **M03 medium** `src/fluxtube.cpp:104` fluxtube.cpp — 15 call(s) to malloc (L104, L105, L108, L109 … (+11)): std::vector / std::make_unique.
- **M02 medium** `src/fluxtube.cpp:106` fluxtube.cpp — 15 `new` and 8 `delete` expression(s) (L106, L137, L154, L162, L163, L199 … (+17)): each is an ownership decision made by hand — std::vector / std::make_unique / std::array.
- **M04 low** `src/fluxtube.cpp:49` fluxtube.cpp — 31 use(s) of NULL: `nullptr` (L49, L67, L73, L90 … (+27)).
- **M03 low** `src/fluxtube.cpp:419` fluxtube.cpp — 1 call(s) to memcpy (L419): std::copy / assignment (memcpy on non-trivial types is UB).
- **M08 low** `src/fluxtube.h:25` threadParameter — 2 raw pointer parameter(s) in the public API (init(volatile _Atomic_word *threadRunning), init(Fluxtube *fluxtube)): document ownership and nullability, or use references / std::span / std::vector&.
- **M08 low** `src/fluxtube.h:73` Fluxtube — 5 raw pointer parameter(s) in the public API (init(Vec3D **poslines), init(Vec3D **maglines), init(uint *numSamples), threadEntryPoint(void *parameter), checkLevel(threadParam *parameter)): document ownership and nullability, or use references / std::span / std::vector&.

## Const-correctness (3)
- **C04 medium** `src/fluxtube.h:13` fluxtube.h — `#define maglineStepSize 10000000`: an untyped macro — `inline constexpr <type> maglineStepSize = 10000000;` (in a namespace, typed, scoped, debuggable).
- **C01 medium** `src/fluxtube.h:87` Fluxtube — 1 member function(s) look const-correct but are not declared const (verify each): edgeInsideFT (L87, body reads only).
- **C05 low** `src/fluxtube.h:77` Fluxtube — 7 function(s) whose result is the point of calling them lack `[[nodiscard]]` (isMaglinePartOfFluxtube, refineTriangulationLevel, appendMagline, expandFluxtube, edgeInsideFT, checkBoundaryVertex, isPointInsideFluxtube) — e.g. a dropped `bool` from an I/O function is a silent failure.

## Cleanup (19)
- **L13 medium** `src/fluxtube.cpp:825` fluxtube.cpp — exit() inside library code: return an error / throw so callers (and tests) can react (2, L825, L834).
- **L10 low** `src/fluxtube.cpp:30` Fluxtube::Fluxtube — 7 parameters: group them in a struct (options object).
- **L10 low** `src/fluxtube.cpp:127` Fluxtube::init — 6 parameters: group them in a struct (options object).
- **L04 low** `src/fluxtube.cpp:135` fluxtube.cpp — 24 write(s) to std streams outside dump/print functions (L135, L141, L144, L160, L194, L243 … (+18)): route errors through one logging function or return/throw them; library code should not decide where messages go.
- **L06 low** `src/fluxtube.cpp:169` fluxtube.cpp — marker: TODO: trouble
- **L09 low** `src/fluxtube.cpp:392` Fluxtube::expandFluxtube — 147-line function.
- **L05 low** `src/fluxtube.cpp:434` fluxtube.cpp — commented-out code L434–L435: delete it (git remembers).
- **L05 low** `src/fluxtube.cpp:451` fluxtube.cpp — commented-out code L451–L452: delete it (git remembers).
- **L05 low** `src/fluxtube.cpp:468` fluxtube.cpp — commented-out code L468–L469: delete it (git remembers).
- **L05 low** `src/fluxtube.cpp:496` fluxtube.cpp — commented-out code L496–L497: delete it (git remembers).
- **L05 low** `src/fluxtube.cpp:511` fluxtube.cpp — commented-out code L511–L512: delete it (git remembers).
- **L06 low** `src/fluxtube.cpp:516` fluxtube.cpp — marker: TODO: what does this do? -> remove
- **L11 low** `src/fluxtube.cpp:553` Fluxtube::checkBoundaryVertex — 3 bool parameters (edge0inFT, edge1inFT, edge2inFT): call sites read `f(true, false)`; an enum class per flag.
- **L05 low** `src/fluxtube.cpp:802` fluxtube.cpp — commented-out code L802–L803: delete it (git remembers).
- **L13 low** `src/fluxtube.cpp:852` fluxtube.cpp — sleep() (1, L852).
- **L05 low** `src/fluxtube.cpp:862` fluxtube.cpp — commented-out code L862–L863: delete it (git remembers).
- **L10 low** `src/fluxtube.h:65` Fluxtube::Fluxtube — 7 parameters: group them in a struct (options object).
- **L10 low** `src/fluxtube.h:73` Fluxtube::init — 6 parameters: group them in a struct (options object).
- **L11 low** `src/fluxtube.h:90` Fluxtube::checkBoundaryVertex — 3 bool parameters (edge0inFT, edge1inFT, edge2inFT).

## Documentation (4)
- **D01 medium** `src/fluxtube.h:16` threadParameter — class threadParameter has no Doxygen block: say what it models, its invariants, ownership and thread-safety.
- **D01 medium** `src/fluxtube.h:18` threadParameter — 7/7 public members undocumented: threadID (L18), workID (L19), fluxtube (L20), threadRunning (L21), threadParameter (L23), init (L25), set (L33).
- **D01 medium** `src/fluxtube.h:58` Fluxtube — 19/36 public members undocumented: numMaxVisVertices (L58), numMaxVisIndices (L59), runningMutex (L61), numRunningThreads (L62), Fluxtube (L64), Fluxtube (L65), ~Fluxtube (L67), clear (L69), initNULL (L70), init (L71), initFromContainer (L72), init (L73) ….
- **D04 low** `src/fluxtube.h:1` fluxtube.h — no `\file` block: without it Doxygen documents none of the file's free functions.

## Tests (1)
- **T01 high** `src/fluxtube.h:1` threadParameter, Fluxtube — no test file references threadParameter, Fluxtube (project test framework: gtest; installed: gtest, gtest_main, boost).

Next: `tu.py check` (compiler warnings), `tu.py tidy` (misc-const-correctness for locals, modernize-*), `doxy_check.py` (the real Doxygen warnings), `usages.py` before any signature change.
