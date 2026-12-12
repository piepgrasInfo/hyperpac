# Refactoring plan: src/grids

Files: `src/grids.h`, `src/grids.cpp`. Classes: SphericalGrid.
Snapshot `before` taken 2026-10-02T23:05:49 @ 3af6b4f.

| | before |
| --- | ---: |
| audit score (high / medium / low) | 53 (2 / 7 / 29) |
| public members documented | 58 / 111 |
| compiler warnings in the target files | 188 |
| clang-tidy diagnostics | 481 |
| doxygen warnings | 87 |
| tests referencing the unit | none |

Refactored together with `src/ellipticalGrid` and `src/cuda_grids` (their plans point here; the gate's first
question). Before-numbers of the three:

| | grids | ellipticalGrid | cuda_grids |
| --- | ---: | ---: | ---: |
| audit score (high / medium / low) | 53 (2 / 7 / 29) | 41 (2 / 6 / 19) | 16 (1 / 1 / 9) |
| public members documented | 58 / 111 | 16 / 28 | — |
| compiler warnings in the target files | 188 | 32 | 410 |
| clang-tidy diagnostics | 481 | 255 | not tidied (CUDA) |
| doxygen warnings | 87 | 42 | 2 |
| lines (header + source) | 661 + 932 | 80 + 880 | 730 |

**One hierarchy, four files.** `SphericalGrid` is declared in grids.h, but its members are defined in four
places: grids.cpp, ellipticalGrid.cpp (the metric's derivatives `compDerivR/T/P`, `getBFromPsi`),
laplaceSolver.cpp (`iterateElliptic_gridPoint`, the solver's: stays there) and cuda_grids.cu (everything on the
device). `EllipticalGrid` derives from it and overrides the two-phase triad and the device code; cuda_grids.cu is
nothing but both classes' device members. A change to how the grid owns its arrays is a change to all three.

**Parked.** Nothing in main() reaches the grids. The solver (`LaplaceSolver`), the PFSS solutions, the magnetic
maps, field lines and instruments use them: the PFSS project, which level 9 detached from the applications.

Call sites (`usages.py`): 25 files.
- **The kernels** (cuda_laplaceSolver.cu, 3) take the grid as `SphericalGrid &gr = *solver.grid`, the solver's
  device copy pointing at the grid's device copy (`:470-471` copy `d_memStruct` there). They read the dimensions
  and the arrays and call the device-callable accessors (`getIndex`, `get/setPsi`, `setTemp`, `setRelError`,
  `getPosArray`, `getPsiArray`). `LaplaceSolver::clear_GPU` frees the grid's device copy (`:444`).
- **The solver** makes the grid, `new SphericalGrid` or `new EllipticalGrid`, then `init()` (laplaceSolver.cpp:97);
  its CPU iteration reads the scaling factors.
- **pfssSolution.cpp**: export/import (`:137`, `:227`), `evaluateCSSS`, `getOptimalGridParameters` (×4, and
  XuBorovskyCompare, pfssSolution_batches); `getEllA`.
- **Readers** of positions and fields: magline (16 elliptical conversions), magMapping (makes an `EllipticalGrid`
  itself, `:874`), fluxtube, instrument, XuBorovskyCompare, synPhotMagfield, sourceSurfShape, DPFSSsolution.
- **A copy:** `Magline3D::createMaglineThroughPos(SphericalGrid grid, …)` (DMagline.h:44) takes the grid by value.
- **`harmSolution`** is set by pfssSolution_batches.cpp:584, to a local.
- `Vec3D`'s eleven elliptical conversions are declared in engine/math/hcVec.h, with a forward declaration of
  `EllipticalGrid`, and defined in ellipticalGrid.cpp: one of the map's engine → src edges (the hcVec report
  left them "for those units").

## Findings that decide the plan

Confirmed by reading, and the bugs by a probe before the gate (a throw-away test binary, not committed):

- **GR1, the copies are partial.** SphericalGrid's copy constructor and assignment, and both of EllipticalGrid's,
  copy 5 of the 30 arrays: the metric, its derivatives and the scaling factors are left null, `sizeofFloat` 0,
  `harmSolution` and `prolate` unset. A copy cannot be iterated (null metric), and cannot be exported: probe,
  "Grid was loaded with different floating point precision", refused. DMagline's by-value parameter copies the
  whole grid per field line, and slices an elliptical grid to a spherical one.
- **GR2, ten pointers nobody sets:** `s_ijmmk` … `s_ijppkp` are declared, never initialised, allocated or freed,
  and read by nothing. The probe printed two garbage addresses.
- **GR3:** `maxSpacingR/Theta/Phi` keep the maximum in a `uint` (`uint maxDist = 0.0`): metres truncated, wrapped
  past 4.29·10⁹ m. Unused.
- **GR4, a refused export empties the file.** `exportEntireGrid` opens (truncates) the file, then refuses a grid
  of another precision. Probe: an existing file, 0 bytes after. The write is not checked.
- **GR5, the import believes any file.** The stream is not checked: a file of 12 bytes for a grid of 1500 points
  is accepted (probe: `true`), the arrays half read. The file holds no dimensions, so a grid of the same size must
  be made first (undocumented). The 16-byte branch is unreachable (refused before it).
- **GR6, interpolation changes `cout`.** `getInterpolatedB` sets `std::cout.precision(4)` on every call, for the
  whole program (probe: 6 before, 4 after). Its debug line prints B's first component three times; its error for
  an invalid position lacks its closing parenthesis.
- **GR7:** `getInterpolatedB` takes every grid as an `EllipticalGrid` (`*(EllipticalGrid*)this`, a cast to an
  incomplete type: a reinterpret_cast), used only when it is one. A `static_cast` where it is; no change.
- **GR8, `init()` half-builds what it cannot build.**
  - numR 0: `initMembers` reports and returns, init() goes on, and `getScalingFactors` loops 4·10⁹ times over
    nothing (`numR-1` wraps);
  - numR 1: `compDerivR` reads past the metric (`i < numR-2` wraps; `getIndex` reports and returns the index);
  - numR 2: `getOptimalGridParameters` never returns: its condition, (q-1)/(q - 1) below lowerR/upperR, cannot
    hold (found by the tests, after the gate);
  - EllipticalGrid: an ellipticity below 0 reports and returns with the spherical metric; one that makes an
    invalid grid calls `exit(1)`.
  The radial derivatives need three shells.
- **GR9, a grid cannot be made where CUDA cannot start.** The constructor (`initNULL_GPU`) checks CUDA's last error,
  and the destructor (`clear_GPU`) too. Under the sanitizers CUDA cannot start, and the probe's first grid threw
  "CUDA error: SphericalGrid::initNULL_GPU: out of memory". Elsewhere, a pending error from any other call throws
  from a grid's constructor, or ends the program (`std::terminate`) from its destructor: cuda_interface's note.
- **GR10, a pull from the device rebuilds the grid.** `pullFromGPU` re-runs `init()` from the device's dimensions
  with ellipticity 1, then copies five arrays back. A prolate grid comes back oblate, and an elliptical grid's
  metric spherical. Probe: `prolate` 1 → 0, g(0,1) 0.0376 → 0. It reads the device's copy of the object into a
  `new SphericalGrid`, which owned storage would free twice.
- **GR11, every EllipticalGrid leaks `a`** (found by the sanitizers once GR9 let them make a grid):
  `SphericalGrid::clear_CPU()` ends in the virtual `initNULL_CPU()`, which nulls `a` before
  `EllipticalGrid::clear_CPU()` deletes it. Suppressed in tests/sanitizer.supp until pass B's vectors remove it.
- **Unused:** `maxSpacing*`, `dumpCoords`, `printGridIndicesFromIndex`, `getIndexPhiPlus`;
  `computeLowerBoundaryPsi` (declared, defined nowhere); `kernel_print` (cuda_grids.cu); two `if(false)` debug dumps
  in the interpolation; a `PHINOTCENTERED` branch that would not compile.
- **Device-callable without need:** six EllipticalGrid members are `HC_HOST_DEVICE` and call host-only conversions
  (9 nvcc warnings, BUGS.md); no kernel calls them. grids.cpp's seven accessors are device code only because the
  kernels call them: defined inline in the header, they need no `nvcc` for grids.cpp. Built with `g++`, the grid's
  code is then what the sanitizers check: today nvcc compiles both sources, and nothing in them is instrumented.
- **Includes:** grids.h includes src/pfss.h (the scene, the overlay, negotiator) for one pointer;
  ellipticalGrid.h includes magMapping.h (instrument, the solver) for one reference.
- **Found for other units:** `harmSolution` is left pointing at a local of pfssSolution_batches.cpp's loop
  (`:584`); `convVecCart2Ell` ignores `solveSLE()`'s status (BUGS.md, kept open: what to return is the solver's).

## Decided at the gate (2026-10-02)

- **One unit:** grids, ellipticalGrid and cuda_grids refactored together, parked code refactored.
- **The API as planned:**
  - grids neither copied nor moved; DMagline takes a reference;
  - `init()` without `clearGPU`, returning whether it built the grid;
  - file names as `std::string`;
  - `Vec3D`'s eleven elliptical conversions become free functions in ellipticalGrid.h, and hcVec.h loses its
    forward declaration of `EllipticalGrid`.
- **Fixed:** GR9 with GR10 (the device copy), GR4 with GR5 (the grid files), GR8 (init refuses), GR6 (the
  interpolation's output).
- **Kept, refactored:** every unused part. Nothing was selected to go: the helpers (GR3's `uint` fixed as its own
  item, its test failing first: a kept part is refactored, and a distance in whole metres is nobody's intent), `computeLowerBoundaryPsi`, the ten scaling-factor pointers (GR2: initialised to null), `kernel_print`,
  the two `if(false)` dumps.

## How the grid will own its arrays

- **Three typed blocks:** a `std::vector<Vec3D>` (pos, B), a `std::vector<hcFloat>` (psi, relError, temp and the
  19 scaling factors) and a `std::vector<Matrix3x3>` (g, h, p and its three derivatives). EllipticalGrid adds a
  `std::vector<hcFloat>` for `a`. The public pointers stay, as views into the blocks: the kernels and twenty files
  index them. One function binds them whenever the blocks change.
- **The device copy keeps its layout**, the object and then the blocks in that order, so the kernels and the
  solver's device copy are unchanged. A push copies the object with its views bound to the device's blocks, then
  the blocks: four copies instead of thirty-one, and initGPUmemStruct's 127 lines go. A pull copies the arrays back
  into the blocks: no re-init.
- **Constructors construct:** an empty grid, no CUDA. `init()` stays the (virtual) way to build one, so the solver
  can choose the class; `initNULL*`/`clear*` go. The destructor frees the device copy and reports a failure;
  nothing in construction or destruction throws.

## Plan

| # | Findings | Change | Behaviour | API / call sites | Pass |
| --- | --- | --- | --- | --- | --- |
| 1 | T01 ×3 | tests/test_grids.cpp: dimensions, positions, metric, index round trip, neighbours, interpolation of a constant field, file round trip, copy, EllipticalGrid at ellipticity 1 and prolate, device round trip | — | — | tests |
| 2 | GR4–GR6, GR8–GR10, as decided | each its own commit, its test failing first | as decided | init → `bool` | fixes |
| 3 | S01, S04, S07, S08, GR1 | constructors that construct; the triads gone; copies as decided; `override` | preserved | copies, `initNULL*`/`clear*` | A |
| 4 | M01–M05, M09, GR2, GR7 | the typed blocks and views; the device copy rewritten on them; `std::string` file names; `static_cast`; binary I/O `static_assert`ed | preserved | file names: pfssSolution.cpp ×3 | B |
| 5 | C01, C02, C05 | const, `const Vec3D&`, `[[nodiscard]]` | preserved | — | C |
| 6 | L*, the unused as decided | PRINTERR; the dead branches; the interpolation into grids.cpp; accessors inline, the sources built by g++, the annotations dropped; includes forward-declared; elliptical conversions as decided | preserved | as decided | D |
| 7 | D01, D04 | `\file` ×3, both classes (coordinates, units, index, device copy, file format), every public member | — | — | E |
| 8 | T | the contract: not copyable as decided, the device layout, an old-format file | — | — | F |

## Behaviour changes proposed

As decided at the gate, above.

## Deferred, with reason

- **The kernels' view of the grid.** A trivially copyable view passed to kernels by value would replace the device
  copy of a polymorphic object. That changes the solver's kernels and its device copy: the laplaceSolver unit.
- **`iterateElliptic_gridPoint`**, a grid member defined in laplaceSolver.cpp: the solver's.
- **The dangling `harmSolution`** and **`solveSLE()`'s status**: their units (pfssSolution_batches, the solver).

## Questions for the user

- Asked and answered at the gate, above.

## Risks

- The kernels read the object at nvcc's member offsets. One class definition serves host and device, so its
  layout is the same on both sides, vectors included. The device never touches the vectors.
- No kernel test exists here: the device tests cover push, pull, extract and the layout, the kernels are the
  solver's. compute-sanitizer runs over the device tests.
- Moving the interpolation out of the header moves 300 lines between files; its tests pin it before.
