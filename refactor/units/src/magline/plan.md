# Refactoring plan: src/magline

Files: `src/magline.h`, `src/magline.cpp`. Classes: Magline.
Snapshot `before` taken 2026-10-10T17:46:32 @ f360474.

| | before |
| --- | ---: |
| audit score (high / medium / low) | 46 (1 / 11 / 19) |
| public members documented | 21 / 28 |
| compiler warnings in the target files | 9 |
| clang-tidy diagnostics | 226 |
| doxygen warnings | 26 |
| tests referencing the unit | tests/test_delaunayTriangulationSpherical.cpp:466, tests/test_delaunayTriangulationUtils.cpp:240, tests/test_instrument.cpp:12, tests/support/globals.cpp:22 |

Call sites (`usages.py`): 17 files outside the unit - DMagline (derives: Magline3D), magMapping, fluxtube,
interpMagField, instrument, pfssSolution, delaunayTriangulationUtils, ellipticalGrid, visMagfield, main.cpp and the
tests. `magdata`/`posdata` are indexed everywhere outside the pair (no pointer arithmetic, no assignment): 9 files.
Stored magnetic maps write every line through `exportBinary` (magMapping.cpp:356, :396) - the byte layout stays.

## Findings that decide the plan

Read in full; a scratch probe (deleted) traced lines through a radial and a nearly azimuthal field on a 5-shell grid.

- **ML1, the elliptical cast** (`magline.cpp:148`, `:354`): every grid is cast to `EllipticalGrid &`, a plain
  SphericalGrid too - UBSan halts on it (probe; BUGS.md's row from pfssSolution). The reference is used only when
  `isElliptical()`.
- **ML2, a line of more than 1000 samples** (`:656-687`): both directions valid but together over 1000 samples -
  the code 32 is set and the data not copied, but `numSamples` is still set to the sum (1060 in the probe, B = (0.007,
  0, 1)), and the sort reads `posdata[1059]` of a 1000-entry array (ASan: `:696`). The line then comes out *valid*
  and the returned code is 64, not 32 (ML4). Every later reader of `numSamples` entries reads past the arrays
  (export, dump, `operator=` writes past them).
- **ML3, exit(1)** (`:661-666`): a start the grid cannot evaluate (theta beyond 2 pi, probe) leaves both directions
  empty and ends the program.
- **ML4, the returned code** (`:726`, `:730`): the documented code is gathered in `retval`, but both success paths
  return `error` - the upward trace's raw flags (another encoding) plus 64. Callers test `<= 1` (DMagline.cpp:102,
  fluxtube.cpp:324, :437).
- **ML5, a file of floats** (`:830-843`): `importBinary` accepts a 4-byte precision, then reads it through an
  `hcFloat *` - garbage (1.1e-313, probe) and a heap overread (ASan: `:839`).
- **ML6, importBinary trusts the file** (`:831-841`): `numSamples` from the stream unchecked - over 1000 writes past
  the arrays; a truncated file still returns true.
- **ML7, a line without samples** (`:406`, `:486`): `getValuesAtHeight` and `getAllValuesAtHeight` read
  `posdata[0]` - a default-constructed line segfaults (probe).
- **ML8, operator=** (`:62-71`): copies `other.numSamples` entries without the copy constructor's clamp - past the
  arrays for ML2's lines. Gone with the vectors (pass B).
- **ML9, found writing the characterization - after the gate, asked: fix.** The grid counts a point up to 1e-4
  above its top shell as inside (grids.cpp:951-953), so a step landing in that band is kept as a sample (3.6e-5
  above for a radial line); the next step ends the line at the boundary, below it - the top is not monotonic, one
  sample's field extrapolated.
- **Found for other units, not fixed here:** DMagline.cpp:101 and instrument.cpp:1255, :1373 call
  `createMaglineThroughPos(grid, pos, true, false)` - an older signature's arguments: debug on (it prints every
  line's start) and epsMin 0 (the step never grows). DMagline is this level's next unit; instrument's is done -
  BUGS rows.
- **Not shown, deferred:** `maglineTracingHandler`'s boundary intersection (`:365-392`) works in spherical
  coordinates on an elliptical grid (the code's own TODO).
- **Parked:** `createMaglineOnTheFly_RK4`, `_RK5`, `_RKF12`, `_RKF23` are declared in the header and never defined -
  their calls are commented out in `createMaglineOnTheFly` (`:128-132`); the commented-out dump loop (`:850-851`).

**Structure:** initNULL/init/clear and hand-written copies over two owning `new[]` arrays (M01, S01, S07); the sort
reallocates them to `numSamples` entries, breaking the 1000-entry capacity the rest assumes; four `new[]`
temporaries in `createMaglineThroughPos`; `using namespace std`; cerr/cout/printf for errors; two `#define`
constants; the colours defined in main.cpp and tests/support/globals.cpp (BUGS.md's main.cpp row).

## Plan

| # | Findings | Change | Behaviour | API / call sites | Pass |
| --- | --- | --- | --- | --- | --- |
| 1 | T01 | characterization: a radial field (straight, open, positive lines - 26 samples), from either boundary, heights, the binary layout byte by byte and its round trip, copies, the colours | - | - | tests |
| 2 | ML1 | the elliptical grid taken only when `isElliptical()` | preserved | - | fix |
| 3 | ML2 | an over-long line is invalid and empty, code 32 | changed | - | fix |
| 4 | ML3 | no exit: code 16 + 128, invalid, empty | changed | - | fix |
| 5 | ML4 | the documented code returned, 64 added for a line between two source-surface points | changed | callers' `<= 1` unchanged | fix |
| 6 | ML5, ML6 | float files read as floats; numSamples bounded; a failed read returns false | changed | - | fix |
| 7 | ML7 | no samples: false / 0 | changed | - | fix |
| 8 | S07 | default member initialisers; initNULL gone, init/clear private or gone | preserved | DMagline calls `Magline::init()` (2 tests too) | A |
| 9 | M01, S01, ML8 | `magdata`, `posdata` as `std::vector<Vec3D>`, rule of zero (virtual destructor kept); the sort in place; the temporaries vectors | preserved | indexed uses compile unchanged | B |
| 10 | C01, C04 | const members, `const SphericalGrid &` for tracing, `inline constexpr` constants, the colours `inline static` (main.cpp, globals.cpp lose their definitions) | preserved | 2 files | C |
| 11 | L13, M05 | PRINTERR/PRINTMSG, named casts, `using namespace std` out, the tracing helpers file-local if nothing outside calls them | preserved | - | D |
| 12 | D01, D04 | `\file`, class, every member; the error codes | - | - | E |
| 13 | - | strict warnings; the contract (static_asserts, moves) | - | - | F |

## Behaviour changes proposed

ML2-ML7 as above (ML1 changes nothing a spherical or elliptical grid computes).

## Deferred, with reason

- The call sites' `(true, false)` - DMagline's unit, and a BUGS row for instrument.
- The elliptical boundary intersection - not shown; the code's own TODO.

## Decided at the gate (2026-10-10)

All of ML1-ML7 fixed (ML4: the documented code); the vectors; the parked declarations and the dump's loop
kept, marked (go). ML9, found after it: fixed.

## Questions for the user (asked)

- Which of ML1-ML7 to fix; ML4 changes what callers receive (an empty upward half returns 4, refused by `<= 1`).
- The vectors (pass B).
- The four declared-never-defined integrators and the dump's loop: parked - refactor or go.

## Risks

- -O0 speed: vector indexing is a call at -O0; magline is traced in mappings, not per frame (scene 2 draws stored
  maps). The key-I shot reads stored maglines through importBinary - the smoke run includes it.
