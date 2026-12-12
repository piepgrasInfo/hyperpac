# Refactoring plan: engine/hcTrajectory

Files: `engine/hcTrajectory.h`, `engine/hcTrajectory.cpp`. Classes: hcTrajectory, hcDTrajectory.
Snapshot `before` taken 2026-10-01T23:55:01 @ 03fb62c.

| | before |
| --- | ---: |
| audit score (high / medium / low) | 76 (3 / 13 / 35) |
| public members documented | 19 / 34 |
| compiler warnings in the target files | 71 |
| clang-tidy diagnostics | 524 |
| doxygen warnings | 28 |
| tests referencing the unit | none |

Call sites (`usages.py`):
- **Live:** hcSpacecraft holds an hcTrajectory, loaded from a TRAJ_UK file (`hcTrajectory(filename, TRAJ_UK)`,
  `init`), placed by `evaluateAt` every frame.
- **Live:** hcDSpacecraft draws the trajectory ±1 year around the date (`hcDTrajectory`: the wrapping constructor,
  `update`, `initDrawables`) — the pink line of scene 2. The live spacecraft is Ulysses, made in
  `interpMagField.cpp:314`.
- **Parked (offline data tools, called only from commented-out lines):** `convertACE`, `convertSOHO`,
  `convertUlysses`, `convertStereo`, `createFromSpice`, `createSTEREOtrajectoryFromHEEQ`, `reduceTrajectory`, and a
  commented-out `convertTrajectoryFile` (~240 lines).

## Findings that decide the plan

Confirmed by a probe under ASan where marked.
- **TR1** `evaluateAt` at exactly the last date walks past the arrays (`while(date[i] - date <= 0) ++i`): ASan
  heap-buffer-overflow (probe). A one-point trajectory at its date, likewise. `reduceTrajectory` ends on the last
  date by design.
- **TR4** copying an hcDTrajectory that owns its data (`hcDTrajectory(filename)`) points the copy at the original
  (`wrapped(other.wrapped)` with `wrapped == &other`): ASan heap-use-after-free once the original goes (probe).
  The live path copies a wrapper (overload resolution picks the copy constructor), which points at the
  spacecraft's trajectory, and that is safe.
- **TR5** `hcDTrajectory::operator=` copies the base data and the line, but not `wrapped`, `ownsData` or the
  window: an assigned wrapper keeps showing what it wrapped.
- **TR7** `initDrawables` calls `exit(1)` on an empty trajectory or a reversed window, so an hcDTrajectory of an
  empty trajectory ends the program (probe): a missing Ulysses file ends the star system's start.
- **TR6** `update`'s window casts signed time differences to `uint` (negative → huge) and subtracts unsigned
  tolerances (underflow). Its loops may set the window right anyway: characterized by the tests before judging.
- **TR14** `save` and the converters write positions with the stream's default 6 significant digits; `init` reads
  them with `strtof`, a float: positions quantized to ~1e-6 (150 km at 1 AU).
- **Parked tools:**
  - `convertStereo` ("TODO inclomplete yet") is a copy of convertUlysses' parser. Its second loop writes the
    class's arrays without allocating them (through null), and it falls off a `bool` function without returning
    (undefined).
  - `createSTEREOtrajectoryFromHEEQ` processes files without a year in their name once per year (13 times) and
    rewrites its output every year.
  - `createFromSpice` uses fopen unchecked and kernels at fixed relative paths.
  - The converters print every line (debug) and compute unused values.
- The rest (`before/audit.md`, 71 warnings): owning raw arrays, `initNULL`, `virtual` delegators, an `enum`
  typedef, boost::format where `std::format` serves, commented-out code, docs 19/34.

## Decided at the gate (2026-10-02)

- **Fixed, each its own commit and test:** TR1 (the last date), TR7 (exit on an empty trajectory), TR4/TR5 (the
  drawable's copies and assignment).
- **TR14, the positions' precision: deferred**, explained on two pages as asked (`positions-precision.pdf`, source
  `.tex`). Measured on the Ulysses file: its 7-digit text ±409 km, the float reading 101.5 km more, `save()`'s 6
  digits 4 090 km.
- **The parked tools: refactored.**
  - Each converter is cleaned and fixed.
  - `convertStereo` is finished as a STEREO converter: one file of HEEQ positions (the 7-column format
    createSTEREOtrajectoryFromHEEQ and the old reader parse), in place of its unfinished copy of the Ulysses parser.
  - `createSTEREOtrajectoryFromHEEQ`'s per-year reprocessing is fixed, and `createFromSpice`'s file is checked.
  - The commented-out `convertTrajectoryFile` is deleted as commented code.
- TR6 (the window's unsigned arithmetic) is characterized by the tests first; a follow-up question if it is wrong.

## Decided after the characterization tests (2026-10-02)

The tests found three more; asked as a follow-up.
- **TR6, the window's wrap: deferred**, explained on one page as asked (`window-wrap.pdf`, source `.tex`).
  - The differences are cast to 32-bit seconds, which wrap after 49 710 days (136 years).
  - Measured: 49 800 days after a 1500-point trajectory, the window is [1223, 1499], not [1499, 1499].
  - Ulysses' file runs from 1990 to 2050, so it matters only before 1854 or after 2186.
  - The test pins today's window, and `update()`'s arithmetic stays as it is.
- **TR15, float's pi: fixed.** evaluateAt and evaluateAtIndex take the colatitude as `(float)PI/2 - latitude`, off
  by 4.4e-8 rad: 6.5 km at 1 AU, 35 km at Ulysses' 5.4 AU.
- **TR16, a line without a date and three numbers: fixed** (reported and skipped).
  - Such a line was read as a point at the Sun, range 0.
  - `data/trajectories/ace.uk` ends in one, `2019-12-25T000000Z` alone.
