# Refactored: src/filenames

## src/filenames — before → after

| | before | after |
| --- | ---: | ---: |
| audit score | 13 | 0 |
| high / medium / low | 1 / 2 / 4 | 0 / 0 / 0 |
| public members documented | 0 / 0 | 0 / 0 |
| compiler warnings (target files) | 8 | 0 |
| compiler warnings (other headers) | 0 | 0 |
| clang-tidy diagnostics | 94 | 25 |
| doxygen warnings | 2 | 2 |
| tests referencing the unit | 0 | 1 |

before: 2026-10-03T12:25:57 @ 16d6451
after: 2026-10-03T12:53:28 @ 4f6eabf (dirty tree: 7 files)

### Audit findings by id

| id | before | after |
| --- | ---: | ---: |
| D04 | 1 | 0 |
| L01 | 1 | 1 |
| L03 | 1 | 0 |
| L04 | 1 | 0 |
| L05 | 1 | 0 |
| L06 | 1 | 0 |
| L13 | 1 | 0 |
| T01 | 1 | 0 |

### Compiler warnings in the target files: 1 fixed, 0 new, 0 unchanged

**fixed**
- `src/filenames.cpp:494` conversion from ‘long int’ to ‘uint’ {aka ‘unsigned int’} may change value [-Wconversion]

### clang-tidy by check

| check | before | after |
| --- | ---: | ---: |
| misc-const-correctness | 30 | 9 |
| cppcoreguidelines-avoid-magic-numbers | 28 | 10 |
| readability-simplify-boolean-expr | 10 | 0 |
| cppcoreguidelines-avoid-non-const-global-variables | 4 | 2 |
| cppcoreguidelines-init-variables | 4 | 0 |
| modernize-raw-string-literal | 2 | 2 |
| readability-container-size-empty | 3 | 0 |
| readability-redundant-string-init | 3 | 0 |
| performance-unnecessary-value-param | 2 | 0 |
| bugprone-unused-local-non-trivial-variable | 2 | 0 |
| google-build-using-namespace | 1 | 1 |
| bugprone-throwing-static-initialization | 2 | 0 |
| cppcoreguidelines-pro-bounds-array-to-pointer-decay | 1 | 1 |
| readability-inconsistent-declaration-parameter-name | 1 | 0 |
| modernize-deprecated-headers | 1 | 0 |

### doxygen by category

| category | before | after |
| --- | ---: | ---: |
| config | 2 | 2 |

## What changed, by pass

**The PFSS project's file names**: 40 free functions that name a solution's files, its magnetic mappings, EUV
maps and analyses, read the names back, tell a file's type by its name, and read the configuration file.

- **Gate** (in `e9c8be0`'s plan): FM1, FM2, FM3 fixed; the self-check throws; nothing parked goes.
- **Tests** (`e9c8be0`), 0 -> 18: every name and its reading back, the file types, the observatories, EUV,
  the analyses, the configuration file - the doubled slashes pinned as they were.
- **FM1** (`2e9c5c3`): a daily map's solution read back - the greedy `"(.*)([0-9]*)"` took the daily ID's digits.
- **FM2** (`97d4575`): a source surface at 10 solar radii or more, an SHC order of 100, a mapping that high: the
  patterns read one digit, or two, where the names wrote more, and `exit(1)` followed.
- **FM3** (`f9d120d`): the directories joined by `std::filesystem::path` - no doubled slash, and a directory
  without a trailing one no longer puts the mappings into "../dataPFSS/output".
- **A** (`2bfb711`): the two analysis names one function; the eight file types one way; the patterns and
  helpers internal (anonymous namespace) instead of global names.
- **B** (`ae3e090`): `strtol`/`strtof` -> `std::from_chars`, in float where `strtof` read float; `smatch` on the
  string; `<cmath>`.
- **C** (`47bc7fc`): `[[nodiscard]]` where no caller drops the result; const references; the patterns
  `constexpr string_view`s; every regex compiled once (a file type's check compiled its regex per call).
- **D** (`1900a86`): the self-check throws `std::logic_error`; PRINTERR; commented code and a debug print gone;
  the patterns raw strings with their groups listed; EIT's rotations and the daily ID's limit named.
- **E** (`bcd94a5`): `\file` - how the names read - and all 40 functions; doxy_check 0.
- **F** (`e5c9afe`): every name reads back into its solution (a matrix of 126); no file is of another's type.
  26 tests.

## API changes and the call sites updated

- **By const reference:** `getFilenameAnalysisXB/SWspeed`'s directory, `getParamFromFN_pfssSolutionInfo`'s
  name. Callers unchanged.
- **`[[nodiscard]]`** on the names, the file types and the observatory; not on `getParamFromFN_*`, whose result
  four callers drop (magMapping.cpp:872, :1146, pfssSolution.cpp:197, pfssSolution_batches.cpp:293 - theirs).
- **No signature changed outside the unit.**

## Behaviour changes (each one deliberate)

- **FM1:** a daily map's solution reads back as its observatory and daily ID, not unknown and 0.
- **FM2:** names with a source surface or height of 10 solar radii or more, an ellipticity of 10 or more, an SHC
  order of 100 or more are made and read back; they ended the program.
- **FM3:** no doubled slash in "../data/PFSS/superconfig.cfg", "../config/crlist", the EUV analysis files, the
  analyses' and AIA's names; a directory without a trailing slash works.
- **The self-check throws** `std::logic_error` (an unknown model or method) instead of `exit(1)`.
- **The reports** go to stderr through PRINTERR and say what is wrong; the analysis's went to stdout.

## Deliberately left, with reason

- **pfssSolution's doubled directory:** five of its writers prefix `dirData/CR/` to `getFilename_magMappingBin()`,
  a full path since `bad66fc`. Its unit (BUGS.md).
- **EN4:** ORIGIN_OWN's name is written and not read back - deferred in src/enum; the round-trip test leaves it
  out and says so.
- **`getFilename_AIA`'s 195:** AIA measures 193; which the files were named by, the data would tell. Its doc says.
- **The parked functions,** kept as decided; `renameFiles` declared and never defined (a `\todo`), the planned
  expansion-factor header a comment.
- **clang-tidy, 25:** PRINTERR's `mess` (9, the project's macro); the regex groups' indices 5-8 and the two
  decimals' 100 (named at the pattern); `dirData`/`dirConfig`, main.cpp's globals; `using namespace std` in the
  source, the project's convention there; `__FILE__`'s decay in PRINTERR; two endings with an escaped dot.
- **The free functions stay global**: 23 are called from a dozen files.
- **`crInfoList`'s "not initialized" lines** in the tests: every PFSSsolutionInfo asks the unloaded rotation list
  for its dates - carRotInfo's, its unit.

## Verification

- full build: `make -j16`, 0 errors; the pair 0 warnings with the strict set (8 before); doxygen 0 but config.
- tests: test_filenames 26, plain and under ASan.
- `make check`: 70 of 70 binaries, 1453 tests; `make check-asan`: 70 of 70, 1443, no report - at `e5c9afe`;
  `4f6eabf` changed comments only (test_filenames 26 again).
- `tools/genmakedeps.py --check`: up to date.

## Commits

`e9c8be0` tests, `2e9c5c3` FM1, `97d4575` FM2, `f9d120d` FM3, `2bfb711` A, `ae3e090` B, `47bc7fc` C, `1900a86` D,
`bcd94a5` E, `e5c9afe` F, `4f6eabf` the ids in the tests' comments, and the record.
