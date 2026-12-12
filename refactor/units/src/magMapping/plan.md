# Refactoring plan: src/magMapping

Files: `src/magMapping.h`, `src/magMapping.cpp`. Classes: threadParameterMagMapping, MagMapping.
Snapshot `before` taken 2026-10-10T22:49:52 @ fd656d6.

| | before |
| --- | ---: |
| audit score (high / medium / low) | 81 (1 / 13 / 50) |
| public members documented | 35 / 47 |
| compiler warnings in the target files | 75 |
| clang-tidy diagnostics | 383 |
| doxygen warnings | 56 |
| tests referencing the unit | tests/test_pfssSolution.cpp:208 |

Call sites (`usages.py`): 15 files. Live: pfssSolution (computes, stores and exports mappings: createAtHeight,
exportBinary/importBinary, exportASCII, the three image exports), DPFSSsolution and helioMagfield (load them), euv,
ellipticalGrid (getCoords/setCoords, convertMagMapping), DMagMapping (derives). No caller outside: getOpenFlux,
diffFootpoints, exportImageFootpoint, convertMagMap2bmp, drawEcliptic; getExpansionFactorComment and
createProjectedView are declared and never defined (the latter's body, with plotLine and createOcculterMap, is
commented out).

## Findings that decide the plan

Read in full; a scratch probe (deleted) mapped a radial PFSS solution at 2 r_sol (5 x 10).

- **MM1, importBinary** (`magMapping.cpp:363-402`; BUGS.md's row from pfssSolutionInfo): its floats read through a
  `new float`/`new double` deleted as a `char *` - ASan stops every stored map's read (`:399`) - and the stream
  never asked; the sizes taken from the file unchecked.
- **MM2, the mapping's time** (`:555`; BUGS.md, from pfssSolution): `timeStart` never set - "took 8.44938e+08 s to
  map" (probe).
- **MM5, operator() on no lines** (`:185-189`): `exit(1)`.
- **MM6, the threaded mapping** (`:607-747`): the running count and flags are `volatile` ints shared without
  atomics (the main thread reads them unlocked), the main thread spins while threads run and sleeps a second at the
  end, a failed pthread_create and an "impossible" state end the program (`exit(1)`, one message profane); the
  header's `typedef int _Atomic_word` redefines libstdc++'s name for it (refactor/README.md).
- **MM7, the ASCII header** (`:776`): "computationalCoordinates:" is printed from sinLatFormat.
- **Parked - with bugs, found reading:** getOpenFlux, diffFootpoints and exportImageFootpoint read `coords` as
  (theta, phi) - they are (r, theta, phi) since an older Vec2D: getOpenFlux of an all-open radial map is 0 (probe;
  about 6.8e18 expected) with 4350 characters of "position does not coincide", and leaks its two arrays on each skip
  (MM3, MM4). convertMagMap2bmp, drawEcliptic; the commented createProjectedView and helpers; the two declarations
  without definitions.
- **Not changed, for its unit:** DMagMapping's createAtHeight hides this one (BUGS.md, float parameters).

**Structure:** initNULL/clear/init with raw `Magline **` and `Vec3D *` arrays and hand-written copies; C strings
(sprintf/strcat into caller buffers, fopen) in the ASCII export; cerr/printf; non-const getters; `NULL`; C casts.

## Plan

| # | Findings | Change | Behaviour | API / call sites | Pass |
| --- | --- | --- | --- | --- | --- |
| 1 | T01 | characterization: a radial solution mapped single- and multi-threaded (every line open, positive, through its pixel), the coordinates, the binary layout and round trip, the image and ASCII exports, copies | - | - | tests |
| 2 | MM1 | read at the file's precision, the stream asked | changed | - | fix |
| 3 | MM2 | the start set | changed | - | fix |
| 4 | MM5 | reported, an empty line returned | changed | - | fix |
| 5 | MM6 | per the question | changed | - | fix |
| 6 | MM7 | the label from compCoords | changed | - | fix |
| 7 | S07, M01 | default member initialisers; the lines a vector of unique_ptr (or of Magline), the coords a vector; rule of zero | preserved | (operator() returns Magline&) | A, B |
| 8 | - | const getters and locals | preserved | - | C |
| 9 | - | PRINTERR, the ASCII export with std::string, named casts, NULL | preserved | - | D |
| 10 | - | \file, the class, every member, the binary layout | - | - | E |
| 11 | - | strict warnings (75), the contract | - | - | F |

## Questions for the user

- MM1, MM2, MM5, MM7: fix.
- MM6: rewrite the threaded mapping with std::thread workers taking lines from an atomic counter (no spinning, no
  exits, the typedef gone), or keep its shape with std::atomic and no exits.
- The parked functions (and MM3/MM4 in them): refactor (fixing the coordinate reads and the leak) or go.
