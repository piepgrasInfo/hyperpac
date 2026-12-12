# Handoff — level01 (Core / Utility) information pass

Written 2026-09-24 by `tool-refactor-cpp` in information-gathering mode. **No source, build or test file was changed.** Everything below lives under `refactor/` and is untracked in git (your call to commit it).

## State of the tree

| | |
| --- | --- |
| HEAD | `6c01918` refactor: clean up include structure, regenerate Makefile dependencies (the include pass; `tools/genmakedeps.py --check` says the Makefile is current) |
| Untracked | `refactor/{HANDOFF.md,LEDGER.md,NOTES.md,scores.json,units/,rank/,build/}`, `.cproject_bu`, `documentation/html/`, `extern/cspice.a` |
| Full clean build | `make clean && make -j16`: exit 0, **923 warnings, 0 errors, 104 s** — `refactor/build/2026-09-24T173358.{log,json}` (per file and per flag) |
| Tests | **none.** `tests/` is empty (emptied today 17:14); `Makefile:371 test:` still compiles `tests/test_hcMatrix.cpp`, which no longer exists, so `make test` fails. gtest 1.x is installed system-wide (`pkg-config gtest gtest_main`). |
| Project audit score | 6082 over 100 pairs (211 high · 1425 medium · 2177 low); 1584 / 4116 public members documented; 0 pairs with tests — `refactor/rank/2026-09-24T173557.json`, `refactor/LEDGER.md` |
| Skill | `<tool-refactor-cpp>` @ `0dd5425` (records every step under `refactor/`; unpushed, its mirror is behind by that commit) |

`refactor/README.md` is the log of the include pass (pass 1) that produced HEAD; its "Known problems, deliberately left alone" list is still open and overlaps with cross-unit finding 10 below.

Level01 = the module the dependency map (`refactor/dependency-map.html`, section 02) orders as **L1 "Core / Utility"**: `engine/hcConstants`, `hcSet`, `hcSortedList`, `hcTime`, `hcTimetable`, `hcTools`, `negotiator`. L0 is third-party code. Everything above L1 includes these headers, which is why they go first.

## The seven units — numbers before, verdict, size

| unit | lines | audit (h/m/l) | docs | warnings (target files) | clang-tidy | doxygen | users | verdict | size |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | --- | :-: |
| `engine/hcConstants` | 25 | 8 (1/1/1) | 0/0 | 0 | 11 | 0 | 37 files (`PI`), 31 (`r_sol`) | make `constexpr`, document units, `inline const` axes; declare the project's duplicated literals here | **S** |
| `engine/hcTime` | 1312 | 61 (2/9/33) | 45/68 | 110 | 383 | 69 | 57 files | value type, no ownership — but a leap-second table frozen in 2012, a default ctor that reads the clock, and `using namespace std` that 79 files lean on | **L** |
| `engine/hcTools` | 690 | 38 (1/9/15) | 0/26 | 42 | 185 | 27 | most of the project | fix in place (memory bug in `strParser`, `sprintf` path buffers → `std::filesystem`, dead sorts, 19-field percentile struct); split by theme and move the solar physics out as a later step | **M** |
| `engine/hcSet` | 595 | 66 (4/13/20) | 9/39 | 2 | 33 | 67 | 18 files | keep the interface, reimplement over `std::vector`; the `occupied[]` array is redundant; OOB read at capacity; `hcDualSet::removeElement` recurses into itself (one user: `skeleton.h`) | **M** |
| `engine/hcSortedList` | 418 | 55 (3/11/18) | 6/25 | 2 | 25 | 28 | 8 + 17 files | same shape as `hcSet`; copying an `hcSortedList` yields an empty list; removing a non-member from the Storage variant drops the last element; `exit(1)` in `operator[]` | **M** |
| `engine/negotiator` | 704 | 32 (2/6/10) | 0/2 | 38 | 415 | 0* | scene graph (all drawables) | the engine's global state plus a junk drawer: 13 dead symbols, 150 duplicated lines with `malloc`/`strcat`, `exit` on GL error. Option B (in place) M; option A (engine-state object, dissolve the header) XL and a design decision | **M / XL** |
| `engine/hcTimetable` | 3229 | 175 (3/35/90) | 125/164 | 70 | 539 | 142 | **0 live callers** (`main.cpp:586` is commented out) | a restaurant staff-rota optimiser ("Dienstplan"), German prompts on stdin, data directory absent — **move out of the repository or delete** (S); refactoring in place would be XL | **S / XL** |

\* negotiator's doxygen count is 0 only because nothing is documented *and* there is no `\file`, so Doxygen sees none of its 21 free functions.

Each unit's plan is `refactor/units/<unit>/plan.md`: findings confirmed or dismissed with `file:line`, the plan table by pass, test strategy, behaviour changes, deferred items, questions, risks. The raw snapshots are next to it under `before/` (audit, warnings, tidy, doxygen — text and JSON).

## Bugs found while reading (independent of any refactoring)

> Superseded by `refactor/BUGS.md`, which carries this table plus everything found since, with
> the commit and test that closed each fixed one. The snapshot below is kept as written.

| where | what |
| --- | --- |
| `engine/hcTools.cpp:244`, `:304` | `char *div = new char(numDiv);` — one char, initialised to `numDiv`; the loop writes `numDiv` chars into it and never frees. Used by every file parser (`strParser`, 12 files). |
| `engine/hcSet.h:207`, `:261`, `:299` | `occupied[++firstFreeSlot] && firstFreeSlot < numMaxSlots` — reads past the array when the set is full (UB; ASan will show it). |
| `engine/hcSet.h:582` | `hcDualSet::removeElement` calls itself — infinite recursion. |
| `engine/hcSet.h:257–260` | `appendElement` writes before it checks capacity: after `appendElementAtPos` fills the last slot, the next append overwrites an occupied slot (edge case, verify with a test). |
| `engine/hcSortedList.h:90`, `:102` | copy ctor / assignment loop over `numElements` right after `init()` zeroed it → the copy is empty. |
| `engine/hcSortedList.h:388–389` | `hcSortedListStorage::removeElement` drops the last element when the argument is not in the list. |
| `engine/hcTime.cpp:19–23` | leap-second table ends 2012-07-01; 2015-07-01 and 2017-01-01 missing → UTC↔TT off by 1–2 s for every current date. |
| `engine/hcTime.cpp:93–100` | `monthLength` indexes past the array for month ≥ 12. |
| `engine/hcTime.cpp:185–189` | default constructor reads the system clock — 60 default constructions, mostly struct members. |
| *withheld* | 2 rows on hcDienstplan - not public: `refactor/README.md`, "Withheld" |
| `engine/negotiator.cpp:216–217`, `:490–491` | contour table entries 9–10 repeat 7–8 (`±10` twice; `±20` intended?). |
| `engine/negotiator.cpp:300–304`, `engine/hcTools.cpp:105–117` | `strcat`/`sprintf` into fixed 1000-byte buffers from arbitrary paths. |
| `src/cuda_laplaceSolver.cu:80` | a second, less precise `PI` because the header's `const double` is not usable in device code (`constexpr` fixes it). |

## Cross-unit findings — decide once, not per file

1. **Test infrastructure does not exist.** Every plan's item 1 needs it: choose gtest (installed; the hcTime plan proposes it as the convention), add a `check` target that builds `tests/test_*.cpp` against the project's objects minus `main.o` (pattern in the skill's `references/testing.md`), fix or remove the stale `test:` target. **Prerequisite for every unit.**
2. **`using namespace std` in headers** — `hcTime.h:7` (load-bearing for 79 files), `hcSortedList.h:8`, `negotiator.h:26`, `hcTimetable.h`, `hcVec.h` (which `hcTools.h` silently depends on), and ~10 more. One project-wide commit after the level01 units, or per unit with the includers fixed each time — the plans assume the former.
3. **`typedef unsigned int uint`** duplicated in `hcSet.h`, `hcSortedList.h`, `hcTools.h`, `hcTimetable.h`, `hcVec.h`, `negotiator.h` → one `engine/hcTypes.h` (or `<sys/types.h>`'s `uint`).
4. **Error strategy**: `exit(1)` inside library code (`hcSortedList.h:117`, `negotiator.cpp:146`, `hcTimetable.cpp`), exceptions (`hcSet::operator[]`), `bool` returns, `printf`/`cerr` messages — four strategies in one module. The plans propose exceptions for containers' out-of-range and `bool`/messages via `PRINTERR` elsewhere; confirm.
5. **Global state**: negotiator's 20 mutable globals + `extern hcEngine hyperpac`; `hcConstants`' mutable `e3x/e3y/e3z`; static tables in `carRotInfo`. An engine-state object owned by `hcEngine` is the honest shape (negotiator option A) — an engine design decision, not a unit refactoring.
6. **Code that is not the engine**: `hcTimetable` (staff rota), and the item/crafting subsystem `hcItem`/`hcCraftingRecipe`/`hcItemType`/`hcTool` in the "Physics / Rig" module (65 of the 75 `hcSortedListStorage` lines are theirs; `hcItem` and `hcMenu` top the project rank at 233 each). Removing them shrinks the portfolio's attack surface more than any refactoring.
7. **Duplicated physics and constants**: `parkerBackmapping` (negotiator) vs `parkerBackmapHGC_s` (hcTools, different rotation convention); `86400` in 12 places; `25.38`, `27.2753`, `24.47` day periods as literals; `PI` twice. Named in `hcConstants`, migrated per unit.
8. **Namespaces**: the project has none. Introduce `hc::` (engine) / `hyperpac::` (science) with the first refactored unit, or never — affects every plan's naming.
9. **Header self-containment** (won by the include pass) must survive: run `python3 tools/genmakedeps.py --check` after every include change; the skill's Step 5 should include it for this project (write it into `refactor/NOTES.md`).
10. **Build-system defects from pass 1** (`refactor/README.md`, "Known problems"): the link step always reruns (`$(TARGET)` rule writes `./bin/hyperpac`); `$(CC)`/`$(CFLAGS)` undefined so the SOIL C files build with no flags; `make test` broken (missing file, links `main.o` into a test binary, no prerequisites); `src/delaunayStereographic` not built; `uint` typedef'd in 21 headers; `strParser`/`numTabEntries` declared a second time in `engine/hcItem.h`; `_Atomic_word` redefined in `src/magMapping.h`. The `test` target fix belongs to decision 1; the rest is one small Makefile step, best done before unit 1 so every unit's `make check` is trustworthy.

## Decisions needed before the first edit

Project-wide (see above): 1 test framework + `check` target · 2 `using namespace std` strategy · 4 error strategy · 6 keep or remove hcTimetable and the item/crafting subsystem · 8 namespaces · 5 whether negotiator goes option A now.

Per unit (from the plans): hcConstants — keep `r_sol = 6.955E8` or IAU 2015? · hcTime — add the 2015/2017 leap seconds (changes TT of post-2015 dates by 1–2 s; cached binaries were written with the old table)? default ctor = J2000 + `hcDate::now()`? privatise the calendar fields (≈12 files)? · hcSet — rename to `hcSlotSet`? fix or replace `hcDualSet` for `skeleton.h`? · hcSortedList — keep names? · hcTools — split by theme now or later? move the solar physics to `src/`? · negotiator — contour `±10` typo? dead byte-order helpers kept for anything? GL error throws? · hcTimetable — still used at all?

## Proposed order, with the reason

0. **Test infrastructure** (S): gtest + `make check`; without it no plan can start.
1. **hcConstants** (S): no risk, exercises the whole pipeline end to end (snapshot → plan → passes → after-snapshot → ledger), and gives the `constexpr` constants the `.cu` file needs.
2. **hcTime** (L): the most-included header; its behaviour decisions (leap seconds, default ctor) must be settled before anything builds tests on `hcDate`. Also the first real characterization-test suite.
3. **hcTools** (M): fixes the `strParser` memory bug that every parser runs through; its tests are table-driven and quick.
4. **hcSet**, 5. **hcSortedList** (M each): the same shape; do them back-to-back with the same error-strategy decision; the scene graph and Delaunay units recompile.
6. **negotiator** (M, option B): dead code out, one contour implementation, constants `constexpr`; option A when the engine-state decision is made.
7. **hcTimetable**: if the answer is "remove", S, any time; if "keep", last and XL.

After each unit: `track.py snapshot <file> --phase after`, `track.py compare`, `track.py set --status done --commit <hash>`; after the batch: `track.py rank` and `track.py build --cmd "make -j16" --clean "make clean"` for the project numbers.

## How to resume

```bash
S=<tool-refactor-cpp>/scripts
python3 $S/track.py status                          # the ledger
python3 $S/track.py status engine/hcConstants.h     # one unit's before-table
cat refactor/units/engine/hcConstants/plan.md       # the plan to execute
# then, per unit, the skill's Steps 3–6 (tests first):
#   /tool-refactor-cpp engine/hcConstants.h
```

Notes for the executing session: the `before` snapshots were taken at `6c01918`; if HEAD moves, re-run `track.py snapshot … --phase before --label "pre-refactor"` so the comparison is against the code you start from. The bugs listed above that only show under sanitizers (hcSet capacity read, `strParser` overflow) are meant to be written as `TODO_TEST`s against the current code first, then flipped green by the pass that fixes them — that flip is what the report shows.

---

## Update 2026-09-24 (evening): test infrastructure is in place — decision 1 is done

`make check` builds one GoogleTest binary per `tests/test_<unit>.cpp` against the
project objects minus `main.o` and runs them from `bin/`; `make check SANITIZE=1`
does the same with ASan/UBSan/LSan (`tests/README.md`). First suites: hcConstants,
hcTime, hcTools, hcSet, hcSortedList — 76 tests pass, 8 are skipped, each skip naming
the bug it waits for. The sanitizer run is clean apart from the `strParser` leak,
suppressed in `tests/sanitizer.supp` with its finding.

Found while writing the tests (add to the bug table above):

| where | what |
| --- | --- |
| `engine/hcTime.cpp:945` | `getWeekDay()` floors a Julian Date whose `.5` falls at midnight: every instant before 12:00 UTC reports the previous weekday (2024-01-01T00:00 → Sunday). |
| `engine/hcTime.cpp:731` vs `:1079` | `getCarringtonTime()` numbers rotations from n−1, `getDateFromCarringtonTime()` from n: the round trip lands one rotation (27.26 d) early. |
| `engine/hcSet.h:132` → `:580` | destroying a *non-empty* `hcDualSet` recurses: `hcSet::clear()` calls the virtual `removeElement`, which is the self-calling override — stack overflow (ASan). `engine/skeleton.h`'s instance must never hold an element at destruction, or never be destroyed. |
| `src/interpMagField.cpp:204` | a file-scope `Fonthandler stdFont("../data/Roboto-Regular.ttf", 14)` does file I/O at static initialisation; every binary that links the object depends on the working directory before `main()` runs. |
| `main.cpp:39–74` | the static data members of `hcCheckbox`, `hcMenuLabel`, `Overlay`, `DelVert`, `DelPoint`, `Magline3D`, `Magline`, `hcImageFITS` are defined in `main.cpp`, so nothing links without it; `tests/support/globals.cpp` mirrors them until each moves to its class's `.cpp` (one line per unit in the plans' pass A). |
| `engine/hcTime.cpp:670` | `getJulianDate()` converts to UTC first: the Julian Date is UTC-based, `getJDfromTT()` is TT-based — a caller mixing the two is 64 s off (documented, not changed). |

Order unchanged; unit 1 (hcConstants) can start with `/tool-refactor-cpp engine/hcConstants.h`.

---

## Update 2026-09-25 (evening): level01 is finished

Six units refactored, `negotiator` deferred with its bugs fixed. Nothing above L1 was touched.

| unit | audit before → after | docs | doxygen | warnings (strict set) | tests | status |
| --- | ---: | ---: | ---: | ---: | ---: | --- |
| `engine/hcConstants` | 5 → **0** | 0/0 | 2 → 2* | 0 → 0 | 6 | done `26c8878` |
| `engine/hcTime` | 56 → 23 | 45/68 → **60/60** | 69 → 2* | 110 → 24 | 37 | done `6dd4469` |
| `engine/hcTools` | 33 → 7 | 0/26 → **32/32** | 27 → 2* | 42 → 9 | 26 | done `f0147de` |
| `engine/hcSet` | 61 → 16 | 9/39 → **36/36** | 69 → 2* | 2 → 0 | 21 | done `71d3d68` |
| `engine/hcSortedList` | 45 → 14 | 6/25 → **22/22** | 30 → 2* | 2 → 0 | 13 | done `ef268df` |
| `engine/hcTimetable` | 170 → **40** | 125/164 → **126/126** | 145 → 2* | 70 → 35 | 57 | done `8688e13` |
| `engine/negotiator` | 22 → 16 | 0/2 | 2 → 2* | 38 → 28 | 6 | **deferred** `0a2c7e9` |

`*` the two remaining doxygen warnings in every unit are `doxy_check.py`'s own — it forces
`GENERATE_HTML = NO` and `CLASS_DIAGRAMS = NO`. Zero real warnings in all seven.

Project-wide: audit **6082 → 5686**, high findings **211 → 175**, documented members
**1584 → 1677**, full clean build **923 → 917 warnings, 0 errors throughout**, and
**0 → 166 tests** across seven suites — no `GTEST_SKIP`, no sanitizer suppressions
(`tests/sanitizer.supp` is empty and says why).

**24 defects fixed, each with a test that fails on the old code.** The ledger is
`refactor/BUGS.md`; the ones that were live crashes or silent wrong answers:
`hcDualSet::removeElement` recursing into itself through `skeleton.cpp` (stack overflow);
`strParser`'s `new char(numDiv)` heap overrun and leak, in the tokeniser twelve files parse with;
a leap-second table frozen in 2012; `getWeekDay` a day behind every morning before noon; the
Carrington round trip a rotation early; one of hcDienstplan's (withheld); `hcSortedList` copies coming out
empty; and `hcTools.cpp` that
could not compile without `-DGUI` at all.

### The decisions, as they were answered

- **1 test framework** — done: GoogleTest, `make check` / `make check SANITIZE=1`.
- **2 `using namespace std` in headers** — done project-wide, `9a03e72`: gone from every header,
  kept in the 49 sources that have one.
- **3 `typedef unsigned int uint`** — *not* consolidated into `engine/hcTypes.h`. Each header keeps
  its own `using uint = unsigned int;` so it stays self-contained; the duplicate declarations are
  legal and harmless. Revisit only if a header ever needs more shared aliases.
- **4 error strategy** — settled in practice, written up in `NOTES.md`: `PRINTERR`/`PRINTMSG` from
  `hcTools.h` for errors and progress, `bool` returns with `[[nodiscard]]`, exceptions for a
  container's out-of-range, `cout` only where the output *is* the product (`dump()`, prompts). No
  `exit()` left in any level01 unit.
- **5 global state / the engine-state object** — still open, and still the one item that would let
  GL leave the scene graph's include path. It is why `negotiator` is deferred.
- **6 code that is not the engine** — still open. `hcTimetable` was refactored rather than removed,
  on the user's instruction; the item/crafting subsystem is untouched and `hcItem` now tops the
  rank at 228.
- **7 duplicated physics and constants** — partly: `PI` deduplicated, the day periods named in
  `hcConstants`, `86400` still literal in places. `parkerBackmapping` vs `parkerBackmapHGC_s`
  remains two conventions in two files.
- **8 namespaces** — decided: **none**. The project has no namespaces and the units keep it that
  way; the `hc` prefix does the work.
- **9 header self-containment** — held: `tools/genmakedeps.py --check` after every include change.
- **10 build-system defects from pass 1** — the `test` target is fixed; the rest is untouched.

### What is queued, in the order it should happen

1. **The standard-header include pass** (`NOTES.md`): 73 files reach `<sstream>`, `<iomanip>` and
   `<filesystem>` through `engine/hcTools.h`, which no longer uses them. Same shape as the
   `using namespace std` sweep and the same method works.
2. **Split `hcTools` by theme**, moving the solar physics out of the engine.
3. **Level02**, bottom-up from the dependency map. `track.py rank`'s top rows are
   `src/instrument` (232), `engine/hcItem` (228), `engine/hcMenu` (223),
   `engine/hcDFragment3D` (169), `engine/hcCSP` (155), `engine/skeleton` (152). Two of them
   already carry findings left by level01: one of hcCrafting's (withheld), and `hcNode.h:84`'s `hcAstarNodeSet`
   overrides were caught by the `hcSet` const sweep.
4. **`documentation/Doxyfile`: `EXTRACT_ALL = NO`** once enough units are documented — the
   decision is recorded in `NOTES.md`; 166 real documentation warnings remain outside level01.

### How to resume

```bash
S=<tool-refactor-cpp>/scripts
python3 $S/track.py status            # the ledger: every unit, before → after
python3 $S/track.py rank              # what to do next, highest score first
cat refactor/BUGS.md                  # the open defects, each with why it is still open
cat refactor/NOTES.md                 # the decisions, including the four from this level
```

Read the unit's `report.md` before touching it again — the "deliberately left" sections are where
the reasons live, and three of them record deviations from their own plan.
