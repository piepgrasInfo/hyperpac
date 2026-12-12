# Audit: src/pfssSolution.h + src/pfssSolution.cpp

Score **79** (high 0 · medium 10 · low 59 · info 1) · classes: PFSSsolution · public API documented 72% (35/48) · tests: tests/test_euv.cpp:242, tests/test_laplaceSolver.cpp:13

Project conventions: build `make` (+CUDA) · C++20 · docs `qt` · guards `ifndef` · null `mixed` · indent `mixed` · float alias `hcFloat` · errors `mixed (30 throw, 675 error returns)`

## Structure (4)
- **S01 medium** `src/pfssSolution.h:23` PFSSsolution — rule of five incomplete: user-defined dtor; missing move_assign/move_ctor — the class owns no resource: remove or `= default` the user-provided ones so copy and move are generated (rule of zero).
- **S07 medium** `src/pfssSolution.h:36` PFSSsolution — two-phase initialisation (initNULL(), clear(), init()): objects exist in a not-yet-initialised state and every path must remember to call clear(). Initialise in the constructor's initializer list / default member initializers, free in the destructor (RAII), and drop the public init/clear pair or make it private.
- **S09 low** `src/pfssSolution.h:26` PFSSsolution — 4 public data member(s) (method, solver, info, photBoundary) next to 42 member functions that maintain them: invariants cannot hold. Make them private with accessors — or, if this is a plain value type, say so in the class doc and keep it a struct. *(verify)*
- **S01 low** `src/pfssSolution.h:34` PFSSsolution — empty user-provided destructor: it suppresses implicit move operations — `= default` or remove it.

## Memory (4)
- **M05 medium** `src/pfssSolution.cpp:83` pfssSolution.cpp — 13 C-style cast(s) (L83, L303, L559, L560 … (+9)): static_cast / narrowing made visible; a cast in numeric code often hides a type choice. *(verify)*
- **M02 medium** `src/pfssSolution.cpp:449` pfssSolution.cpp — 15 `new` and 6 `delete` expression(s) (L449, L501, L507, L653, L654, L666 … (+15)): each is an ownership decision made by hand — std::vector / std::make_unique / std::array.
- **M07 low** `src/pfssSolution.cpp:353` pfssSolution.cpp — 1 fixed char buffer(s) (L353): std::string / std::array<char, N>.
- **M04 low** `src/pfssSolution.cpp:656` pfssSolution.cpp — 5 use(s) of NULL: `nullptr` (L656, L802, L803, L804 … (+1)).

## Const-correctness (4)
- **C01 medium** `src/pfssSolution.h:43` PFSSsolution — 7 member function(s) look const-correct but are not declared const (verify each): getFilenamePhotMagfield (L43, body reads only), getFilenameGrid (L46, body reads only), getFilenameConfig (L49, body reads only), compareAnaInter (L140, by name; no body found), compareSHCorders (L142, by name; no body found), compareRdist (L145, by name; no body found), createProjectedView (L182, body reads only).
- **C03 low** `src/pfssSolution.h:36` PFSSsolution — 3 member function(s) use no instance state (initNULL (L36), isDirSet (L40), insertFootpointData (L167)): make them static or free functions (verify).
- **C05 low** `src/pfssSolution.h:40` PFSSsolution — 23 function(s) whose result is the point of calling them lack `[[nodiscard]]` (isDirSet, loadPhotBoundary, save, load, computeKielSHC, computeKielGrid, mapHeightLevel, multiMapSolution …) — e.g. a dropped `bool` from an I/O function is a silent failure.
- **C02 low** `src/pfssSolution.h:176` PFSSsolution — 2 class-type parameter(s) passed by value (createWhitelightCorona(std::string fnLOS), createWhitelightCorona(std::string fnImgCor)): `const T&` unless the function stores/moves it (verify: enums are fine by value).

## Cleanup (55)
- **L09 medium** `src/pfssSolution.cpp:756` PFSSsolution::footpointAnalysis — 220-line function: extract the phases into named helpers (only with the characterization tests green).
- **L09 medium** `src/pfssSolution.cpp:1279` PFSSsolution::createProjectedView — 222-line function: extract the phases into named helpers (only with the characterization tests green).
- **L04 low** `src/pfssSolution.cpp:58` pfssSolution.cpp — 38 write(s) to std streams outside dump/print functions (L58, L104, L112, L315, L357, L739 … (+32)): route errors through one logging function or return/throw them; library code should not decide where messages go.
- **L05 low** `src/pfssSolution.cpp:200` pfssSolution.cpp — commented-out code L200–L202: delete it (git remembers).
- **L06 low** `src/pfssSolution.cpp:208` pfssSolution.cpp — marker: TODO: this does not load maxsinlat and doesnt init members like scaling factors
- **L06 low** `src/pfssSolution.cpp:245` pfssSolution.cpp — marker: TODO: here you need to add r_ss to constructor
- **L10 low** `src/pfssSolution.cpp:265` PFSSsolution::computeKielGrid — 6 parameters: group them in a struct (options object).
- **L06 low** `src/pfssSolution.cpp:309` pfssSolution.cpp — marker: TODO not working so far
- **L10 low** `src/pfssSolution.cpp:310` PFSSsolution::loadAndMapCSSS — 6 parameters: group them in a struct (options object).
- **L10 low** `src/pfssSolution.cpp:399` PFSSsolution::mapHeightLevel — 6 parameters: group them in a struct (options object).
- **L11 low** `src/pfssSolution.cpp:399` PFSSsolution::mapHeightLevel — 2 bool parameters (sinLatFormat, compCoords): call sites read `f(true, false)`; an enum class per flag.
- **L11 low** `src/pfssSolution.cpp:446` PFSSsolution::multiMapSolution — 3 bool parameters (computeIntermediateHeightLevels, sinLatFormat, compCoords): call sites read `f(true, false)`; an enum class per flag.
- **L09 low** `src/pfssSolution.cpp:518` PFSSsolution::EUVanalysis — 131-line function.
- **L10 low** `src/pfssSolution.cpp:518` PFSSsolution::EUVanalysis — 7 parameters: group them in a struct (options object).
- **L05 low** `src/pfssSolution.cpp:691` pfssSolution.cpp — commented-out code L691–L692: delete it (git remembers).
- **L10 low** `src/pfssSolution.cpp:997` PFSSsolution::computeAndMapKielSHC — 7 parameters: group them in a struct (options object).
- **L10 low** `src/pfssSolution.cpp:1022` PFSSsolution::computeAndMapKielGrid — 9 parameters: group them in a struct (options object).
- **L10 low** `src/pfssSolution.cpp:1058` PFSSsolution::loadAndMapStanfordSHC — 6 parameters: group them in a struct (options object).
- **L05 low** `src/pfssSolution.cpp:1159` pfssSolution.cpp — commented-out code L1159–L1162: delete it (git remembers).
- **L05 low** `src/pfssSolution.cpp:1204` pfssSolution.cpp — commented-out code L1204–L1205: delete it (git remembers).
- **L05 low** `src/pfssSolution.cpp:1220` pfssSolution.cpp — commented-out code L1220–L1222: delete it (git remembers).
- **L05 low** `src/pfssSolution.cpp:1224` pfssSolution.cpp — commented-out code L1224–L1225: delete it (git remembers).
- **L05 low** `src/pfssSolution.cpp:1262` pfssSolution.cpp — commented-out code L1262–L1263: delete it (git remembers).
- **L10 low** `src/pfssSolution.cpp:1279` PFSSsolution::createProjectedView — 10 parameters: group them in a struct (options object).
- **L05 low** `src/pfssSolution.cpp:1286` pfssSolution.cpp — commented-out code L1286–L1287: delete it (git remembers).
- **L05 low** `src/pfssSolution.cpp:1307` pfssSolution.cpp — commented-out code L1307–L1308: delete it (git remembers).
- **L05 low** `src/pfssSolution.cpp:1330` pfssSolution.cpp — commented-out code L1330–L1331: delete it (git remembers).
- **L05 low** `src/pfssSolution.cpp:1453` pfssSolution.cpp — commented-out code L1453–L1454: delete it (git remembers).
- **L05 low** `src/pfssSolution.cpp:1476` pfssSolution.cpp — commented-out code L1476–L1477: delete it (git remembers).
- **L05 low** `src/pfssSolution.cpp:1492` pfssSolution.cpp — commented-out code L1492–L1497: delete it (git remembers).
- **L05 low** `src/pfssSolution.cpp:1542` pfssSolution.cpp — commented-out code L1542–L1543: delete it (git remembers).
- **L05 low** `src/pfssSolution.cpp:1764` pfssSolution.cpp — commented-out code L1764–L1765: delete it (git remembers).
- **L10 low** `src/pfssSolution.h:70` PFSSsolution::computeKielGrid — 6 parameters: group them in a struct (options object).
- **L10 low** `src/pfssSolution.h:74` PFSSsolution::mapHeightLevel — 6 parameters: group them in a struct (options object).
- **L11 low** `src/pfssSolution.h:74` PFSSsolution::mapHeightLevel — 2 bool parameters (sinLatFormat, computationalCoords).
- **L11 low** `src/pfssSolution.h:84` PFSSsolution::multiMapSolution — 3 bool parameters (computeIntermediateHeightLevels, sinLatFormat, computaionalCoords).
- **L10 low** `src/pfssSolution.h:88` PFSSsolution::loadAndMapCSSS — 6 parameters: group them in a struct (options object).
- **L06 low** `src/pfssSolution.h:90` pfssSolution.h — marker: TODO: not working so far)						*/
- **L10 low** `src/pfssSolution.h:92` PFSSsolution::computeAndMapKielSHC — 7 parameters: group them in a struct (options object).
- **L10 low** `src/pfssSolution.h:96` PFSSsolution::computeAndMapKielGrid — 9 parameters: group them in a struct (options object).
- **L10 low** `src/pfssSolution.h:104` PFSSsolution::loadAndMapStanfordSHC — 6 parameters: group them in a struct (options object).
- **L10 low** `src/pfssSolution.h:112` PFSSsolution::batchKielSHC — 6 parameters: group them in a struct (options object).
- **L10 low** `src/pfssSolution.h:122` PFSSsolution::paramStudyThresh — 6 parameters: group them in a struct (options object).
- **L10 low** `src/pfssSolution.h:127` PFSSsolution::paramStudyRss — 6 parameters: group them in a struct (options object).
- **L10 low** `src/pfssSolution.h:142` PFSSsolution::compareSHCorders — 6 parameters: group them in a struct (options object).
- **L10 low** `src/pfssSolution.h:145` PFSSsolution::compareRdist — 6 parameters: group them in a struct (options object).
- **L10 low** `src/pfssSolution.h:149` PFSSsolution::compare2Stanford — 10 parameters: group them in a struct (options object).
- **L11 low** `src/pfssSolution.h:149` PFSSsolution::compare2Stanford — 2 bool parameters (rDistribution, mapIntermediateHeights).
- **L10 low** `src/pfssSolution.h:156` PFSSsolution::batchFootpointAnalysis — 7 parameters: group them in a struct (options object).
- **L10 low** `src/pfssSolution.h:169` PFSSsolution::EUVanalysis — 7 parameters: group them in a struct (options object).
- **L10 low** `src/pfssSolution.h:173` PFSSsolution::batchCoronagraphAnalysis — 8 parameters: group them in a struct (options object).
- **L10 low** `src/pfssSolution.h:176` PFSSsolution::createWhitelightCorona — 7 parameters: group them in a struct (options object).
- **L05 low** `src/pfssSolution.h:179` pfssSolution.h — commented-out code L179–L180: delete it (git remembers).
- **L10 low** `src/pfssSolution.h:182` PFSSsolution::createProjectedView — 10 parameters: group them in a struct (options object).
- **L01 info** `src/pfssSolution.cpp:21` pfssSolution.cpp — `using namespace std` at file scope in a source file (acceptable; keep it out of headers).

## Documentation (3)
- **D04 medium** `src/pfssSolution.h:1` pfssSolution.h — no `\file` block although the header declares 1 free function(s) (rescaleAnalysis): without it Doxygen documents none of the file's free functions.
- **D01 medium** `src/pfssSolution.h:23` PFSSsolution — class PFSSsolution has no Doxygen block: say what it models, its invariants, ownership and thread-safety.
- **D01 medium** `src/pfssSolution.h:36` PFSSsolution — 13/48 public members undocumented: initNULL (L36), clear (L37), init (L38), paramStudyRadialRes (L138), compareAnaInter (L140), compareSHCorders (L142), compareRdist (L145), footpointAnalysis (L154), insertFootpointData (L167), batchCoronagraphAnalysis (L173), createWhitelightCorona (L176), createProjectedView (L182) ….

Next: `tu.py check` (compiler warnings), `tu.py tidy` (misc-const-correctness for locals, modernize-*), `doxy_check.py` (the real Doxygen warnings), `usages.py` before any signature change.
