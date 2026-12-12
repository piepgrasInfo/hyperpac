# Refactoring plan: src/filenames

Files: `src/filenames.h`, `src/filenames.cpp`. Classes: none.
Snapshot `before` taken 2026-10-03T12:25:57 @ 16d6451.

| | before |
| --- | ---: |
| audit score (high / medium / low) | 13 (1 / 2 / 4) |
| public members documented | 0 / 0 |
| compiler warnings in the target files | 8 |
| clang-tidy diagnostics | 94 |
| doxygen warnings | 2 |
| tests referencing the unit | none |

Call sites: 23 of the 40 functions are called, from pfssSolution, pfssSolution_batches, DPFSSsolution,
synPhotMagfield, XuBorovskyCompare, euv, main.cpp and others; 17 are not (below). The globals `dirData`,
`dirConfig` are main.cpp's (tests/support/globals.cpp for the tests).

## Findings that decide the plan

_The ids are FM1-FM3 (file names); the fix commits say FN1-FN3, which hcDFragmentND had used already._

- **FM1, a daily map's solution is read back as unknown** (`src/filenames.cpp:447-461`): the name carries the
  daily ID after the observatory ("MDIDAILY00012345", `:96-100`), and `getParamFromFN_pfssSolutionInfo` splits it
  with `"(.*)([0-9]*)"`, whose greedy first group takes the digits too: the origin is
  `getOriginIDfromString("MDIDAILY00012345")`, ORIGIN_UNKNOWN, the daily ID 0. Shown by
  `ADailyMapsNameIsReadBack`. pfssSolution reads solutions back by name (`pfssSolution.cpp:197`,
  `pfssSolution_batches.cpp:293`). Fix: the name's letters, then its digits.
- **FM2, a source surface at 10 solar radii or more ends the program** (`:19`, `:99-115`): the name writes
  `rss/r_sol` with two decimals, the pattern reads one digit before the point (`[0-9]{1}\.[0-9]{2}`); the name
  checks itself against the pattern and calls `exit(1)` when it does not match. CSSS models put the source
  surface that far out. The same holds for an ellipticity of 10 and an SHC order of 100 (`setw(2)` against
  `[0-9]{2}`), and for a mapping's height (`:21`, `:159-164`). Fix: the patterns take any number of digits
  before the point, and any order; every name written so far reads as before.
- **L13, `exit(1)`** (`:114`, `:163`): the self-check's. With FM2 fixed it fires only if the writer and the
  pattern drift apart - a programming error. For the gate: throw, or report and return "".
- **FM3, the directory joined by hand** (`:171`, `:304`, `:334`, `getFilename_crlist`): `dirData + "PFSS/..."`
  needs `dirData` to end in a slash, `dirData + "/PFSS/..."` doubles it ("../data//PFSS/superconfig.cfg"). With
  the default "../data/" only the double slash shows; a configuration file (`setConfig`, parked) giving the
  directory without one would put the mappings in "../dataPFSS/output". Fix: `std::filesystem::path`'s `/`; the
  names lose their doubled slashes.
- **For src/pfssSolution, not this unit:** five of its writers (`pfssSolution.cpp:457`, `:796-797`, `:1357`,
  `:1669`) put `dirData/CR/` in front of `getFilename_magMappingBin()`, which since `bad66fc` (2025, "loading a
  PFSS solution does work again") returns a full path, "../data/PFSS/output/CR/...". BUGS.md, for that unit.
- **Not called** - parked, for the gate: `setConfig` (main.cpp has no --config any more),
  `getFilename_AIA`, `getFilenameAnalysisSWspeed`, `getFilename_magMappingASCII`, `...FootImg`,
  `...ExpansionBitmap`, seven `isFileType_*` (all but the config's), `getHeader_main`. `renameFiles` is declared
  and was never defined (since the initial commit); `getHeader_expansionFactorImage` is a commented declaration.
- **`getFilename_AIA`** takes W195 and refuses W193, but AIA measures 193 A, not 195 (EIT measured 195);
  `getFilename_EUVdata`, which is used, names both. No AIA data here to tell which files existed: left, noted.
- **The rest:** the two analysis names are one function twice (`:228-300`); every call compiles its regex anew,
  the patterns are writable globals with external linkage; `cout`/`cerr` with `__FILE__` instead of PRINTERR;
  `string` by value; `strtol`/`strtof`; `<math.h>`; the version header's literal lines. No `\file`, 0 of 40
  documented; 8 `-Wconversion` (`strtol` into `uint`).
- **Audit:** T01 (tests), L13 (above), D04 (pass E).

## Decided at the gate (2026-10-03)

- **FM1, FM2, FM3 fixed**, each in its own commit with its test failing first.
- **The self-check throws** `std::logic_error` on a mismatch instead of `exit(1)`.
- **Nothing parked goes:** the 17 uncalled functions are kept and refactored; `renameFiles`' declaration and the
  commented `getHeader_expansionFactorImage` stay, documented for what they are.

## Plan

| # | Findings | Change | Behaviour | API / call sites | Pass |
| --- | --- | --- | --- | --- | --- |
| 1 | T01 | tests: every name, read back; the types; the observatories; EUV; the analyses; the configuration | — | — | tests |
| 2 | FM1 | the daily ID read back | **changed** | — | fix |
| 3 | FM2 | the patterns' digits | **changed**: no exit for rss >= 10 | — | fix |
| 4 | FM3 | paths joined by `std::filesystem::path` | **changed**: no doubled slash | — | fix |
| 5 | L13 | the self-check as decided | as decided | — | D |
| 6 | structure | one helper for the analyses; the patterns and regexes internal and compiled once | preserved | — | A/B |
| 7 | memory | `std::from_chars`/`stod` for `strtol`/`strtof`; `const std::string &` | preserved | callers unchanged | B |
| 8 | C | `[[nodiscard]]` | preserved | — | C |
| 9 | L | PRINTERR, `<cmath>`, the parked parts as decided | preserved | — | D |
| 10 | D04 | `\file`, every function | — | — | E |
| 11 | T | the contract | — | — | F |

## Deferred, with reason

- **pfssSolution's doubled directory:** its unit (BUGS.md).
- **`getFilename_AIA`'s wavelengths:** the data decide; noted in its doc.
- **The free functions stay global** (no namespace): 23 are called from a dozen files; a namespace is a
  project-wide decision, not this unit's.

## Risks

- `getFilename_pfssSolutionInfo` names every solution the program writes and reads: the characterization tests
  pin each name before the first edit.
