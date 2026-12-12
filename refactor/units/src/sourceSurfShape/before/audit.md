# Audit: src/sourceSurfShape.h + src/sourceSurfShape.cpp

Score **78** (high 2 · medium 18 · low 32 · info 0) · classes: PFSS_surfaceShape, PFSS_ellipsoidShape, PFSS_sphericalShape · public API documented 16% (6/36) · tests: none

Project conventions: build `make` (+CUDA) · C++20 · docs `qt` · guards `ifndef` · null `mixed` · indent `mixed` · float alias `hcFloat` · errors `mixed (29 throw, 664 error returns)`

## Structure (20)
- **S01 medium** `src/sourceSurfShape.h:9` PFSS_surfaceShape — rule of five incomplete: user-defined copy_assign/copy_ctor/dtor; missing move_assign/move_ctor (no move operations: every return/insert copies the owned buffers) — prefer the rule of zero (std::vector/unique_ptr members, then `= default` or nothing); otherwise declare all five.
- **S02 medium** `src/sourceSurfShape.h:20` PFSS_surfaceShape — constructor `PFSS_surfaceShape(SphericalGrid *grid)` is callable with one argument and not `explicit`: `PFSS_surfaceShape x = grid;` compiles silently.
- **S07 medium** `src/sourceSurfShape.h:25` PFSS_surfaceShape — two-phase initialisation (initNULL(), clear(), init()): objects exist in a not-yet-initialised state and every path must remember to call clear(). Initialise in the constructor's initializer list / default member initializers, free in the destructor (RAII), and drop the public init/clear pair or make it private.
- **S01 medium** `src/sourceSurfShape.h:44` PFSS_ellipsoidShape — rule of five incomplete: user-defined copy_assign/copy_ctor/dtor; missing move_assign/move_ctor — the class owns no resource: remove or `= default` the user-provided ones so copy and move are generated (rule of zero).
- **S07 medium** `src/sourceSurfShape.h:56` PFSS_ellipsoidShape — two-phase initialisation (init(), initNULL()): objects exist in a not-yet-initialised state and every path must remember to call clear(). Initialise in the constructor's initializer list / default member initializers, free in the destructor (RAII), and drop the public init/clear pair or make it private.
- **S01 medium** `src/sourceSurfShape.h:66` PFSS_sphericalShape — rule of five incomplete: user-defined copy_assign/copy_ctor/dtor; missing move_assign/move_ctor — the class owns no resource: remove or `= default` the user-provided ones so copy and move are generated (rule of zero).
- **S07 medium** `src/sourceSurfShape.h:78` PFSS_sphericalShape — two-phase initialisation (init(), initNULL()): objects exist in a not-yet-initialised state and every path must remember to call clear(). Initialise in the constructor's initializer list / default member initializers, free in the destructor (RAII), and drop the public init/clear pair or make it private.
- **S08 low** `src/sourceSurfShape.h:12` PFSS_surfaceShape — 3 fundamental/pointer member(s) without default member initializer (shapeID, surfaceShapeLookup, grid): `T x{};` / `T* p = nullptr;` makes every constructor safe by construction.
- **S09 low** `src/sourceSurfShape.h:12` PFSS_surfaceShape — 3 public data member(s) (shapeID, surfaceShapeLookup, grid) next to 8 member functions that maintain them: invariants cannot hold. Make them private with accessors — or, if this is a plain value type, say so in the class doc and keep it a struct. *(verify)*
- **S06 low** `src/sourceSurfShape.h:16` PFSS_surfaceShape — 2 virtual function(s) in a derived class without `override` (isInside, dump): verify which ones override a base member and mark them.
- **S04 low** `src/sourceSurfShape.h:19` PFSS_surfaceShape — copy constructor delegates to operator=: the assignment must then cope with an unconstructed object. Initialise members in the initializer list instead.
- **S04 low** `src/sourceSurfShape.h:23` PFSS_surfaceShape — copy assignment is hand-written over owning pointers: copy-and-swap (or value members) gives the strong exception guarantee for free.
- **S08 low** `src/sourceSurfShape.h:47` PFSS_ellipsoidShape — 3 fundamental/pointer member(s) without default member initializer (a2, b2, c2): `T x{};` / `T* p = nullptr;` makes every constructor safe by construction.
- **S09 low** `src/sourceSurfShape.h:47` PFSS_ellipsoidShape — 3 public data member(s) (a2, b2, c2) next to 3 member functions that maintain them: invariants cannot hold. Make them private with accessors — or, if this is a plain value type, say so in the class doc and keep it a struct. *(verify)*
- **S01 low** `src/sourceSurfShape.h:52` PFSS_ellipsoidShape — empty user-provided destructor: it suppresses implicit move operations — `= default` or remove it.
- **S06 low** `src/sourceSurfShape.h:57` PFSS_ellipsoidShape — 2 virtual function(s) in a derived class without `override` (isInside, dump): verify which ones override a base member and mark them.
- **S08 low** `src/sourceSurfShape.h:69` PFSS_sphericalShape — 1 fundamental/pointer member(s) without default member initializer (radius): `T x{};` / `T* p = nullptr;` makes every constructor safe by construction.
- **S09 low** `src/sourceSurfShape.h:69` PFSS_sphericalShape — 1 public data member(s) (radius) next to 3 member functions that maintain them: invariants cannot hold. Make them private with accessors — or, if this is a plain value type, say so in the class doc and keep it a struct. *(verify)*
- **S01 low** `src/sourceSurfShape.h:74` PFSS_sphericalShape — empty user-provided destructor: it suppresses implicit move operations — `= default` or remove it.
- **S06 low** `src/sourceSurfShape.h:79` PFSS_sphericalShape — 2 virtual function(s) in a derived class without `override` (isInside, dump): verify which ones override a base member and mark them.

## Memory (8)
- **M01 high** `src/sourceSurfShape.h:13` PFSS_surfaceShape — owning raw pointer member(s): surfaceShapeLookup (uint *). Replace with std::vector / std::array / std::unique_ptr so copy, move and destruction are generated correctly.
- **M03 medium** `src/sourceSurfShape.cpp:78` sourceSurfShape.cpp — 3 call(s) to free (L78, L99, L599): RAII owner instead.
- **M03 medium** `src/sourceSurfShape.cpp:101` sourceSurfShape.cpp — 2 call(s) to malloc (L101, L420): std::vector / std::make_unique.
- **M02 medium** `src/sourceSurfShape.cpp:419` sourceSurfShape.cpp — 5 `new` and 2 `delete` expression(s) (L419, L421, L573, L574, L587, L598 … (+1)): each is an ownership decision made by hand — std::vector / std::make_unique / std::array.
- **M04 low** `src/sourceSurfShape.cpp:69` sourceSurfShape.cpp — 4 use(s) of NULL: `nullptr` (L69, L70, L77, L98).
- **M08 low** `src/sourceSurfShape.h:27` PFSS_surfaceShape — 2 raw pointer parameter(s) in the public API (init(SphericalGrid *grid), create3Dmodel(uint *lu)): document ownership and nullability, or use references / std::span / std::vector&.
- **M08 low** `src/sourceSurfShape.h:56` PFSS_ellipsoidShape — 1 raw pointer parameter(s) in the public API (init(SphericalGrid *grid)): document ownership and nullability, or use references / std::span / std::vector&.
- **M08 low** `src/sourceSurfShape.h:78` PFSS_sphericalShape — 1 raw pointer parameter(s) in the public API (init(SphericalGrid *grid)): document ownership and nullability, or use references / std::span / std::vector&.

## Const-correctness (4)
- **C01 medium** `src/sourceSurfShape.h:29` PFSS_surfaceShape — 1 member function(s) look const-correct but are not declared const (verify each): interpolateVertexPositionOnEdge (L29, body reads only).
- **C05 low** `src/sourceSurfShape.h:16` PFSS_surfaceShape — 1 function(s) whose result is the point of calling them lack `[[nodiscard]]` (isInside) — e.g. a dropped `bool` from an I/O function is a silent failure.
- **C05 low** `src/sourceSurfShape.h:57` PFSS_ellipsoidShape — 1 function(s) whose result is the point of calling them lack `[[nodiscard]]` (isInside) — e.g. a dropped `bool` from an I/O function is a silent failure.
- **C05 low** `src/sourceSurfShape.h:79` PFSS_sphericalShape — 1 function(s) whose result is the point of calling them lack `[[nodiscard]]` (isInside) — e.g. a dropped `bool` from an I/O function is a silent failure.

## Cleanup (9)
- **L09 medium** `src/sourceSurfShape.cpp:118` PFSS_surfaceShape::create3Dmodel — 484-line function: extract the phases into named helpers (only with the characterization tests green).
- **L04 low** `src/sourceSurfShape.cpp:59` sourceSurfShape.cpp — 3 write(s) to std streams outside dump/print functions (L59, L62, L64): route errors through one logging function or return/throw them; library code should not decide where messages go.
- **L05 low** `src/sourceSurfShape.cpp:542` sourceSurfShape.cpp — commented-out code L542–L543: delete it (git remembers).
- **L06 low** `src/sourceSurfShape.cpp:578` sourceSurfShape.cpp — marker: TODO: take a good look here, this seems to be wrong
- **L06 low** `src/sourceSurfShape.cpp:606` sourceSurfShape.cpp — marker: TODO!\n");
- **L06 low** `src/sourceSurfShape.cpp:682` sourceSurfShape.cpp — marker: TODO!\n");
- **L06 low** `src/sourceSurfShape.cpp:743` sourceSurfShape.cpp — marker: TODO!\n");
- **L06 low** `src/sourceSurfShape.h:16` sourceSurfShape.h — marker: TODO: private?
- **L06 low** `src/sourceSurfShape.h:35` sourceSurfShape.h — marker: TODO: move outside of class                                             */

## Documentation (10)
- **D01 medium** `src/sourceSurfShape.h:9` PFSS_surfaceShape — class PFSS_surfaceShape has no Doxygen block: say what it models, its invariants, ownership and thread-safety.
- **D01 medium** `src/sourceSurfShape.h:16` PFSS_surfaceShape — 10/16 public members undocumented: isInside (L16), PFSS_surfaceShape (L20), ~PFSS_surfaceShape (L21), operator= (L23), initNULL (L25), clear (L26), init (L27), interpolateVertexPositionOnEdge (L29), create3Dmodel (L34), dump (L37).
- **D01 medium** `src/sourceSurfShape.h:44` PFSS_ellipsoidShape — class PFSS_ellipsoidShape has no Doxygen block: say what it models, its invariants, ownership and thread-safety.
- **D01 medium** `src/sourceSurfShape.h:47` PFSS_ellipsoidShape — 11/11 public members undocumented: a2 (L47), b2 (L47), c2 (L47), PFSS_ellipsoidShape (L49), PFSS_ellipsoidShape (L50), PFSS_ellipsoidShape (L51), ~PFSS_ellipsoidShape (L52), operator= (L54), init (L56), isInside (L57), dump (L59).
- **D01 medium** `src/sourceSurfShape.h:66` PFSS_sphericalShape — class PFSS_sphericalShape has no Doxygen block: say what it models, its invariants, ownership and thread-safety.
- **D01 medium** `src/sourceSurfShape.h:69` PFSS_sphericalShape — 9/9 public members undocumented: radius (L69), PFSS_sphericalShape (L71), PFSS_sphericalShape (L72), PFSS_sphericalShape (L73), ~PFSS_sphericalShape (L74), operator= (L76), init (L78), isInside (L79), dump (L81).
- **D04 low** `src/sourceSurfShape.h:1` sourceSurfShape.h — no `\file` block: without it Doxygen documents none of the file's free functions.
- **D02 low** `src/sourceSurfShape.h:41` PFSS_surfaceShape — 1 non-public member(s) undocumented.
- **D02 low** `src/sourceSurfShape.h:63` PFSS_ellipsoidShape — 1 non-public member(s) undocumented.
- **D02 low** `src/sourceSurfShape.h:85` PFSS_sphericalShape — 1 non-public member(s) undocumented.

## Tests (1)
- **T01 high** `src/sourceSurfShape.h:1` PFSS_surfaceShape, PFSS_ellipsoidShape, PFSS_sphericalShape — no test file references PFSS_surfaceShape, PFSS_ellipsoidShape, PFSS_sphericalShape (project test framework: gtest; installed: gtest, gtest_main, boost).

Next: `tu.py check` (compiler warnings), `tu.py tidy` (misc-const-correctness for locals, modernize-*), `doxy_check.py` (the real Doxygen warnings), `usages.py` before any signature change.
