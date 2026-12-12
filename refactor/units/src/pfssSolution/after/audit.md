# Audit: src/pfssSolution.h + src/pfssSolution.cpp

Score **61** (high 0 · medium 4 · low 53 · info 1) · classes: PFSSsolution · public API documented 100% (43/43) · tests: tests/test_euv.cpp:242, tests/test_laplaceSolver.cpp:13, tests/test_pfssSolution.cpp:9

Project conventions: build `make` (+CUDA) · C++20 · docs `qt` · guards `ifndef` · null `mixed` · indent `mixed` · float alias `hcFloat` · errors `mixed (30 throw, 691 error returns)`

## Structure (1)
- **S09 low** `src/pfssSolution.h:52` PFSSsolution — 4 public data member(s) (method, solver, info, photBoundary) next to 39 member functions that maintain them: invariants cannot hold. Make them private with accessors — or, if this is a plain value type, say so in the class doc and keep it a struct. *(verify)*

## Memory (1)
- **M02 medium** `src/pfssSolution.cpp:423` pfssSolution.cpp — 13 `new` and 6 `delete` expression(s) (L423, L632, L633, L645, L646, L676 … (+13)): each is an ownership decision made by hand — std::vector / std::make_unique / std::array.

## Const-correctness (3)
- **C01 medium** `src/pfssSolution.h:101` PFSSsolution — 6 member function(s) look const-correct but are not declared const (verify each): save (L101, body reads only), mapHeightLevel (L146, body reads only), compareAnaInter (L315, by name; no body found), compareSHCorders (L325, by name; no body found), compareRdist (L337, by name; no body found), createProjectedView (L455, body reads only).
- **C05 low** `src/pfssSolution.h:96` PFSSsolution — 22 function(s) whose result is the point of calling them lack `[[nodiscard]]` (loadPhotBoundary, save, load, computeKielSHC, computeKielGrid, mapHeightLevel, multiMapSolution, computeAndMapKielSHC …) — e.g. a dropped `bool` from an I/O function is a silent failure.
- **C02 low** `src/pfssSolution.h:434` PFSSsolution — 2 class-type parameter(s) passed by value (createWhitelightCorona(std::string fnLOS), createWhitelightCorona(std::string fnImgCor)): `const T&` unless the function stores/moves it (verify: enums are fine by value).

## Cleanup (53)
- **L09 medium** `src/pfssSolution.cpp:736` PFSSsolution::footpointAnalysis — 218-line function: extract the phases into named helpers (only with the characterization tests green).
- **L09 medium** `src/pfssSolution.cpp:1212` PFSSsolution::createProjectedView — 226-line function: extract the phases into named helpers (only with the characterization tests green).
- **L05 low** `src/pfssSolution.cpp:175` pfssSolution.cpp — commented-out code L175–L177: delete it (git remembers).
- **L10 low** `src/pfssSolution.cpp:248` PFSSsolution::computeKielGrid — 6 parameters: group them in a struct (options object).
- **L10 low** `src/pfssSolution.cpp:293` PFSSsolution::loadAndMapCSSS — 6 parameters: group them in a struct (options object).
- **L10 low** `src/pfssSolution.cpp:375` PFSSsolution::mapHeightLevel — 6 parameters: group them in a struct (options object).
- **L11 low** `src/pfssSolution.cpp:375` PFSSsolution::mapHeightLevel — 2 bool parameters (sinLatFormat, compCoords): call sites read `f(true, false)`; an enum class per flag.
- **L11 low** `src/pfssSolution.cpp:420` PFSSsolution::multiMapSolution — 3 bool parameters (computeIntermediateHeightLevels, sinLatFormat, compCoords): call sites read `f(true, false)`; an enum class per flag.
- **L05 low** `src/pfssSolution.cpp:431` pfssSolution.cpp — commented-out code L431–L432: delete it (git remembers).
- **L05 low** `src/pfssSolution.cpp:438` pfssSolution.cpp — commented-out code L438–L439: delete it (git remembers).
- **L09 low** `src/pfssSolution.cpp:492` PFSSsolution::EUVanalysis — 135-line function.
- **L10 low** `src/pfssSolution.cpp:492` PFSSsolution::EUVanalysis — 7 parameters: group them in a struct (options object).
- **L05 low** `src/pfssSolution.cpp:671` pfssSolution.cpp — commented-out code L671–L672: delete it (git remembers).
- **L04 low** `src/pfssSolution.cpp:719` pfssSolution.cpp — 27 write(s) to std streams outside dump/print functions (L719, L886, L887, L888, L889, L890 … (+21)): route errors through one logging function or return/throw them; library code should not decide where messages go.
- **L10 low** `src/pfssSolution.cpp:957` PFSSsolution::computeAndMapKielSHC — 7 parameters: group them in a struct (options object).
- **L10 low** `src/pfssSolution.cpp:965` PFSSsolution::computeAndMapKielGrid — 9 parameters: group them in a struct (options object).
- **L10 low** `src/pfssSolution.cpp:984` PFSSsolution::loadAndMapStanfordSHC — 6 parameters: group them in a struct (options object).
- **L05 low** `src/pfssSolution.cpp:1094` pfssSolution.cpp — commented-out code L1094–L1097: delete it (git remembers).
- **L05 low** `src/pfssSolution.cpp:1141` pfssSolution.cpp — commented-out code L1141–L1142: delete it (git remembers).
- **L05 low** `src/pfssSolution.cpp:1157` pfssSolution.cpp — commented-out code L1157–L1159: delete it (git remembers).
- **L05 low** `src/pfssSolution.cpp:1161` pfssSolution.cpp — commented-out code L1161–L1162: delete it (git remembers).
- **L05 low** `src/pfssSolution.cpp:1194` pfssSolution.cpp — commented-out code L1194–L1195: delete it (git remembers).
- **L10 low** `src/pfssSolution.cpp:1212` PFSSsolution::createProjectedView — 10 parameters: group them in a struct (options object).
- **L05 low** `src/pfssSolution.cpp:1220` pfssSolution.cpp — commented-out code L1220–L1221: delete it (git remembers).
- **L05 low** `src/pfssSolution.cpp:1242` pfssSolution.cpp — commented-out code L1242–L1243: delete it (git remembers).
- **L05 low** `src/pfssSolution.cpp:1266` pfssSolution.cpp — commented-out code L1266–L1267: delete it (git remembers).
- **L05 low** `src/pfssSolution.cpp:1388` pfssSolution.cpp — commented-out code L1388–L1389: delete it (git remembers).
- **L05 low** `src/pfssSolution.cpp:1413` pfssSolution.cpp — commented-out code L1413–L1414: delete it (git remembers).
- **L05 low** `src/pfssSolution.cpp:1429` pfssSolution.cpp — commented-out code L1429–L1434: delete it (git remembers).
- **L05 low** `src/pfssSolution.cpp:1481` pfssSolution.cpp — commented-out code L1481–L1482: delete it (git remembers).
- **L05 low** `src/pfssSolution.cpp:1703` pfssSolution.cpp — commented-out code L1703–L1704: delete it (git remembers).
- **L10 low** `src/pfssSolution.h:133` PFSSsolution::computeKielGrid — 6 parameters: group them in a struct (options object).
- **L10 low** `src/pfssSolution.h:146` PFSSsolution::mapHeightLevel — 6 parameters: group them in a struct (options object).
- **L11 low** `src/pfssSolution.h:146` PFSSsolution::mapHeightLevel — 2 bool parameters (sinLatFormat, compCoords).
- **L11 low** `src/pfssSolution.h:169` PFSSsolution::multiMapSolution — 3 bool parameters (computeIntermediateHeightLevels, sinLatFormat, compCoords).
- **L10 low** `src/pfssSolution.h:182` PFSSsolution::loadAndMapCSSS — 6 parameters: group them in a struct (options object).
- **L10 low** `src/pfssSolution.h:195` PFSSsolution::computeAndMapKielSHC — 7 parameters: group them in a struct (options object).
- **L10 low** `src/pfssSolution.h:210` PFSSsolution::computeAndMapKielGrid — 9 parameters: group them in a struct (options object).
- **L10 low** `src/pfssSolution.h:236` PFSSsolution::loadAndMapStanfordSHC — 6 parameters: group them in a struct (options object).
- **L10 low** `src/pfssSolution.h:252` PFSSsolution::batchKielSHC — 6 parameters: group them in a struct (options object).
- **L10 low** `src/pfssSolution.h:282` PFSSsolution::paramStudyThresh — 6 parameters: group them in a struct (options object).
- **L10 low** `src/pfssSolution.h:295` PFSSsolution::paramStudyRss — 6 parameters: group them in a struct (options object).
- **L10 low** `src/pfssSolution.h:325` PFSSsolution::compareSHCorders — 6 parameters: group them in a struct (options object).
- **L10 low** `src/pfssSolution.h:337` PFSSsolution::compareRdist — 6 parameters: group them in a struct (options object).
- **L10 low** `src/pfssSolution.h:354` PFSSsolution::compare2Stanford — 10 parameters: group them in a struct (options object).
- **L11 low** `src/pfssSolution.h:354` PFSSsolution::compare2Stanford — 2 bool parameters (rDistribution, mapIntermediateHeights).
- **L10 low** `src/pfssSolution.h:376` PFSSsolution::batchFootpointAnalysis — 7 parameters: group them in a struct (options object).
- **L10 low** `src/pfssSolution.h:407` PFSSsolution::EUVanalysis — 7 parameters: group them in a struct (options object).
- **L10 low** `src/pfssSolution.h:421` PFSSsolution::batchCoronagraphAnalysis — 8 parameters: group them in a struct (options object).
- **L10 low** `src/pfssSolution.h:434` PFSSsolution::createWhitelightCorona — 7 parameters: group them in a struct (options object).
- **L05 low** `src/pfssSolution.h:438` pfssSolution.h — commented-out code L438–L439: delete it (git remembers).
- **L10 low** `src/pfssSolution.h:455` PFSSsolution::createProjectedView — 10 parameters: group them in a struct (options object).
- **L01 info** `src/pfssSolution.cpp:19` pfssSolution.cpp — `using namespace std` at file scope in a source file (acceptable; keep it out of headers).

Next: `tu.py check` (compiler warnings), `tu.py tidy` (misc-const-correctness for locals, modernize-*), `doxy_check.py` (the real Doxygen warnings), `usages.py` before any signature change.
