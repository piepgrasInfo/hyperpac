# Refactoring plan: src/XuBorovskyCompare

Files: `src/XuBorovskyCompare.h`, `src/XuBorovskyCompare.cpp`. Classes: MagfieldInsituCompareSample, XuBorovskySample,
MagfieldInsituCompare, XuBorovskyCompare, threadParameterXB (the source's).
Snapshot `before` taken 2026-10-04T02:29:36 @ fa3504c.

| | before |
| --- | ---: |
| audit score (high / medium / low) | 140 (5 / 32 / 51) |
| public members documented | 51 / 113 |
| compiler warnings in the target files | 133 |
| clang-tidy diagnostics | 607 |
| doxygen warnings | 68 |
| tests referencing the unit | none |

Call sites: **parked, all of it.** The one caller, `batchXuBorovsky` (`interpMagField.cpp:1297`, the STEREO calls at
`:1309` and `:1320` commented out), runs after the `exit(1)` at `interpMagField.cpp:1233` in
`computeRotationsAndExit()`. Within the parked unit: `MagfieldInsituCompare` is never made, and `histogramSWstreams`' one
call is commented out (`cpp:1873`). `getFilenameAnalysisXB` (filenames, done) names the result files; `main.cpp:189`
reads them. Outside the pair, only the header's include (`interpMagField.cpp:9`) and the Makefile see the unit. No data
here (no `../data`): the PFSS solutions, SPICE's kernels and the missions' files are absent, so the analysis itself (the
single- and multi-threaded loops, `getPosBM_HGC_s`, `loadSolution`) can be compiled but not run.

## Findings that decide the plan

Run in a scratch probe before the gate (ACE's and STEREO's instruments on a fixed craft; compilations written by hand).

- **XB1, the default compare dereferences a null** (`cpp:513`): `init` reads `instMag->samplePeriod` - `XuBorovskyCompare
  x;` dies.
- **XB2, the copy copies nothing** (`cpp:450-458`): the assignment prints "ass op not implemented"; the copy has no
  rotations and indeterminate instrument pointers.
- **XB3, the default MagfieldInsituCompare dies** (`cpp:288-297`): 0 bins make `new hcFloat[numBins-1]` 2^32-1 floats and
  read the null bounds.
- **XB4, MagfieldInsituCompare leaks every buffer** (no destructor) **and its copy drops the invalid samples' bin** (`cpp:227`
  copies `numBins` of `numBins+1`): the probe's copy had 0 invalid samples for 1.
- **XB5, MagfieldInsituCompare's dump with one bin reads `binUpperBounds[-1]`** (`cpp:397`): SEGV under ASan.
- **XB6, the cross-validation's median is one element too high** (`cpp:787-791`): odd n reads `sort[n/2+1]`, even n
  `(sort[n/2]+sort[n/2+1])/2`. Three rotations with leave-one-out fractions 0.1667, 0.2, 0.6667 print 0.666667 (the
  largest) for 0.2, and the "std. error" - a standard deviation about this value - 0.483621 for 0.330824. One or two
  rotations read past the array (ASan: heap-buffer-overflow at `cpp:787`).
- **XB7, a rotation without samples stays in the cross-validation** (`cpp:1668-1669` lists an excluded rotation, then skips
  it): its leave-one-out row is the whole set's fraction and counts into the median and the spread; its own rows print
  nan. The probe's four rotations, one empty: rows 0.5, 1.0, 0.6667 (the empty one: the whole set), 0.5.
- **XB8, `addSample` files an unlisted rotation under the first** (`cpp:565-578` checks the range, not the list: 2051 in
  {2050, 2052} counted for 2050) **and reads past an empty list** (no rotations: a crash).
- **XB9, `addSample` takes ownership through a reference** (`cpp:612`): the storage deletes what it is given, so callers
  must `new`; a sample out of range is neither stored nor freed.
- **XB10, a null magnetometer is dereferenced** (`cpp:1621-1634`): `paramValidityCheck` tests the plasma instrument twice -
  the first test's message says "Magnetometer" - then reads `instrMag->spacecraft->id`: analyzeXuBorovsky dies.
- **XB11, the moving average** (`cpp:1711-1751`, printed "TODO: creating moving average..."):
  - it casts every magnetometer record to ACE's: STEREO's MAG dies (null dereference);
  - it overwrites the instrument's list without freeing it: 21 records leaked per run in the probe;
  - it writes the averaged list under the instrument's own compilation name. When the name is resample()'s (the last
    720-s bin holds one 240-s record: ACE with 3k+1 records), the next run reads the averaged data as resampled and
    averages it again. The probe's bin 10: 1.13067e-9 after one run, 1.20853e-9 after two (a Python model of two passes:
    1.2085259e-9).
- **XB12, histogramSWstreams (never called) dies on an empty bin** (`cpp:1251` reads `elements[0]` of each of four bins).
- **The rest, preserved:** dump's `numThreads` local shadows the member - the member is never read, the dump prints
  NUMTHREADS (12), which is what runs; `getPosBM_HGC_s` computes its "old approach" for a string it never prints, with an
  `exit(1)` on a negative root that cannot occur (a line through the origin, inside the surface); the density is
  documented as kg/m^3 - it is 1/m^3 (`getType` divides by 1E6 for 1/cm^3; instrument.h:206).
- **The multi-threaded driver** (`cpp:1499-1607`, NUMTHREADS = 12): pthreads with 19-field parameters; the main loop
  spins without sleeping while every thread runs, reads `numRunningThreads` without its mutex, and threads write
  `compXB.valid` without theirs; `exit(1)` when no thread is free. instrument's pool (IN10) is the pattern.

**Structure:** initNULL/init/clear on both compares; 45 `new` / 42 `delete`; a 354-line dump with 15 parallel arrays;
file-local functions with external linkage (`loadObservations`, `bubble`, a global `maximum`); per-sample prints;
commented code (a copy of getType in addSample, the footpoint file, batch's single runs, histogram's other output).
133 warnings, 68 doxygen.

## Decided at the gate (2026-10-04)

- **Refactored, all of it**, though parked: MagfieldInsituCompare and histogramSWstreams included.
- **Fixed:** the multi-threaded driver - instrument's pool (IN10's pattern), one PFSS solution per block as before.
  Its test passes on the old code too (the races are read, not run: no ThreadSanitizer build); what fails first is the
  build without NUMTHREADS - the `#else` branch calls `PFSSsolution::setOutDir`, which no longer exists.
- **Deferred, kept as they are and pinned by tests:** XB1-XB8, XB10-XB12 - the defaults and copies, the one-bin dump,
  the cross-validation's median and its empty rotations, the rotation lookup, the null magnetometer, the moving
  average, histogram's empty bin. The leaks in them stay too: MagfieldInsituCompare without a destructor (XB4) and the
  moving average's records (XB11), each suppressed in `tests/sanitizer.supp` by its finding, as TC2's. XB9 (ownership
  through a reference) was not asked about: `addSample` taking a const reference changes no output, only who frees.
- **Commented-out code and debug output:** the copy of getType in addSample, the commented debug blocks and the
  per-sample prints go; the footpoint file, batch's single runs and histogram's other output stay, marked parked.

What the deferred findings mean for the passes: MagfieldInsituCompare keeps its raw buffers and no destructor (XB4),
its (numBins, bounds) constructor (XB3) and its copy of numBins bins (XB4); XuBorovskyCompare keeps the copy that says
"ass op not implemented" and copies nothing (XB2), and its constructor still reads the magnetometer (XB1); each with a
`\todo` naming its finding.

## Plan

| # | Findings | Change | Behaviour | API / call sites | Pass |
| --- | --- | --- | --- | --- | --- |
| 1 | T01 | characterization tests: samples, getType, both compares, dump, analyzeXuBorovsky's early returns | - | - | tests |
| 2 | the driver | the thread pool, chosen at the gate | changed (timing, races) | - | fix |
| 3 | S01, S02, S07 | XuBorovskyCompare: vectors, constructors that construct, its copy kept (XB2); MagfieldInsituCompare: constructors that construct, its buffers kept (XB3, XB4); explicit | preserved | pair only | A |
| 4 | M01, M02, XB9 | addSample by const reference (the compare copies), make_unique, the dump's arrays as vectors | preserved | pair only | B |
| 5 | C01 | const | preserved | - | C |
| 6 | L09, L13 | anonymous namespace, dump's statistics as helpers, dead "old approach" out, PRINTERR | preserved | - | D |
| 7 | D01, D04 | `\file`, every class and member: units, frames, the scheme's formulas | - | - | E |
| 8 | T | the contract | - | - | F |

## Questions for the user

- Refactor or go (the unit is parked); which fixes; the commented-out code - asked and decided.
