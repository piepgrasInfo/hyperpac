# Refactored: src/magMapping

## src/magMapping — before → after

| | before | after |
| --- | ---: | ---: |
| audit score | 81 | 29 |
| high / medium / low | 1 / 13 / 50 | 0 / 1 / 27 |
| public members documented | 35 / 47 | 48 / 48 |
| compiler warnings (target files) | 75 | 0 |
| compiler warnings (other headers) | 0 | 3 |
| clang-tidy diagnostics | 383 | 58 |
| doxygen warnings | 56 | 2 |
| tests referencing the unit | 1 | 2 |

before: 2026-10-10T22:49:52 @ fd656d6
after: 2026-10-11T14:28:25 @ 8aa752f (dirty tree: 5 files)

### Audit findings by id

| id | before | after |
| --- | ---: | ---: |
| C01 | 1 | 0 |
| C02 | 1 | 0 |
| C05 | 1 | 1 |
| D01 | 4 | 0 |
| D02 | 1 | 0 |
| D04 | 1 | 0 |
| D05 | 1 | 0 |
| L01 | 1 | 1 |
| L04 | 1 | 0 |
| L05 | 4 | 2 |
| L06 | 5 | 0 |
| L08 | 1 | 0 |
| L09 | 2 | 0 |
| L10 | 12 | 10 |
| L11 | 10 | 10 |
| L13 | 2 | 0 |
| M01 | 1 | 0 |
| M02 | 1 | 0 |
| M03 | 2 | 0 |
| M04 | 1 | 0 |
| M05 | 1 | 1 |
| M07 | 1 | 0 |
| M08 | 2 | 1 |
| M09 | 1 | 1 |
| S01 | 1 | 0 |
| S04 | 2 | 0 |
| S07 | 1 | 1 |
| S08 | 2 | 0 |
| S09 | 1 | 1 |

### Compiler warnings in the target files: 28 fixed, 0 new, 0 unchanged

**fixed**
- `src/magMapping.h:38` declaration of ‘grid’ shadows a member of ‘threadParameterMagMapping’ [-Wshadow]
- `src/magMapping.h:38` declaration of ‘threadRunning’ shadows a member of ‘threadParameterMagMapping’ [-Wshadow]
- `src/magMapping.h:37` declaration of ‘runningMutex’ shadows a member of ‘threadParameterMagMapping’ [-Wshadow]
- `src/magMapping.h:37` declaration of ‘numRunningThreads’ shadows a member of ‘threadParameterMagMapping’ [-Wshadow]
- `src/magMapping.h:37` declaration of ‘threadID’ shadows a member of ‘threadParameterMagMapping’ [-Wshadow]
- `src/magMapping.h:47` declaration of ‘posStart’ shadows a member of ‘threadParameterMagMapping’ [-Wshadow]
- `src/magMapping.h:47` declaration of ‘magline’ shadows a member of ‘threadParameterMagMapping’ [-Wshadow]
- `src/magMapping.cpp:123` use of old-style cast to ‘double’ [-Wold-style-cast]
- `src/magMapping.cpp:123` useless cast to type ‘double’ [-Wuseless-cast]
- `src/magMapping.cpp:138` conversion from ‘double’ to ‘uint’ {aka ‘unsigned int’} may change value [-Wfloat-conversion]
- `src/magMapping.cpp:139` conversion from ‘uint’ {aka ‘unsigned int’} to ‘unsigned char’ may change value [-Wconversion]
- `src/magMapping.cpp:1142` declaration of ‘height’ shadows a member of ‘MagMapping’ [-Wshadow]
- `src/magMapping.cpp:607` declaration of ‘numPhi’ shadows a member of ‘MagMapping’ [-Wshadow]
- `src/magMapping.cpp:607` declaration of ‘numTheta’ shadows a member of ‘MagMapping’ [-Wshadow]
- `src/magMapping.cpp:975` declaration of ‘maxSinLat’ shadows a member of ‘MagMapping’ [-Wshadow]
- `src/magMapping.cpp:1143` declaration of ‘compCoords’ shadows a member of ‘MagMapping’ [-Wshadow]
- `src/magMapping.cpp:1143` declaration of ‘sinLatFormat’ shadows a member of ‘MagMapping’ [-Wshadow]
- `src/magMapping.cpp:1141` declaration of ‘info’ shadows a member of ‘MagMapping’ [-Wshadow]
- `src/magMapping.cpp:419` variable ‘numPolChange’ set but not used [-Wunused-but-set-variable=]
- `src/magMapping.cpp:994` conversion to ‘uint’ {aka ‘unsigned int’} from ‘int’ may change the sign of the result [-Wsign-conversion]
- `src/magMapping.cpp:571` use of old-style cast to ‘class EllipticalGrid*’ [-Wold-style-cast]
- `src/magMapping.cpp:576` conversion from ‘int128’ {aka ‘__int128’} to ‘double’ may change value [-Wconversion]
- `src/magMapping.cpp:673` ‘++’ expression of ‘volatile’-qualified type is deprecated [-Wvolatile]
- `src/magMapping.cpp:678` use of old-style cast to ‘void*’ [-Wold-style-cast]
- `src/magMapping.cpp:727` use of old-style cast to ‘threadParamMag*’ {aka ‘struct threadParameterMagMapping*’} [-Wold-style-cast]
- `src/magMapping.cpp:743` ‘--’ expression of ‘volatile’-qualified type is deprecated [-Wvolatile]
- `src/magMapping.cpp:986` use of old-style cast to ‘using uint = unsigned int’ {aka ‘unsigned int’} [-Wold-style-cast]
- `src/magMapping.cpp:1188` conversion to ‘int’ from ‘uint’ {aka ‘unsigned int’} may change the sign of the result [-Wsign-conversion]

### clang-tidy by check

| check | before | after |
| --- | ---: | ---: |
| misc-const-correctness | 135 | 26 |
| cppcoreguidelines-avoid-magic-numbers | 54 | 25 |
| cppcoreguidelines-pro-bounds-array-to-pointer-decay | 50 | 1 |
| cert-err33-c | 25 | 0 |
| clang-analyzer-security.insecureAPI.strcpy | 25 | 0 |
| cppcoreguidelines-owning-memory | 15 | 0 |
| cppcoreguidelines-init-variables | 13 | 0 |
| modernize-avoid-c-arrays | 11 | 0 |
| modernize-use-nodiscard | 4 | 4 |
| modernize-use-nullptr | 7 | 0 |
| modernize-use-auto | 7 | 0 |
| cppcoreguidelines-narrowing-conversions | 6 | 0 |
| bugprone-signed-bitwise | 6 | 0 |
| cppcoreguidelines-pro-type-member-init | 4 | 0 |
| readability-make-member-function-const | 4 | 0 |
| google-build-using-namespace | 1 | 1 |
| readability-inconsistent-declaration-parameter-name | 2 | 0 |
| modernize-use-using | 2 | 0 |
| bugprone-implicit-widening-of-multiplication-result | 2 | 0 |
| performance-unnecessary-value-param | 2 | 0 |
| cppcoreguidelines-pro-type-cstyle-cast | 2 | 0 |
| bugprone-integer-division | 1 | 0 |
| clang-analyzer-core.NonNullParamChecker | 1 | 0 |
| performance-inefficient-string-concatenation | 0 | 1 |
| readability-avoid-const-params-in-decls | 1 | 0 |
| cppcoreguidelines-special-member-functions | 1 | 0 |
| modernize-use-equals-default | 1 | 0 |
| readability-convert-member-functions-to-static | 1 | 0 |

### doxygen by category

| category | before | after |
| --- | ---: | ---: |
| config | 2 | 2 |
| incomplete | 36 | 0 |
| param-mismatch | 6 | 0 |
| undocumented | 12 | 0 |

## What changed, by pass

**MagMapping** (magMapping.h/.cpp): a magnetic mapping - a field line traced through a PFSS solution from every pixel
of a sine- or linear-latitude lattice at one height, single- or multi-threaded; stored in binary, exported as a text
map, a polarity bitmap, a footpoint bitmap and FITS images of the field and the expansion factor. Its free functions:
the text map's converter to a bitmap and the ecliptic drawn into a synoptic image (both parked, no caller). The
projected view, commented out against APIs since gone, made to work. magMapping.h 175 -> 349 lines (most of it
documentation), magMapping.cpp 1426 -> 1143.

- **Gate** (`010b4e7`'s plan): MM1, MM2, MM5, MM7 fixed; MM6 rewritten with std::thread; the parked code
  **refactored**; createProjectedView **made to work**; the footpoint image's scale (MM8, asked after) fixed.
- **Tests** (`010b4e7`), 0 -> 22 (40 at the end), on a radial PFSS solution B_r = (r_sol/r)^2: every line open,
  positive and through its pixel, single- and multi-threaded; the coordinates; the binary layout and its round trip;
  the image and text exports; copies.
- **Fixes**, each with its test, failing first (BUGS.md has them all): MM1 (`a5c011f`) the stored floats, MM2
  (`c6f5481`) the time, MM5 (`5c8bb35`) the exit, MM7 (`c107662`) the header's flag, MM6 (`9c0a3db`) the threads -
  1.14 s -> 0.57 s, MM3/MM4 (`4de2901`) the (r, theta, phi) reads, MM8 (`9883c5a`) the footpoint columns. Found after
  the gate, in the parked and the made-to-work code and reading for the passes: MM9-MM12 the text-map converter (two
  divisions by zero, a throw, upside down, a write past the image), MM13 the FITS comment from the file name, MM14 a
  header cut off, MM15 the text header's columns, MM16 fopen unasked, MM17 the latitude lattice's spacing, MM18 an
  undefined cast, MM19 the one-way longitude wrap, MM20 cout's alignment.
- **The projected view** (`f92357e`): a file-local ProjectedCanvas - the coronagraph's near plane, its pixels spread
  as Imager::drawImage spreads them, the world projected in double with a depth linear about the Sun's centre; the
  images through occulters; the Sun by a ray per pixel in double (hcLine3D's float intersection loses 0.3% at 1 AU,
  H4); the lines turned by the solar orientation and drawn by a clipped DDA against the depth buffer. Its test views
  a radial mapping from 1 AU: the disk (about 200 pixels), the open lines around it, those behind hidden.
- **A, B** (`1f0b1da`): the lines `std::vector<Magline>` for `Magline **`, the coordinates `std::vector<Vec3D>`;
  initNULL/clear gone, the copies, moves and destructor defaulted (the moves were copies); the text export and its
  header by streams (sprintf/strcat into a 100000-byte buffer before), byte-identical but for the time stamp; the
  converter on std::string, the file read once. **C** (`fd984f4`): a const operator(), const getters and exports,
  the locals' const (west, as the project writes it). **D** (`2393175`): PRINTERR for printf, named casts; the two
  FITS exports' 20 shared keys written once by writeImageKeys() (byte-identical but "pfss" -> "PFSS"); the parked
  comments - the DSINLAT key, the helioprojective axes, the expansion factor's debug bitmap - refactored and kept
  commented (the bitmap compiled uncommented first); drawEcliptic's declaration under GUI. **E** (`91fc602`,
  `8aa752f`): \file blocks, the class (lattice, coordinates, the binary layout, public data and its invariant,
  value type and threads), every member. **Strict warnings** (`6f7d330`) to 0: the In-suffixed parameters, the
  narrowing casts. **F** (`26b0354`): moves take the lines over; nothrow moves, copies, the virtual destructor and the
  const operator() asserted. **Remainder** (`7eb8f80`): RGBA82char for the signed shifts, the definitions' parameter
  names, the view's constants.

## API changes and the call sites updated

- `maglines` is `std::vector<Magline>`: DMagMapping::create3Dobject asks `isComputed()` for `maglines == NULL`.
- `createMappingHeader` returns a `std::string` (no caller outside); `exportASCII` takes its file name by const
  reference and its heights as `const hcFloat *` (pfssSolution's two calls compile unchanged).
- `convertMagMap2bmp(const std::string &)` (no caller). drawEcliptic declared under GUI.
- const: the getters, `diffFootpoints(const MagMapping &)`, `getOpenFlux`, the exports but exportBinary, `dump`,
  `createProjectedView`; a const `operator()` added; `checkExportedFile` static; [[nodiscard]] on the getters.
- `getExpansionFactorComment` defined (declared before, never defined); `createProjectedView` defined (its body was
  commented out), its file name by reference.
- The constructor's, init()'s and createAtHeight*'s parameters renamed with the In suffix.

## Behaviour changes (each one deliberate)

- **MM1-MM20**, as listed in BUGS.md.
- An init() of no pixels is not computed (it was, over `new Magline *[0]`).
- The expansion image's comment says "PFSS program" as the field images' do.

## Deliberately left, with reason

- **init() public** (the audit's S07): DMagMapping and the importers build the lattice through it; a constructor
  alone would not serve importBinary.
- **exportBinary mutable**: PFSSsolutionInfo::exportBinary is not const (its unit, done).
- **[[nodiscard]] on the exports**: pfssSolution ignores their results (its unit).
- **A lattice of one row** divides by numTheta - 1: which latitude it should have is a choice - BUGS.md, open,
  documented as "at least 2". **exportImageMagfield** refuses only when all three files exist - BUGS.md, open.
- **The 3 strict warnings in other headers**: instrument.h:739, drawImage's grey channel as unsigned char,
  instantiated by the projected view - the instrument unit's.
- **clang-tidy's 58**: 26 const-correctness are the 'mess' in PRINTERR's expansion; 25 magic numbers are colours,
  tolerances and the dump's widths; four [[nodiscard]] (above); `using namespace std` is the project's .cpp habit.

## Verification

- full build (`7eb8f80`): `make -j` clean; `tu.py check --werror` on magMapping.cpp 0 (3 in instrument.h);
  `genmakedeps.py --check` up to date.
- tests: `make check` 95/95 binaries, 1966 tests; tests/test_magMapping.cpp 40 (39 under the sanitizers: the
  threads' timing is skipped there).
- sanitizers: `make check-asan` 95 binaries, 1939 tests, clean.
- doxy_check 0 besides the Doxyfile's two config notices.
- the text and binary exports byte-identical to the code's before pass B (with heights, both coordinate kinds); the
  FITS and polarity images to before pass D but for "PFSS".
- scene 2's frame at 5 s byte-identical to level 11's reference; with the superconfig's solution (key I) to level
  13's; no hyperpac process left.
- `8aa752f` changed comments only, after the verification.

## Commits

`010b4e7` tests, `a5c011f` MM1, `c6f5481` MM2, `5c8bb35` MM5, `c107662` MM7, `a1ee99a` PS1's pin, `9c0a3db` MM6,
`4de2901` MM3/MM4, `9883c5a` MM8, `f92357e` the projected view, `5f2bece` tests for the parked functions,
`3884a07` MM9, `3ca84d2` MM10, `24580d2` MM11, `c5ab096` MM12, `c20a97a` MM13, `7450cc3` MM14, `c7b7ee2` MM15,
`7055a24` MM16, `1f0b1da` A/B, `fd984f4` C, `968139b` MM17, `88ff908` MM18, `2393175` D, `96fb073` MM19, `91fc602` E,
`0ecfe4e` MM20, `6f7d330` strict warnings, `26b0354` F, `7eb8f80` the tidy remainder, `8aa752f` docs.
