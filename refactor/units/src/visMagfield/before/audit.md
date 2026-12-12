# Audit: src/visMagfield.h + src/visMagfield.cpp

Score **59** (high 2 · medium 11 · low 27 · info 0) · classes: VisMagfield · public API documented 17% (11/62) · tests: none

Project conventions: build `make` (+CUDA) · C++20 · docs `qt` · guards `ifndef` · null `nullptr` · indent `mixed` · float alias `hcFloat` · errors `mixed (30 throw, 719 error returns)`

## Structure (6)
- **S01 medium** `src/visMagfield.h:18` VisMagfield — rule of five incomplete: user-defined copy_assign/dtor; missing move_assign/move_ctor (no move operations: every return/insert copies the owned buffers) — prefer the rule of zero (std::vector/unique_ptr members, then `= default` or nothing); otherwise declare all five.
- **S02 medium** `src/visMagfield.h:70` VisMagfield — constructor `VisMagfield(const char *path)` is callable with one argument and not `explicit`: `VisMagfield x = path;` compiles silently.
- **S07 medium** `src/visMagfield.h:77` VisMagfield — two-phase initialisation (clear(), initNULL(), init()): objects exist in a not-yet-initialised state and every path must remember to call clear(). Initialise in the constructor's initializer list / default member initializers, free in the destructor (RAII), and drop the public init/clear pair or make it private.
- **S09 low** `src/visMagfield.h:21` VisMagfield — 39 public data member(s) (testlight, path, date, crInfo, surfaceShape, surfaceShapeID …) next to 19 member functions that maintain them: invariants cannot hold. Make them private with accessors — or, if this is a plain value type, say so in the class doc and keep it a struct. *(verify)*
- **S08 low** `src/visMagfield.h:22` VisMagfield — 31 fundamental/pointer member(s) without default member initializer (path, surfaceShape, surfaceShapeID, showSurfaceShape, surfShapeA, surfShapeB, surfShapeC, fluxTubeID …): `T x{};` / `T* p = nullptr;` makes every constructor safe by construction.
- **S04 low** `src/visMagfield.h:75` VisMagfield — copy assignment is hand-written over owning pointers: copy-and-swap (or value members) gives the strong exception guarantee for free.

## Memory (10)
- **M01 high** `src/visMagfield.h:32` VisMagfield — owning raw pointer member(s): fluxTubeID (int *), fluxtubes (Fluxtube **). Replace with std::vector / std::array / std::unique_ptr so copy, move and destruction are generated correctly.
- **M03 medium** `src/visMagfield.cpp:53` visMagfield.cpp — 2 call(s) to free (L53, L143): RAII owner instead.
- **M03 medium** `src/visMagfield.cpp:82` visMagfield.cpp — 7 call(s) to sprintf (L82, L495, L500, L505 … (+3)): std::format / std::ostringstream / snprintf.
- **M02 medium** `src/visMagfield.cpp:122` visMagfield.cpp — 5 `new` and 6 `delete` expression(s) (L122, L159, L169, L352, L353, L47 … (+5)): each is an ownership decision made by hand — std::vector / std::make_unique / std::array.
- **M03 medium** `src/visMagfield.cpp:157` visMagfield.cpp — 1 call(s) to malloc (L157): std::vector / std::make_unique.
- **M04 low** `src/visMagfield.cpp:49` visMagfield.cpp — 17 use(s) of NULL: `nullptr` (L49, L64, L65, L66 … (+13)).
- **M07 low** `src/visMagfield.cpp:493` visMagfield.cpp — 2 fixed char buffer(s) (L493, L594): std::string / std::array<char, N>.
- **M06 low** `src/visMagfield.h:22` VisMagfield — raw fixed-size array member(s) (path[1000]): std::array<T, N> gives value semantics, bounds-checked at(), and iterators.
- **M07 low** `src/visMagfield.h:22` visMagfield.h — 1 fixed char buffer(s) (L22): std::string / std::array<char, N>.
- **M08 low** `src/visMagfield.h:117` VisMagfield — 1 raw pointer parameter(s) in the public API (control(GLFWwindow *window)): document ownership and nullability, or use references / std::span / std::vector&.

## Const-correctness (2)
- **C05 low** `src/visMagfield.h:84` VisMagfield — 4 function(s) whose result is the point of calling them lack `[[nodiscard]]` (loadPhotMap, loadSuperConfig, mapSolution, initMaglines) — e.g. a dropped `bool` from an I/O function is a silent failure.
- **C02 low** `src/visMagfield.h:103` VisMagfield — 2 class-type parameter(s) passed by value (draw(GLuint programID), draw(GLuint programID)): `const T&` unless the function stores/moves it (verify: enums are fine by value).

## Cleanup (18)
- **L13 medium** `src/visMagfield.cpp:40` visMagfield.cpp — exit() inside library code: return an error / throw so callers (and tests) can react (1, L40).
- **L09 medium** `src/visMagfield.cpp:638` VisMagfield::control — 588-line function: extract the phases into named helpers (only with the characterization tests green).
- **L04 low** `src/visMagfield.cpp:39` visMagfield.cpp — 20 write(s) to std streams outside dump/print functions (L39, L105, L111, L120, L129, L134 … (+14)): route errors through one logging function or return/throw them; library code should not decide where messages go.
- **L05 low** `src/visMagfield.cpp:56` visMagfield.cpp — commented-out code L56–L57: delete it (git remembers).
- **L09 low** `src/visMagfield.cpp:208` VisMagfield::initialFluxtubeGuess — 136-line function.
- **L06 low** `src/visMagfield.cpp:256` visMagfield.cpp — marker: TODO: marker
- **L09 low** `src/visMagfield.cpp:348` VisMagfield::mergeFluxtubes — 138-line function.
- **L05 low** `src/visMagfield.cpp:548` visMagfield.cpp — commented-out code L548–L551: delete it (git remembers).
- **L05 low** `src/visMagfield.cpp:553` visMagfield.cpp — commented-out code L553–L554: delete it (git remembers).
- **L05 low** `src/visMagfield.cpp:656` visMagfield.cpp — commented-out code L656–L657: delete it (git remembers).
- **L05 low** `src/visMagfield.cpp:660` visMagfield.cpp — commented-out code L660–L661: delete it (git remembers).
- **L05 low** `src/visMagfield.cpp:663` visMagfield.cpp — commented-out code L663–L664: delete it (git remembers).
- **L05 low** `src/visMagfield.cpp:666` visMagfield.cpp — commented-out code L666–L667: delete it (git remembers).
- **L05 low** `src/visMagfield.cpp:669` visMagfield.cpp — commented-out code L669–L674: delete it (git remembers).
- **L05 low** `src/visMagfield.cpp:681` visMagfield.cpp — commented-out code L681–L682: delete it (git remembers).
- **L05 low** `src/visMagfield.cpp:709` visMagfield.cpp — commented-out code L709–L712: delete it (git remembers).
- **L05 low** `src/visMagfield.cpp:784` visMagfield.cpp — commented-out code L784–L785: delete it (git remembers).
- **L10 low** `src/visMagfield.h:87` VisMagfield::initGrid — 16 parameters: group them in a struct (options object).

## Documentation (3)
- **D01 medium** `src/visMagfield.h:18` VisMagfield — class VisMagfield has no Doxygen block: say what it models, its invariants, ownership and thread-safety.
- **D01 medium** `src/visMagfield.h:21` VisMagfield — 51/62 public members undocumented: testlight (L21), path (L22), date (L23), crInfo (L24), surfaceShape (L26), surfaceShapeID (L27), showSurfaceShape (L28), surfShapeA (L29), surfShapeB (L29), surfShapeC (L29), numFluxtubes (L33), fluxtubes (L34) ….
- **D04 low** `src/visMagfield.h:1` visMagfield.h — no `\file` block: without it Doxygen documents none of the file's free functions.

## Tests (1)
- **T01 high** `src/visMagfield.h:1` VisMagfield — no test file references VisMagfield (project test framework: gtest; installed: gtest, gtest_main, boost).

Next: `tu.py check` (compiler warnings), `tu.py tidy` (misc-const-correctness for locals, modernize-*), `doxy_check.py` (the real Doxygen warnings), `usages.py` before any signature change.
