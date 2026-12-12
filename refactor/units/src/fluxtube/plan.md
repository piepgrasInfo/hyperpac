# Refactoring plan: src/fluxtube

Files: `src/fluxtube.h`, `src/fluxtube.cpp`. Classes: threadParameter, Fluxtube.
Snapshot `before` taken 2026-10-11T16:10:25 @ 26e97b3.

| | before |
| --- | ---: |
| audit score (high / medium / low) | 64 (3 / 11 / 27) |
| public members documented | 17 / 43 |
| compiler warnings in the target files | 62 |
| clang-tidy diagnostics | 237 |
| doxygen warnings | 36 |
| tests referencing the unit | none |

Call sites (`usages.py`): 6 files; one maker - VisMagfield (createFluxtubes, the fluxtube test view), which nothing
makes. **The whole unit is parked.** The Delaunay field-line triangulation (MaglineTriangulation) is its engine.

## Findings that decide the plan

Read in full; a scratch probe (deleted) made tubes of six radial lines on a 5-shell grid in a headless GL context,
plain and under the sanitizers.

- Made and destroyed - empty, or from line arrays - it runs clean under ASan: the line container does not own its
  lines, the drawn object deletes them (they are its fragments).
- **FT1, a redraw frees the lines** (`fluxtube.cpp:864`): create3DObjects starts with hcDObject3D::init(), which
  destroys the fragments - the container's lines - while the container and the triangulations' payloads keep
  pointing at them. VisMagfield's sequence (append lines, create3DObjects, initFromContainer, which draws again):
  heap-use-after-free (probe, ASan).
- **FT2, levels past the grid** (`:189-210`): initFromContainer(lower, upper) triangulates up to `upper` unchecked;
  VisMagfield passes 50 - on a 5-shell grid a heap-buffer-overflow (probe, ASan).
- **FT3, reallocation** (`:150-187`): initFromContainer allocates the area, flux, point storages and triangulations
  again over init()'s, which leak.
- **FT4, isPointInsideFluxtube** (`:576`): createMaglineThroughPos(grid, point, true, false) - the debug print on
  and epsMin 0 (DM1's kind).
- **FT5, isMaglinePartOfFluxtube** (`:293`): with one line in the tube the second-nearest line stays null and is
  dereferenced when the nearest fails (reading).
- **FT6, refineTriangulationLevel** (`:350`): appends the subdivision's points - owned by a local set - to level 0's
  storage whatever the level: owned twice (reading).
- **FT7, the threaded check** (`:632-856`): volatile flags shared without atomics, a spinning loop, pthread_exit,
  exit(1) on a failed thread, sleep(1) polling; libstdc++'s internal `_Atomic_word` (MM6's kind).
- **FT8, small:** edgeInsideFT leaks its line and always returns false; the triangulation log's fopen unasked;
  expandFluxtube leaks its boundary list when it returns early.
- **Structure:** initNULL/init/clear over malloc'd arrays and `new[]`; reference members bound to the container's
  counts; a public `threadParameter` struct and `#define maglineStepSize` (unused); printf throughout; no docs,
  no tests.

## Plan

| # | Findings | Change | Behaviour | API / call sites | Pass |
| --- | --- | --- | --- | --- | --- |
| 1 | T01 | characterization of what runs clean: made empty and from lines; triangulated at every shell; drawn as wire and lines | - | - | tests |
| 2 | FT1-FT8 | per the question | changed | VisMagfield's calls | fix |
| 3 | S07, M01 | vectors and unique_ptrs for the arrays; constructors that construct; the thread struct private | preserved | - | A, B |
| 4 | - | const, PRINTERR, the define, the dead code | preserved | - | C, D |
| 5 | D01 | \file, the class, every member | - | - | E |
| 6 | - | strict warnings (62), the contract | - | - | F |

## Answered (2026-10-11)

- At the gate: **refactor**; the threaded check **std::thread, as MM6**.
- After it, asked: **FT9** - initFromContainer ignores getValuesAtHeight's failure: a line without a crossing at a
  shell is a point at the origin; every line misses the grid's top shell (it ends 3e-6 r_sol below) - fixed: such
  lines left out, a shell of fewer than 3 points not triangulated. Its cause in magline, **ML10** -
  getValuesAtHeight forgives 1% below the lowest sample, nothing above the highest - fixed in magline, its own
  commit.

- After it, asked: **FT6 corrected** - the double ownership claimed was wrong (the subdivision's points are owned
  once, by shell 0's storage, not their own shell's); refineTriangulationLevel leaks every line it rejects
  (LeakSanitizer) - fixed. **FT10** - expandFluxtube walks a copy of the boundary triangles that its own insertions
  free (heap-use-after-free) - fixed. **FT5** confirmed: UBSan's null member access.

## Questions for the user (as asked)

- The unit is parked: refactor (FT1-FT8 fixed, each with a test, then the passes) or go (left as it is, the findings
  recorded)?
- If refactored: the threaded check rewritten with std::thread as MM6, or made single-threaded?
