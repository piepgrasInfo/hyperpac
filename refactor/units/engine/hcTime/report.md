# Refactored: engine/hcTime

## engine/hcTime — before → after

| | before | after |
| --- | ---: | ---: |
| audit score | 56 | 23 |
| high / medium / low | 1 / 9 / 33 | 1 / 0 / 18 |
| public members documented | 45 / 68 | 60 / 60 |
| compiler warnings (target files) | 110 | 24 |
| compiler warnings (other headers) | 34 | 34 |
| clang-tidy diagnostics | 383 | 136 |
| doxygen warnings | 69 | 2 |
| tests referencing the unit | 1 | 1 |

before: 2026-09-24T22:51:16 @ f5569fe (dirty tree: 2 files) · pre-refactor @f5569fe (corrected heuristics)
after: 2026-09-25T01:54:58 @ 6dd4469 (dirty tree: 1 files) · after hcTime passes A-F

### Audit findings by id

| id | before | after |
| --- | ---: | ---: |
| C01 | 1 | 0 |
| C02 | 1 | 0 |
| C05 | 1 | 1 |
| D01 | 2 | 0 |
| D04 | 1 | 0 |
| D05 | 1 | 0 |
| L01 | 5 | 5 |
| L03 | 1 | 0 |
| L04 | 1 | 1 |
| L05 | 3 | 1 |
| L06 | 4 | 1 |
| L07 | 6 | 2 |
| L08 | 1 | 0 |
| L10 | 8 | 8 |
| M05 | 1 | 1 |
| M07 | 1 | 1 |
| M09 | 1 | 1 |
| S01 | 1 | 0 |
| S02 | 2 | 0 |
| S03 | 1 | 0 |
| S04 | 1 | 0 |
| S07 | 1 | 0 |
| S08 | 1 | 0 |
| S09 | 1 | 1 |

### Compiler warnings in the target files: 15 fixed, 0 new, 11 unchanged

**fixed**
- `engine/hcTime.cpp:1091` conversion to ‘uint’ {aka ‘unsigned int’} from ‘int’ may change the sign of the result [-Wsign-conversion]
- `engine/hcTime.cpp:156` conversion to ‘int’ from ‘uint’ {aka ‘unsigned int’} may change the sign of the result [-Wsign-conversion]
- `engine/hcTime.cpp:1091` use of old-style cast to ‘int’ [-Wold-style-cast]
- `engine/hcTime.cpp:399` declaration of ‘calendarID’ shadows a member of ‘hcDate’ [-Wshadow]
- `engine/hcTime.cpp:499` declaration of ‘second’ shadows a member of ‘hcDate’ [-Wshadow]
- `engine/hcTime.cpp:498` declaration of ‘minute’ shadows a member of ‘hcDate’ [-Wshadow]
- `engine/hcTime.cpp:497` declaration of ‘hour’ shadows a member of ‘hcDate’ [-Wshadow]
- `engine/hcTime.cpp:495` declaration of ‘month’ shadows a member of ‘hcDate’ [-Wshadow]
- `engine/hcTime.cpp:494` declaration of ‘year’ shadows a member of ‘hcDate’ [-Wshadow]
- `engine/hcTime.cpp:337` declaration of ‘doy’ shadows a member of ‘hcDate’ [-Wshadow]
- `engine/hcTime.cpp:214` conversion from ‘double’ to ‘long int’ may change value [-Wfloat-conversion]
- `engine/hcTime.cpp:217` conversion from ‘double’ to ‘uint’ {aka ‘unsigned int’} may change value [-Wfloat-conversion]
- `engine/hcTime.cpp:355` declaration of ‘dom’ shadows a member of ‘hcDate’ [-Wshadow]
- `engine/hcTime.cpp:507` declaration of ‘absoluteTime’ shadows a member of ‘hcDate’ [-Wshadow]
- `engine/hcTime.cpp:537` use of old-style cast to ‘int128’ {aka ‘__int128’} [-Wold-style-cast]

### clang-tidy by check

| check | before | after |
| --- | ---: | ---: |
| cppcoreguidelines-avoid-magic-numbers | 198 | 86 |
| misc-const-correctness | 92 | 20 |
| cppcoreguidelines-narrowing-conversions | 20 | 8 |
| cppcoreguidelines-init-variables | 17 | 3 |
| modernize-use-nodiscard | 10 | 0 |
| readability-simplify-boolean-expr | 7 | 3 |
| google-build-using-namespace | 5 | 5 |
| bugprone-implicit-widening-of-multiplication-result | 4 | 4 |
| modernize-avoid-c-arrays | 4 | 3 |
| cppcoreguidelines-pro-type-member-init | 6 | 0 |
| modernize-use-using | 5 | 0 |
| performance-enum-size | 3 | 2 |
| readability-make-member-function-const | 3 | 0 |
| bugprone-integer-division | 2 | 1 |
| cppcoreguidelines-pro-bounds-array-to-pointer-decay | 1 | 1 |
| google-explicit-constructor | 2 | 0 |
| modernize-deprecated-headers | 2 | 0 |
| performance-unnecessary-value-param | 1 | 0 |
| cppcoreguidelines-special-member-functions | 1 | 0 |

### doxygen by category

| category | before | after |
| --- | ---: | ---: |
| config | 2 | 2 |
| incomplete | 39 | 0 |
| stale-doc | 4 | 0 |
| undocumented | 24 | 0 |

## What changed, by pass

Nine commits: three bug fixes that stand on their own, then the six passes.

| commit | what |
| --- | --- |
| `c99334a` | the leap-second table, frozen in 2012, completed to 2017 |
| `bbec772` | `getWeekDay()` was a day behind every morning |
| `506a8fe` | the Carrington round trip was one rotation early |
| `1c1525e` | **pass A** — hcDate becomes a value type |
| `4289b19` | **pass B** — types that do not lie, and two bugs behind them |
| `b59b728` | **pass C** — const-correctness, one error channel, Julian Date as a value |
| `003afc2` | **pass D** — dead code out, the duplicated loops written once |
| `0be63b5` | **pass E** — the header says what the class is |
| `6dd4469` | **pass F** — the contract as compile-time assertions |

- **A structure** — default member initializers replace the `initNULL()` ritual, so `hcDate()`
  is `= default` and yields J2000.0; the memberwise copy constructor and `operator=` are the
  compiler's again, which also restores the moves the user-declared copy had suppressed; the
  `double` and `std::string` constructors are `explicit`; five relational operators collapse to
  `==` and `<=>`; `computeInternalTT()` and `setFromInternalTT()` go private. New: `hcDate::now()`
  and `setSubSecond()`.
- **B memory / types** — `monthLength`'s out-of-bounds read fixed; 41 `-Wshadow` warnings gone
  because constructor and `set()` parameters no longer shadow the members they assign; old-style
  casts named; `exportBinary`/`importBinary` take `std::ostream&`/`std::istream&`, return
  `stream.good()`, and the 24-byte layout is pinned by three `static_assert`s and a fixed enum
  underlying type.
- **C const** — `const` and `[[nodiscard]]` across the query surface, `facSec` `constexpr`, 57
  locals `const`; nine `printf("ERROR! …")` and one `cerr` become `PRINTERR`; `set(year, doy, …)`
  returns `bool`; the leap-second validation moves into `validateLeapSecond()`; `getJulianDate`
  and `getModifiedJulianDate` return an `hcJulianDate` instead of writing through out-parameters.
- **D cleanup** — the `WIN` branch, `str()`, `computeDayAndMonthFromDOY`, three dead enums and
  `JD_of_J2000` deleted; `financeGetDayCountSince` moved to its only caller; the leap-second loop,
  written five times with a magic number, becomes three documented helpers; named constants;
  `floorDiv`; the Carrington fit written once; the unbounded fixed point capped.
- **E docs** — `\file` block, class block, 60 of 60 members, four doc bugs fixed.
- **F tests** — about twenty `static_assert`s for the contract, four runtime tests for what a
  compiler cannot check.

### Six bugs fixed, each with a test

| where | what | test |
| --- | --- | --- |
| `hcTime.cpp:19` | leap-second table ended 2012-07-01, so UTC↔TT was 1–2 s wrong after mid-2015 | `LeapSecondTableIsCompleteToTheLatestEntry` |
| `hcTime.cpp:945` | `getWeekDay()` floored a Julian Date that rolls over at noon, so every instant before 12:00 UTC named the previous weekday | `WeekDayCountsFromMonday` |
| `hcTime.cpp:731` vs `:1079` | encoder counted rotations from n−1, decoder from n: the round trip landed 27.26 d early | `CarringtonTimeRoundTrip` |
| `hcTime.cpp:93` | `monthLength` indexed its own 12-entry table with the caller's month | `MonthLengthRejectsAMonthThatDoesNotExist` |
| `hcTime.cpp:1022` | `getJDfromDate` held the year in a `uint`, so **every year before 1** wrapped and the Julian Date was nonsense | `JulianDateOfYearsBeforeTheCommonEra` |
| `hcTime.cpp:656` | `computeInternalTT` reset the object for a bad `second == 60` *after* `set()` had returned `true` | `SetRejectsASecondOfSixtyThatIsNotALeapSecond` |

`setFromTimeStamp` parsing six fields from `strtol`'s `long` into `uint` was fixed in the same
commit as the two type bugs. All six had been `GTEST_SKIP`ped against their finding; the suite has
no skipped test left.

## API changes and the call sites updated

| change | call sites | done |
| --- | --- | --- |
| `hcDate()` is J2000, not the current time | all 51 default constructions reviewed; 2 relied on the clock — `engine/hcTools.cpp:22` (every debug message's timestamp) and `src/magMapping.cpp:911` (the FITS "File generated" stamp) | both call `hcDate::now()` |
| copy constructor and `operator=` removed | 0 — the compiler's are identical | — |
| `explicit` on the `double` and `string` constructors | 0; every `hcDate x = y;` in the tree copies another hcDate | — |
| five relational operators → `==` and `<=>` | 0, source-compatible, and `!=` is now available where it was not | — |
| `computeInternalTT` / `setFromInternalTT` private | `engine/testEnv.cpp`, 53 live calls of each | 52 were `set(); computeInternalTT(); setFromInternalTT();` where `set()` already ends in `computeInternalTT()` — verified empirically that for all 52 dates the object is bit-identical with and without, and removed 104 lines; the 53rd wrote `millisec` directly and is now `setSubSecond(250, 0, 0)` |
| `set(year, doy, …)` `void` → `bool` | source-compatible | — |
| `exportBinary`/`importBinary` take `ostream&`/`istream&` | 6, all passing `ofstream`/`ifstream` | source-compatible |
| `getJulianDate`/`getModifiedJulianDate` return `hcJulianDate` | **12 live**, all in `engine/math/hcCoordTransform.cpp`; the 3 the plan also counted in `hcTrajectory.cpp` are inside a comment block | rewritten, removing 24 uninitialised locals |
| `financeGetDayCountSince` removed from `hcDate` | 1, `engine/testEnv.cpp` | moved there as a file-local function of two dates |
| parameters renamed (`year`→`yr`, `month`→`mon`, …) | 0 — they are parameter names | — |

## Behaviour changes (each one deliberate)

- **Leap seconds.** TT of any UTC date after mid-2015 moves by 1–2 s. `absoluteTime` values in
  binaries written before `c99334a` — carRotInfo, pfssSolutionInfo, instrument exports — carry the
  old conversion.
- **`hcDate()` is the epoch.** Three places take a default-constructed date as a *value* and now
  get J2000 rather than the current time: `src/carRotInfo.cpp:408` (the not-found return of
  `getStopDate`), `:84-85` (resetting a rotation's bounds), and the never-exercised default
  arguments at `src/XuBorovskyCompare.h:83,91,142,153`.
- **`getWeekDay()`** answers correctly before noon, where it used to name the previous day.
- **`getCarringtonTime()`** returns one rotation more than before — 360·n rather than 360·(n−1) —
  so that it agrees with `getCarringtonRotationNum()` and with its own inverse. No production
  caller; `src/XuBorovskyCompare.cpp:1766-1767` reaches Carrington dates through
  `getCarringtonRotStartDate`/`EndDate`, which never touch the encoder.
- **`monthLength(year, ≥12, …)`** returns 0 with an error instead of reading past its table.
- **`set()`** rejects a `second == 60` that is not a real leap second, and the day-of-year overload
  reports failure at all. The error path leaves J2000 rather than `absoluteTime = 0` next to
  `year = 0`, a combination no instant corresponds to.
- **`getDateFromCarringtonTime`** gives up after 100 iterations. Checked first that real and
  extreme inputs converge in a few steps, so this is a guard rather than a change.
- **`importBinary`** reports the stream's state instead of returning `true` unconditionally.
- **Dead public API removed**: `financeGetDayCountSince`, `str`, `computeDayAndMonthFromDOY`,
  `hcEpochIdentifier`, `hcEpoch`, `hcTimeStd`.

## Deliberately left, with reason

| left | reason |
| --- | --- |
| `using namespace std` in the header (`L01`, the one high finding) | 79 files use unqualified `std` names without a directive of their own and 15 headers carry one. This unit qualifies its own declarations; the removal is the project-wide commit scheduled next. Pass D hit the same wall: taking `<iostream>` out of the header breaks `engine/math/hcVec.h` and others, which reach `cerr` through it. |
| the pre-4800-BC calendar arithmetic | Of the five integer divisions in `setFromInternalTT`, three round towards minus infinity but **the two subtracted terms adjust in the opposite direction**, putting the reconstructed date two days off for `JD < -32044`. Verified numerically. Preserved exactly in `quotientAsWritten` with the discrepancy documented: correcting it is a behaviour change and belongs to its own item. `BUGS.md`. |
| `getJulianDate` vs `getJDfromTT` | One converts to UTC first, the other is TT-based; a caller mixing them is 64 s out. Which is right is a scientific decision. Documented as a `\warning` on three functions. |
| `[[nodiscard]]` on `set()` and `setFromTimeStamp()` | 12 production call sites ignore their result, so marking them would put warnings in four files outside this unit. Each site needs a decision about what to do on failure; listed in `BUGS.md`. |
| the public calendar fields | Privatising them behind getters is ≈180 lines across a dozen files. Deferred by decision; documented as unwritable, with a `\todo`. |
| 8 × `L10` (six or more parameters) | What taking a year, month, day, hour, minute and second costs. An options struct would read worse at the 60-odd call sites. |
| two `86400.0` literals | In divisions where `secondsPerDay` being an `int` — deliberately, so `hcTools`' integer division keeps truncating — would change the arithmetic. |
| `boost::format` / `posix_time` | Ten other files use `boost::format`; replacing it with `<format>`/`<chrono>` is a project decision. |
| 2 doxygen warnings | Artefacts of `doxy_check.py`'s own overrides (`GENERATE_HTML = NO`, `CLASS_DIAGRAMS = NO`), not defects of `documentation/Doxyfile`. |

## Verification

| check | result |
| --- | --- |
| `make clean && make -j16` | exit 0, **923 warnings, 0 errors, 88 s** — the same warning count as the pre-refactor baseline, across the 91 objects that include this header (`build/2026-09-25T015529.log`) |
| `make check` | 37 hcTime tests, **all passing, none skipped**; 91 tests project-wide, 85 passing, the 6 skips all belonging to hcSet/hcSortedList/hcTools |
| `make check SANITIZE=1` | the same, no sanitizer report |
| `tu.py check` on the pair | 110 → **24** strict warnings; `-Wshadow` and `-Wsign-conversion` at zero. Under the project's own `-Wall -Wextra -Wpedantic` this pair reported 0 before and after |
| `tu.py tidy` on the pair | 383 → **136**; of the 20 `misc-const-correctness` left, 19 are copies of `mess` from inside the `PRINTERR` macro (`engine/hcTools.h:30`), which belongs to the hcTools unit |
| `doxy_check.py` | 69 → **0** attributable to the pair |
| `genmakedeps.py --check` | clean |
| empirical check before deleting code | a generated program compared `hcDate` state with and without the 104 lines removed from `testEnv.cpp`, over all 52 dates that file uses: bit-identical |

Project audit score **6019 → 5986**; documented members 1584 → 1599.

## Next candidates

The project-wide **`using namespace std` sweep** is scheduled next by decision — 15 headers carry
the directive, 79 files depend on one, and it is this unit's only remaining high finding.

Then the rest of level01 in the handoff's order: `engine/hcTools` (M; carries the `strParser`
one-char allocation every file parser in the project runs through), `engine/hcSet` and
`engine/hcSortedList` (M each, the same shape, five open bugs between them),
`engine/negotiator` (M), `engine/hcTimetable` (XL, kept by decision).

`track.py rank` top of the project: `engine/hcItem` 233, `src/instrument` 232, `engine/hcMenu` 228,
`engine/hcTimetable` 175, `engine/hcDFragment3D` 169.
