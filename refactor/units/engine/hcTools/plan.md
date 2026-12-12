# Refactoring plan: engine/hcTools

Files: `engine/hcTools.h`, `engine/hcTools.cpp` (690 lines together). Classes: `percentileDataStruct`.
Snapshot `before` taken 2026-09-24 @ 6c01918.

| | before |
| --- | ---: |
| audit score (high / medium / low) | 38 (1 / 9 / 15) |
| public members documented | 0 / 26 (the free functions have briefs; the struct has none) |
| compiler warnings in the target files | 42 (`-Wshadow` ×19 — the percentile constructor, `-Wsign-conversion` ×9, `-Wconversion` ×8, `-Wold-style-cast` ×3, …) |
| clang-tidy diagnostics | 185 (magic numbers ×79, `misc-const-correctness` ×40, prefer-member-initializer ×19, array-to-pointer-decay ×8, owning-memory ×6, `clang-analyzer-cplusplus.NewDeleteLeaks` ×2, `security.ArrayBound` ×2, …) |
| doxygen warnings | 25 (undocumented 25) |
| tests referencing the unit | none |

Call sites: `hcTools.h` is included by most of the project (through `hcSet.h`, `negotiator.h`, `hcImage.h`). Per symbol (files outside the unit): `char2RGBA8` 26, `doesFileExist` 17, `checkFileEx` 13, `strParser` 12, `toStr` 8, `createFolderStructureTo` 8, `directoryExists` 6, `posTransform` 5, `percentileDataStruct` 4, `createDir` 4, `cyclicPhi` 4, `printHexCodedInt` 3, `RGBA82char` 2, `numTabEntries` 2, `strParser_singleDiv` 1, `computationTimeEstimate` 1, `solarDiffRotSpeed` 1, `parkerBackmapHAE_c/HAE_s/HGC_s` 1 each; **0**: `genStreamMessage` (only through the `PRINTMSG`/`PRINTERR` macros), `sort_bubble`, `sort_std`. `sort(hcFloat*, uint)` cannot be counted by name (it collides with `std::sort`, visible through `hcVec.h`'s `using namespace std`).

## What is in this unit

| theme | symbols | note |
| --- | --- | --- |
| logging | `PRINTMSG`, `PRINTERR` macros (`:20–32`), `genStreamMessage` (`:155`), `VERBOSITY_LEVEL` default (`:17`) | both macros print to `cout`; the error one too (`hcTools.cpp:40` "TODO should be cerr") |
| strings | `toStr`, `strParser`, `strParser_singleDiv`, `numTabEntries` | tokenising with hand-rolled loops |
| files | `doesFileExist` ×2, `directoryExists`, `createDir`, `createFolderStructureTo`, `checkFileEx` | `std::filesystem` is already included and half-used |
| colour | `char2RGBA8`, `RGBA82char`, `printHexCodedInt` | bit packing for shaders/images |
| numerics | `posTransform`, `cyclicPhi`, `sort`, `sort_bubble`, `sort_std`, `num_eps` | |
| statistics | `percentileDataStruct` / `percentiles` (`:43–152`) | 19 percentile fields, copy-paste operators |
| solar physics | `solarDiffRotSpeed`, `parkerBackmapHAE_s/HAE_c/HGC_s`, `computationTimeEstimate` | `#ifdef GUI` around two of them (`hcTools.cpp:407–434`) because they need `hcCoordTransform` |

Dead: `sort_bubble`, `sort_std` (0 uses), the commented-out `printStdOutMess`/`printErrMess` (`:36–40`, `hcTools.cpp:30–41`), `sort()`'s timing variables (`hcTools.cpp:154–159`, measured and discarded).

## Findings that decide the plan

- [x] **Memory bug (heuristics missed; tidy `NewDeleteLeaks` ×2, `security.ArrayBound` ×2): `strParser` and `strParser_singleDiv` allocate one char and write `numDiv` of them.** `hcTools.cpp:244` and `:304`: `char *div = new char(numDiv);` — parentheses, not brackets: a single `char` initialised to the value `numDiv`; the loop `div[i] = divider.at(i)` then writes past it for any divider longer than one character, and `div` is never freed (a leak per call; `strParser` is called 12 files wide, in file parsers, in loops). Fix: `divider.find(input[pos]) != npos` — no buffer at all.
- [x] **M03 medium** `hcTools.cpp:113`, `:117` — confirmed: `sprintf` into `char dirname2[1000]` from an arbitrary path; `createDir` (`:102–141`) and `createFolderStructureTo` (`:194–221`) re-implement `std::filesystem::create_directories` with two 1000-byte buffers, `strncat`, and a `cout` line on every call (`:196`).
- [x] **S01 medium** `hcTools.h:43` `percentileDataStruct` — confirmed: hand-written `operator=` (`:66–76`) that is memberwise anyway; `= default` or nothing. The string constructor (`:50–64`) uses `strtof` with an ignored `endC` — a non-numeric field silently becomes 0; nineteen parameters named like the members (`-Wshadow` ×19).
- [x] **C04 medium** `hcTools.h:13` `num_eps` — confirmed, and defined a second time in `hcVec.h` (`#ifndef` guards hide the duplication); `:17` `VERBOSITY_LEVEL` is a build-time switch (`-DVERBOSITY_LEVEL=2` in the Makefile) — a legitimate macro default, keep but document.
- [x] **C01 medium** `hcTools.h:146` `dump()` — confirmed (and it prints only 12 of 19 fields, `:148–149`).
- [x] **D04 medium**, **D01** (struct undocumented; `/* \brief` without `!` at `:169`, `:200` so two briefs are not doc comments), **T01** — confirmed.
- [x] **Header hygiene**: `hcTools.h` uses `string`, `stringstream`, `cout` unqualified (`:23`, `:31`, `:133`, `:155`) — it compiles only because `hcVec.h` says `using namespace std` (L01 in another unit). `<sstream>`/`<iomanip>` are for the struct's `toString`; `<filesystem>` is included in the header but used only in the source.
- [x] **Misplaced code**: the Parker back-mapping and differential rotation (`hcTools.cpp:397–462`) are heliophysics, guarded by `#ifdef GUI` because of the coordinate-transform dependency — physics that only compiles with the GUI is a wrong coupling; `computationTimeEstimate` is a progress printer with the `86400`/`3600` arithmetic that `std::chrono` does.
- [x] **`sort(hcFloat*, uint)`** wraps `std::sort` with unused timing code; its name shadows `std::sort` for callers with `using namespace std` — a source of the ambiguous-call kind of bug. Remove; callers use `std::sort(arr, arr + n)`.
- [x] **L04**: `cerr`/`cout` in library functions (`:234`, `:240`, `:294`, `:300`, `:447`, `:453`, `:196`, `:166`); the `PRINTMSG` macro exists for exactly this but is not used consistently.

## What a portfolio reviewer would notice first

- `new char(numDiv)` — the classic parentheses/brackets slip, in a function used everywhere.
- `sprintf` into fixed buffers next to an `#include <filesystem>`.
- A 19-field struct with 19-way copy-pasted operators and `TODO: does this even make sense?`.
- Solar-wind physics in a file called "tools", inside `#ifdef GUI`.

## Plan

Recommendation: keep one unit for now (option B) and fix in place; the split by theme (option A: `hcLog.h`, `hcString.h`, `hcFilesystem.h`, `hcColor.h`, and the physics into a `solarKinematics` unit) is the right end state but moves includes in 30+ files — do it as its own step after this one, when the tests exist.

| # | Findings | Change | Behaviour | API / call sites | Pass |
| --- | --- | --- | --- | --- | --- |
| 1 | T01 | table-driven tests: `strParser` (single/multiple dividers, consecutive dividers, trailing divider, empty input, entry index past the end — **runs the `:244` overflow under ASan**), `strParser_singleDiv`, `numTabEntries`, `char2RGBA8`↔`RGBA82char` round trip, `posTransform`, `cyclicPhi` (−ε, 0, 2π, 7π), `solarDiffRotSpeed` (equator vs formula, pole), `percentileDataStruct` from strings (numeric, malformed), file helpers in a temp directory | — | — | tests |
| 2 | (bug) | `strParser`/`strParser_singleDiv`: no buffer; `divider.find(ch)`; one shared tokeniser returning `std::string_view` or the entry | preserved (same entries; the leak and overflow gone) | none | B |
| 3 | M03 M07 | `createDir`/`createFolderStructureTo` → `std::filesystem::create_directories(path.parent_path())`; `doesFileExist` → `std::filesystem::exists` (one overload, `const std::string&` or `std::filesystem::path`); `directoryExists` → `is_directory`; drop the `cout` line | preserved except: `directoryExists` on a *file* path returns false now (today true, `:97` comment admits) — say so | `doesFileExist(const char*)` overload removed: 17 files call it with `std::string`s mostly; check | B |
| 4 | S01 C01 | `percentileDataStruct`: `std::array<hcFloat, 19>` behind an `enum class Percentile { p00, p01, … p100 }`, `= default` copy, `operator+=`/`/=` as loops, `toString`/`dump` const and complete, constructor from a `std::span<const std::string>` with `std::from_chars` and a `bool ok` (or throw) | preserved for valid input; malformed input is reported instead of 0 | 4 files use the struct's fields by name (`perc50` …): accessors `p(Percentile::p50)` or keep named accessors — verify | A/C |
| 5 | C04 | `num_eps` → `inline constexpr hcFloat numEps` in one place (`hcVec.h` or `hcConstants.h`); `VERBOSITY_LEVEL` stays a macro, documented | preserved | `num_eps` used where? (grep) — same name kept as an alias for one release | C |
| 6 | dead code | delete `sort`, `sort_bubble`, `sort_std`, the commented-out message functions, the timing variables | none | `sort(arr, n)` callers → `std::sort(arr, arr + n)` (grep by signature: `sort(` with two args of `hcFloat*`, `uint`) | D |
| 7 | L04 | `PRINTERR` → `cerr`; the raw `cerr`/`cout` lines → the macros or return values; `computationTimeEstimate` → `std::chrono` durations, one `PRINTMSG` | messages move from stdout to stderr for errors | none | D |
| 8 | (header) | qualify `std::` in the header; include what is used (`<string>`, `<string_view>`); `<filesystem>` to the source; `typedef uint` → shared | — | includers that relied on `hcTools.h` for `<sstream>` will tell | D |
| 9 | (misplaced) | move `solarDiffRotSpeed`, `parkerBackmap*`, `cyclicPhi` to a new `src/solarKinematics.{h,cpp}` (no GUI guard: `hcCoordTransform` is math, not GUI — check why it is guarded) | preserved | 1–4 files each | deferred (own step) |
| 10 | D04 D01 | `\file`, struct doc, every free function with units (`theta` colatitude rad, speeds m/s, radii m) | — | — | E |
| 11 | F | `static_assert`s, sanitizer run, `make check` | — | — | F |

## Test strategy

Almost everything is a pure function: table-driven, fast, no fixtures. File helpers use `std::filesystem::temp_directory_path()` with a unique subdirectory created and removed by the test. `computationTimeEstimate` prints — test the arithmetic by extracting it (item 7) into a function returning the three durations. The physics functions have closed forms to check against (`solarDiffRotSpeed(π/2)` = A in rad/s; `cyclicPhi` idempotence). The `strParser` overflow is observable only under ASan — the sanitizer run is part of the baseline.

## Behaviour changes proposed

- `directoryExists` on a file → false (item 3).
- Malformed percentile fields → error instead of silent 0 (item 4).
- Error messages to stderr instead of stdout (item 7).

## Deferred, with reason

- The split into themed headers (30+ include lists) and the physics move (item 9): each is a multi-file include change; do them as a dedicated step once this unit has tests.
- `using namespace std` in `hcVec.h` (which this header silently depends on): belongs to the `hcVec` unit — but this refactoring must not *add* new reliance on it.

## Questions for the user

1. Split by theme now (one step, ~30 files' includes) or later?
2. `percentileDataStruct` users read fields by name (`perc50`): keep named accessors (`p50()`) or switch to the enum index?
3. Move the solar-physics functions to `src/` (they are science, the engine is supposed to be reusable)?

## Risks

- `doesFileExist(const char*)` removal and `sort` removal are signature changes across many files: `usages.py` before, `tu.py check` on every includer after.
- Removing `<filesystem>`/`<sstream>` from the header may break includers that got them transitively (the include pass made headers self-contained, so the fallout should be small; the compiler lists it).

## Size estimate

**M** — a day with the tests; the split and the physics move add another half day later. Touches `hcConstants` (`numEps`, `secondsPerDay`), `hcTime` (`genStreamMessage` uses `hcDate::getTOD`), `hcVec` (the `using namespace std` dependency).

---

## Decisions taken — execution session, 2026-09-25

Re-baselined at `54144ea` (after the `using namespace std` sweep): audit **33** (0 high / 9
medium / 15 low), 0/26 documented, **42** compiler warnings in the target files, **186**
clang-tidy diagnostics, **27** doxygen warnings. Plan item 1 is already done:
`tests/test_hcTools.cpp` exists with 22 tests, 21 passing and one `GTEST_SKIP`ped against the
`strParser` bug, green plain and under ASan with the leak suppressed in `tests/sanitizer.supp`.

The before-numbers differ from the plan's because two things happened in between: the audit
heuristics were corrected (`NOTES.md`), and the project-wide `using namespace std` sweep
qualified 39 occurrences in `hcTools.h`, removing the L01 high finding this unit used to carry
by proxy.

### Answers

1. **The non-GUI build is meant to work, and is fixed here.** Found while reading:
   `hcTools.cpp:8-13` puts `using namespace std;` *and* the `engine/hcConstants.h` include inside
   `#ifdef GUI`, while `string`, `cout`, `cerr` are used throughout the file and `PI`/`deg2rad`
   are used by `solarDiffRotSpeed` and `cyclicPhi` **outside** the guard. With `-DGUI` absent the
   translation unit does not compile at all; the Makefile always defines it, so nothing notices.
   The directive and the constants include move out; only the two Parker back-mapping functions
   that genuinely need `hcCoordTransform` stay guarded. (The project-wide sweep skipped this file
   precisely because a directive was present — at column 0, but conditionally.)
2. **`percentileDataStruct` becomes one `std::array<hcFloat, 19>` behind named accessors.**
   `perc50()` rather than `p(Percentile::p50)`: the ~30 call sites in `engine/hcImageFITS.cpp`
   (20), `src/pfssSolution.cpp` (7), `src/instrument.h` and `src/footpointData.cpp` change from
   `.perc50` to `.perc50()` and nothing else, and a misspelled percentile stays a compile error.
   The three copy-pasted 19-line operators become loops.
3. **The split by theme is deferred**, as the plan recommends, and so is the move of the solar
   physics to `src/`. Fix in place first so the tests exist and the split is then a pure move.

### Behaviour changes accepted

- `directoryExists` on a path that is a *file* returns false (today it returns true; the comment
  at `hcTools.cpp:99` already admits the check is wrong).
- A malformed percentile field is reported instead of silently becoming 0.
- Error messages go to stderr; `PRINTERR` writes to `cout` today, with "TODO should be cerr" in
  the commented-out code it replaced.

### Pass assignment

| pass | items |
| --- | --- |
| A — structure | 4 (percentileDataStruct: array, named accessors, `= default`, loops for the operators) |
| B — memory | 2 (`strParser`/`strParser_singleDiv`: the `new char(numDiv)` bug), 3 (`createDir`, `createFolderStructureTo`, `doesFileExist`, `directoryExists` → `std::filesystem`) |
| C — const | `const`/`[[nodiscard]]`, `misc-const-correctness`, 5 (`num_eps`) |
| D — cleanup | 6 (dead `sort`/`sort_bubble`/`sort_std`, commented-out message functions), 7 (one error channel, `computationTimeEstimate`), 8 (header hygiene), the `#ifdef GUI` fix |
| E — docs | 10 |
| F — tests | 11 |
