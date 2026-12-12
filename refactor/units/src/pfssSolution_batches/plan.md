# Refactoring plan: src/pfssSolution_batches

Files: `src/pfssSolution_batches.cpp`. Classes: none.
Snapshot `before` taken 2026-10-05T00:18:04 @ 07e1891 (dirty tree: 18 files).

| | before |
| --- | ---: |
| audit score (high / medium / low) | 16 (0 / 2 / 12) |
| public members documented | 0 / 0 |
| compiler warnings in the target files | 11 |
| clang-tidy diagnostics | 205 |
| doxygen warnings | 14 |
| tests referencing the unit | tests/test_XuBorovskyCompare.cpp:20, tests/test_carRotInfo.cpp:16, tests/test_euv.cpp:14, tests/test_filenames.cpp:14, tests/test_flares.cpp:23, tests/test_fonthandler.cpp:14, tests/test_footpointData.cpp:13, tests/test_grids.cpp:29, tests/test_hcCoordTransform.cpp:16, tests/test_hcCraftingRecipe.cpp, tests/test_hcDObject3D.cpp:29, tests/test_hcEngine.cpp:21, tests/test_hcImage.cpp:19, tests/test_hcImageFITS.cpp:21, tests/test_hcItem.cpp, tests/test_hcOrbit.cpp:21, tests/test_hcSSObjects.cpp:19, tests/test_hcSpacecraft.cpp:16, tests/test_hcStarSystem.cpp:18, tests/test_hcTime.cpp:19, tests/test_hcTimetable.cpp, tests/test_hcTools.cpp:9, tests/test_hcTrajectory.cpp:23, tests/test_hcVec.cpp:16, tests/test_instrument.cpp:18, tests/test_instrumentsACE.cpp:17, tests/test_instrumentsSTEREO.cpp:15, tests/test_instrumentsUlysses.cpp:13, tests/test_laplaceSolver.cpp:300, tests/test_pfss.cpp:12, tests/test_pfssSolutionInfo.cpp:17, tests/test_shaders.cpp:16, tests/test_spice.cpp:15, tests/test_swregimes.cpp:12, tests/test_textureContainer.cpp:18 |

Part of the pfssSolution unit: 15 of PFSSsolution's members, the batches and the parameter studies, all parked. The
plan, the findings (PS4, PS5) and the decisions are in `refactor/units/src/pfssSolution/plan.md`.
