# Refactoring plan: src/visMagfield

Files: `src/visMagfield.h`, `src/visMagfield.cpp`. Classes: VisMagfield.
Snapshot `before` taken 2026-10-11T20:55:55 @ f35cfcc.

| | before |
| --- | ---: |
| audit score (high / medium / low) | 59 (2 / 11 / 27) |
| public members documented | 11 / 62 |
| compiler warnings in the target files | 92 |
| clang-tidy diagnostics | 151 |
| doxygen warnings | 62 |
| tests referencing the unit | none |

Call sites (`usages.py`): none live - laplaceSolverApp, its only holder, is commented out (engine/application.h).
**The whole unit is parked.** It is Fluxtube's only maker: an old scene with its own camera, light, overlay and keys
that bundles the active solution's inverse map into flux tubes and debugs one.

## Findings that decide the plan

Read in full (1350 lines).

- **VM1, members never set** (`visMagfield.cpp:62-69`): initNULL sets four pointers; fluxtubeActual,
  idConsideredFluxtube, numFluxtubes, fluxTubePointer, numTriangPoints, texID, primitiveID, maglineID,
  tFluxtubeAnimPtr, the overlay text IDs and more are read uninitialised - draw() asks fluxtubeActual first.
- **VM2, delete for new[]** (`:121`): createFluxtubes frees the ID array with delete.
- **VM3, type punning** (`:365-477`): mergeFluxtubes keeps fluxtube IDs (ints) in a Vec2D's floats through
  reinterpret_cast - undefined (strict aliasing).
- **VM4, the merge's condition** (`:393`): `fluxTubeID[ind1] && fluxTubeID[ind2]` - ID 0 counts as none and -1 (no
  tube) as one.
- **VM5, the wrong neighbour** (`:291`): initialFluxtubeGuess asks whether line (j, k) is valid where it means
  (j2, k2).
- **VM6, declared, never defined:** the photosphere-file constructor, triangulateFluxtube, loadPhotMap, initGrid,
  drawGrid, loadSuperConfig, mapSolution, folderBatchProcess.
- **Also:** operator= ends the program (exit(1)) instead of being deleted; the path copied by sprintf into
  char[1000]; control() is 600 lines of static key flags (GLFW polled, KeyBindings elsewhere now) with three
  commented key blocks; draw(GLuint) throws; printf throughout; malloc'd tube arrays.

## Answered at the gate (2026-10-11)

- **Refactor**; the eight undefined members **kept, marked parked**.
- Found writing the tests: VM3 is no aliasing nicety - Vec2D is double now, the ints punned through floats come back
  as garbage, the merge never merges and loops forever once two tubes need merging (a test hung). VM7, from
  reading: createFluxtubes deletes the old tubes while the scene still holds them.

## Questions for the user (as asked)

- The unit is parked: refactor or go?
- The eight declared, never defined members: keep the declarations (marked parked), or drop them?
