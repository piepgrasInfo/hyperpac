# Audit: src/euv.h + src/euv.cpp

Score **104** (high 2 · medium 31 · low 32 · info 1) · classes: EUVdata, EUVmapSolution, DEUVdata, EITobservation, EITcontainer · public API documented 75% (56/74) · tests: none

Project conventions: build `make` (+CUDA) · C++20 · docs `qt` · guards `ifndef` · null `mixed` · indent `mixed` · float alias `hcFloat` · errors `mixed (29 throw, 662 error returns)`

## Structure (30)
- **S01 medium** `src/euv.h:27` EUVdata — rule of five incomplete: user-defined copy_assign/copy_ctor/dtor; missing move_assign/move_ctor — the class owns no resource: remove or `= default` the user-provided ones so copy and move are generated (rule of zero).
- **S02 medium** `src/euv.h:37` EUVdata — constructor `EUVdata(const std::string &filename)` is callable with one argument and not `explicit`: `EUVdata x = filename;` compiles silently.
- **S07 medium** `src/euv.h:42` EUVdata — two-phase initialisation (initNULL(), clear(), init()): objects exist in a not-yet-initialised state and every path must remember to call clear(). Initialise in the constructor's initializer list / default member initializers, free in the destructor (RAII), and drop the public init/clear pair or make it private.
- **S01 medium** `src/euv.h:53` EUVmapSolution — rule of five incomplete: user-defined copy_assign/copy_ctor/dtor; missing move_assign/move_ctor — the class owns no resource: remove or `= default` the user-provided ones so copy and move are generated (rule of zero).
- **S07 medium** `src/euv.h:69` EUVmapSolution — two-phase initialisation (initNULL(), clear(), init()): objects exist in a not-yet-initialised state and every path must remember to call clear(). Initialise in the constructor's initializer list / default member initializers, free in the destructor (RAII), and drop the public init/clear pair or make it private.
- **S01 medium** `src/euv.h:79` DEUVdata — rule of five incomplete: user-defined copy_assign/copy_ctor/dtor; missing move_assign/move_ctor — the class owns no resource: remove or `= default` the user-provided ones so copy and move are generated (rule of zero).
- **S02 medium** `src/euv.h:87` DEUVdata — constructor `DEUVdata(const char *euvFN)` is callable with one argument and not `explicit`: `DEUVdata x = euvFN;` compiles silently.
- **S07 medium** `src/euv.h:93` DEUVdata — two-phase initialisation (initNULL(), clear(), init()): objects exist in a not-yet-initialised state and every path must remember to call clear(). Initialise in the constructor's initializer list / default member initializers, free in the destructor (RAII), and drop the public init/clear pair or make it private.
- **S01 medium** `src/euv.h:108` EITobservation — rule of five incomplete: user-defined copy_assign/copy_ctor/dtor; missing move_assign/move_ctor (no move operations: every return/insert copies the owned buffers) — prefer the rule of zero (std::vector/unique_ptr members, then `= default` or nothing); otherwise declare all five.
- **S03 medium** `src/euv.h:126` EITobservation — operator== is a non-const member: cannot compare const objects; with C++20 consider `bool operator==(const EITobservation&) const = default;` / `auto operator<=>(...) const = default;`.
- **S03 medium** `src/euv.h:127` EITobservation — operator> is a non-const member: cannot compare const objects; with C++20 consider `bool operator==(const EITobservation&) const = default;` / `auto operator<=>(...) const = default;`.
- **S03 medium** `src/euv.h:128` EITobservation — operator>= is a non-const member: cannot compare const objects; with C++20 consider `bool operator==(const EITobservation&) const = default;` / `auto operator<=>(...) const = default;`.
- **S03 medium** `src/euv.h:129` EITobservation — operator< is a non-const member: cannot compare const objects; with C++20 consider `bool operator==(const EITobservation&) const = default;` / `auto operator<=>(...) const = default;`.
- **S03 medium** `src/euv.h:130` EITobservation — operator<= is a non-const member: cannot compare const objects; with C++20 consider `bool operator==(const EITobservation&) const = default;` / `auto operator<=>(...) const = default;`.
- **S07 medium** `src/euv.h:132` EITobservation — two-phase initialisation (initNULL(), clear(), init()): objects exist in a not-yet-initialised state and every path must remember to call clear(). Initialise in the constructor's initializer list / default member initializers, free in the destructor (RAII), and drop the public init/clear pair or make it private.
- **S01 medium** `src/euv.h:144` EITcontainer — rule of five incomplete: user-defined copy_assign/copy_ctor/dtor; missing move_assign/move_ctor — the class owns no resource: remove or `= default` the user-provided ones so copy and move are generated (rule of zero).
- **S02 medium** `src/euv.h:152` EITcontainer — constructor `EITcontainer(hcStarSystem *starSystem)` is callable with one argument and not `explicit`: `EITcontainer x = starSystem;` compiles silently.
- **S07 medium** `src/euv.h:157` EITcontainer — two-phase initialisation (initNULL(), clear(), init()): objects exist in a not-yet-initialised state and every path must remember to call clear(). Initialise in the constructor's initializer list / default member initializers, free in the destructor (RAII), and drop the public init/clear pair or make it private.
- **S08 low** `src/euv.h:30` EUVdata — 3 fundamental/pointer member(s) without default member initializer (crNum, wavelength, height): `T x{};` / `T* p = nullptr;` makes every constructor safe by construction.
- **S09 low** `src/euv.h:30` EUVdata — 4 public data member(s) (crNum, data, wavelength, height) next to 4 member functions that maintain them: invariants cannot hold. Make them private with accessors — or, if this is a plain value type, say so in the class doc and keep it a struct. *(verify)*
- **S09 low** `src/euv.h:56` EUVmapSolution — 3 public data member(s) (magmap, solution, euv) next to 3 member functions that maintain them: invariants cannot hold. Make them private with accessors — or, if this is a plain value type, say so in the class doc and keep it a struct. *(verify)*
- **S08 low** `src/euv.h:57` EUVmapSolution — 2 fundamental/pointer member(s) without default member initializer (solution, euv): `T x{};` / `T* p = nullptr;` makes every constructor safe by construction.
- **S09 low** `src/euv.h:82` DEUVdata — 2 public data member(s) (euv, solutions) next to 7 member functions that maintain them: invariants cannot hold. Make them private with accessors — or, if this is a plain value type, say so in the class doc and keep it a struct. *(verify)*
- **S06 low** `src/euv.h:103` DEUVdata — 1 virtual function(s) in a derived class without `override` (update): verify which ones override a base member and mark them.
- **S09 low** `src/euv.h:111` EITobservation — 6 public data member(s) (rotInfo, starSystem, w171, w195, w284, w304) next to 6 member functions that maintain them: invariants cannot hold. Make them private with accessors — or, if this is a plain value type, say so in the class doc and keep it a struct. *(verify)*
- **S08 low** `src/euv.h:112` EITobservation — 5 fundamental/pointer member(s) without default member initializer (starSystem, w171, w195, w284, w304): `T x{};` / `T* p = nullptr;` makes every constructor safe by construction.
- **S04 low** `src/euv.h:124` EITobservation — copy assignment is hand-written over owning pointers: copy-and-swap (or value members) gives the strong exception guarantee for free.
- **S03 low** `src/euv.h:126` EITobservation — 5 hand-written comparison operators: C++20 `operator<=>` (defaulted, or one three-way function) replaces them.
- **S08 low** `src/euv.h:148` EITcontainer — 1 fundamental/pointer member(s) without default member initializer (starSystem): `T x{};` / `T* p = nullptr;` makes every constructor safe by construction.
- **S09 low** `src/euv.h:148` EITcontainer — 1 public data member(s) (starSystem) next to 8 member functions that maintain them: invariants cannot hold. Make them private with accessors — or, if this is a plain value type, say so in the class doc and keep it a struct. *(verify)*

## Memory (9)
- **M01 high** `src/euv.h:113` EITobservation — owning raw pointer member(s): w171 (DEUVdata *), w195 (DEUVdata *), w284 (DEUVdata *), w304 (DEUVdata *). Replace with std::vector / std::array / std::unique_ptr so copy, move and destruction are generated correctly.
- **M02 medium** `src/euv.cpp:169` euv.cpp — 7 `new` and 2 `delete` expression(s) (L169, L265, L394, L395, L396, L397 … (+3)): each is an ownership decision made by hand — std::vector / std::make_unique / std::array.
- **M03 medium** `src/euv.cpp:387` euv.cpp — 5 call(s) to sprintf (L387, L388, L389, L390 … (+1)): std::format / std::ostringstream / snprintf.
- **M04 low** `src/euv.cpp:150` euv.cpp — 17 use(s) of NULL: `nullptr` (L150, L151, L361, L362 … (+13)).
- **M07 low** `src/euv.cpp:386` euv.cpp — 1 fixed char buffer(s) (L386): std::string / std::array<char, N>.
- **M08 low** `src/euv.h:103` DEUVdata — 1 raw pointer parameter(s) in the public API (update(hcCamera3D *cam=NULL)): document ownership and nullability, or use references / std::span / std::vector&.
- **M04 low** `src/euv.h:103` euv.h — 1 use(s) of NULL: `nullptr` (L103).
- **M08 low** `src/euv.h:134` EITobservation — 1 raw pointer parameter(s) in the public API (init(hcStarSystem *starSystem)): document ownership and nullability, or use references / std::span / std::vector&.
- **M08 low** `src/euv.h:159` EITcontainer — 2 raw pointer parameter(s) in the public API (init(hcStarSystem *starSystem), appendObservedRotations(HelioMagfield *magfield)): document ownership and nullability, or use references / std::span / std::vector&.

## Const-correctness (9)
- **C01 medium** `src/euv.h:46` EUVdata — 1 member function(s) look const-correct but are not declared const (verify each): dump (L46, body reads only).
- **C01 medium** `src/euv.h:93` DEUVdata — 1 member function(s) look const-correct but are not declared const (verify each): initNULL (L93, body reads only).
- **C01 medium** `src/euv.h:126` EITobservation — 6 member function(s) look const-correct but are not declared const (verify each): operator== (L126, body reads only), operator> (L127, body reads only), operator>= (L128, body reads only), operator< (L129, body reads only), operator<= (L130, body reads only), dump (L141, body reads only).
- **C01 medium** `src/euv.h:157` EITcontainer — 5 member function(s) look const-correct but are not declared const (verify each): initNULL (L157, body reads only), clear (L158, body reads only), setVisibility (L163, body reads only), footpointAnalysis (L167, body reads only), dump (L169, body reads only).
- **C05 low** `src/euv.h:44` EUVdata — 1 function(s) whose result is the point of calling them lack `[[nodiscard]]` (init) — e.g. a dropped `bool` from an I/O function is a silent failure.
- **C05 low** `src/euv.h:95` DEUVdata — 2 function(s) whose result is the point of calling them lack `[[nodiscard]]` (init, loadEUV) — e.g. a dropped `bool` from an I/O function is a silent failure.
- **C03 low** `src/euv.h:139` EITobservation — 1 member function(s) use no instance state (footpointAnalysis (L139)): make them static or free functions (verify).
- **C05 low** `src/euv.h:139` EITobservation — 1 function(s) whose result is the point of calling them lack `[[nodiscard]]` (footpointAnalysis) — e.g. a dropped `bool` from an I/O function is a silent failure.
- **C05 low** `src/euv.h:162` EITcontainer — 3 function(s) whose result is the point of calling them lack `[[nodiscard]]` (appendObservation, setVisibility, footpointAnalysis) — e.g. a dropped `bool` from an I/O function is a silent failure.

## Cleanup (8)
- **L13 medium** `src/euv.cpp:29` euv.cpp — exit() inside library code: return an error / throw so callers (and tests) can react (3, L29, L201, L208).
- **L04 low** `src/euv.cpp:27` euv.cpp — 18 write(s) to std streams outside dump/print functions (L27, L48, L78, L117, L123, L143 … (+12)): route errors through one logging function or return/throw them; library code should not decide where messages go.
- **L06 low** `src/euv.cpp:92` euv.cpp — marker: TODO adjust for different wavelengths
- **L06 low** `src/euv.cpp:169` euv.cpp — marker: TODO: maxsinlat richtig
- **L06 low** `src/euv.cpp:174` euv.cpp — marker: TODO: substitue
- **L06 low** `src/euv.cpp:263` euv.cpp — marker: TODO: magmap has to be added to euv sphere
- **L08 low** `src/euv.h:22` euv.h — 1 typedef(s): `using X = ...;` (L22).
- **L01 info** `src/euv.cpp:8` euv.cpp — `using namespace std` at file scope in a source file (acceptable; keep it out of headers).

## Documentation (9)
- **D01 medium** `src/euv.h:69` EUVmapSolution — 3/11 public members undocumented: initNULL (L69), clear (L70), init (L71).
- **D01 medium** `src/euv.h:93` DEUVdata — 5/14 public members undocumented: initNULL (L93), clear (L94), init (L95), update (L103), dump (L105).
- **D01 medium** `src/euv.h:108` EITobservation — class EITobservation has no Doxygen block: say what it models, its invariants, ownership and thread-safety.
- **D01 medium** `src/euv.h:132` EITobservation — 5/22 public members undocumented: initNULL (L132), clear (L133), init (L134), footpointAnalysis (L139), dump (L141).
- **D01 medium** `src/euv.h:144` EITcontainer — class EITcontainer has no Doxygen block: say what it models, its invariants, ownership and thread-safety.
- **D01 medium** `src/euv.h:157` EITcontainer — 5/14 public members undocumented: initNULL (L157), clear (L158), init (L159), footpointAnalysis (L167), dump (L169).
- **D04 low** `src/euv.h:1` euv.h — no `\file` block: without it Doxygen documents none of the file's free functions.
- **D05 low** `src/euv.h:108` EITobservation — identical brief on several members ('comparison operator' ×5): say what each one does differently.
- **D05 low** `src/euv.h:126` EITobservation — 5 doc comment(s) without \brief while AUTOBRIEF is off in the Doxyfile: they render with an empty summary line (operator==, operator>, operator>=, operator<, operator<=).

## Tests (1)
- **T01 high** `src/euv.h:1` EUVdata, EUVmapSolution, DEUVdata, EITobservation, EITcontainer — no test file references EUVdata, EUVmapSolution, DEUVdata, EITobservation, EITcontainer (project test framework: gtest; installed: gtest, gtest_main, boost).

Next: `tu.py check` (compiler warnings), `tu.py tidy` (misc-const-correctness for locals, modernize-*), `doxy_check.py` (the real Doxygen warnings), `usages.py` before any signature change.
