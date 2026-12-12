# Audit: engine/hcSSObjects.h + engine/hcSSObjects.cpp

Score **53** (high 1 · medium 12 · low 24 · info 1) · classes: hcSSobject, hcPlanet · public API documented 54% (27/50) · tests: none

Project conventions: build `make` (+CUDA) · C++20 · docs `qt` · guards `ifndef` · null `mixed` · indent `mixed` · float alias `hcFloat` · errors `mixed (24 throw, 639 error returns)`

## Structure (12)
- **S01 medium** `engine/hcSSObjects.h:23` hcSSobject — rule of five incomplete: user-defined copy_assign/copy_ctor/dtor; missing move_assign/move_ctor — the class owns no resource: remove or `= default` the user-provided ones so copy and move are generated (rule of zero).
- **S07 medium** `engine/hcSSObjects.h:40` hcSSobject — two-phase initialisation (initNULL(), clear(), init()): objects exist in a not-yet-initialised state and every path must remember to call clear(). Initialise in the constructor's initializer list / default member initializers, free in the destructor (RAII), and drop the public init/clear pair or make it private.
- **S01 medium** `engine/hcSSObjects.h:73` hcPlanet — rule of five incomplete: user-defined copy_assign/copy_ctor/dtor; missing move_assign/move_ctor — the class owns no resource: remove or `= default` the user-provided ones so copy and move are generated (rule of zero).
- **S07 medium** `engine/hcSSObjects.h:88` hcPlanet — two-phase initialisation (initNULL(), clear(), init()): objects exist in a not-yet-initialised state and every path must remember to call clear(). Initialise in the constructor's initializer list / default member initializers, free in the destructor (RAII), and drop the public init/clear pair or make it private.
- **S08 low** `engine/hcSSObjects.h:26` hcSSobject — 3 fundamental/pointer member(s) without default member initializer (name, mass, radius): `T x{};` / `T* p = nullptr;` makes every constructor safe by construction.
- **S09 low** `engine/hcSSObjects.h:26` hcSSobject — 5 public data member(s) (name, orbit, mass, radius, orientation) next to 20 member functions that maintain them: invariants cannot hold. Make them private with accessors — or, if this is a plain value type, say so in the class doc and keep it a struct. *(verify)*
- **S04 low** `engine/hcSSObjects.h:33` hcSSobject — copy constructor delegates to operator=: the assignment must then cope with an unconstructed object. Initialise members in the initializer list instead.
- **S01 low** `engine/hcSSObjects.h:36` hcSSobject — empty user-provided destructor: it suppresses implicit move operations — `= default` or remove it.
- **S06 low** `engine/hcSSObjects.h:44` hcSSobject — 7 virtual function(s) in a derived class without `override` (getPos, getOrientation, update, appendModel, appendCoordinateSystem, plotTrajectory): verify which ones override a base member and mark them.
- **S09 low** `engine/hcSSObjects.h:76` hcPlanet — 1 public data member(s) (rotAxis) next to 14 member functions that maintain them: invariants cannot hold. Make them private with accessors — or, if this is a plain value type, say so in the class doc and keep it a struct. *(verify)*
- **S01 low** `engine/hcSSObjects.h:85` hcPlanet — empty user-provided destructor: it suppresses implicit move operations — `= default` or remove it.
- **S06 low** `engine/hcSSObjects.h:111` hcPlanet — 6 virtual function(s) in a derived class without `override` (getPos, getOrientation, update, appendModel, appendCoordinateSystem, plotTrajectory): verify which ones override a base member and mark them.

## Memory (8)
- **M03 medium** `engine/hcSSObjects.cpp:47` hcSSObjects.cpp — 2 call(s) to sprintf (L47, L241): std::format / std::ostringstream / snprintf.
- **M02 medium** `engine/hcSSObjects.cpp:170` hcSSObjects.cpp — 12 `new` and 2 `delete` expression(s) (L170, L171, L172, L177, L204, L217 … (+8)): each is an ownership decision made by hand — std::vector / std::make_unique / std::array.
- **M04 low** `engine/hcSSObjects.cpp:108` hcSSObjects.cpp — 1 use(s) of NULL: `nullptr` (L108).
- **M06 low** `engine/hcSSObjects.h:26` hcSSobject — raw fixed-size array member(s) (name[1000]): std::array<T, N> gives value semantics, bounds-checked at(), and iterators.
- **M07 low** `engine/hcSSObjects.h:26` hcSSObjects.h — 1 fixed char buffer(s) (L26): std::string / std::array<char, N>.
- **M08 low** `engine/hcSSObjects.h:50` hcSSobject — 1 raw pointer parameter(s) in the public API (update(hcCamera3D *cam=NULL)): document ownership and nullability, or use references / std::span / std::vector&.
- **M04 low** `engine/hcSSObjects.h:50` hcSSObjects.h — 2 use(s) of NULL: `nullptr` (L50, L117).
- **M08 low** `engine/hcSSObjects.h:117` hcPlanet — 1 raw pointer parameter(s) in the public API (update(hcCamera3D *cam=NULL)): document ownership and nullability, or use references / std::span / std::vector&.

## Const-correctness (3)
- **C01 medium** `engine/hcSSObjects.h:66` hcSSobject — 2 member function(s) look const-correct but are not declared const (verify each): setVisible_coordinateSystem (L66, body reads only), setVisibility (L68, body reads only).
- **C01 medium** `engine/hcSSObjects.h:96` hcPlanet — 4 member function(s) look const-correct but are not declared const (verify each): setActiveTexture (L96, body reads only), addTexture (L99, body reads only), addTexture (L102, body reads only), addTexture (L105, body reads only).
- **C05 low** `engine/hcSSObjects.h:96` hcPlanet — 1 function(s) whose result is the point of calling them lack `[[nodiscard]]` (setActiveTexture) — e.g. a dropped `bool` from an I/O function is a silent failure.

## Cleanup (8)
- **L05 low** `engine/hcSSObjects.cpp:78` hcSSObjects.cpp — commented-out code L78–L79: delete it (git remembers).
- **L04 low** `engine/hcSSObjects.cpp:89` hcSSObjects.cpp — 12 write(s) to std streams outside dump/print functions (L89, L136, L143, L153, L359, L365 … (+6)): route errors through one logging function or return/throw them; library code should not decide where messages go.
- **L06 low** `engine/hcSSObjects.cpp:167` hcSSObjects.cpp — marker: TODO: what happens, if already appended?
- **L06 low** `engine/hcSSObjects.cpp:272` hcSSObjects.cpp — marker: TODO: not tested
- **L05 low** `engine/hcSSObjects.cpp:416` hcSSObjects.cpp — commented-out code L416–L417: delete it (git remembers).
- **L05 low** `engine/hcSSObjects.cpp:439` hcSSObjects.cpp — commented-out code L439–L441: delete it (git remembers).
- **L06 low** `engine/hcSSObjects.h:16` hcSSObjects.h — marker: TODO: try implementing the first fragment to be some arbitrary 3D model
- **L01 info** `engine/hcSSObjects.cpp:7` hcSSObjects.cpp — `using namespace std` at file scope in a source file (acceptable; keep it out of headers).

## Documentation (6)
- **D01 medium** `engine/hcSSObjects.h:23` hcSSobject — class hcSSobject has no Doxygen block: say what it models, its invariants, ownership and thread-safety.
- **D01 medium** `engine/hcSSObjects.h:34` hcSSobject — 20/30 public members undocumented: hcSSobject (L34), ~hcSSobject (L36), operator= (L38), initNULL (L40), clear (L41), init (L42), update (L50), appendModel (L51), appendCoordinateSystem (L52), plotTrajectory (L53), setName (L57), setOrbit (L58) ….
- **D01 medium** `engine/hcSSObjects.h:73` hcPlanet — class hcPlanet has no Doxygen block: say what it models, its invariants, ownership and thread-safety.
- **D01 medium** `engine/hcSSObjects.h:88` hcPlanet — 3/20 public members undocumented: initNULL (L88), clear (L89), init (L90).
- **D04 low** `engine/hcSSObjects.h:1` hcSSObjects.h — no `\file` block: without it Doxygen documents none of the file's free functions.
- **D05 low** `engine/hcSSObjects.h:73` hcPlanet — identical brief on several members ('adds a texture for the planet' ×3): say what each one does differently.

## Tests (1)
- **T01 high** `engine/hcSSObjects.h:1` hcSSobject, hcPlanet — no test file references hcSSobject, hcPlanet (project test framework: gtest; installed: gtest, gtest_main, boost).

Next: `tu.py check` (compiler warnings), `tu.py tidy` (misc-const-correctness for locals, modernize-*), `doxy_check.py` (the real Doxygen warnings), `usages.py` before any signature change.
