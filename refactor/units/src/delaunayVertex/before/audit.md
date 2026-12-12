# Audit: src/delaunayVertex.h + src/delaunayVertex.cpp

Score **58** (high 1 · medium 17 · low 19 · info 0) · classes: DelVert, DelVertPayload, DelVertPayloadMag · public API documented 49% (29/59) · tests: tests/support/globals.cpp:21

Project conventions: build `make` (+CUDA) · C++20 · docs `qt` · guards `ifndef` · null `nullptr` · indent `mixed` · float alias `hcFloat` · errors `mixed (30 throw, 694 error returns)`

## Structure (16)
- **S01 medium** `src/delaunayVertex.h:23` DelVert — rule of five incomplete: user-defined copy_assign/copy_ctor/dtor; missing move_assign/move_ctor (no move operations: every return/insert copies the owned buffers) — prefer the rule of zero (std::vector/unique_ptr members, then `= default` or nothing); otherwise declare all five.
- **S07 medium** `src/delaunayVertex.h:58` DelVert — two-phase initialisation (clear(), initNULL()): objects exist in a not-yet-initialised state and every path must remember to call clear(). Initialise in the constructor's initializer list / default member initializers, free in the destructor (RAII), and drop the public init/clear pair or make it private.
- **S01 medium** `src/delaunayVertex.h:122` DelVertPayload — rule of five incomplete: user-defined copy_ctor; missing copy_assign/dtor/move_assign/move_ctor — the class owns no resource: remove or `= default` the user-provided ones so copy and move are generated (rule of zero).
- **S05 medium** `src/delaunayVertex.h:122` DelVertPayload — class has virtual functions / derived classes but no destructor: declare `virtual ~DelVertPayload() = default;` (or make it protected non-virtual).
- **S02 medium** `src/delaunayVertex.h:127` DelVertPayload — constructor `DelVertPayload(DelVert *parent)` is callable with one argument and not `explicit`: `DelVertPayload x = parent;` compiles silently.
- **S01 medium** `src/delaunayVertex.h:133` DelVertPayloadMag — rule of five incomplete: user-defined copy_ctor; missing copy_assign/dtor/move_assign/move_ctor — the class owns no resource: remove or `= default` the user-provided ones so copy and move are generated (rule of zero).
- **S02 medium** `src/delaunayVertex.h:140` DelVertPayloadMag — constructor `DelVertPayloadMag(DelVert *parent)` is callable with one argument and not `explicit`: `DelVertPayloadMag x = parent;` compiles silently.
- **S10 low** `src/delaunayVertex.h:26` DelVert — mutable static data (idCounter): global state that tests cannot isolate and that needs explicit init/clear calls. Prefer an instance passed in, a function-local static, or `static constexpr` for constants.
- **S08 low** `src/delaunayVertex.h:27` DelVert — 16 fundamental/pointer member(s) without default member initializer (id, radius, circumRadius, flatness, area, point0, point1, point2 …): `T x{};` / `T* p = nullptr;` makes every constructor safe by construction.
- **S09 low** `src/delaunayVertex.h:27` DelVert — 16 public data member(s) (id, radius, circumRadius, flatness, area, point0 …) next to 24 member functions that maintain them: invariants cannot hold. Make them private with accessors — or, if this is a plain value type, say so in the class doc and keep it a struct. *(verify)*
- **S04 low** `src/delaunayVertex.h:56` DelVert — copy assignment is hand-written over owning pointers: copy-and-swap (or value members) gives the strong exception guarantee for free.
- **S08 low** `src/delaunayVertex.h:125` DelVertPayload — 1 fundamental/pointer member(s) without default member initializer (parent): `T x{};` / `T* p = nullptr;` makes every constructor safe by construction.
- **S09 low** `src/delaunayVertex.h:125` DelVertPayload — 1 public data member(s) (parent) next to 1 member functions that maintain them: invariants cannot hold. Make them private with accessors — or, if this is a plain value type, say so in the class doc and keep it a struct. *(verify)*
- **S08 low** `src/delaunayVertex.h:136` DelVertPayloadMag — 2 fundamental/pointer member(s) without default member initializer (isPartOfFluxube, flux): `T x{};` / `T* p = nullptr;` makes every constructor safe by construction.
- **S09 low** `src/delaunayVertex.h:136` DelVertPayloadMag — 3 public data member(s) (isPartOfFluxube, meanMagVec, flux) next to 4 member functions that maintain them: invariants cannot hold. Make them private with accessors — or, if this is a plain value type, say so in the class doc and keep it a struct. *(verify)*
- **S06 low** `src/delaunayVertex.h:143` DelVertPayloadMag — 1 virtual function(s) in a derived class without `override` (clone): verify which ones override a base member and mark them.

## Memory (6)
- **M01 high** `src/delaunayVertex.h:49` DelVert — owning raw pointer member(s): payload (DelVertPayload *). Replace with std::vector / std::array / std::unique_ptr so copy, move and destruction are generated correctly.
- **M02 medium** `src/delaunayVertex.cpp:36` delaunayVertex.cpp — 1 `new` and 1 `delete` expression(s) (L36, L104): each is an ownership decision made by hand — std::vector / std::make_unique / std::array.
- **M05 medium** `src/delaunayVertex.cpp:67` delaunayVertex.cpp — 4 C-style cast(s) (L67, L131, L569, L638): static_cast / narrowing made visible; a cast in numeric code often hides a type choice. *(verify)*
- **M02 medium** `src/delaunayVertex.h:130` delaunayVertex.h — 2 `new` and 0 `delete` expression(s) (L130, L143): each is an ownership decision made by hand — std::vector / std::make_unique / std::array.
- **M04 low** `src/delaunayVertex.cpp:34` delaunayVertex.cpp — 19 use(s) of NULL: `nullptr` (L34, L51, L52, L53 … (+15)).
- **M08 low** `src/delaunayVertex.h:70` DelVert — 13 raw pointer parameter(s) in the public API (setNeighbor(DelVert *other), createDeletionList(DelVert **list), isOnList(DelVert **list), getPointsToTriangulate(DelPoint **list), getPointsToTriangulate(DelPoint *&point1) …): document ownership and nullability, or use references / std::span / std::vector&.

## Const-correctness (2)
- **C01 medium** `src/delaunayVertex.h:61` DelVert — 8 member function(s) look const-correct but are not declared const (verify each): hasMember (L61, body reads only), shareEdge (L67, body reads only), isNeighborOf (L73, body reads only), isEdgeLeftOfPoint (L81, body reads only), isOnList (L87, body reads only), getBarycenter (L92, body reads only), dump (L112, body reads only), dumpToFile (L114, body reads only).
- **C05 low** `src/delaunayVertex.h:61` DelVert — 9 function(s) whose result is the point of calling them lack `[[nodiscard]]` (hasMember, isPointInCircumSphere, shareEdge, setNeighbor, isNeighborOf, isOnBoundary, isEdgeLeftOfPoint, isOnList …) — e.g. a dropped `bool` from an I/O function is a silent failure.

## Cleanup (7)
- **L13 medium** `src/delaunayVertex.cpp:227` delaunayVertex.cpp — exit() inside library code: return an error / throw so callers (and tests) can react (2, L227, L241).
- **L04 low** `src/delaunayVertex.cpp:17` delaunayVertex.cpp — 19 write(s) to std streams outside dump/print functions (L17, L22, L76, L77, L78, L91 … (+13)): route errors through one logging function or return/throw them; library code should not decide where messages go.
- **L05 low** `src/delaunayVertex.cpp:57` delaunayVertex.cpp — commented-out code L57–L60: delete it (git remembers).
- **L06 low** `src/delaunayVertex.cpp:96` delaunayVertex.cpp — marker: TODO: real assignment
- **L05 low** `src/delaunayVertex.cpp:577` delaunayVertex.cpp — commented-out code L577–L579: delete it (git remembers).
- **L05 low** `src/delaunayVertex.cpp:644` delaunayVertex.cpp — commented-out code L644–L646: delete it (git remembers).
- **L05 low** `src/delaunayVertex.cpp:655` delaunayVertex.cpp — commented-out code L655–L656: delete it (git remembers).

## Documentation (6)
- **D01 medium** `src/delaunayVertex.h:26` DelVert — 17/46 public members undocumented: idCounter (L26), retriangulated1 (L44), retriangulated2 (L45), marked (L47), DelVert (L51), DelVert (L52), DelVert (L53), ~DelVert (L54), operator= (L56), clear (L58), initNULL (L59), sortPoints (L76) ….
- **D01 medium** `src/delaunayVertex.h:122` DelVertPayload — class DelVertPayload has no Doxygen block: say what it models, its invariants, ownership and thread-safety.
- **D01 medium** `src/delaunayVertex.h:125` DelVertPayload — 4/4 public members undocumented: parent (L125), DelVertPayload (L127), DelVertPayload (L128), clone (L130).
- **D01 medium** `src/delaunayVertex.h:133` DelVertPayloadMag — class DelVertPayloadMag has no Doxygen block: say what it models, its invariants, ownership and thread-safety.
- **D01 medium** `src/delaunayVertex.h:136` DelVertPayloadMag — 9/9 public members undocumented: isPartOfFluxube (L136), meanMagVec (L137), flux (L138), DelVertPayloadMag (L140), DelVertPayloadMag (L141), clone (L143), clear (L145), getMeanVec (L146), getFlux (L147).
- **D04 low** `src/delaunayVertex.h:1` delaunayVertex.h — no `\file` block: without it Doxygen documents none of the file's free functions.

Next: `tu.py check` (compiler warnings), `tu.py tidy` (misc-const-correctness for locals, modernize-*), `doxy_check.py` (the real Doxygen warnings), `usages.py` before any signature change.
