# Refactored: src/grids

## src/grids — before → after

| | before | after |
| --- | ---: | ---: |
| audit score | 53 | 19 |
| high / medium / low | 2 / 7 / 29 | 0 / 3 / 13 |
| public members documented | 58 / 111 | 96 / 96 |
| compiler warnings (target files) | 188 | 0 |
| compiler warnings (other headers) | 7 | 0 |
| clang-tidy diagnostics | 481 | 122 |
| doxygen warnings | 87 | 2 |
| tests referencing the unit | 0 | 1 |

before: 2026-10-02T23:05:49 @ 3af6b4f
after: 2026-10-03T00:48:17 @ 8a07ea4 (dirty tree: 9 files)

### Audit findings by id

| id | before | after |
| --- | ---: | ---: |
| C01 | 1 | 1 |
| C02 | 1 | 0 |
| C05 | 1 | 1 |
| D01 | 1 | 0 |
| D04 | 1 | 0 |
| L01 | 1 | 1 |
| L03 | 1 | 0 |
| L04 | 2 | 2 |
| L06 | 4 | 0 |
| L09 | 3 | 2 |
| L10 | 6 | 6 |
| L11 | 2 | 0 |
| M01 | 1 | 0 |
| M02 | 1 | 0 |
| M03 | 1 | 0 |
| M04 | 2 | 0 |
| M05 | 1 | 0 |
| M08 | 1 | 1 |
| M09 | 1 | 1 |
| S01 | 1 | 0 |
| S04 | 2 | 0 |
| S07 | 1 | 1 |
| S08 | 1 | 0 |
| S09 | 1 | 1 |
| T01 | 1 | 0 |

### Compiler warnings in the target files: 10 fixed, 0 new, 0 unchanged

**fixed**
- `src/grids.h:246` implicit conversion loses floating-point precision: 'double' to 'float' [-Wimplicit-float-conversion]
- `src/grids.h:485` implicit conversion turns floating-point number into integer: 'double' to 'uint' (aka 'unsigned int') [-Wfloat-conversion]
- `src/grids.h:339` while loop has empty body [-Wempty-body]
- `src/grids.h:655` use of old-style cast [-Wold-style-cast]
- `src/grids.cpp:231` use of old-style cast [-Wold-style-cast]
- `src/grids.cpp:718` declaration shadows a field of 'SphericalGrid' [-Wshadow]
- `src/grids.cpp:176` unused parameter 'a' [-Wunused-parameter]
- `src/grids.cpp:457` unused parameter 'computationalCoords' [-Wunused-parameter]
- `src/grids.cpp:867` unused parameter 'ellipticCoords' [-Wunused-parameter]
- `src/grids.cpp:923` implicit conversion turns floating-point number into integer: 'double' to 'uint' (aka 'unsigned int') [-Wfloat-conversion]

### clang-tidy by check

| check | before | after |
| --- | ---: | ---: |
| misc-const-correctness | 173 | 15 |
| cppcoreguidelines-init-variables | 38 | 35 |
| bugprone-signed-bitwise | 30 | 29 |
| cppcoreguidelines-avoid-magic-numbers | 36 | 19 |
| cppcoreguidelines-narrowing-conversions | 51 | 0 |
| cppcoreguidelines-owning-memory | 47 | 0 |
| modernize-use-nullptr | 34 | 0 |
| readability-make-member-function-const | 12 | 10 |
| modernize-use-nodiscard | 13 | 1 |
| clang-analyzer-optin.cplusplus.VirtualCall | 9 | 0 |
| cppcoreguidelines-pro-type-cstyle-cast | 7 | 0 |
| modernize-use-auto | 6 | 1 |
| misc-unused-parameters | 5 | 0 |
| misc-use-anonymous-namespace | 2 | 2 |
| modernize-return-braced-init-list | 2 | 2 |
| readability-simplify-boolean-expr | 2 | 2 |
| modernize-avoid-c-arrays | 0 | 3 |
| readability-inconsistent-declaration-parameter-name | 2 | 1 |
| bugprone-inc-dec-in-conditions | 3 | 0 |
| google-build-using-namespace | 1 | 1 |
| cert-err33-c | 1 | 1 |
| cppcoreguidelines-pro-type-member-init | 2 | 0 |
| misc-unconventional-assign-operator | 2 | 0 |
| cppcoreguidelines-special-member-functions | 1 | 0 |
| modernize-deprecated-headers | 1 | 0 |
| bugprone-suspicious-semicolon | 1 | 0 |

### doxygen by category

| category | before | after |
| --- | ---: | ---: |
| config | 2 | 2 |
| incomplete | 31 | 0 |
| param-mismatch | 4 | 0 |
| undocumented | 50 | 0 |

## What changed, by pass

The grid hierarchy - **SphericalGrid** and **EllipticalGrid**, their device copy, and the elliptical conversions -
refactored as one unit with src/ellipticalGrid and src/cuda_grids, as decided: SphericalGrid's members were defined
in four files, EllipticalGrid overrode its two-phase triad, and cuda_grids.cu was both classes' device code. Parked
(the PFSS project; nothing in main() reaches it), refactored as decided. 3283 lines in five files became 2632; the
header documented, the device code 730 lines → 128.

- **Gate** (`ca64c50`):
  - one unit, refactored;
  - the API as planned: neither copied nor moved, DMagline by reference, `init()` without `clearGPU` returning
    whether it built the grid, file names as strings, the elliptical conversions free functions;
  - GR4–GR6 and GR8–GR10 fixed;
  - every unused part kept.
  A probe before it confirmed the bugs found by reading.
- **Tests** (`e93aba1`): 52, the values computed independently:
  - the shells from the geometric series, the latitudes from their sine, the spherical metric in solar radii;
  - the solver's stencil applied to a constant (zero) and to r (2 r sin(theta));
  - a constant field interpolated inside and through a pole, spherical and elliptical;
  - the file's layout, a single-precision file, the device's push and pull.
  The ten bugs' tests were skipped by id, each shown failing on the old code.
- **Fixes**, each with its test failing first:
  - GR9 (`79676ac`): no CUDA in construction, none thrown from destruction. It let the sanitizers make a grid, and
    they found GR11, below;
  - GR10 (`50c5e6a`): the pull keeps the host's grid;
  - GR4 (`caa0a12`): a refused or failed export, reported, the file untouched;
  - GR5 (`c119370`): an import checks the file's size and the stream;
  - GR8 (`c69dc36`): `init()` refuses fewer than three shells and an ellipticity not above zero. Two shells never
    returned: getOptimalGridParameters' condition cannot hold, a finding of the tests;
  - GR6 (`cf2a472`): `cout`'s precision left alone, the debug line's components;
  - GR3 (`0b32f56`), not asked: a distance in a `uint`.
- **A** (`6470d27`):
  - default member initializers, the constructors `= default`;
  - the `initNULL*`/`clear*` triads gone for one protected virtual `release()`;
  - copies and moves deleted (GR1), DMagline by reference;
  - `init()` without `clearGPU`, `override`;
  - GR11 gone with the triad, its suppression removed.
- **B** (`435de24`):
  - three typed blocks owned by vectors, the public pointers views bound by `bindViews()`;
  - the device copy on the blocks: the object, its views bound to the device, then the blocks. Four copies for
    thirty-one; EllipticalGrid's device overrides gone;
  - the file one block, `std::string` names;
  - the interpolation moved into grids.cpp for a `static_cast` (GR7).
- **C** (`b69204d`):
  - const members and parameters, `[[nodiscard]]` where no caller drops the result;
  - const locals, west const. tidy's const members that write through the views reverted.
- **D**:
  - `097b1fc`: the eight elliptical conversions free functions in ellipticalGrid.h (61 calls), hcVec.h without
    `EllipticalGrid`;
  - `14bcc1b`: both sources built by g++ (the accessors a kernel calls inline), so the sanitizers check them; the
    neighbours `std::array<uint, 8>`; shadowing, reports through PRINTERR, dead text, includes forward-declared.
- **E** (`e97e459`, `8a07ea4`):
  - the files, both classes, every member, the file format;
  - the metric's derivatives and `getBFromPsi` moved to grids.cpp, beside the rest of SphericalGrid.
- **F** (`915be61`):
  - the contract as `static_assert`s;
  - the device copy's layout read back from the device;
  - a file written byte by byte;
  - the GPU solver end to end against the code before the unit.

## API changes and the call sites updated

- **Gone:**
  - SphericalGrid's and EllipticalGrid's copies, assignments and moves. `Magline3D::createMaglineThroughPos` takes
    `SphericalGrid &` (DMagline.h, DMagline.cpp): it copied the grid per field line;
  - `initNULL`, `initNULL_CPU`, `clear`, `clear_CPU`, `initNULL_GPU` (both classes): `release()`, protected;
  - `allocateGPUmem`, `initGPUmemStruct` (internal steps of the push);
  - EllipticalGrid's five device overrides.
- **Changed:**
  - `init()` returns `[[nodiscard]] bool` and has no `clearGPU`. LaplaceSolver::init returns it,
    MagMapping::exportImageMagfield returns false;
  - `exportEntireGrid`, `importEntireGrid`, `evaluateCSSS` take `const std::string &`: pfssSolution.cpp ×3;
  - the eight `Vec3D::conv*Ell*` members are free functions `conv*Ell*(x, …, grid)` taking the grid const:
    grids.cpp 18, ellipticalGrid.cpp 11, magline.cpp 16, magMapping.cpp 2, XuBorovskyCompare.cpp 2,
    instrument.cpp 1; engine/math/hcVec.h no longer declares them nor names EllipticalGrid;
  - `getNearestNeighbors` fills a `std::array<uint, 8>` (no caller outside);
  - `getEllAArray` returns `const hcFloat *`; `push`, `pull` and `extract_relError` are not virtual;
  - `getScalingFactors` is `computeScalingFactors`; it, `initMembers` and the derivatives are protected;
  - the parameters' names (none used by name outside).
- **Includes forced by grids.h's trimming:** laplaceSolver.cpp `hcTime.h`; magline.cpp `hcConstants.h`,
  `hcTools.h`; cuda_grids.cu `hcTools.h`.
- **The build:** grids.o and ellipticalGrid.o are ordinary g++ objects (`$(OBJ_DIR)`), out of `CUDA_OBJECTS` and
  `PLAIN_OBJECTS`.

## Behaviour changes (each one deliberate)

- **GR9:** a grid's construction calls no CUDA, and its destruction frees the device copy, reporting a failure:
  neither takes nor throws CUDA's pending error. A grid can be made where CUDA cannot start.
- **GR10:** a pull copies back pos, B, psi, relError and temp into the grid as it is; an elliptical grid keeps its
  orientation and metric.
- **GR4, GR5:** an export refused or failed is reported, an existing file untouched; an import refuses a file of
  another size, a precision not 4 or 8, a failed read, and keeps the grid's precision when it refuses.
- **GR8:** `init()` refuses fewer than three shells, an ellipticity not above zero and an invalid elliptical grid:
  reported, the grid empty, false. No `exit(1)`, no endless loop.
- **GR6:** interpolation leaves `cout`'s precision alone; its debug line names B's three components; the invalid
  position's report closes its parenthesis.
- **GR3:** the largest spacings are distances, not whole metres.
- **GR1:** grids are not copied; DMagline traces on the grid itself, an elliptical one no longer sliced to
  spherical.
- **Reports** moved from stdout to stderr (PRINTERR): diff's, EllipticalGrid's ranges, push's empty grid.
  `extract_relError()` without a device copy reports instead of failing in CUDA.
- **Not a change:**
  - the solver's results: the GPU solve on 6400 points, spherical, oblate and prolate, is identical to the last
    digit with the code before the unit;
  - the storage's zeroes where uninitialised memory was never read (the boundary shells' stencil);
  - the device copy's layout.

## Deliberately left, with reason

- **S07, `init()`:** the solver chooses the class at run time, then builds it. A constructor cannot be virtual;
  `init()` is the polymorphic build, documented. The empty default state is a valid grid.
- **S09, the public views and dimensions:** the kernels and twenty files index them, documented as views. Behind
  accessors they would change the solver's kernels, the PFSS unit's.
- **The device copy of a polymorphic object:** the kernels read the grid through `SphericalGrid &`. A trivially
  copyable view passed by value would replace it; that changes the solver's kernels and its device copy, for the
  laplaceSolver unit (plan, deferred).
- **C01:** the derivatives, the stencil, the setters, `diff`, `evaluateCSSS`, `bindViews` write the grid through
  its views: not const.
- **C05:** `pushToGPU`, `pullFromGPU`, `getInterpolatedB`, `exportEntireGrid`, `evaluateCSSS` without
  `[[nodiscard]]`: callers drop their results today (cuda_laplaceSolver, fluxtube, instrument, pfssSolution).
- **L09, `getInterpolatedB` (222 lines):** one numerical routine, its two branches (inside, through a pole) each
  pinned by tests; the `if(false)` dump kept as decided is a third of it.
- **The unused parts, kept as decided:** `maxSpacing*`, `dumpCoords`, `printGridIndicesFromIndex`,
  `getIndexPhiPlus`, `computeLowerBoundaryPsi` (declared, defined nowhere), the ten wider-stencil pointers (null),
  `kernel_print`, the two `if(false)` dumps.
- **`sinLatGrid`** is stored but `init()` spaces latitudes in sin(latitude) either way: whether a solution in
  latitude format should get an even-latitude grid is the PFSS unit's question (BUGS.md).
- **`solveSLE()`'s status** in `convVecCart2Ell`: a conversion returning a vector has no way to report; what a
  failed inversion should give is for its callers, the field lines (BUGS.md).
- **`iterateElliptic_gridPoint`**, a grid member defined in laplaceSolver.cpp: the solver's.
- **clang-tidy, 122 + 27 left:** the stencil's and conversions' constants (magic numbers), the public views, the
  pointer arithmetic of the views, the long functions, `using namespace std` in the sources.

## What the grids need from the rest

For detaching the PFSS project later:
- **The engine:** `engine/math/hcVec.h`, `hcMatrix.h`, `engine/hcHostDevice.h` (headers); `engine/hcTools.h`,
  `engine/hcConstants.h` (sources); hcVec's spherical conversions and `convertEllipticalCoordsToCartesian`;
  `checkFileEx`, `createFolderStructureTo`, PRINTERR.
- **The PFSS code:** src/pfss.h (`PFSSsolution_SHC` behind `harmSolution`, `CSSS_magfield` for `evaluateCSSS`),
  src/magMapping.h (`convertMagMapping`), src/cuda_interface.h (the device copy). grids → pfss is an upward edge of
  the dependency map; it is now in the source only.
- engine/math/hcVec.h no longer names the grids: that engine → src edge is gone.

## Verification

- full build: `make -j16`, 0 errors. The three files: 0 warnings with the strict set under g++, `--werror` (188, 32
  and 410 before); doxygen 0 but the two config notices (87, 42, 2 before).
- tests:
  - `make check` — 66 of 66 binaries, 1367 tests; test_grids 58 (0 before);
  - `make check-asan` — 66 of 66, 1357 passed, the device tests skipped, no report; the grid's own code
    instrumented for the first time.
- the device: compute-sanitizer over test_grids' device tests, 0 errors. It reports 3 × 56 bytes leaked per GPU
  solve, LaplaceSolver's own device copy (BUGS.md, for its unit).
- the GPU solver end to end: identical to ca64c50, pinned in pass F.
- `tools/genmakedeps.py --check`: up to date.
- frame time and the pictures: level 10's end, in NOTES.md.

## Commits

- plan and gate `ca64c50` · tests `e93aba1`
- fixes: GR9 `79676ac` · GR10 `50c5e6a` · GR4 `caa0a12` · GR5 `c119370` · GR8 `c69dc36` · GR6 `cf2a472` ·
  GR3 `0b32f56`
- passes: A `6470d27` · B `435de24` · C `b69204d` · D `097b1fc`, `14bcc1b` · E `e97e459`, `8a07ea4` ·
  F `915be61`
