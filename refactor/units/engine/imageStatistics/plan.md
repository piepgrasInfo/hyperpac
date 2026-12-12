# Refactoring plan: src/imageStatistics

Files: `src/imageStatistics.h`, `src/imageStatistics.cpp`. Classes: ImageStatistics.
Snapshot `before` taken 2026-10-03T02:36:38 @ 7ae0c7e.

| | before |
| --- | ---: |
| audit score (high / medium / low) | 14 (0 / 4 / 6) |
| public members documented | 7 / 13 |
| compiler warnings in the target files | 5 |
| clang-tidy diagnostics | 16 |
| doxygen warnings | 12 |
| tests referencing the unit | tests/test_hcImageFITS.cpp:517 |

Call sites:
- engine/hcImageFITS computes the statistics of an image (`getImageStatistics()`): an engine → src edge;
- src/pfssSolution.cpp (`:607-640`) takes those of the EUV image, the footpoints, the open and closed regions and
  of 50 random footpoint sets, averaged with `+=` and `/=`;
- src/footpointData holds five, reads and writes them (`toString()`), and calls `initNULL()` on each (`:81-85`).

## Findings that decide the plan

- **IS1, `+=` sums the means into the standard deviation:** `stddev += other.mean`. pfssSolution's average of
  the random footpoint statistics therefore has the mean of the means as its standard deviation, and footpointData
  writes it to the footpoint files.
- **IS2, `dump()` leaves `cout` left-aligned** for the whole program.
- **`/=` truncates the pixel count** (`uint /= hcFloat`): an average of counts. The random runs take the same
  number of pixels each time, so nothing is lost but a fraction; documented.
- **Structure:** a hand-written copy and assignment the compiler would write; `initNULL()` for member
  initializers; operators returning `void`; percentiles by value; a duplicate `uint` typedef; no docs; tests
  only through hcImageFITS (test_hcImageFITS: the counts, the mean).
- **The place:** a value type over the engine's `percentiles`, computed by the engine's hcImageFITS, in src/.

## Decided at the gate (2026-10-03)

- **IS1 and IS2 fixed.** Footpoint files written after IS1's fix carry the real averaged standard deviation; those
  written before keep theirs.
- **Moved to engine/** (engine/imageStatistics.{h,cpp}, the class's name unchanged): one engine → src edge fewer;
  the map's Imaging module.
- **The API as planned:**
  - `initNULL()` goes, footpointData's five calls become assignments;
  - `+=` and `/=` return the object;
  - percentiles by const reference;
  - the typedef goes.

## Plan

| # | Findings | Change | Behaviour | API / call sites | Pass |
| --- | --- | --- | --- | --- | --- |
| 1 | T | tests/test_imageStatistics.cpp: construction, the sum and average of two, toString's columns, dump's lines | — | — | tests |
| 2 | IS1, IS2 | each its own commit, failing first | as decided | — | fixes |
| 3 | S01, S04, S07, S08 | rule of zero, default member initializers, `initNULL()` gone | preserved | footpointData.cpp ×5 | A |
| 4 | C02, C05 | operators return `*this`, const reference, `[[nodiscard]]` | preserved | — | C |
| 5 | L08, the place | to engine/, the typedef, the commented-out line | preserved | footpointData.h, hcImageFITS.h, Makefile, the map | D |
| 6 | D | `\file`, the class, every member | — | — | E |
| 7 | T | the contract: a regular value type | — | — | F |

## Deferred, with reason

- **`percentiles`' own `+=` and `/=` return `void`:** engine/hcTools', done; changing them is that unit's.
- **The averaging of standard deviations** by their mean (not a pooled deviation) is the analysis' method, not a
  defect of the type.
