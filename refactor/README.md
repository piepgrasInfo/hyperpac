# Refactoring log

Working notes for the staged refactoring of HyperpaC. One directory entry per pass,
newest last. Nothing here is compiled or linked; it is the record of what was changed,
why, and how it was checked.

This record was written by the AI coding agent that carried out the run, directed by the
author - "the user" in it is the author.

| Pass | Scope | Date | Result |
|------|-------|------|--------|
| 1 | Include structure + Makefile dependency lists | 2026-09-24 | done, verified |
| 2 | Level01 (Core / Utility) — information pass, no code change | 2026-09-24 | plans and baselines written, see `HANDOFF.md` |
| 3 | Test infrastructure — GoogleTest, `make check`, first five suites | 2026-09-24 | done, 76 tests |
| 4 | `engine/hcConstants` — unit 1 of level01 | 2026-09-24 | done, audit 5 → 0, see `units/engine/hcConstants/report.md` |
| 5 | Doxyfile brought up to date, `src/` and `main.cpp` documented | 2026-09-24 | done |
| 6 | `engine/hcTime` — unit 2 of level01 | 2026-09-25 | done, audit 56 → 23, docs 100 %, six bugs fixed, see `units/engine/hcTime/report.md` |
| — | From here on, one row per unit in `LEDGER.md`; the build changes below are the exceptions | | |
| 7 | `make check-asan` checks the code under test: `SANITIZE=1` builds `engine/` and `src/` a second time into `bin/asan/` | 2026-09-28 | done, see `NOTES.md` and `tests/README.md` |
| — | Dependency map regenerated after level 9: four files written since 2026-09-26 registered (`engine/hcHostDevice` core, `engine/input` render, `engine/hcDFragment5D` scene graph, `engine/applicationManager` UI); its counts drawn from the data | 2026-10-02 | `dependency-map.html`, `tools/gendepgraph.py` |

---

## Pass 1 — include structure and build dependencies

**Rule for this pass:** no behaviour change. Only `#include` lines and Makefile
prerequisite lists were touched.

### Artefacts

| File | What it is |
|------|------------|
| `dependency-map.html` | The dependency map. Open in a browser; the matrix is clickable. |
| `dependency-modules.dot` | Module → module graph, Graphviz. Edge weight = number of files carrying the dependency. |
| `dependency-files.dot` | File → file graph, clustered by module. |

Regenerate the `.dot` files with `python3 tools/gendepgraph.py`, then e.g.

```sh
dot -Tsvg refactor/dependency-modules.dot -o modules.svg
fdp -Tsvg refactor/dependency-files.dot   -o files.svg
```

### What changed

* **124 unnecessary includes removed** — 96 project headers, 28 system or duplicated.
* **192 missing includes added** — every file now names the headers whose symbols it
  actually uses, instead of relying on something else to pull them in.
* **18 include paths canonicalised** to the repo-root spelling the Makefile's `-I.`
  implies: `"negotiator.h"` → `"engine/negotiator.h"`, `"math/hcVec.h"` →
  `"engine/math/hcVec.h"`.
* **All 95 headers are now self-contained.** `engine/shaders.h` was missing
  `<GL/glew.h>` and `<string>`; `engine/hcTrajectory.h` was missing
  `engine/math/hcVec.h`. Both compile standalone now, as do the other 93.
* **All 99 Makefile object rules rewritten** with complete dependency lists.

Direct includes went up (600 → 693) because files now state what they use. Header
inclusions actually processed by the compiler went down: **3 206 → 2 653, −17 %**.
`src/swregimes.cpp` went from 55 headers to 6, `src/carRotInfo.cpp` from 58 to 12.

### Makefile dependency lists

The old lists named a source file and usually its own header. `engine/hcTime.h` is
reached by 174 files but appeared as a prerequisite in three rules, so editing a header
left almost every object file stale — the reason a `make clean` was needed after every
header edit.

The new form gives each header one variable holding the header plus everything it
includes:

```make
H_hcTime     = ./engine/hcTime.h
H_hcVec      = ./engine/math/hcVec.h $(H_hcTime)
H_hcMatrix   = ./engine/math/hcMatrix.h $(H_hcVec)

$(DST_DIR)hcMenu.o: ./engine/hcMenu.cpp $(H_hcMenu) $(H_negotiator) $(H_hcImage) $(H_SOIL)
	$(CXX) -c $(CXXFLAGS) $(INCPATH) -o $(DST_DIR)hcMenu.o ./engine/hcMenu.cpp
```

`make` expands `=` variables lazily and the header graph is acyclic, so a rule naming
only its source's *direct* includes gets the exact transitive closure. 102 variable
lines replace what would otherwise be several thousand repeated paths.

Regenerate after changing any `#include`:

```sh
python3 tools/genmakedeps.py           # rewrite the block in place
python3 tools/genmakedeps.py --check   # exit 1 if it has drifted
```

Touching `engine/hcTime.h` now rebuilds 91 objects. Before this pass it rebuilt none.

### Verification

| Check | Result |
|-------|--------|
| Clean build | `make clean && make -j12` — exit 0, no errors, binary links |
| Header self-containment | 95 / 95 compile as a one-line translation unit |
| Symbol table | Pristine tree rebuilt separately; all **14 098** project symbols identical — none added, none lost |
| Only binary difference | 8 translation units stopped emitting Bullet's per-TU `btInfinityMask` static, because they no longer include Bullet at all |
| Makefile lists | All 94 C++/CUDA rules diffed against `g++ -MM`: 0 missing, 0 spurious prerequisites |
| Compiler warnings | 999 → 924, the drop coming from headers no longer pulled in |
| `make test` | Broken before and after, for reasons unrelated to this pass — see below |

### Structure the map exposes

The file-level header graph is acyclic, but at module level 13 of the 15 modules
collapse into a single strongly-connected component. 21 upward edges (46 of 437 total
weight, 10.5 %) close every cycle. The two with the widest blast radius:

* `engine/math/hcVec.h` → `engine/hcTime.h` — the vector class declares coordinate
  transforms taking an `hcDate`, so all of Math depends on the time system.
* `engine/negotiator.h` → `hcCamera.h`, `hcProjection.h`, `hcLightSource.h` — the
  global-state header drags rendering into everything that reads a global.

`engine/` → `src/` inversions are down from 20 to 12, of which only 5 sit in headers
and therefore propagate. Closing those five would make `engine/` compilable on its own.

### Known problems, deliberately left alone

Out of scope for an include-only pass; each is small and independently fixable.

* **The link step always reruns.** The rule is `$(TARGET):` but the recipe writes
  `./bin/hyperpac`, so `make` never finds the file it was asked to build and relinks
  42 MB every invocation. Renaming the rule to `$(DST_DIR)$(TARGET)` and pointing
  `all:` at it fixes this.
* **`$(CC)` and `$(CFLAGS)` are never defined.** The four SOIL C files build through
  make's built-in `cc` with an empty flag set — no `-g`, no `-O`, no `$(DEFINES)`.
  `triangle.o` instead passes `$(CXXFLAGS)` to a C compiler, so `-std=c++20` is parsed
  and ignored.
* **`make test` is broken.** The rule compiles `$(TEST_DIR)test_hcMatrix.cpp`, which
  is no longer in the tree, so it now fails immediately. Even with the file present it
  could not link: it pulls in `$(OBJECTS_IN_DIR)`, which contains `main.o`, against a
  test that has its own `main()`. The rule also declares no prerequisites, so it never
  rebuilds on its own. (While the file was still present it had 18 compile errors,
  identical before and after this pass — none of them caused by it.)
* **`src/delaunayStereographic` is not built.** Neither the `.cpp` nor its `.o` appears
  in `OBJECTS`, and after the cleanup nothing includes the header. It is an umbrella
  header whose three includes are its entire content; those were restored rather than
  stripped, so it still works if it gets wired back in.
* **`uint` is typedef'd in 21 headers** independently, and glibc declares it too. No
  file can be said to depend on any particular header *for* `uint`.
* **`strParser` and `numTabEntries` are declared twice**, in `engine/hcTools.h` and
  `engine/hcItem.h`. Only `hcTools.cpp` defines them — the copy in `hcItem.cpp` is
  commented out, so the declarations in `hcItem.h` are dead.
* **`_Atomic_word` is redefined** in `src/magMapping.h`, shadowing a libstdc++ internal
  name; four files use it without including that header. It compiles only because the
  two definitions happen to agree.

### Tools added

| Tool | Purpose |
|------|---------|
| `tools/genmakedeps.py` | Regenerate the Makefile's header dependency block from the real includes. `--check` for CI. |
| `tools/gendepgraph.py` | Regenerate the Graphviz dependency graphs in this directory. |

Both read the source tree directly and take no arguments beyond the flags shown.

---

## Pass 2 — level01 information pass (no code change)

Snapshots, plans and baselines for the seven Core / Utility units, taken with the
`tool-refactor-cpp` skill at `6c01918`. Nothing outside `refactor/` was touched.

| File | What it is |
|------|------------|
| `HANDOFF.md` | Read first: tree state, the seven units with their numbers and verdicts, bugs found, cross-unit decisions, proposed order, how to resume. |
| `BUGS.md` | Every defect found while reading or refactoring: fixed ones with their commit and test, open ones grouped by the unit that owns them. |
| `LEDGER.md` | Generated by `track.py`: one row per unit (audit score, warnings, tidy, doxygen before → after), project score and full-build history. Do not edit; notes go to `NOTES.md`. |
| `units/<unit>/plan.md`, `before/` | The plan per unit and its raw before-snapshot (audit, compiler warnings, clang-tidy, doxygen; text and JSON). |
| `rank/`, `build/`, `scores.json` | Project-wide audit scores per run; full clean builds with warnings parsed per file and flag. |

## Tools the record names

The record's notes and reports name `<perf>`: the headless screenshot and frame-time tools, kept in the
agent's home during the run. They are in the repository now, as `tools/perf/` (`shots.sh`, `ab.sh`, `measure.sh`,
`compare_ppm.py`, the `LD_PRELOAD` shim `headless.c`), with the machine's paths made variables. The scripts of single
levels and the screenshots that the record names under that folder (`level13.sh`, `work.sh`, `shots/`) were not kept.

## Withheld

Three projects that are not public were part of hyperpac while this record was written: hcDienstplan and hcCrafting
(proprietary) and hcMortgage (private). They left the tree with hyperpac 0.5 (`CHANGELOG.md`). The record's totals
include them, and their names, scores and dates stand where they stood. Their detail is not published:

- the unit folders under `units/` of `engine/hcTimetable`, `engine/hcItem`, `engine/hcCraftingRecipe`,
  and of `engine/testEnv`, whose record is interleaved with the loan calculator's (84 files);
- the table rows about their files - 43 in `BUGS.md`, 2 in `HANDOFF.md`: each run of them is one row
  that says how many - and 7 passages of prose that restated such a row;
- their rows, and their tests' rows, in the 101 rank snapshots (327 rows; each `rank/*.json` says
  how many, and their score);
- the line numbers of 436 references into their files.

The compiler's output of the 29 full builds is not published either (58 files,
23 MB): `build/README.md` is the table of them. `scores.json`, `LEDGER.md`, `HANDOFF.md`,
`NOTES.md` and some of the units' reports still name the builds' logs.

`NOTES.md` names `documentation/publishing.md`, `documentation/extraction.md`, `documentation/hcCore-options.pdf`,
scripts under `tools/publish/` and the folder `extract/` they wrote into: the author's notes and tooling for the
publication and for the projects' extraction, which are not part of this repository.

## About the commit hashes

This repository holds one commit per release. The record above was written in the development history, and the
commit hashes it cites (`a6eefcb`, ...) refer to that history; they do not resolve here. Every change they name is
part of the tree as published.
