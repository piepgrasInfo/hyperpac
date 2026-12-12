# Audit: src/pfss.h + src/pfss.cpp

Score **131** (high 7 · medium 33 · low 30 · info 2) · classes: PFSSsolution_SHC, PFSSsolution_SHC_sun, PFSSsolution_SHC_hoek, CSSS_magfield, PFSS_visualization · public API documented 57% (46/80) · tests: none

Project conventions: build `make` (+CUDA) · C++20 · docs `qt` · guards `ifndef` · null `mixed` · indent `mixed` · float alias `hcFloat` · errors `mixed (29 throw, 665 error returns)`

## Structure (25)
- **S05 high** `src/pfss.h:59` PFSSsolution_SHC_sun — public non-virtual destructor in a class with virtual functions: deleting through a base pointer is undefined behaviour.
- **S05 high** `src/pfss.h:74` PFSSsolution_SHC_hoek — public non-virtual destructor in a class with virtual functions: deleting through a base pointer is undefined behaviour.
- **S01 high** `src/pfss.h:124` PFSS_visualization — rule of five incomplete: user-defined dtor; missing copy_assign/copy_ctor/move_assign/move_ctor (no move operations: every return/insert copies the owned buffers) — prefer the rule of zero (std::vector/unique_ptr members, then `= default` or nothing); otherwise declare all five.
- **S01 medium** `src/pfss.h:22` PFSSsolution_SHC — rule of five incomplete: user-defined copy_assign/copy_ctor/dtor; missing move_assign/move_ctor (no move operations: every return/insert copies the owned buffers) — prefer the rule of zero (std::vector/unique_ptr members, then `= default` or nothing); otherwise declare all five.
- **S07 medium** `src/pfss.h:37` PFSSsolution_SHC — two-phase initialisation (initNULL(), clear(), init()): objects exist in a not-yet-initialised state and every path must remember to call clear(). Initialise in the constructor's initializer list / default member initializers, free in the destructor (RAII), and drop the public init/clear pair or make it private.
- **S01 medium** `src/pfss.h:54` PFSSsolution_SHC_sun — rule of five incomplete: user-defined copy_assign/copy_ctor/dtor; missing move_assign/move_ctor — the class owns no resource: remove or `= default` the user-provided ones so copy and move are generated (rule of zero).
- **S07 medium** `src/pfss.h:64` PFSSsolution_SHC_sun — two-phase initialisation (init()): objects exist in a not-yet-initialised state and every path must remember to call clear(). Initialise in the constructor's initializer list / default member initializers, free in the destructor (RAII), and drop the public init/clear pair or make it private.
- **S01 medium** `src/pfss.h:69` PFSSsolution_SHC_hoek — rule of five incomplete: user-defined copy_assign/copy_ctor/dtor; missing move_assign/move_ctor — the class owns no resource: remove or `= default` the user-provided ones so copy and move are generated (rule of zero).
- **S07 medium** `src/pfss.h:79` PFSSsolution_SHC_hoek — two-phase initialisation (init()): objects exist in a not-yet-initialised state and every path must remember to call clear(). Initialise in the constructor's initializer list / default member initializers, free in the destructor (RAII), and drop the public init/clear pair or make it private.
- **S01 medium** `src/pfss.h:90` CSSS_magfield — rule of five incomplete: user-defined copy_assign/copy_ctor/dtor; missing move_assign/move_ctor (no move operations: every return/insert copies the owned buffers) — prefer the rule of zero (std::vector/unique_ptr members, then `= default` or nothing); otherwise declare all five.
- **S02 medium** `src/pfss.h:100` CSSS_magfield — constructor `CSSS_magfield(const char *filename)` is callable with one argument and not `explicit`: `CSSS_magfield x = filename;` compiles silently.
- **S07 medium** `src/pfss.h:105` CSSS_magfield — two-phase initialisation (initNULL(), clear(), init()): objects exist in a not-yet-initialised state and every path must remember to call clear(). Initialise in the constructor's initializer list / default member initializers, free in the destructor (RAII), and drop the public init/clear pair or make it private.
- **S02 medium** `src/pfss.h:148` PFSS_visualization — constructor `PFSS_visualization(char* filename)` is callable with one argument and not `explicit`: `PFSS_visualization x = filename;` compiles silently.
- **S07 medium** `src/pfss.h:152` PFSS_visualization — two-phase initialisation (init(), clear()): objects exist in a not-yet-initialised state and every path must remember to call clear(). Initialise in the constructor's initializer list / default member initializers, free in the destructor (RAII), and drop the public init/clear pair or make it private.
- **S08 low** `src/pfss.h:24` PFSSsolution_SHC — 5 fundamental/pointer member(s) without default member initializer (assLegPoly, coeffOrder, g, h, sourceSurfaceFactor): `T x{};` / `T* p = nullptr;` makes every constructor safe by construction.
- **S09 low** `src/pfss.h:24` PFSSsolution_SHC — 5 public data member(s) (assLegPoly, coeffOrder, g, h, sourceSurfaceFactor) next to 7 member functions that maintain them: invariants cannot hold. Make them private with accessors — or, if this is a plain value type, say so in the class doc and keep it a struct. *(verify)*
- **S04 low** `src/pfss.h:35` PFSSsolution_SHC — copy assignment is hand-written over owning pointers: copy-and-swap (or value members) gives the strong exception guarantee for free.
- **S04 low** `src/pfss.h:58` PFSSsolution_SHC_sun — copy constructor delegates to operator=: the assignment must then cope with an unconstructed object. Initialise members in the initializer list instead.
- **S06 low** `src/pfss.h:64` PFSSsolution_SHC_sun — 2 virtual function(s) in a derived class without `override` (init, eval): verify which ones override a base member and mark them.
- **S04 low** `src/pfss.h:73` PFSSsolution_SHC_hoek — copy constructor delegates to operator=: the assignment must then cope with an unconstructed object. Initialise members in the initializer list instead.
- **S06 low** `src/pfss.h:79` PFSSsolution_SHC_hoek — 2 virtual function(s) in a derived class without `override` (init, eval): verify which ones override a base member and mark them.
- **S08 low** `src/pfss.h:92` CSSS_magfield — 5 fundamental/pointer member(s) without default member initializer (assLegPoly, order, g, h, sourceSurfaceFactor): `T x{};` / `T* p = nullptr;` makes every constructor safe by construction.
- **S09 low** `src/pfss.h:92` CSSS_magfield — 5 public data member(s) (assLegPoly, order, g, h, sourceSurfaceFactor) next to 7 member functions that maintain them: invariants cannot hold. Make them private with accessors — or, if this is a plain value type, say so in the class doc and keep it a struct. *(verify)*
- **S09 low** `src/pfss.h:127` PFSS_visualization — 18 public data member(s) (sun, sources, overlay, magfield, magLines, drawScale …) next to 11 member functions that maintain them: invariants cannot hold. Make them private with accessors — or, if this is a plain value type, say so in the class doc and keep it a struct. *(verify)*
- **S08 low** `src/pfss.h:132` PFSS_visualization — 14 fundamental/pointer member(s) without default member initializer (magLines, drawScale, numFrames, lowerSS, upperSS, lowerOrder, upperOrder, animationPlaying …): `T x{};` / `T* p = nullptr;` makes every constructor safe by construction.

## Memory (12)
- **M01 high** `src/pfss.h:24` PFSSsolution_SHC — owning raw pointer member(s): assLegPoly (AssocLegendrePoly_sun**), g (hcFloat **), h (hcFloat **). Replace with std::vector / std::array / std::unique_ptr so copy, move and destruction are generated correctly.
- **M01 high** `src/pfss.h:92` CSSS_magfield — owning raw pointer member(s): assLegPoly (AssocLegendrePoly_sun**), g (double **), h (double **). Replace with std::vector / std::array / std::unique_ptr so copy, move and destruction are generated correctly.
- **M01 high** `src/pfss.h:132` PFSS_visualization — owning raw pointer member(s): magLines (hcDObject3D *). Replace with std::vector / std::array / std::unique_ptr so copy, move and destruction are generated correctly.
- **M05 medium** `src/pfss.cpp:32` pfss.cpp — 30 C-style cast(s) (L32, L68, L209, L228 … (+26)): static_cast / narrowing made visible; a cast in numeric code often hides a type choice. *(verify)*
- **M03 medium** `src/pfss.cpp:304` pfss.cpp — 14 call(s) to sprintf (L304, L308, L320, L324 … (+10)): std::format / std::ostringstream / snprintf.
- **M03 medium** `src/pfss.cpp:309` pfss.cpp — 14 call(s) to strcat (L309, L312, L313, L325 … (+10)): std::string.
- **M02 medium** `src/pfss.cpp:406` pfss.cpp — 23 `new` and 14 `delete` expression(s) (L406, L407, L408, L412, L413, L414 … (+31)): each is an ownership decision made by hand — std::vector / std::make_unique / std::array.
- **M03 medium** `src/pfss.cpp:1092` pfss.cpp — 8 call(s) to malloc (L1092, L1093, L1094, L1095 … (+4)): std::vector / std::make_unique.
- **M03 medium** `src/pfss.cpp:1276` pfss.cpp — 8 call(s) to free (L1276, L1277, L1278, L1279 … (+4)): RAII owner instead.
- **M04 low** `src/pfss.cpp:107` pfss.cpp — 21 use(s) of NULL: `nullptr` (L107, L108, L109, L115 … (+17)).
- **M07 low** `src/pfss.cpp:185` pfss.cpp — 17 fixed char buffer(s) (L185, L186, L297, L298 … (+13)): std::string / std::array<char, N>.
- **M03 low** `src/pfss.cpp:203` pfss.cpp — 15 call(s) to strncpy (L203, L226, L237, L257 … (+11)): std::string.

## Const-correctness (10)
- **C04 medium** `src/pfss.cpp:1289` pfss.cpp — `#define maxNumPointsPerMagLine 1000`: an untyped macro — `inline constexpr <type> maxNumPointsPerMagLine = 1000;` (in a namespace, typed, scoped, debuggable).
- **C04 medium** `src/pfss.cpp:1507` pfss.cpp — `#define outputwidth 800`: an untyped macro — `inline constexpr <type> outputwidth = 800;` (in a namespace, typed, scoped, debuggable).
- **C04 medium** `src/pfss.cpp:1508` pfss.cpp — `#define outputheight 200`: an untyped macro — `inline constexpr <type> outputheight = 200;` (in a namespace, typed, scoped, debuggable).
- **C01 medium** `src/pfss.h:47` PFSSsolution_SHC — 1 member function(s) look const-correct but are not declared const (verify each): exportCoefficients (L47, body reads only).
- **C01 medium** `src/pfss.h:62` PFSSsolution_SHC_sun — 1 member function(s) look const-correct but are not declared const (verify each): operator- (L62, body reads only).
- **C01 medium** `src/pfss.h:77` PFSSsolution_SHC_hoek — 1 member function(s) look const-correct but are not declared const (verify each): operator- (L77, body reads only).
- **C01 medium** `src/pfss.h:109` CSSS_magfield — 3 member function(s) look const-correct but are not declared const (verify each): eval (L109, body reads only), exportCoefficients (L112, body reads only), dump (L115, body reads only).
- **C05 low** `src/pfss.h:44` PFSSsolution_SHC — 1 function(s) whose result is the point of calling them lack `[[nodiscard]]` (importCoefficients) — e.g. a dropped `bool` from an I/O function is a silent failure.
- **C05 low** `src/pfss.h:111` CSSS_magfield — 1 function(s) whose result is the point of calling them lack `[[nodiscard]]` (load) — e.g. a dropped `bool` from an I/O function is a silent failure.
- **C02 low** `src/pfss.h:166` PFSS_visualization — 1 class-type parameter(s) passed by value (draw(GLuint programID)): `const T&` unless the function stores/moves it (verify: enums are fine by value).

## Cleanup (16)
- **L13 medium** `src/pfss.cpp:1000` pfss.cpp — exit() inside library code: return an error / throw so callers (and tests) can react (1, L1000).
- **L09 medium** `src/pfss.cpp:1040` PFSS_visualization::compareCoeffFiles — 246-line function: extract the phases into named helpers (only with the characterization tests green).
- **L03 low** `src/pfss.cpp:8` pfss.cpp — 2 C / quoted standard header include(s) (L8, L9): `<cstdio>`, `<cmath>` … in angle brackets.
- **L04 low** `src/pfss.cpp:35` pfss.cpp — 33 write(s) to std streams outside dump/print functions (L35, L64, L91, L100, L314, L316 … (+27)): route errors through one logging function or return/throw them; library code should not decide where messages go.
- **L09 low** `src/pfss.cpp:182` PFSSsolution_SHC::importCoefficients — 112-line function.
- **L05 low** `src/pfss.cpp:774` pfss.cpp — commented-out code L774–L775: delete it (git remembers).
- **L06 low** `src/pfss.cpp:1319` pfss.cpp — marker: TODO please review this
- **L06 low** `src/pfss.cpp:1320` pfss.cpp — marker: TODO please review this
- **L05 low** `src/pfss.cpp:1368` pfss.cpp — commented-out code L1368–L1369: delete it (git remembers).
- **L09 low** `src/pfss.cpp:1385` PFSS_visualization::loadAnimation — 121-line function.
- **L06 low** `src/pfss.cpp:1524` pfss.cpp — marker: TODO review this
- **L06 low** `src/pfss.cpp:1525` pfss.cpp — marker: TODO review this
- **L06 low** `src/pfss.cpp:1551` pfss.cpp — marker: TODO review this
- **L06 low** `src/pfss.cpp:1552` pfss.cpp — marker: TODO review this
- **L01 info** `src/pfss.cpp:15` pfss.cpp — `using namespace std` at file scope in a source file (acceptable; keep it out of headers).
- **L01 info** `src/pfss.cpp:16` pfss.cpp — `using namespace boost` at file scope in a source file (acceptable; keep it out of headers).

## Documentation (8)
- **D04 medium** `src/pfss.h:1` pfss.h — no `\file` block although the header declares 2 free function(s) (getDipoleField, getDipoleCurrentField): without it Doxygen documents none of the file's free functions.
- **D01 medium** `src/pfss.h:37` PFSSsolution_SHC — 3/17 public members undocumented: initNULL (L37), clear (L38), init (L39).
- **D01 medium** `src/pfss.h:54` PFSSsolution_SHC_sun — class PFSSsolution_SHC_sun has no Doxygen block: say what it models, its invariants, ownership and thread-safety.
- **D01 medium** `src/pfss.h:69` PFSSsolution_SHC_hoek — class PFSSsolution_SHC_hoek has no Doxygen block: say what it models, its invariants, ownership and thread-safety.
- **D01 medium** `src/pfss.h:72` PFSSsolution_SHC_hoek — 5/7 public members undocumented: PFSSsolution_SHC_hoek (L72), PFSSsolution_SHC_hoek (L73), ~PFSSsolution_SHC_hoek (L74), init (L79), eval (L81).
- **D01 medium** `src/pfss.h:105` CSSS_magfield — 7/17 public members undocumented: initNULL (L105), clear (L106), init (L107), eval (L109), load (L111), exportCoefficients (L112), dump (L115).
- **D01 medium** `src/pfss.h:127` PFSS_visualization — 17/32 public members undocumented: sun (L127), sources (L128), overlay (L130), magfield (L131), magLines (L132), drawScale (L133), lowerOrder (L138), contourProjScreenID (L146), PFSS_visualization (L148), PFSS_visualization (L149), ~PFSS_visualization (L150), init (L152) ….
- **D01 low** `src/pfss.h:64` PFSSsolution_SHC_sun — 2/7 public members undocumented: init (L64), eval (L66).

## Tests (1)
- **T01 high** `src/pfss.h:1` PFSSsolution_SHC, PFSSsolution_SHC_sun, PFSSsolution_SHC_hoek, CSSS_magfield, PFSS_visualization — no test file references PFSSsolution_SHC, PFSSsolution_SHC_sun, PFSSsolution_SHC_hoek, CSSS_magfield, PFSS_visualization (project test framework: gtest; installed: gtest, gtest_main, boost).

Next: `tu.py check` (compiler warnings), `tu.py tidy` (misc-const-correctness for locals, modernize-*), `doxy_check.py` (the real Doxygen warnings), `usages.py` before any signature change.
