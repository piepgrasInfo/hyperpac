# Refactoring plan: engine/hcTime

Files: `engine/hcTime.h`, `engine/hcTime.cpp`. Classes: hcDate.
Snapshot `before` taken 2026-09-24T17:32:28 @ 6c01918 (dirty tree: 6 files).

| | before |
| --- | ---: |
| audit score (high / medium / low) | 61 (2 / 9 / 33) |
| public members documented | 45 / 68 |
| compiler warnings in the target files | 110 |
| clang-tidy diagnostics | 383 (361 in the .cpp, 22 in the header) |
| doxygen warnings | 69 |
| tests referencing the unit | none |

Call sites (`usages.py`): hcDate is named in **57 files outside the unit** (60 files, 641 lines).
Hot members: `facSec` 19 files, `toString` 16, `toSpiceString` 10, `int128` 15, `getCarringtonRotationNum` 4;
public fields read outside: `year` 10 files, `month` 7, `hour`/`minute` 6, `dom`/`second` 5, `doy` 4, `absoluteTime` 4 (reads only),
`millisec/microsec/nanosec` 2, `calendarID`/`timeStandard`/`equTTtime`/`timeSinceJ2000` 1. Binary format readers: src/carRotInfo.cpp:116-126,
src/pfssSolutionInfo.cpp:170,193, src/instrument.cpp:161,169. `computeInternalTT` is called from engine/testEnv.cpp (14 lines).
Note: `usages.py` counts by member *name*, so `initNULL` (22), `dump` (26), `set` (5), `str` (18) are inflated by other classes' members.

## Findings that decide the plan

- [x] **S01 medium** `engine/hcTime.h:65,76` — confirmed: copy ctor (cpp:191-195) delegates to a hand-written memberwise `operator=` (cpp:253-278) that equals the generated one; no resource owned, moves suppressed. Delete both.
- [x] **S02 medium** `engine/hcTime.h:70` — confirmed: `hcDate d = 2010;` compiles (int→double, then the converting ctor, cpp:211-223). `explicit`.
- [x] **S02 medium** `engine/hcTime.h:72` — confirmed: `hcDate(string)` by value, implicit (cpp:225-229). `explicit`, `const std::string&`.
- [x] **S07 medium** `engine/hcTime.h:74` — partially: `initNULL()` (cpp:231-251) is the error-reset in `set()`/`computeInternalTT` (cpp:343,350,360,383,391,404,411,433,440,447,664) and the "null" state is inconsistent (absoluteTime=0 is J2000 but year=0, cpp:236,240). No external caller found. Default member initializers + private reset.
- [x] **C01 medium** `engine/hcTime.h:125,149,152,175,179` — confirmed for getCarringtonRotStartDate/EndDate (cpp:592-600) and exportBinary (cpp:970-976, needs `const char*` casts); financeGetDayCountSince is dead (below); `str` is declared but never defined — dismissed, delete the declaration.
- [x] **D01 medium** `engine/hcTime.h:28` — confirmed, no class block.
- [x] **D01 medium** `engine/hcTime.h:66` — confirmed, doxygen.txt lists 24 undocumented members.
- [x] **L01 high** `engine/hcTime.h:7` — confirmed, but load-bearing: 79 files use std names unqualified without their own directive and 15 headers carry one. Qualify hcTime.h's own names now; the removal is a project-wide commit (deferred, question 4).
- [x] **D04 medium** `engine/hcTime.h:1` — confirmed: 9 free functions (h:26,185-201) without a `\file` block.
- [x] **M05 medium** `engine/hcTime.cpp:115` — partially: cpp:115,141 `(int)retval` sign games, cpp:537 `(int128)(frac*86400*facSec)`, cpp:734,1089,1091 `(int)`, cpp:1102,1107 `(double)0.01` is pointless. Named casts, and fix the types behind them (B7).
- [x] **T01 high** `engine/hcTime.h:1` — confirmed: `tests/` is empty; Makefile:371 `test:` builds only `tests/test_hcMatrix.cpp` (absent); engine/testEnv.cpp:380-574 is an ad-hoc harness.

Found while reading (heuristics missed):

- **B1 stale leap-second table** (S10 / magic numbers) `engine/hcTime.cpp:19-23`: 25 entries, last = 2012-07-01 (394372867 = 4564.5 d·86400 + 67). 2015-07-01 (488980868) and 2017-01-01 (536500869) are missing, so UTC↔TT is off by 1 s after 2015-07-01 and 2 s after 2017-01-01 for `setFromSystemTime`, `toSpiceString`, `setFromUnix` and the Carrington longitude of every current date.
- **B2 default ctor reads the system clock** (S07, hidden environment state) `engine/hcTime.cpp:185-189` → `setFromSystemTime` (cpp:457-464): 60 default constructions found, most of them struct members that never wanted the clock (src/carRotInfo.h:15-16, src/flares.h:20-22, engine/hcStarSystem.h:28); a few mean "now" (engine/hcTools.cpp:22,361, engine/hcItem.cpp, engine/hcCraftingRecipe.cpp, engine/drawfunc.cpp:98). Non-deterministic, expensive (boost clock + full conversion per object), untestable.
- **B3 out-of-bounds read** (M06 / UB) `engine/hcTime.cpp:93-100`: public static `monthLength` indexes `monthLength[numMonth]` without checking `numMonth <= 11` (`set()` checks first at cpp:437, the static API does not).
- **B4 duplicated code** (L09, magic numbers): leap-second loop 5× with `816000000` (cpp:519-526, 646-653, 887-895, 909-918, 920-935); floor-division idiom 5× (cpp:774-797); Carrington longitude computed twice (cpp:714-723 vs 738-746); DOY→month/day loop twice (cpp:107-157); constant epoch `hcDate ep(1995,…)` rebuilt per call (cpp:717,740,1082).
- **B5 dead code** (L05): `computeDayAndMonthFromDOY` h:158 (body commented out cpp:159-183); `str(char*)` h:179 (no definition); `financeGetDayCountSince` h:125/cpp:557-590 (0 callers, prints to cout on every call cpp:569,588); `enum hcEpochIdentifier`, `hcEpoch`, `hcTimeStd` h:21-24 (0 users); `JD_of_J2000` cpp:18 unused (cpp:1035 uses the literal); WIN branch h:9-14 (`WIN` defined nowhere in the Makefile).
- **B6 inconsistent error path** (L04): `set(doy)` returns void, `set(month)` bool (h:105,109); `computeInternalTT` nulls the object on `second==60` (cpp:656-666) *after* `set()` returned true (cpp:452-454); errors go through printf (cpp:342), PRINTERR (cpp:403), cout (cpp:569) and cerr (cpp:1058).
- **B7 wrong types / shadowing** (M05, C02): `uint year` in setFromTimeStamp (cpp:480,494) and `uint y = … year` in getJDfromDate (cpp:1065) wrap negative years; 41 `-Wshadow` from parameters named like members (cpp:197-220,337,398,480-485), 26 conversion warnings (warnings.txt); `convert2(hcTimeStandard std)` names a parameter `std` (h:163, cpp:858).
- **B8 unbounded iteration** `engine/hcTime.cpp:1089-1095`: `while((int)(dist/facSec) != 0)` has no iteration cap; `long double → int128` implicit at cpp:1092.
- **B9 binary format** (M09) `engine/hcTime.cpp:970-991`: 16+4+4 bytes native-endian, enums written with `sizeof(int)` (underlying type not fixed), stream state never checked, always `return true`. Any `enum class` change (L07) must keep `: int`.
- **B10** `static const int128 facSec` in-class (h:31) has no out-of-class definition; ODR-use would not link. `static constexpr` (C04).
- **B11 includes**: header includes `<iostream>` (h:4) for nothing it uses and gets `ofstream`/`ifstream` (h:175,177) only via `<iosfwd>` transitively; cpp uses setw/setfill/stringstream (cpp:995-1024) via hcTools.h:8-9; `<stdio.h>`,`<math.h>` (cpp:5-6, L03).
- **Doc bugs**: h:120 says `setFromUnix` takes seconds, cpp:462 passes ns; h:138 and h:141 share one brief with "TODO ???"; h:147 `brief` lacks the backslash (D05); cpp:1029-1041 "WARNING: JD from TT not UT" belongs in a `\warning`.

## What a portfolio reviewer would notice first

- `using namespace std;` and a global `typedef unsigned int uint;` in a header included by ~90 objects (h:7,15).
- 15 public fields, three of them redundant encodings of one instant (h:48-50), all writable — and a default constructor that silently asks the OS what time it is (cpp:185-189).
- A hand-written copy constructor and `operator=` that do exactly what the compiler would, plus the `initNULL()` ritual (cpp:191-278).
- `printf("ERROR! …")` next to PRINTERR, cout and cerr; a German 30/360 interest-day-count method in an astrophysics time class that prints "compute distance beteen" on every call (cpp:548-590).
- A leap-second table frozen in 2012 (cpp:19-23) and a `TODO THIS BREAKS THE ENTIRE TIME MODULE` in the header (h:10).
- 110 compiler warnings in 1300 lines: shadowed members, narrowing, old-style casts.

## Plan

| # | Findings | Change | Behaviour | API / call sites | Pass |
| --- | --- | --- | --- | --- | --- |
| 1 | T01 | characterization tests `tests/test_hcTime.cpp` (gtest, installed; no framework in the project yet — this sets the convention), registered in the Makefile `test:` target next to test_hcMatrix, run with `-fsanitize=address,undefined` | — | — | tests |
| 2 | S07, S08, B2 | default member initializers (`int128 absoluteTime = 0;` …); `initNULL()` → private `reset()` = `*this = hcDate{}`; `hcDate()` = J2000 epoch (fields consistent with absoluteTime 0: 2000-01-01T12:00:00 TT); new `static hcDate now()`; the "now" sites switch to it | **changed** (default ctor) | ≈5 files (hcTools.cpp, hcItem.cpp, hcCraftingRecipe.cpp, drawfunc.cpp, + grep of all 60 default constructions) | A |
| 3 | S01, S04 | delete copy ctor and `operator=` (h:65,76); `static_assert(std::is_trivially_copyable_v<hcDate>)` in tests | preserved | 0 | A |
| 4 | S02, C02 | `explicit hcDate(double,…)`, `explicit hcDate(const std::string&)` | preserved (implicit conversions become compile errors; none found by grep) | 0 expected | A |
| 5 | S03 | five comparison operators (h:84-96) → `operator==` + `operator<=>` on `absoluteTime`, `noexcept` | preserved | 0 | A |
| 6 | B5, L05, L06 | delete: `computeDayAndMonthFromDOY`, `str`, `financeGetDayCountSince`, `hcEpochIdentifier`/`hcEpoch`/`hcTimeStd`, WIN branch, `JD_of_J2000`, commented blocks (cpp:159-183, 674, 956-957, 1044-1045); `TODO ???` briefs rewritten | preserved (0 callers each) | 0 | D |
| 7a | S09 | private: `equTTtime`, `timeSinceJ2000`, `computeInternalTT`, `setFromInternalTT`; `convert2` stays public, parameter `std` → `target`; `computeDOMfromDOY`/`computeMonthFromDOY` merged into one private static helper | preserved | engine/testEnv.cpp (14 lines) | A |
| 7b | S09 | calendar fields `year…nanosec`, `calendarID`, `timeStandard`, `absoluteTime` private with `[[nodiscard]] const` getters | preserved | ≈12 files, ≈180 lines (counts above) — only with the user's yes (Q3) | A |
| 8 | B4, magic numbers | one private static `leapSecondsBefore(int128 tt)` replaces the five loops; `constexpr std::array` for the table; named constants (`nsPerSec`, `secPerDay`, `jdJ2000 = 2451545`, `carringtonEpochLonDeg = 349.03`, `carringtonPeriodDays = 27.2753`, `carringtonEpochRotNum = 1891`); one `floorDiv` helper; one private `carringtonLongitudeRaw()` for cpp:714-746; epoch `hcDate ep(1995,…)` as function-local `static const` | preserved | 0 | D |
| 9 | B1 | append 488980868 (2015-07-01) and 536500869 (2017-01-01) to the table | **changed** | 0 | own commit, after Q1 |
| 10 | B3 | `numMonth > 11` → PRINTERR + return 0, like the calendar branch (cpp:103-104) | **changed** for invalid input only | 0 | B |
| 11 | M05, B7 | `static_cast`, `long` years in setFromTimeStamp/getJDfromDate, initializer lists / renamed parameters (`yr`, `mon`, `dayOfMonth`) — clears 41 `-Wshadow` and the 26 conversion warnings | preserved | 0 | B/C |
| 12 | C01, C03, C04, C05 | `const` on getCarringtonRotStartDate/EndDate, exportBinary; `static constexpr int128 facSec`; `[[nodiscard]]` on getters, predicates, `set`, `setFromTimeStamp`, `exportBinary`, `importBinary`; `misc-const-correctness` sweep for the 92 locals | preserved | 0 | C |
| 13 | B6, L04 | `set(doy)` returns bool; the `second==60` validation moves from `computeInternalTT` into `set()` so a bad leap second makes `set()` return false; all errors via PRINTERR (hcTools.h:28) | **changed**: void→bool (source compatible), error channel | 0 | C |
| 14 | M09, B9, L07 | `exportBinary(std::ostream&) const` / `importBinary(std::istream&)` (ofstream is-a ostream: 3 readers unchanged), return `stream.good()`; `static_assert(sizeof(int128)==16)`; `enum hcTimeStandard : int`, `enum hcCalendarIdentifier : int`; layout documented (16 B TT ns, 4 B standard, 4 B calendar, native endianness) | preserved (byte layout identical); return value now honest | 0 | B |
| 15 | L08, L03, B11 | `typedef` → `using`; `<cstdio>`, `<cmath>`, `<iomanip>`, `<sstream>`, `<array>`, `<iosfwd>` where used; header qualifies `std::string` | preserved | 0 | D |
| 16 | B8 | iteration cap (100) with PRINTERR in `getDateFromCarringtonTime`; explicit `static_cast<int128>` at cpp:1092 | preserved except where it looped forever | 0 | D |
| 17 | C02 | `getJulianDate`/`getModifiedJulianDate` out-params → `struct hcJulianDate { long day; long double frac; }` return (0 external callers) | preserved | 0 | C |
| 18 | D01, D04, D05, doc bugs | `\file` block; class block (model: instant as TT ns since J2000 + a display standard; invariants; trivially copyable; no shared state); every member against the new shape; `\warning` for the UT/TT JD caveat; `setFromUnix` unit fixed | — | — | E |
| 19 | F | second round: trivially-copyable and `!is_convertible<double,hcDate>` asserts, `<=>` consistency, `hcDate{} == J2000`, `now() > hcDate{}`, binary round trip through `std::stringstream` | — | — | F |

## Test strategy

- **Pure statics, analytic**: `isLeapYear` (1900 no / 2000 yes / 2100 no Gregorian; 1900 yes Julian), `monthLength` (Feb 2000 = 29, Feb 1900 = 28, month 12 → 0 after item 10, OOB read under ASan before it), DOY helpers (doy 59 of 2000 → Feb 29; doy 365 of 2001 → error).
- **Julian Day**: `getJDfromDate(2000,0,0,12,0,0)` = 2451545.0; `getTTfromJD`/`getJDfromTT` round trip; `getWeekDay()` of 2000-01-01 = 5 (Saturday, 0 = Monday, cpp:937-951); MJD = JD − 2400000.5.
- **Calendar ↔ TT round trips**: grid of every month boundary 1970–2030, leap days, 23:59:59, in TT, TAI and UTC; `toString`/`toSpiceString` formats; `setFromTimeStamp` accepts both patterns (cpp:468-469) and returns false on garbage.
- **Leap seconds (fixture = the in-source table, cross-checked against IERS Bulletin C)**: 2005-12-31T23:59:60 UTC valid, +1 s to 2006-01-01T00:00:00; the same instant in TT rejected; `numLSsinceBeginning` of 2000-01-01 = 22; TT−UTC at 2000-01-01T12:00 UTC = 64.184 s exactly in `absoluteTime`; a 2020 date pins TT−UTC = 69.184 s after item 9 (67.184 s before) — the test documents the decision either way.
- **Unix**: `setFromUnix(0)` → 1970-01-01T00:00:00 UTC; `getUnixTime` round trip; `setFromSystemTime` smoke test only (year ≥ 2026, string round trip).
- **Carrington**: `getDateFromCarringtonTime(getCarringtonTime())` within 1 s; rotation start dates against the project's own table (`crInfoList` in src/carRotInfo) with a tolerance of hours; the iteration cap (item 16) tested with an out-of-range input.
- **Binary**: round trip through `std::stringstream` once item 14 widens the parameter (until then a file in the scratch dir); a hand-written 24-byte blob pins the layout.
- **Operators**: `+=`, `-=`, `-`, `+`, all comparisons, `<=>` vs `==` consistency; copy/assign/move pins after item 3.
- **Cannot be tested**: the WIN branch (deleted); the exact "now"; UT1-vs-TT accuracy of the JD (scientific caveat, documented). No SPICE kernels needed — `toSpiceString` is string formatting only; no external date files.

## Behaviour changes proposed

- Default constructor yields the J2000 epoch, `hcDate::now()` reads the clock (item 2, Q2).
- Leap-second table completed with 2015-07-01 and 2017-01-01 (item 9, Q1): TT of post-2015 dates shifts by 1–2 s.
- `set(doy)` returns bool; an invalid `second == 60` makes `set()` return false instead of true with a nulled object (item 13).
- `monthLength(year, ≥12, …)` returns 0 with an error instead of reading past the array (item 10).
- `getDateFromCarringtonTime` gives up after 100 iterations (item 16).
- Dead public API removed (item 6): `financeGetDayCountSince`, `str`, `computeDayAndMonthFromDOY`, `hcEpoch`/`hcTimeStd`/`hcEpochIdentifier`.

## Deferred, with reason

- **L01** removal of `using namespace std` from hcTime.h and of `<iostream>` from the header: 79 files rely on a header-provided directive; fixing them is a project-wide commit, not this unit's.
- **L07** `enum class` for `hcTimeStandard`/`hcCalendarIdentifier`: `HC_TT`/`HC_UTC`/`HC_GREGORIAN` are passed unqualified at every `hcDate` constructor call across the project; fixed underlying type now (item 14), scoping later with a count.
- **7b** private calendar fields: ≈12 files; done only on request.
- UT1 vs TT in the Julian Day (cpp:1029-1041): a scientific decision (introduce an `equUTCtime`?), documented as `\warning`.
- Replacing boost `format`/`posix_time` by `<format>`/`<chrono>`: 10 other files use `boost::format`; a project decision.
- A strong duration type instead of `int128` nanoseconds: 15 files; the unit is documented instead.
- `hcDate(double year)` fractional-year rounding via `trunc` (cpp:214-217): needs a spec before a fix.

## Questions for the user

1. Leap seconds: add 2015-07-01 and 2017-01-01 (recommended)? TT values of post-2015 dates change by 1–2 s; binaries carrying `absoluteTime` (carRotInfo, pfssSolutionInfo, instrument exports) were written with the old conversion.
2. Default constructor: J2000 epoch + `hcDate::now()`, or keep "now" semantics? (60 default constructions, most of them struct members.)
3. Make the calendar fields private with getters now (≈12 files), or later?
4. Schedule the project-wide `using namespace std` removal (79 files) as its own commit right after this unit?
5. May the WIN `__int64` branch (h:9-14) go? `WIN` is defined nowhere in the build.
6. Is engine/testEnv.cpp (14 calls to `computeInternalTT`) still needed, or may the new gtest file replace those checks?

## Risks

- Binary compatibility: enum size 4 and `int128` size 16 must stay; pinned by `static_assert` and the blob test (item 14).
- `explicit` on the double ctor may reveal `hcDate d = someDouble;` sites the grep did not see → compile errors fixed at the site.
- Default-ctor change: any `hcDate x;` that meant "now" silently becomes J2000 — mitigated by reviewing all 60 default constructions and by `hcDate{} == J2000` in the tests.
- Making sync functions private breaks engine/testEnv.cpp (1 file) — adapted in the same commit.
- Every header edit recompiles ~90 objects (hcTools.h:4 includes hcTime.h); keep header commits few.
- `usages.py` counts are by name; `initNULL`/`dump`/`set` numbers overstate this class's blast radius — verified by compiling, not by the counts.

## Size estimate

**L.** The pair itself is M (1300 lines, no ownership, one value type), but it is an L1 header with 57 dependent files, three behaviour changes that need decisions, and an optional privatisation touching ≈12 files.
Other level01 units touched: engine/hcTools (hcTools.h:4 includes hcTime.h — recompiles, no edit; PRINTERR reused), engine/hcConstants (PI, no edit); call-site edits in engine/testEnv.cpp, engine/hcTools.cpp, engine/hcItem.cpp, engine/hcCraftingRecipe.cpp, engine/drawfunc.cpp; src/carRotInfo, src/flares, src/XuBorovskyCompare only if 7b is approved.

---

## Decisions taken — execution session, 2026-09-24

Re-baselined at `f5569fe` with the corrected audit heuristics: score **56** (1 high /
9 medium / 33 low), 45/68 documented, **110** compiler warnings in the target files,
**383** clang-tidy diagnostics, **69** doxygen warnings (39 incomplete, 24 undocumented,
4 stale-doc, 2 checker artefacts). Plan item 1 is already done: `tests/test_hcTime.cpp`
exists with 28 tests, 24 passing and 4 `GTEST_SKIP`ped against the bugs below, green
plain and under ASan/UBSan.

Project-wide, already settled: no namespaces · one commit per pass · commits on `master`.

### Answers

1. **Leap seconds — add both** (item 9), as its own commit. 2015-07-01 (`488980868`) and
   2017-01-01 (`536500869`). TT of post-2015 dates shifts 1–2 s; flips
   `hcDate.LeapSecondTableEndsIn2012` green.
2. **Default constructor — J2000 epoch, plus `static hcDate now()`** (item 2). All 51
   default constructions are reviewed; the sites that meant "now" call `now()`.
3. **`getWeekDay()` — fix** (new item 20). `hcTime.cpp:945` returns `jd % 7` on a Julian
   Date that carries .5 until noon, so every instant before 12:00 UTC reports the previous
   weekday. Use the civil day number `floor(jd + frac + 0.5)`. **No production caller** —
   `grep` finds only `hcTime.h:169` and the tests. Flips
   `hcDate.WeekDayCountsFromMonday` green and retires the characterization test that
   pinned the wrong answer.
4. **Carrington round trip — fix the encoder** (new item 21). `getCarringtonTime()`
   (`hcTime.cpp:731`) returns `360*((int)n-1) + (360-longitude)` while
   `getDateFromCarringtonTime()` (`:1079`) decodes `floor(crTime/360)` as n. The encoder
   changes to `360*n + (360-longitude)`, consistent with `getCarringtonRotationNum()`,
   which the decoder is already written for. **No production caller.** Flips
   `hcDate.CarringtonTimeRoundTrip` green.
5. **Item 7b (private calendar fields) — deferred**, not done in this unit. ≈12 files and
   ≈180 lines; separable from the class's own shape, and it would put a dozen unrelated
   files in this commit. Its own commit once hcTime is settled.
6. **WIN branch — deleted and replaced by `static_assert(sizeof(int128) == 16)`**
   (item 6, extended). A platform without `__int128` now fails loudly at compile time
   instead of silently narrowing to 64 bits, which is what the `TODO THIS BREAKS THE
   ENTIRE TIME MODULE` comment was warning about.
7. **`engine/testEnv.cpp` — adapted** (item 7a). `computeInternalTT` and
   `setFromInternalTT` go private; the 14 call sites are rewritten against the public API
   in the same commit. Retiring testEnv's date checks in favour of the gtest suite is a
   separate question, not this unit's.
8. **`using namespace std` — qualified here, removed project-wide next.** This unit writes
   `std::` on its own declarations, but `hcTime.h:7` stays until the dedicated commit.
   **That sweep is scheduled as the next task after this unit** — all 15 headers that
   carry a directive, and the 79 files that depend on one. The L01 high finding therefore
   survives this unit by design; see `NOTES.md`.

### Pass assignment (one commit each)

| pass | items |
| --- | --- |
| A — structure | 2 (default ctor + `now()`), 3 (drop copy ctor / `operator=`), 4 (`explicit`), 5 (`==` and `<=>`), 7a (privatise sync methods, adapt testEnv) |
| B — memory / types | 10 (`monthLength` range check), 11 (named casts, `long` years, renamed parameters — clears 41 `-Wshadow` and 26 conversion warnings), 14 (stream-based binary I/O, fixed enum underlying type) |
| C — const | 12 (`const`, `static constexpr facSec`, `[[nodiscard]]`, `misc-const-correctness`), 13 (`set(doy)` → bool, one error channel), 17 (`hcJulianDate` return instead of out-params) |
| D — cleanup | 6 (dead code, WIN branch → `static_assert`), 8 (one `leapSecondsBefore`, `constexpr std::array` table, named constants, one `floorDiv`), 15 (`using`, correct includes), 16 (iteration cap) |
| E — docs | 18 (`\file`, class block, all 68 members, the UT/TT `\warning`, `setFromUnix` unit) |
| F — tests | 19 (contract asserts, binary round trip) |
| own commits | 9 (leap seconds), 20 (`getWeekDay`), 21 (Carrington encoder) — one behaviour change each |
