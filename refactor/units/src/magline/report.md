# Refactored: src/magline

## src/magline — before → after

| | before | after |
| --- | ---: | ---: |
| audit score | 46 | 13 |
| high / medium / low | 1 / 11 / 19 | 0 / 1 / 11 |
| public members documented | 21 / 28 | 24 / 24 |
| compiler warnings (target files) | 9 | 0 |
| compiler warnings (other headers) | 0 | 0 |
| clang-tidy diagnostics | 226 | 112 |
| doxygen warnings | 26 | 2 |
| tests referencing the unit | 4 | 5 |

before: 2026-10-10T17:46:32 @ f360474
after: 2026-10-10T18:32:26 @ 6470bac (dirty tree: 3 files)

### Audit findings by id

| id | before | after |
| --- | ---: | ---: |
| C01 | 1 | 0 |
| C04 | 2 | 0 |
| C05 | 1 | 1 |
| D01 | 2 | 0 |
| D04 | 1 | 0 |
| L01 | 1 | 1 |
| L03 | 1 | 0 |
| L04 | 1 | 1 |
| L05 | 3 | 3 |
| L06 | 4 | 0 |
| L09 | 1 | 1 |
| L13 | 1 | 0 |
| M01 | 1 | 0 |
| M02 | 1 | 0 |
| M04 | 1 | 0 |
| M05 | 1 | 0 |
| M08 | 1 | 1 |
| M09 | 1 | 1 |
| S01 | 1 | 0 |
| S04 | 1 | 0 |
| S05 | 1 | 1 |
| S07 | 1 | 1 |
| S08 | 1 | 0 |
| S09 | 1 | 1 |
| S10 | 1 | 1 |

### Compiler warnings in the target files: 5 fixed, 0 new, 0 unchanged

**fixed**
- `src/magline.cpp:354` use of old-style cast to ‘class EllipticalGrid*’ [-Wold-style-cast]
- `src/magline.cpp:309` variable ‘posC’ set but not used [-Wunused-but-set-variable=]
- `src/magline.cpp:373` conversion from ‘double’ to ‘float’ may change value [-Wfloat-conversion]
- `src/magline.cpp:661` use of old-style cast to ‘int’ [-Wold-style-cast]
- `src/magline.cpp:758` conversion from ‘double’ to ‘float’ changes value from ‘1.0000000000000001e-5’ to ‘9.99999975e-6f’ [-Wfloat-conversion]

### clang-tidy by check

| check | before | after |
| --- | ---: | ---: |
| cppcoreguidelines-avoid-magic-numbers | 78 | 55 |
| misc-const-correctness | 68 | 22 |
| bugprone-signed-bitwise | 30 | 34 |
| cppcoreguidelines-owning-memory | 15 | 0 |
| readability-simplify-boolean-expr | 6 | 0 |
| readability-make-member-function-const | 5 | 0 |
| modernize-use-auto | 4 | 0 |
| clang-analyzer-deadcode.DeadStores | 3 | 0 |
| google-build-using-namespace | 1 | 1 |
| cppcoreguidelines-init-variables | 2 | 0 |
| cppcoreguidelines-pro-type-member-init | 2 | 0 |
| modernize-use-nullptr | 2 | 0 |
| cppcoreguidelines-macro-usage | 2 | 0 |
| modernize-return-braced-init-list | 2 | 0 |
| cppcoreguidelines-pro-type-cstyle-cast | 2 | 0 |
| modernize-deprecated-headers | 1 | 0 |
| clang-analyzer-security.ArrayBound | 1 | 0 |
| cppcoreguidelines-special-member-functions | 1 | 0 |
| cppcoreguidelines-narrowing-conversions | 1 | 0 |

### doxygen by category

| category | before | after |
| --- | ---: | ---: |
| config | 2 | 2 |
| incomplete | 14 | 0 |
| param-mismatch | 2 | 0 |
| undocumented | 8 | 0 |

## What changed, by pass

**Magline** (magline.h/.cpp): a magnetic field line traced through a grid's field from a point, down and up to the
grid's boundaries, kept as samples lowest first; read at heights, compared, stored in the mappings' files. Traced by
the mappings (in threads), the instruments, the interpolated field and the flux tubes; drawn by Magline3D.
magline.h 115 -> 187 lines, magline.cpp 878 -> 831.

- **Gate** (`b6d47ff`'s plan): ML1-ML7 fixed (ML4: the documented code), the samples std::vectors, the parked
  integrators and the dump's loop kept, marked. **Found after it, asked:** ML9, fixed.
- **Tests** (`b6d47ff`), 0 -> 13 (20 at the end): a radial field B_r = 1/r^2 on a 5-shell grid - a straight, open,
  positive line from boundary to boundary, from either boundary, inward; a start outside the shells; heights
  interpolated, every crossing; samples out of range; two lines compared; copies; the binary layout byte by byte and
  its round trip; the colours. Under the sanitizers the traces were skipped naming ML1, the round trip naming ML5.
- **ML1** (`cf6784f`): the elliptical grid taken only when it is one - the traces, test_euv's EU3 and
  test_pfssSolution's PS1 mappings run under UBSan now. **ML2** (`f471ac5`): a line over 1000 samples invalid and
  empty, code 32 - it read past its arrays and came out valid. **ML3** (`82d948b`): no exit for a start the grid
  refuses. **ML4** (`e828b14`): the documented code returned - reading only, no trace found where it differs.
  **ML5** (`347c09b`): a file of floats read as floats - garbage and an overread before; the buffer's mismatched
  delete. **ML6** (`4658ee7`): a stored count bounded, the stream asked. **ML7** (`50f1678`): no values on a line
  without samples - it segfaulted. **ML9** (`c45ef96`, after the gate): above the top shell is the boundary crossed -
  lines end on it, monotonic; the radial line has 29 samples, 26 before.
- **A** (`b9a1f45`): default member initialisers, the default constructor defaulted; initNULL gone into a private
  clear(). **B** (`cbf1a76`): `magdata`, `posdata` std::vectors - the hand-written copies gone (ML8 with them), the
  sort in place, the temporaries vectors; pfssSolution.cpp:1326 held a line it writes as const. **C** (`5a31994`):
  the readers const, the grid const, `inline constexpr` constants, the colours `inline static` (main.cpp and
  globals.cpp lose their definitions), 52 const locals. **D** (`7efdaca`): PRINTERR, named casts, `<cstdio>`, the
  tracing helpers file-local, the TODOs resolved or one `\todo`, the parked groups marked. **E** (`669bbed`): the
  file, the class, every member, the code bit by bit, the binary format byte by byte; the parked integrators behind
  `\cond`. **Strict warnings** (`e95891a`) 9 -> 0. **F** (`a9a8e96`): the contract's static_asserts - and pass B's
  defaulted moves corrected: they copied numSamples while emptying the vectors (`AMovedFromLineHasNoSamples` failing
  first). **Remainder** (`6470bac`): a dead store, two braced returns.

## API changes and the call sites updated

- `magdata`, `posdata`: `Vec3D *` -> `std::vector<Vec3D>`; every use outside indexes them - unchanged, except
  `src/pfssSolution.cpp:1326`, which wrote into a line held as `const Magline &` (now non-const).
- The colours `inline static`: their definitions in `main.cpp` and `tests/support/globals.cpp` removed.
- `createMaglineThroughPos` takes `const SphericalGrid &` (callers unchanged); the readers, the comparison and
  `exportBinary` const; `getMagVec`, `getPosVec`, the comparisons `[[nodiscard]]`.
- `clear()` private, `initNULL()` gone (nothing outside called them); the copies, moves and destructor defaulted or
  written as rule of zero needs; `maxNumPointsPerMagline` and `MAGLINE_NUM_POSITIONS` `inline constexpr uint`.
- `createMaglineOnTheFly`, `createMaglineOnTheFly_RKF45`, `maglineTracingHandler` file-local (no callers outside).
- Tests lifted: test_euv's EU3 and test_pfssSolution's PS1 run under the sanitizers; test_DPFSSsolution's comment.

## Behaviour changes (each one deliberate)

- **ML1-ML7, ML9**, as listed in BUGS.md; ML9 found after the gate. Newly traced lines that reach the source surface
  end with smaller steps; stored maps are read, not traced, and are unchanged.
- **importBinary refuses** a damaged line, so MagMapping::importBinary refuses a damaged map (it ands the lines).
- **The messages**: errors through PRINTERR to stderr; the debug trace keeps cout.

## Deliberately left, with reason

- **init() public** (the audit's S07): DMagline, instrument.cpp and two tests call it; a line without samples is a
  valid state, and createMaglineThroughPos/importBinary start from it.
- **The public samples and flags** (S09): read by nine files; pfssSolution's projection writes positions.
- **The call sites' `(true, false)`** (DMagline.cpp:101, instrument.cpp:1255, :1373): their units' - BUGS rows.
- **The elliptical boundary intersection**: not shown; a `\todo` and a BUGS row.
- **The parked integrators** (declared, never defined) and the dump's loop: kept at the gate, marked, behind `\cond`.
- **clang-tidy's remainder**: magic numbers (the RKF45 coefficients and the tolerances), signed-bitwise (the codes'
  `1 << n`, documented bit by bit), const-correctness (PRINTERR's macro-internal `mess`), using-namespace in the
  source (as pfssSolution's).
- **-O0 speed**: vector indexing is a call at -O0; tracing is not per frame (the scene draws stored maps).

## Verification

- full build (`6470bac`): `make -j` clean; `tu.py check --werror` on magline.cpp 0; `genmakedeps.py --check` up to date.
- tests: `make check` 91/91 binaries, 1889 tests; tests/test_magline.cpp 20, all under the sanitizers too.
- sanitizers: `make check-asan` 91 binaries, 1858 tests, clean - with test_euv's EU3 and test_pfssSolution's PS1
  mapping tests running there for the first time.
- doxy_check 0 besides the Doxyfile's two config notices.
- scene 2's frame at 5 s byte-identical to level 11's reference; scene 2 with a stored solution (key I at 3 s, the
  frame at 20 s: its maps' lines read through importBinary) byte-identical to level 13's; no hyperpac process left.

## Commits

`b6d47ff` tests, `cf6784f` ML1, `f471ac5` ML2, `82d948b` ML3, `e828b14` ML4, `347c09b` ML5, `4658ee7` ML6, `50f1678`
ML7, `c45ef96` ML9, `b9a1f45` A, `cbf1a76` B, `5a31994` C, `7efdaca` D, `669bbed` E, `e95891a` strict warnings,
`a9a8e96` F, `6470bac` the tidy remainder.
