# Refactoring plan: src/DPFSSsolution

Files: `src/DPFSSsolution.h`, `src/DPFSSsolution.cpp`. Classes: DGrid, DPFSSsolution.
Snapshot `before` taken 2026-10-09T14:03:09 @ c943064.

| | before |
| --- | ---: |
| audit score (high / medium / low) | 53 (1 / 16 / 16) |
| public members documented | 24 / 37 |
| compiler warnings in the target files | 14 |
| clang-tidy diagnostics | 82 |
| doxygen warnings | 36 |
| tests referencing the unit | tests/test_euv.cpp:200 |

Call sites (`usages.py`): **live.** Scene 2's key I loads the superconfig's solutions: HelioMagfield makes one
DPFSSsolution per configuration (`helioMagfield.cpp:99`), `loadPrecomputed()` loads it and its two visualization maps
(15 x 30 field lines, made and saved when the file is missing) and hangs the grid and the maps on the sun; the
interplanetary field shows, hides and re-slices them (`interpMagField.cpp:552-575`, `:869`, `:879`), HelioMagfield
turns them (`helioMagfield.cpp:441-447`). euv's EUVmapSolution reads one (parked GUI); VisMagfield calls
createInvMapping (`visMagfield.cpp:589`, never made). The solutions live in an `hcSetStorage`, never copied:
HelioMagfield's copies exit. 5 files outside the unit; test_euv makes one (its DP1 skip).

## Findings that decide the plan

From reading and a scratch probe (`tests/test_probeDP.cpp`, deleted): CR 2066's solution from `../data/` loads in
1.2 s with a GL context (the photosphere becomes a texture of the sun), its maps 15 x 30 at the source surface and the
photosphere; with the maps' files missing it makes and saves them (12 s).

- **DP1, every construction binds null references** (`DPFSSsolution.cpp:182-218`, `:266-271`; BUGS.md, euv's row):
  the constructor runs `init()`, which runs `clear()` -> `removeObjectsFromScene()` -> `sun.removeCompoundFrag(*dGrid)`
  while `dGrid`, `invMap`, `forwMap` are still null. UBSan stops every construction there (probe), so nothing that
  makes a DPFSSsolution - scene 2's key I included - runs under the sanitizers.
- **DP2, a map made before the scene leaks the one it replaces** (`:337-338`, `:357-358`): createInvMapping and
  createForwMapping `removeCompoundFrag` the old map - which destroys it only when the sun holds it - then `new` a
  map. In loadPrecomputed the maps are not in the scene yet, so the two made by `init()` leak: LeakSanitizer, 1880
  bytes in 12 allocations per map (probe, an elliptical solution: magline.cpp:148 downcasts any other). Reached
  whenever a solution's 15 x 30 map file is missing.
- **DP3, an out-of-range spherical slice is reported and then used** (`:95-100`): the bounds check falls back to
  slice 0, the next line sets the slice again. `getIndex` reports every point (a line each: 2775 for a 15-shell grid,
  probe) and returns the index anyway, which lands in another shell and latitude - for slice numR+3, shell 3 of the
  next latitude - and for the last three points past the grid's end, which `getPos` reports and draws at the origin.
  The radial slice falls back as meant. Unreachable
  from the program: the interplanetary field sets slice 0 or numR-1 (`interpMagField.cpp:1020`, `:1197-1205`).
- **DP4, the copy constructor makes an empty solution** (`:175-180`): no grid, no description, no maps, no texture
  (probe: CR 0, grid null), sharing the sun. Nothing copies one (above); PFSSsolution's copies are deleted (LS1).
- **DP5, dump prints the texture slot through `%u`** (`:409`): a solution without a texture says 4294967295 (probe).
- **DP6, a second load of a solution crashes** (`:314-323`): initDrawables first `removeObjectsFromScene()`, which
  destroys the grid and the maps the sun holds and nulls the pointers, then calls `dGrid->init()` - a segmentation
  fault (probe, exit 139). Unreachable today: HelioMagfield makes a new solution per configuration. The `// TODO`
  on that line.
- **Found for other units:** DMagMapping's `createAtHeight` takes float height and latitude, so it hides
  MagMapping's virtual instead of overriding it: the maps are made at 1738749952 m (48 m under the source surface)
  and 695500032 m (32 m above the photosphere), the latitude limit 0.93548387289 for 0.93548387097 (probe). For the
  DMagMapping unit. And a load under the sanitizers stops in two open rows before this unit's code: SynopticInfo's
  `new`/`delete` mismatch (synPhotMagfield) and textureContainer's `sphericalPadding` stack overflow.

**Structure:** two initNULL/clear/init triads; DGrid's initNULL and clear hide hcSet's and hcDObjectND's (tidy) -
nothing calls DGrid::clear; the drawables are raw pointers whose owner changes - the solution's while out of the
scene, the sun's while in it (`appendCompoundFrag` takes them over, `removeCompoundFrag` destroys them,
`extractCompoundFrag` hands them back), so they stay raw and the ownership is written into the class doc; three
macros; printf, cout and cerr beside PRINTERR; error messages naming functions that no longer exist (appenTextureToSun,
makeVisible). 14 warnings, 82 tidy, 36 doxygen.

**Parked:** `getVisibility` (prints, called nowhere), `loadPhotBoundary` (declared, never defined - it hides
PFSSsolution's), `dSurfaceShape` (never set up: sourceSurfShape's unit), DGrid's commented-out `visible` (hcDObjectND
has one) and the commented-out prints in setVisibility.

## Decided at the gate (2026-10-09)

- **Fixed, each its own commit, its test failing first:** DP1 and DP6 (the constructor makes the drawables before
  anything touches the scene; initDrawables hands them back from the sun instead of destroying them), DP2 (a replaced
  map deleted when the sun does not hold it), DP3 and DP5 (the spherical slice falls back to slice 0; dump prints -1),
  DP4 (the copy constructor deleted).
- **The parked parts kept, all of them, refactored** - marked "parked (kept at the gate)".

## Plan

| # | Findings | Change | Behaviour | API / call sites | Pass |
| --- | --- | --- | --- | --- | --- |
| 1 | T01 | characterization: a default solution, CR 2066 loaded (GL), a missing configuration, the visibility, the grid's slices, a map made for a small elliptical solution, the copy, the dump | - | - | tests |
| 2 | asked | the fixes chosen at the gate, each its own commit, test first | changed | per fix | fix |
| 3 | S01, S02, S07, S08 | constructors that construct (the drawables made in the initializer list, no clear() before they exist), default member initializers, `explicit`, `override`; DGrid's triad out; clear() private for the destructor | preserved | DGrid::initNULL/clear, DPFSSsolution::initNULL/init gone (no callers outside) | A |
| 4 | M02, M04 | the slices' positions in a std::vector; nullptr; the drawables stay raw, their ownership documented | preserved | - | B |
| 5 | C01, C04, C05 | getters const and [[nodiscard]]; the macros constexpr; tidy's const locals | preserved | - | C |
| 6 | L04, L05, L06 | PRINTERR/PRINTMSG for printf, cout and cerr; the messages naming the right functions; the parked parts per the gate; the TODOs resolved; the shadowing parameters renamed | messages | - | D |
| 7 | D01, D02, D04 | `\file`, both classes (ownership, the scene), every member | - | - | E |
| 8 | T | the contract: static_asserts, explicit | - | - | F |

## Behaviour changes proposed

The fixes (asked), and the messages through the project's logging (pass D).

## Deferred, with reason

- DMagMapping's float `createAtHeight` (its unit); the sanitizer stops in synPhotMagfield and textureContainer (theirs).

## Questions for the user

Which of DP1-DP6 to fix; the parked parts.

## Risks

- Loading needs a GL context (HeadlessGL) and `../data/`; those tests skip without either, and under the sanitizers
  (the two open rows above).
