# Audit: engine/hcScene3D.h + engine/hcScene3D.cpp

Score **59** (high 2 · medium 13 · low 23 · info 0) · classes: hcScene3D · public API documented 50% (9/18) · tests: none

Project conventions: build `make` (+CUDA) · C++20 · docs `qt` · guards `ifndef` · null `mixed` · indent `mixed` · float alias `hcFloat` · errors `mixed (27 throw, 615 error returns)`

## Structure (6)
- **S01 medium** `engine/hcScene3D.h:14` hcScene3D — rule of five incomplete: user-defined dtor; missing move_assign/move_ctor (no move operations: every return/insert copies the owned buffers) — prefer the rule of zero (std::vector/unique_ptr members, then `= default` or nothing); otherwise declare all five.
- **S02 medium** `engine/hcScene3D.h:19` hcScene3D — constructor `hcScene3D(bool physicsEnabled = false)` is callable with one argument and not `explicit`: `hcScene3D x = physicsEnabled;` compiles silently.
- **S07 medium** `engine/hcScene3D.h:26` hcScene3D — two-phase initialisation (init(), initNULL(), clear()): objects exist in a not-yet-initialised state and every path must remember to call clear(). Initialise in the constructor's initializer list / default member initializers, free in the destructor (RAII), and drop the public init/clear pair or make it private.
- **S09 low** `engine/hcScene3D.h:17` hcScene3D — 1 public data member(s) (camera) next to 14 member functions that maintain them: invariants cannot hold. Make them private with accessors — or, if this is a plain value type, say so in the class doc and keep it a struct. *(verify)*
- **S06 low** `engine/hcScene3D.h:55` hcScene3D — 3 virtual function(s) in a derived class without `override` (draw, dump, prepareDraw): verify which ones override a base member and mark them.
- **S08 low** `engine/hcScene3D.h:62` hcScene3D — 10 fundamental/pointer member(s) without default member initializer (physicsEnabled, skeletalAnimated, bibo, bwbo, bibo_data, bwbo_data, shadowsEnabled, shadowProgramID …): `T x{};` / `T* p = nullptr;` makes every constructor safe by construction.

## Memory (6)
- **M01 high** `engine/hcScene3D.h:65` hcScene3D — owning raw pointer member(s): skeletalAnimated (bool *), bibo (GLuint *), bwbo (GLuint *), bibo_data (int *), bwbo_data (float *). Replace with std::vector / std::array / std::unique_ptr so copy, move and destruction are generated correctly.
- **M03 medium** `engine/hcScene3D.cpp:37` hcScene3D.cpp — 5 call(s) to free (L37, L38, L39, L40 … (+1)): RAII owner instead.
- **M03 medium** `engine/hcScene3D.cpp:79` hcScene3D.cpp — 5 call(s) to malloc (L79, L80, L81, L82 … (+1)): std::vector / std::make_unique.
- **M04 low** `engine/hcScene3D.cpp:35` hcScene3D.cpp — 6 use(s) of NULL: `nullptr` (L35, L48, L49, L50 … (+2)).
- **M07 low** `engine/hcScene3D.cpp:347` hcScene3D.cpp — 1 fixed char buffer(s) (L347): std::string / std::array<char, N>.
- **M03 low** `engine/hcScene3D.cpp:348` hcScene3D.cpp — 1 call(s) to memset (L348): value-initialisation `T x{}` / std::fill.

## Const-correctness (6)
- **C04 medium** `engine/hcScene3D.cpp:7` hcScene3D.cpp — `#define NUM_BONES_PER_VERTEX 4`: an untyped macro — `inline constexpr <type> NUM_BONES_PER_VERTEX = 4;` (in a namespace, typed, scoped, debuggable).
- **C04 medium** `engine/hcScene3D.cpp:176` hcScene3D.cpp — `#define numberOfNewlyCreatedInstances 10`: an untyped macro — `inline constexpr <type> numberOfNewlyCreatedInstances = 10;` (in a namespace, typed, scoped, debuggable).
- **C04 medium** `engine/hcScene3D.cpp:340` hcScene3D.cpp — `#define NUM_MAX_BONES 100`: an untyped macro — `inline constexpr <type> NUM_MAX_BONES = 100;` (in a namespace, typed, scoped, debuggable).
- **C01 medium** `engine/hcScene3D.h:33` hcScene3D — 2 member function(s) look const-correct but are not declared const (verify each): removeObject (L33, body reads only), stepPhysicalWorld (L35, body reads only).
- **C05 low** `engine/hcScene3D.h:38` hcScene3D — 3 function(s) whose result is the point of calling them lack `[[nodiscard]]` (isAppended, isOccupied, lastOccSlot) — e.g. a dropped `bool` from an I/O function is a silent failure.
- **C02 low** `engine/hcScene3D.h:55` hcScene3D — 1 class-type parameter(s) passed by value (draw(GLuint programID)): `const T&` unless the function stores/moves it (verify: enums are fine by value).

## Cleanup (15)
- **L13 medium** `engine/hcScene3D.cpp:153` hcScene3D.cpp — exit() inside library code: return an error / throw so callers (and tests) can react (1, L153).
- **L09 medium** `engine/hcScene3D.cpp:258` hcScene3D::draw — 301-line function: extract the phases into named helpers (only with the characterization tests green).
- **L06 low** `engine/hcScene3D.cpp:65` hcScene3D.cpp — marker: TODO: physics...here
- **L04 low** `engine/hcScene3D.cpp:152` hcScene3D.cpp — 3 write(s) to std streams outside dump/print functions (L152, L211, L221): route errors through one logging function or return/throw them; library code should not decide where messages go.
- **L06 low** `engine/hcScene3D.cpp:181` hcScene3D.cpp — marker: TODO this seems to be done twice, see hcScene3D::createNewInstanceSlots
- **L06 low** `engine/hcScene3D.cpp:241` hcScene3D.cpp — marker: TODO: instance actual
- **L06 low** `engine/hcScene3D.cpp:242` hcScene3D.cpp — marker: TODO: this should be done by callback
- **L05 low** `engine/hcScene3D.cpp:274` hcScene3D.cpp — commented-out code L274–L275: delete it (git remembers).
- **L06 low** `engine/hcScene3D.cpp:301` hcScene3D.cpp — marker: TODO: somethign is not right here.....
- **L06 low** `engine/hcScene3D.cpp:302` hcScene3D.cpp — marker: TODO: somethign is not right here.....
- **L06 low** `engine/hcScene3D.cpp:327` hcScene3D.cpp — marker: TODO: belongs to the init procedure
- **L05 low** `engine/hcScene3D.cpp:354` hcScene3D.cpp — commented-out code L354–L355: delete it (git remembers).
- **L05 low** `engine/hcScene3D.cpp:424` hcScene3D.cpp — commented-out code L424–L425: delete it (git remembers).
- **L06 low** `engine/hcScene3D.cpp:486` hcScene3D.cpp — marker: TODO texturePointer is uint, the first expression is never true
- **L06 low** `engine/hcScene3D.h:64` hcScene3D.h — marker: TODO

## Documentation (4)
- **D01 medium** `engine/hcScene3D.h:14` hcScene3D — class hcScene3D has no Doxygen block: say what it models, its invariants, ownership and thread-safety.
- **D01 medium** `engine/hcScene3D.h:17` hcScene3D — 9/18 public members undocumented: camera (L17), init (L26), enableShadows (L28), appendObject (L30), removeObject (L33), stepPhysicalWorld (L35), appendInstance (L36), createNewInstanceSlots (L41), dump (L58).
- **D04 low** `engine/hcScene3D.h:1` hcScene3D.h — no `\file` block: without it Doxygen documents none of the file's free functions.
- **D02 low** `engine/hcScene3D.h:62` hcScene3D — 9 non-public member(s) undocumented.

## Tests (1)
- **T01 high** `engine/hcScene3D.h:1` hcScene3D — no test file references hcScene3D (project test framework: gtest; installed: gtest, gtest_main, boost).

Next: `tu.py check` (compiler warnings), `tu.py tidy` (misc-const-correctness for locals, modernize-*), `doxy_check.py` (the real Doxygen warnings), `usages.py` before any signature change.
