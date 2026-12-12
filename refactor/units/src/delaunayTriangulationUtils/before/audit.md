# Audit: src/delaunayTriangulationUtils.h + src/delaunayTriangulationUtils.cpp

Score **64** (high 2 · medium 16 · low 22 · info 0) · classes: DelPoint, DelPointPr, DelPointPayload, DelPointPayloadMag · public API documented 33% (15/45) · tests: tests/support/globals.cpp:49

Project conventions: build `make` (+CUDA) · C++20 · docs `qt` · guards `ifndef` · null `mixed` · indent `mixed` · float alias `hcFloat` · errors `mixed (30 throw, 694 error returns)`

## Structure (18)
- **S01 high** `src/delaunayTriangulationUtils.h:19` DelPoint — rule of five incomplete: user-defined copy_ctor/dtor; missing copy_assign/move_assign/move_ctor (no move operations: every return/insert copies the owned buffers) — prefer the rule of zero (std::vector/unique_ptr members, then `= default` or nothing); otherwise declare all five.
- **S02 medium** `src/delaunayTriangulationUtils.h:34` DelPoint — constructor `DelPoint(Vec3D *pos)` is callable with one argument and not `explicit`: `DelPoint x = pos;` compiles silently.
- **S07 medium** `src/delaunayTriangulationUtils.h:37` DelPoint — two-phase initialisation (init(), clear(), initNULL()): objects exist in a not-yet-initialised state and every path must remember to call clear(). Initialise in the constructor's initializer list / default member initializers, free in the destructor (RAII), and drop the public init/clear pair or make it private.
- **S01 medium** `src/delaunayTriangulationUtils.h:64` DelPointPr — rule of five incomplete: user-defined copy_assign/copy_ctor; missing dtor/move_assign/move_ctor — the class owns no resource: remove or `= default` the user-provided ones so copy and move are generated (rule of zero).
- **S01 medium** `src/delaunayTriangulationUtils.h:82` DelPointPayload — rule of five incomplete: user-defined copy_ctor; missing copy_assign/dtor/move_assign/move_ctor — the class owns no resource: remove or `= default` the user-provided ones so copy and move are generated (rule of zero).
- **S05 medium** `src/delaunayTriangulationUtils.h:82` DelPointPayload — class has virtual functions / derived classes but no destructor: declare `virtual ~DelPointPayload() = default;` (or make it protected non-virtual).
- **S02 medium** `src/delaunayTriangulationUtils.h:87` DelPointPayload — constructor `DelPointPayload(DelPoint *parent)` is callable with one argument and not `explicit`: `DelPointPayload x = parent;` compiles silently.
- **S01 medium** `src/delaunayTriangulationUtils.h:95` DelPointPayloadMag — rule of five incomplete: user-defined copy_ctor; missing copy_assign/dtor/move_assign/move_ctor — the class owns no resource: remove or `= default` the user-provided ones so copy and move are generated (rule of zero).
- **S10 low** `src/delaunayTriangulationUtils.h:22` DelPoint — mutable static data (idCounter): global state that tests cannot isolate and that needs explicit init/clear calls. Prefer an instance passed in, a function-local static, or `static constexpr` for constants.
- **S08 low** `src/delaunayTriangulationUtils.h:23` DelPoint — 3 fundamental/pointer member(s) without default member initializer (id, radius, payload): `T x{};` / `T* p = nullptr;` makes every constructor safe by construction.
- **S09 low** `src/delaunayTriangulationUtils.h:23` DelPoint — 5 public data member(s) (id, radius, coordsSpher, coordsCart, payload) next to 11 member functions that maintain them: invariants cannot hold. Make them private with accessors — or, if this is a plain value type, say so in the class doc and keep it a struct. *(verify)*
- **S08 low** `src/delaunayTriangulationUtils.h:67` DelPointPr — 2 fundamental/pointer member(s) without default member initializer (parent, projection): `T x{};` / `T* p = nullptr;` makes every constructor safe by construction.
- **S09 low** `src/delaunayTriangulationUtils.h:67` DelPointPr — 3 public data member(s) (parent, projection, planarPos) next to 1 member functions that maintain them: invariants cannot hold. Make them private with accessors — or, if this is a plain value type, say so in the class doc and keep it a struct. *(verify)*
- **S08 low** `src/delaunayTriangulationUtils.h:85` DelPointPayload — 1 fundamental/pointer member(s) without default member initializer (parent): `T x{};` / `T* p = nullptr;` makes every constructor safe by construction.
- **S09 low** `src/delaunayTriangulationUtils.h:85` DelPointPayload — 1 public data member(s) (parent) next to 1 member functions that maintain them: invariants cannot hold. Make them private with accessors — or, if this is a plain value type, say so in the class doc and keep it a struct. *(verify)*
- **S09 low** `src/delaunayTriangulationUtils.h:98` DelPointPayloadMag — 5 public data member(s) (magVec, magline, fte, swspeed, magFieldStrength) next to 2 member functions that maintain them: invariants cannot hold. Make them private with accessors — or, if this is a plain value type, say so in the class doc and keep it a struct. *(verify)*
- **S08 low** `src/delaunayTriangulationUtils.h:99` DelPointPayloadMag — 4 fundamental/pointer member(s) without default member initializer (magline, fte, swspeed, magFieldStrength): `T x{};` / `T* p = nullptr;` makes every constructor safe by construction.
- **S06 low** `src/delaunayTriangulationUtils.h:107` DelPointPayloadMag — 1 virtual function(s) in a derived class without `override` (clone): verify which ones override a base member and mark them.

## Memory (6)
- **M01 high** `src/delaunayTriangulationUtils.h:28` DelPoint — owning raw pointer member(s): payload (DelPointPayload *). Replace with std::vector / std::array / std::unique_ptr so copy, move and destruction are generated correctly.
- **M02 medium** `src/delaunayTriangulationUtils.cpp:40` delaunayTriangulationUtils.cpp — 3 `new` and 1 `delete` expression(s) (L40, L42, L51, L70): each is an ownership decision made by hand — std::vector / std::make_unique / std::array.
- **M02 medium** `src/delaunayTriangulationUtils.h:90` delaunayTriangulationUtils.h — 2 `new` and 0 `delete` expression(s) (L90, L107): each is an ownership decision made by hand — std::vector / std::make_unique / std::array.
- **M04 low** `src/delaunayTriangulationUtils.cpp:59` delaunayTriangulationUtils.cpp — 7 use(s) of NULL: `nullptr` (L59, L69, L77, L96 … (+3)).
- **M05 low** `src/delaunayTriangulationUtils.cpp:84` delaunayTriangulationUtils.cpp — 1 C-style cast(s) (L84): static_cast / narrowing made visible; a cast in numeric code often hides a type choice. *(verify)*
- **M08 low** `src/delaunayTriangulationUtils.h:37` DelPoint — 4 raw pointer parameter(s) in the public API (init(DelPointPayload *payload), isOnList(DelPoint **list), sortPointsAround(DelPoint **list), dumpToFile(FILE *file)): document ownership and nullability, or use references / std::span / std::vector&.

## Const-correctness (3)
- **C01 medium** `src/delaunayTriangulationUtils.h:52` DelPoint — 3 member function(s) look const-correct but are not declared const (verify each): isOnList (L52, body reads only), sortPointsAround (L54, body reads only), dumpToFile (L60, body reads only).
- **C01 medium** `src/delaunayTriangulationUtils.h:78` DelPointPr — 1 member function(s) look const-correct but are not declared const (verify each): dump (L78, body reads only).
- **C05 low** `src/delaunayTriangulationUtils.h:44` DelPoint — 3 function(s) whose result is the point of calling them lack `[[nodiscard]]` (dist, isLeftOf, isOnList) — e.g. a dropped `bool` from an I/O function is a silent failure.

## Cleanup (7)
- **L06 low** `src/delaunayTriangulationUtils.cpp:125` delaunayTriangulationUtils.cpp — marker: TODO: ask yourself: when should this function return false or true? Upon this it depends, if triangl
- **L05 low** `src/delaunayTriangulationUtils.cpp:128` delaunayTriangulationUtils.cpp — commented-out code L128–L130: delete it (git remembers).
- **L04 low** `src/delaunayTriangulationUtils.cpp:142` delaunayTriangulationUtils.cpp — 9 write(s) to std streams outside dump/print functions (L142, L144, L145, L146, L147, L252 … (+3)): route errors through one logging function or return/throw them; library code should not decide where messages go.
- **L05 low** `src/delaunayTriangulationUtils.cpp:148` delaunayTriangulationUtils.cpp — commented-out code L148–L150: delete it (git remembers).
- **L05 low** `src/delaunayTriangulationUtils.cpp:228` delaunayTriangulationUtils.cpp — commented-out code L228–L230: delete it (git remembers).
- **L06 low** `src/delaunayTriangulationUtils.cpp:275` delaunayTriangulationUtils.cpp — marker: TODO: real assignment here!
- **L02 low** `src/delaunayTriangulationUtils.h:1` delaunayTriangulationUtils.h — include guard `DELAUNYTRIANGULATION_H` does not contain the file name `delaunayTriangulationUtils`: collisions are silent.

## Documentation (6)
- **D01 medium** `src/delaunayTriangulationUtils.h:22` DelPoint — 17/24 public members undocumented: idCounter (L22), DelPoint (L30), DelPoint (L31), DelPoint (L32), DelPoint (L33), DelPoint (L34), ~DelPoint (L35), init (L37), clear (L38), initNULL (L39), copy (L40), operator== (L42) ….
- **D01 medium** `src/delaunayTriangulationUtils.h:64` DelPointPr — class DelPointPr has no Doxygen block: say what it models, its invariants, ownership and thread-safety.
- **D01 medium** `src/delaunayTriangulationUtils.h:69` DelPointPr — 4/8 public members undocumented: projection (L69), DelPointPr (L74), operator= (L76), dump (L78).
- **D01 medium** `src/delaunayTriangulationUtils.h:85` DelPointPayload — 4/4 public members undocumented: parent (L85), DelPointPayload (L87), DelPointPayload (L88), clone (L90).
- **D01 medium** `src/delaunayTriangulationUtils.h:102` DelPointPayloadMag — 5/9 public members undocumented: magFieldStrength (L102), DelPointPayloadMag (L104), DelPointPayloadMag (L105), clone (L107), determineCharacteristics (L109).
- **D04 low** `src/delaunayTriangulationUtils.h:1` delaunayTriangulationUtils.h — no `\file` block: without it Doxygen documents none of the file's free functions.

Next: `tu.py check` (compiler warnings), `tu.py tidy` (misc-const-correctness for locals, modernize-*), `doxy_check.py` (the real Doxygen warnings), `usages.py` before any signature change.
