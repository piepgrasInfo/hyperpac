# Refactoring plan: src/pfssSolution

Files: `src/pfssSolution.h`, `src/pfssSolution.cpp`. Classes: PFSSsolution.
Snapshot `before` taken 2026-10-05T00:17:49 @ 07e1891 (dirty tree: 17 files).

| | before |
| --- | ---: |
| audit score (high / medium / low) | 79 (0 / 10 / 59) |
| public members documented | 35 / 48 |
| compiler warnings in the target files | 82 |
| clang-tidy diagnostics | 455 |
| doxygen warnings | 66 |
| tests referencing the unit | tests/test_euv.cpp:242, tests/test_laplaceSolver.cpp:13 |

Call sites (`usages.py`): **live in one place, parked otherwise.** The program reaches PFSSsolution through
`load()`: key I in the interplanetary scene loads the superconfig's solutions (HelioMagfield ->
DPFSSsolution::loadPrecomputed -> `load()`); DPFSSsolution, the field lines, the mappings and the EUV comparison read
its `solver`, `info` and `photBoundary`. Everything that computes is parked: the batches run from
`batchRotationComputing`, whose two callers are never called (InterplanetaryMagField::computeRotationsAndExit) or never
made (VisMagfield); the parameter studies, the comparisons, the footpoint analyses and the GUI images have no caller;
XuBorovskyCompare (parked) solves with one. `src/pfssSolution_batches.cpp` holds 15 of its members and is part of the
unit (its own snapshot). The one solution in `data/` (CR 2066) loads; the tests can make small ones (8 shells, by
spherical harmonics, no GPU) in a temporary `dirData`.

## Findings that decide the plan

From reading, and a scratch probe (`tests/test_probePS.cpp`, deleted) before the gate.

- **PS1, a mapping's time is counted from J2000** (`pfssSolution.cpp:468-486`): `multiMapSolution` never sets its
  start, a default hcDate - it reports "took 844424792 s to compute all heights" (probe), 26.8 years. Its `heights`
  leak on each early return. (magMapping's own "took 8.4e+08 s to map" is the same mistake in magMapping, for it.)
- **PS2, a file name printed through `%s` from a std::string** (`loadAndMapStanfordSHC`, `:1064`): the message names
  garbage ("input file '\x..$kU'", probe), undefined behaviour; GCC warns.
- **PS3, files beside the solution written where no one made the folder** (`:237`, `:1087`, and the mappings'
  `:439`, `:778-780`, `:1339`): computeKielSHC and loadAndMapStanfordSHC write their coefficients to
  `dirData/<CR>/`, while the solution is in `dirData/PFSS/output/<CR>/` - the probe's run wrote no coefficient file
  at all. The magnetic mappings are named the same way (the filenames unit's open row).
- **PS4, the parameter studies call with an older argument order** (`pfssSolution_batches.cpp:631`, `:682`, `:759`,
  `:789-790`; compare2Stanford `:403`): `false` lands in the map's resolution, a 1 in the scale method, 0 in the
  ellipticity - the remesh refuses ("the output grid reaches beyond a pole", probe) and nothing is computed.
- **PS5, two comparisons that cannot run:** compareRdist names its files with an uninitialised `char[1000]` and
  solves without a magnetogram (`:454-516`); compareAnaInter calls `exit(1)` on its first file and would leave the
  grid pointing at a local (`:560`, `:584`, BUGS.md's open row).
- **PS6, the footpoint analysis** (`:756-975`, GUI): its EUV data leak on the early return, the summary file is
  written without checking that it opened. **PS7**, EUVanalysis's random sample (`:607-612`) draws until a pixel is
  valid *or outside* the latitude limit - with a finite limit the comparison sample takes pixels outside it (with the
  default, infinity, it is right).
- **PS8, rescaleAnalysis** (`:651-753`, called nowhere): leaks everything, and fills 200 slots per output pixel with no
  check.
- **Dismissed:** the superconfig is read into a `char[1000]` with `>>` - since C++20 that stops at 999 characters
  (a longer path splits, ASan saw nothing); it becomes a std::string in pass B anyway. load()'s "TODO: this does not
  load maxsinlat" is stale: a solution saved and loaded keeps its maxSinLat and field (probe).

**Structure:** an empty initNULL/clear/init (DPFSSsolution has its own, so they can go); the global `dirData`; 13 C
casts, 15 `new`; printf, cout and cerr beside PRINTERR; three large blocks of commented-out older versions
(createWhitelightCorona, createProjectedView for Imagers, batchCoronagraphAnalysis); a per-pixel debug print in
drawImageThesis. 82 + 11 warnings, 66 + 14 doxygen.

## Decided at the gate (2026-10-05)

- **Deferred, each explained on two pages with its fix:** PS1 (the mapping's time), PS2 (the Stanford message), PS3
  (the files' folder), PS4 + PS5 (the studies and comparisons) - four PDFs, grouped as the gate's options were;
  pinned by tests where a test can see them, marked where they act.
- **Left as they are, recorded open:** PS6, PS7 (the footpoint analysis), PS8 (rescaleAnalysis).
- **The parked parts kept, all of them, refactored** - the commented-out older versions too.
- **Consequence:** the passes leave every deferred bug's code as it is - multiMapSolution's start and its `new`
  heights (PS1), the printf (PS2), the paths (PS3), the studies' calls and compareRdist's char buffer (PS4, PS5), the
  footpoint analysis's raw EUV data (PS6), rescaleAnalysis (PS8). They are marked, not rewritten.

## Decided after the gate (2026-10-09)

Found by the characterization tests and the passes, each asked:

- **PS9, fixed** (8a737fc): load() read the solution's description from the configuration file's whole path, so a
  folder name with an underscore in it (the tests' first temporary folder) shifted every field. It reads the file's
  name now. Consequence: test_XuBorovskyCompare's fixture, whose solutions had failed to load only through that
  misreading, now loads the real CR 2066 data and reaches XB6's out-of-bounds abort - the fixture points `dirData` at
  its own folder (f5ffbb1).
- **PS10, fixed** (52a2b69): computeKielSHC never set dateComputed and computationTime; it records both, as
  computeKielGrid does.
- **PS11, deferred, in stanford-message.pdf with PS2:** loadAndMapStanfordSHC and loadAndMapCSSS pass an ellipticity of
  0 to LaplaceSolver::init, which refuses it - the two load nothing. Pinned (15ca3a9) and marked.

## Plan

| # | Findings | Change | Behaviour | API / call sites | Pass |
| --- | --- | --- | --- | --- | --- |
| 1 | T01 | characterization: a small SHC solution made, saved and loaded back in a temporary dirData; the config's text; the superconfig; the filenames; load() of a missing file | - | - | tests |
| 2 | asked | the fixes chosen at the gate, each its own commit, test first | changed | - | fix |
| 3 | S01, S07 | rule of zero (the solver moves since LaplaceSolver's LS1), the empty triad out | preserved | - | A |
| 4 | M02, M03 | vectors and unique_ptrs for the new arrays and EUV data, strings for the char buffers | per the gate | - | B |
| 5 | C01 | const for the filename getters, isDirSet, dump | preserved | - | C |
| 6 | M05, L13, L04 | casts, errors through PRINTERR, the parked parts per the gate | per the gate | - | D |
| 7 | D | the solution, its files and folders, live and parked | - | - | E |
| 8 | T | the contract | - | - | F |

**Deferred:** the global `dirData` (main.cpp, filenames) - a project-wide design question; magMapping's timing.

## Questions for the user

Which fixes; the parked parts. Asked at the gate.
