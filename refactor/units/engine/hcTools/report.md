# Refactored: engine/hcTools

## engine/hcTools — before → after

| | before | after |
| --- | ---: | ---: |
| audit score | 33 | 7 |
| high / medium / low | 0 / 9 / 15 | 0 / 1 / 5 |
| public members documented | 0 / 26 | 32 / 32 |
| compiler warnings (target files) | 42 | 9 |
| compiler warnings (other headers) | 17 | 17 |
| clang-tidy diagnostics | 186 | 51 |
| doxygen warnings | 27 | 2 |
| tests referencing the unit | 1 | 1 |

before: 2026-09-25T11:52:58 @ 54144ea · pre-refactor @54144ea
after: 2026-09-25T12:44:30 @ f0147de (dirty tree: 1 files) · after hcTools passes A-F

### Audit findings by id

| id | before | after |
| --- | ---: | ---: |
| C01 | 1 | 0 |
| C04 | 2 | 1 |
| C05 | 1 | 0 |
| D01 | 2 | 0 |
| D04 | 1 | 0 |
| L01 | 1 | 1 |
| L03 | 1 | 0 |
| L04 | 2 | 1 |
| L06 | 5 | 0 |
| L08 | 1 | 0 |
| L10 | 1 | 2 |
| M02 | 1 | 0 |
| M03 | 1 | 0 |
| M04 | 1 | 0 |
| M05 | 1 | 1 |
| M07 | 1 | 0 |
| M08 | 0 | 1 |
| S01 | 1 | 0 |
| S08 | 1 | 0 |

### Compiler warnings in the target files: 3 fixed, 0 new, 7 unchanged

**fixed**
- `engine/hcTools.h:50` declaration of ‘perc00’ shadows a member of ‘percentileDataStruct’ [-Wshadow]
- `engine/hcTools.cpp:288` conversion from ‘std::__cxx11::basic_string<char>::size_type’ {aka ‘long unsigned int’} to ‘uint’ {aka ‘unsigned int’} may change value [-Wconversion]
- `engine/hcTools.cpp:306` conversion from ‘uint’ {aka ‘unsigned int’} to ‘char’ may change value [-Wconversion]

### clang-tidy by check

| check | before | after |
| --- | ---: | ---: |
| cppcoreguidelines-avoid-magic-numbers | 79 | 34 |
| misc-const-correctness | 40 | 9 |
| cppcoreguidelines-prefer-member-initializer | 19 | 0 |
| cppcoreguidelines-pro-bounds-array-to-pointer-decay | 8 | 0 |
| cppcoreguidelines-owning-memory | 6 | 0 |
| cert-err33-c | 5 | 0 |
| cppcoreguidelines-macro-usage | 2 | 2 |
| cppcoreguidelines-narrowing-conversions | 3 | 1 |
| modernize-return-braced-init-list | 2 | 2 |
| modernize-avoid-c-arrays | 3 | 0 |
| modernize-use-nullptr | 2 | 0 |
| clang-analyzer-security.ArrayBound | 2 | 0 |
| misc-unused-parameters | 1 | 1 |
| modernize-use-using | 2 | 0 |
| readability-redundant-string-init | 2 | 0 |
| clang-analyzer-cplusplus.NewDeleteLeaks | 2 | 0 |
| google-build-using-namespace | 1 | 1 |
| readability-container-size-empty | 1 | 1 |
| modernize-deprecated-headers | 1 | 0 |
| readability-make-member-function-const | 1 | 0 |
| readability-simplify-boolean-expr | 1 | 0 |
| cppcoreguidelines-special-member-functions | 1 | 0 |
| cppcoreguidelines-init-variables | 1 | 0 |
| modernize-use-nodiscard | 1 | 0 |

### doxygen by category

| category | before | after |
| --- | ---: | ---: |
| config | 2 | 2 |
| undocumented | 25 | 0 |

## What changed, by pass

Six commits, one per pass.

| commit | what |
| --- | --- |
| `4f4885f` | **pass A** — percentiles stop being nineteen copy-pasted fields |
| `d25b89f` | **pass B** — the strParser heap overrun and leak; std::filesystem |
| `9bcbf59` | **pass C** — const-correctness |
| `317a0d2` | **pass D** — dead code out, and the headless build compiles again |
| `f9a9367` | **pass E** — documentation, and what the `\file` block costs |
| `f0147de` | **pass F** — the contract as compile-time assertions |

- **A structure** — `percentileDataStruct`'s nineteen named fields become one
  `std::array<hcFloat, 19>` behind a `constexpr levels` table and nineteen named accessors; the
  hand-written `operator=` goes to the compiler and `+=` / `/=` become loops. `fromSortedSamples()`
  takes over the nineteen assignments `hcImageFITS` used to spell out. The string constructor stops
  discarding `strtof`'s end pointer.
- **B memory** — `new char(numDiv)` is gone from both tokenisers, and with it the heap overrun and
  the per-call leak; `createDir`, `createFolderStructureTo`, `doesFileExist` and `directoryExists`
  become `std::filesystem` calls instead of `sprintf` and `strncat` into two 1000-byte buffers.
- **C const** — `[[nodiscard]]` on the fifteen pure functions, `const` on 33 locals, and the dead
  `num_eps` duplication removed.
- **D cleanup** — the headless build fixed, `sort`/`sort_bubble`/`sort_std` and the commented-out
  message functions deleted, `PRINTERR` to stderr, the d/h/m/s split written once, `typedef` to
  `using`.
- **E docs** — `\file` block, 32 of 32 members, units and frames on the physics, the
  `\todo` for the deferred split.
- **F tests** — twelve `static_assert`s and three tests for gaps.

### Three bugs fixed

| where | what | test |
| --- | --- | --- |
| `hcTools.cpp:246`, `:306` | `char *div = new char(numDiv);` allocates **one** char and the loop writes `numDiv` of them, never freeing. In the tokeniser twelve files parse their data with, called in loops. | `StrParserWithMultiCharacterDivider`, and `tests/sanitizer.supp` is now empty |
| `hcTools.cpp:8-13` | `using namespace std;` and the `hcConstants.h` include sat inside `#ifdef GUI` while `string`, `cout`, `cerr`, `PI` and `deg2rad` were used outside it: **the file could not compile without `-DGUI`**. Found while reading; not in the plan. | checked directly with `g++ -fsyntax-only` and no `-DGUI` |
| `hcTools.h:57-64` | the percentile constructor called `strtof` and threw the end pointer away, so a non-numeric field became 0 in silence | `PercentileStructMalformedFieldIsReported` |

## API changes and the call sites updated

| change | call sites | done |
| --- | --- | --- |
| percentile fields → named accessors | 17 reads across `engine/hcImageFITS.cpp`, `src/pfssSolution.cpp`, `src/instrument.h`, `src/footpointData.cpp`, the tests | `.perc50` → `.perc50()` |
| the nineteen assignments → `fromSortedSamples()` | `engine/hcImageFITS.cpp:504-522` | one line |
| `sort`, `sort_bubble`, `sort_std` deleted | 1 production (`hcImageFITS.cpp:502`) + 1 test | `std::sort`, `<algorithm>` added to both |
| `doesFileExist(const char*)` overload removed | 5 sites pass `.data()` or `.c_str()` | source-compatible through the implicit conversion |
| `createFolderStructureTo(const char*)` → `const std::string&` | 21 | source-compatible |
| `percentiles` typedef → alias, `uint` typedef → alias | 0 | — |

## Behaviour changes (each one deliberate)

- **`directoryExists` on a plain file returns false**, where it returned true. The old body was
  `exists()` with `// && isdirectory` written next to it.
- **`PRINTERR` writes to stderr.** It wrote to stdout, and the commented-out function it replaced
  carried "TODO should be cerr". Every error message in the project moves channel with it.
- **A malformed percentile field is reported.** The value is still 0 — the struct cannot refuse
  construction — but nothing is swallowed.
- **`createDir` reports the `error_code`** instead of a bare "cannot create directory".
- `computationTimeEstimate` goes through `PRINTMSG` rather than raw `cout`, so it now respects
  `VERBOSITY_LEVEL`.

## Deliberately left, with reason

| left | reason |
| --- | --- |
| the split by theme, and the solar physics move | Decided: later, as its own step. `hcTools` is a grab-bag — logging, strings, paths, colour, statistics and heliophysics — and splitting it moves the include lists of more than thirty files. Now that the unit has tests the split is a pure move. `\todo` in the header. |
| `<sstream>`, `<iomanip>`, `<filesystem>` in the header | The header no longer uses any of them, but **73 files** reach them through it. Pass 1 made every project header self-contained without making sources name the *standard* headers they use, so `hcTools.h` is load-bearing the way `hcTime.h` was for `<iostream>`. Its own project-wide step, recorded in `NOTES.md`; the reason sits next to the includes. |
| `[[nodiscard]]` on `createDir`, `createFolderStructureTo`, `checkFileEx` | 16 call sites ignore their results. Marking them would put warnings in files outside this unit, and that those sites swallow a failure is a finding of its own (`BUGS.md`). |
| `VERBOSITY_LEVEL` as a macro (`C04`, the one remaining medium) | It is a build-time switch the Makefile sets with `-DVERBOSITY_LEVEL=2`, and `PRINTMSG` compares against it in the preprocessor so the message costs nothing when it is off. A `constexpr` would not preserve that. Documented instead. |
| 19-parameter percentile constructor (`L10` ×2) | It is how a nineteen-column table row arrives. An options struct would move the problem, not solve it. |
| `splitSeconds()` untested directly | It is file-local in the source; exporting it purely for a test is the wrong trade. Its only callers are the three lines of `computationTimeEstimate`. |
| 34 `cppcoreguidelines-avoid-magic-numbers` | Mostly the colour bit masks (`0x00000100`, `0xFF000000`) and the differential rotation coefficients, which are clearer as literals in context than as named constants. |

## Verification

| check | result |
| --- | --- |
| `make clean && make -j16` | exit 0, **921 warnings, 0 errors, 98 s** — two fewer than the 923 baseline, from the deleted dead code (`build/2026-09-25T124438.log`) |
| `make check` | **26 hcTools tests, all passing**; 97 project-wide, 91 passing, the 6 skips all belonging to `hcSet` and `hcSortedList` |
| `make check SANITIZE=1` | the same, no sanitizer report, **and `tests/sanitizer.supp` is empty** — it existed only for the `strParser` leak |
| `tu.py check` on the pair | 42 → **9** strict warnings |
| `tu.py tidy` on the pair | 186 → **51** |
| `doxy_check.py` | 27 → **0** attributable to the pair |
| headless build | `g++ -fsyntax-only` without `-DGUI`: 0 errors, where the file previously did not compile at all |
| `genmakedeps.py --check` | clean |

Project audit score **5911 → 5884**; documented members 1599 → 1631.

## Next candidates

Two project-wide steps are now queued, both recorded in `NOTES.md`: the **standard-header include
pass** this unit ran into (73 files reach `<sstream>`/`<iomanip>`/`<filesystem>` through
`hcTools.h`), and the **`hcTools` split by theme** with the solar physics moving out of the engine.

Level01 continues with **`engine/hcSet`** and **`engine/hcSortedList`** — the same shape as each
other, five open bugs between them and six skipped tests waiting, which is every skip left in the
suite. Then `engine/negotiator` and `engine/hcTimetable`.
