# Refactored: src/pfssSolution

## src/pfssSolution — before → after

| | before | after |
| --- | ---: | ---: |
| audit score | 79 | 61 |
| high / medium / low | 0 / 10 / 59 | 0 / 4 / 53 |
| public members documented | 35 / 48 | 43 / 43 |
| compiler warnings (target files) | 82 | 4 |
| compiler warnings (other headers) | 11 | 11 |
| clang-tidy diagnostics | 455 | 193 |
| doxygen warnings | 66 | 2 |
| tests referencing the unit | 2 | 3 |

before: 2026-10-05T00:17:49 @ 07e1891 (dirty tree: 17 files)
after: 2026-10-09T13:41:58 @ 1c7ab6c (dirty tree: 17 files)

### Audit findings by id

| id | before | after |
| --- | ---: | ---: |
| C01 | 1 | 1 |
| C02 | 1 | 1 |
| C03 | 1 | 0 |
| C05 | 1 | 1 |
| D01 | 2 | 0 |
| D04 | 1 | 0 |
| L01 | 1 | 1 |
| L04 | 1 | 1 |
| L05 | 16 | 18 |
| L06 | 4 | 0 |
| L09 | 3 | 3 |
| L10 | 25 | 25 |
| L11 | 5 | 5 |
| M02 | 1 | 1 |
| M04 | 1 | 0 |
| M05 | 1 | 0 |
| M07 | 1 | 0 |
| S01 | 2 | 0 |
| S07 | 1 | 0 |
| S09 | 1 | 1 |

### Compiler warnings in the target files: 23 fixed, 0 new, 2 unchanged

**fixed**
- `src/pfssSolution.cpp:76` conversion from ‘double’ to ‘float’ changes value from ‘1.0000000000000001e-1’ to ‘1.00000001e-1f’ [-Wfloat-conversion]
- `src/pfssSolution.cpp:83` use of old-style cast to ‘class SynopticInfo*’ [-Wold-style-cast]
- `src/pfssSolution.cpp:712` use of old-style cast to ‘using uint = unsigned int’ {aka ‘unsigned int’} [-Wold-style-cast]
- `src/pfssSolution.cpp:1148` conversion to ‘uint’ {aka ‘unsigned int’} from ‘int’ may change the sign of the result [-Wsign-conversion]
- `src/pfssSolution.cpp:265` unused parameter ‘optionalID’ [-Wunused-parameter]
- `src/pfssSolution.cpp:403` declaration of ‘solver’ shadows a member of ‘PFSSsolution’ [-Wshadow]
- `src/pfssSolution.cpp:485` conversion from ‘int128’ {aka ‘__int128’} to ‘uint’ {aka ‘unsigned int’} may change value [-Wconversion]
- `src/pfssSolution.cpp:505` C++20 says that these are ambiguous, even though the second is reversed: 
- `src/pfssSolution.cpp:1116` conversion to ‘int’ from ‘uint’ {aka ‘unsigned int’} may change the sign of the result [-Wsign-conversion]
- `src/pfssSolution.cpp:713` use of old-style cast to ‘int’ [-Wold-style-cast]
- `src/pfssSolution.cpp:1327` use of old-style cast to ‘class EllipticalGrid*’ [-Wold-style-cast]
- `src/pfssSolution.cpp:1142` conversion from ‘double’ to ‘int’ may change value [-Wfloat-conversion]
- `src/pfssSolution.cpp:1305` conversion from ‘double’ to ‘float’ may change value [-Wfloat-conversion]
- `src/pfssSolution.cpp:1174` conversion from ‘double’ to ‘float’ changes value from ‘-6.955e+8’ to ‘-6.95500032e+8f’ [-Wfloat-conversion]
- `src/pfssSolution.cpp:1174` conversion from ‘double’ to ‘float’ changes value from ‘6.955e+8’ to ‘6.95500032e+8f’ [-Wfloat-conversion]
- `src/pfssSolution.cpp:1397` use of old-style cast to ‘double’ [-Wold-style-cast]
- `src/pfssSolution.cpp:1397` useless cast to type ‘double’ [-Wuseless-cast]
- `src/pfssSolution.cpp:1155` unused parameter ‘imager’ [-Wunused-parameter]
- `src/pfssSolution.cpp:1156` unused parameter ‘date’ [-Wunused-parameter]
- `src/pfssSolution.cpp:1253` conversion from ‘double’ to ‘uint’ {aka ‘unsigned int’} may change value [-Wfloat-conversion]
- `src/pfssSolution.cpp:1396` declaration of ‘pos’ shadows a previous local [-Wshadow]
- `src/pfssSolution.cpp:1479` declaration of ‘info’ shadows a member of ‘PFSSsolution’ [-Wshadow]
- `src/pfssSolution.cpp:1280` unused parameter ‘photImg’ [-Wunused-parameter]

### clang-tidy by check

| check | before | after |
| --- | ---: | ---: |
| misc-const-correctness | 208 | 43 |
| cppcoreguidelines-avoid-magic-numbers | 86 | 47 |
| cert-err33-c | 34 | 26 |
| cppcoreguidelines-init-variables | 22 | 22 |
| cppcoreguidelines-owning-memory | 17 | 17 |
| cppcoreguidelines-narrowing-conversions | 22 | 0 |
| modernize-use-auto | 11 | 8 |
| readability-redundant-string-init | 6 | 6 |
| readability-simplify-boolean-expr | 5 | 5 |
| bugprone-implicit-widening-of-multiplication-result | 4 | 4 |
| bugprone-unchecked-string-to-number-conversion | 3 | 3 |
| readability-inconsistent-declaration-parameter-name | 4 | 1 |
| modernize-use-nullptr | 5 | 0 |
| bugprone-derived-method-shadowing-base-method | 4 | 1 |
| bugprone-random-generator-seed | 2 | 2 |
| misc-unused-parameters | 4 | 0 |
| cppcoreguidelines-pro-type-cstyle-cast | 3 | 0 |
| modernize-avoid-c-arrays | 2 | 1 |
| readability-convert-member-functions-to-static | 2 | 0 |
| modernize-loop-convert | 1 | 1 |
| cppcoreguidelines-special-member-functions | 1 | 1 |
| cppcoreguidelines-avoid-non-const-global-variables | 1 | 1 |
| google-build-using-namespace | 1 | 1 |
| cppcoreguidelines-pro-bounds-array-to-pointer-decay | 2 | 0 |
| readability-container-size-empty | 1 | 1 |
| clang-diagnostic-non-pod-varargs | 1 | 1 |
| cppcoreguidelines-pro-type-member-init | 1 | 0 |
| modernize-use-nodiscard | 0 | 1 |
| readability-make-member-function-const | 1 | 0 |
| modernize-use-equals-default | 1 | 0 |

### doxygen by category

| category | before | after |
| --- | ---: | ---: |
| config | 2 | 2 |
| incomplete | 38 | 0 |
| other | 3 | 0 |
| param-mismatch | 12 | 0 |
| undocumented | 11 | 0 |

## What changed, by pass

**PFSSsolution** (pfssSolution.h/.cpp) and 15 of its members in `pfssSolution_batches.cpp` (its own snapshot under
`units/src/pfssSolution_batches/`). Live in one place: key I in the interplanetary scene loads the superconfig's
solutions through `load()`. Everything that computes is parked: the batches, the parameter studies, the comparisons,
the footpoint analyses and the GUI images. pfssSolution.h 201 -> 480 lines (the docs), pfssSolution.cpp 1818 -> 1757,
pfssSolution_batches.cpp 796 -> 716.

- **Gate** (`9c7e584`'s plan): PS1-PS5 deferred, each written up on two pages with its fix - `mapping-time.pdf` (PS1),
  `stanford-message.pdf` (PS2, later PS11), `file-locations.pdf` (PS3), `studies-and-comparisons.pdf` (PS4 + PS5);
  PS6-PS8 recorded open; every parked part kept, the commented-out older versions too.
- **Tests** (`9c7e584`), 0 -> 14: a small solution by spherical harmonics from CR 2066's magnetogram in a temporary
  `dirData`, saved, its configuration's text pinned, the superconfig, loaded back to the bit; the GPU solution; the
  deferred findings pinned where a test can see them.
- **After the gate, asked:** **PS9** (`8a737fc`): load() parsed the configuration's whole path, so a folder like
  `run_12345_x` gave the rotation 2345 - it parses the file's name. **PS10** (`52a2b69`): computeKielSHC recorded no
  date and no computation time - it records both. **PS11** (`15ca3a9`, deferred into `stanford-message.pdf`): the
  Stanford and CSSS solutions are described with the ellipticity 0, which LaplaceSolver::init refuses - pinned.
- **A** (`66fe6f9`): the empty initNULL/clear/init out (DPFSSsolution has its own), the constructor and the virtual
  destructor defaulted; the copies stay deleted (LS1), no moves (a polymorphic base nothing moves); `method`, never
  read, starts METH_UNKNOWN. **B** (`26fd955`): the superconfig read into a std::string; insertFootpointData's entries
  by make_unique, released to the list that owns them; nullptr; the batches' sprintf'd names as strings. **C**
  (`ccd0f80`): the file-name getters, getMagneticMappingFilename, EUVanalysis and insertSolutionInSuperConfig const;
  isDirSet and insertFootpointData static; [[nodiscard]]; tidy's const locals. **D** (`779bd53`): PRINTERR/PRINTMSG
  for cerr and printf (45 banner lines gone); drawImageThesis' per-pixel debug print gone; named casts; the parked
  code marked "parked (kept at the gate)", its `//*` toggles plain comments; the deferred and open findings marked
  where they act; the TODOs resolved; boost/format, <regex> and <iomanip> out. **E** (`3252ac3`): the file, the class
  (its files and folders, ownership, the findings) and every member; the header's parameter names those of the
  definitions; the sources' doc blocks plain comments. **Strict warnings** (`623565f`) 64 + 11 -> 4. **F**
  (`81f8dea`): static_asserts, the getters on a const solution, a magnetogram remeshed and saved. The two locals pass
  C left (`1c7ab6c`, from the after-snapshot's tidy): createProjectedView's `eclipseFN` and the footpoint batch's end
  iterators, declared together, which tidy's fix does not split.
- **Tests' own fixes:** `f5ffbb1` - test_XuBorovskyCompare's fixture meant its solutions not to load, and they had not
  only through PS9's misreading of its folder name; since PS9 they loaded CR 2066 and reached XB6's abort. The
  fixture now points `dirData` at its own folder. `d6819da` - after PS10, the pinned configuration text's
  "comptime 0" failed for a solve of a second or more; it is compared with the solution's record.

## API changes and the call sites updated

- `initNULL`, `clear`, `init` removed - nothing outside the class called them (the whole build compiles).
- `isDirSet()` static and [[nodiscard]]; `insertFootpointData(const std::string &, const FootpointData &)` static, its
  record by const reference (FootpointData's `==` is a non-const member, and C++20 found the two non-const operands
  ambiguous). Their callers are in the class.
- `getFilenameConfig`, `getFilenameGrid`, `getFilenamePhotMagfield`, `getMagneticMappingFilename`, `EUVanalysis`,
  `insertSolutionInSuperConfig` const; the getters [[nodiscard]]. No call site changes.
- `batchMap`'s first parameter named `outDir`, `batchFootpointAnalysis`'s method `solutionMethod` (names only).
- `tests/test_XuBorovskyCompare.cpp`: the Analysis fixture's `dirData`.

## Behaviour changes (each one deliberate)

- **PS9, PS10**, as listed in BUGS.md, asked after the gate.
- **The batches' and studies' messages** go through PRINTMSG/PRINTERR, one line at each end instead of banners.
- **drawImageThesis** prints nothing per pixel.
- **The superconfig** reads a path of 1000 characters or more whole.

## Deliberately left, with reason

- **PS1-PS5, PS11**: deferred, the four PDFs; pinned where a test can see them, marked where they act. Their code is
  as it was - multiMapSolution's start and `new` heights, PS2's printf, the paths, the studies' calls, compareRdist's
  char buffer.
- **PS6, PS7, PS8**: open in BUGS.md, marked.
- **The global `dirData`** (main.cpp, filenames): a project-wide question (NOTES.md).
- **The 4 strict warnings:** PS2's format (deferred) and three -Wcomment for the `/*` inside the parked Imager block
  comments at the end of pfssSolution.cpp (kept at the gate). The same nesting is doxy_check's one warning with GUI
  predefined (`pfssSolution.cpp:1758`, from 1441, 1584, 1624).
- **The batches' 12 stale docs** in their own snapshot: doxygen run on the .cpp alone, without the header that
  declares the members (0 with the header).
- **Public data** (S09): DPFSSsolution, the field lines, the mappings and the EUV comparison read `solver`, `info` and
  `photBoundary`; written into the class doc.
- **The owning raw pointers left** (`new` heights, EUV data, rescaleAnalysis): PS1, PS6, PS8.
- **tidy's 43 const-correctness**: 42 are PRINTERR/PRINTMSG's own `mess` (hcTools' macro), one PS1's start.
- **tidy's 17 owning-memory and 26 cert-err33-c**: all in multiMapSolution (`:423`, `:456`, PS1), rescaleAnalysis
  (`:632-683`, PS8) and footpointAnalysis (`:778-951`, PS6 - its summary's fprintf unchecked).

## Verification

- full build (`1c7ab6c`): `make -j` clean; `tu.py check --werror` on pfssSolution.cpp 4 (above), pfssSolution_batches.cpp 0.
- tests: `make check` 84/84 binaries, 1777 tests; tests/test_pfssSolution.cpp 19 (17 under the sanitizers: the
  mapping skips for magline.cpp:148's downcast, the GPU solve as the device tests do); test_XuBorovskyCompare 39.
- sanitizers: `make check-asan` 84, 1749 tests, clean (on `1c7ab6c`, and on `15ca3a9` before it).
- doxy_check 1 on the pair and the batches with CUDA and GUI predefined (the nested comment above); `genmakedeps.py
  --check` up to date.
- scene 2's frame at 5 s byte-identical to level 11's reference.

## Commits

`9c7e584` tests, `8a737fc` PS9, `52a2b69` PS10, `66fe6f9` A, `26fd955` B, `ccd0f80` C, `779bd53` D, `3252ac3` E,
`623565f` strict warnings, `81f8dea` F, `f5ffbb1` the XuBorovskyCompare fixture, `d6819da` the comptime test,
`15ca3a9` PS11, `1c7ab6c` two locals const.
