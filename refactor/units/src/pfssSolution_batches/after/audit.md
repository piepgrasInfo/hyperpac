# Audit: src/pfssSolution_batches.cpp

Score **12** (high 0 · medium 1 · low 10 · info 1) · classes: none · public API documented 0% (0/0) · tests: tests/test_XuBorovskyCompare.cpp:20, tests/test_carRotInfo.cpp:16, tests/test_euv.cpp:14, tests/test_filenames.cpp:14, tests/test_flares.cpp:23, tests/test_fonthandler.cpp:14, tests/test_footpointData.cpp:13, tests/test_grids.cpp:29, tests/test_hcCoordTransform.cpp:16, tests/test_hcCraftingRecipe.cpp, tests/test_hcDObject3D.cpp:29, tests/test_hcEngine.cpp:21, tests/test_hcImage.cpp:19, tests/test_hcImageFITS.cpp:21, tests/test_hcItem.cpp, tests/test_hcOrbit.cpp:21, tests/test_hcSSObjects.cpp:19, tests/test_hcSpacecraft.cpp:16, tests/test_hcStarSystem.cpp:18, tests/test_hcTime.cpp:19, tests/test_hcTimetable.cpp, tests/test_hcTools.cpp:9, tests/test_hcTrajectory.cpp:23, tests/test_hcVec.cpp:16, tests/test_instrument.cpp:18, tests/test_instrumentsACE.cpp:17, tests/test_instrumentsSTEREO.cpp:15, tests/test_instrumentsUlysses.cpp:13, tests/test_laplaceSolver.cpp:300, tests/test_pfss.cpp:12, tests/test_pfssSolution.cpp:16, tests/test_pfssSolutionInfo.cpp:17, tests/test_shaders.cpp:16, tests/test_spice.cpp:15, tests/test_swregimes.cpp:12, tests/test_textureContainer.cpp:18

Project conventions: build `make` (+CUDA) · C++20 · docs `qt` · guards `ifndef` · null `mixed` · indent `mixed` · float alias `hcFloat` · errors `mixed (30 throw, 691 error returns)`

## Memory (1)
- **M07 low** `src/pfssSolution_batches.cpp:413` pfssSolution_batches.cpp — 1 fixed char buffer(s) (L413): std::string / std::array<char, N>.

## Cleanup (11)
- **L13 medium** `src/pfssSolution_batches.cpp:512` pfssSolution_batches.cpp — exit() inside library code: return an error / throw so callers (and tests) can react (1, L512).
- **L10 low** `src/pfssSolution_batches.cpp:23` PFSSsolution::batchKielSHC — 6 parameters: group them in a struct (options object).
- **L10 low** `src/pfssSolution_batches.cpp:130` PFSSsolution::batchFootpointAnalysis — 7 parameters: group them in a struct (options object).
- **L10 low** `src/pfssSolution_batches.cpp:343` PFSSsolution::compare2Stanford — 10 parameters: group them in a struct (options object).
- **L10 low** `src/pfssSolution_batches.cpp:371` PFSSsolution::compareSHCorders — 6 parameters: group them in a struct (options object).
- **L10 low** `src/pfssSolution_batches.cpp:393` PFSSsolution::compareRdist — 6 parameters: group them in a struct (options object).
- **L05 low** `src/pfssSolution_batches.cpp:504` pfssSolution_batches.cpp — commented-out code L504–L506: delete it (git remembers).
- **L04 low** `src/pfssSolution_batches.cpp:511` pfssSolution_batches.cpp — 1 write(s) to std streams outside dump/print functions (L511): route errors through one logging function or return/throw them; library code should not decide where messages go.
- **L10 low** `src/pfssSolution_batches.cpp:550` PFSSsolution::paramStudyThresh — 6 parameters: group them in a struct (options object).
- **L10 low** `src/pfssSolution_batches.cpp:586` PFSSsolution::paramStudyRss — 6 parameters: group them in a struct (options object).
- **L01 info** `src/pfssSolution_batches.cpp:19` pfssSolution_batches.cpp — `using namespace std` at file scope in a source file (acceptable; keep it out of headers).

Next: `tu.py check` (compiler warnings), `tu.py tidy` (misc-const-correctness for locals, modernize-*), `doxy_check.py` (the real Doxygen warnings), `usages.py` before any signature change.
