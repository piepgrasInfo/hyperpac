# Changelog

hyperpac's version is `VERSION_MAJOR.VERSION_MINOR` in the Makefile; the program writes it into the headers of the
files it produces (`src/filenames.cpp`, `src/magMapping.cpp`, `engine/hcTrajectory.cpp`). Nothing reads it back.

## 0.6 - the first view (2026-12-12)

What someone sees who has just cloned, fetched and built.

- **Each scene has a start view**, and Home returns to it: scene 1 opens on its wall of turning 3D, 4D and 5D cubes,
  filling the window; scene 2 on the Sun close up with its field lines when a PFSS solution is computed, on the
  solar system from above when none is. The solutions computed before are loaded at the start (the key I did that).
- **Computing the PFSS solution no longer ends the program, and no longer freezes it**: X computes on a thread of
  the scene's own while the program goes on, with a progress bar - the step, its share, the time taken and left -
  and loads the solutions when it is done. Without a solution the scene says how to get one and how long this
  build takes. Quitting stops the computation within a solver sweep or a field line; what is finished is kept.
- `hyperpac --compute` computes without a window, `--scene N` shows another scene first, `--help`.
- **CUDA or not is said**: by the build's last lines and by the program's first, and in scene 2's notice. Without
  `CUDA=...` the Makefile follows whether `nvcc` is there.
- `tools/fetch_external.sh`: Pluto's texture (NASA's New Horizons map) - `make check` failed without it after a
  fresh `fetch_external.sh demo` -, a progress bar for the downloads on a terminal, interrupted downloads
  continued, and a check that what came for a texture is a JPEG.
- The mouse is free at the start (Tab hands the camera to it), so that a start view stays; a scene without Ulysses'
  trajectory says so once instead of twice a frame.
- Fixed: computing a rotation again while its solution was loaded left the stored magnetogram without its keys - it
  never loaded again (PS12, `refactor/BUGS.md`); a mapping's time was reported from J2000, "took 849499099 s"
  (PS1); a solution listed twice in the superconfig, or the superconfig read twice, loaded the solution twice.
- The licence: GPL-3.0-or-later (`LICENSE`), Copyright (C) 2010-2026 Dr. Martin A. Kruse; hcCore's is MIT.
- **A build without CUDA warns** that computing a PFSS solution on the CPU takes a very long time, possibly several
  hours a map: in the build's last lines, at the program's start and in scene 2's notice.
- The files the program writes name `martin@piepgras.info` as the author's address, no longer the university's
  (`src/filenames.cpp`, `src/magMapping.cpp`).
- Removed: `textures/spicules_sst_big.jpg`, a Swedish Solar Telescope image whose observers could not be credited
  (the parked `PFSS_visualization` scene reads the fetched `sun.jpg` instead); `textures/img_test.png`, the SOIL
  library's test image, which only the commented-out physics demo named; `TODO` and `packages` at the root, a wish
  list of 2023 and a package list the README has replaced.
- `THIRD_PARTY.md`: `data/trajectories/d1/` is the author's own data.
- `CONTRIBUTING.md`: issues are welcome, pull requests are not taken in.
- The README says how the project was made: the author's own work from 2010 on, and the work since September 2026
  carried out by an AI coding agent that the author directed; `refactor/README.md` says whose record it is.
- Parked code in `src/interpMagField.cpp` wrote its analyses to an old machine's folder; it writes to
  `../data/magana`. Likewise the commented-out `unpackPlasticFiles` in `src/instrumentsSTEREO.cpp` reads from
  `../data/instruments/<sc>/plastic_cau/level0_ascii/` instead of a folder of the university's server.
- Publication: the public repositories of hyperpac and hcCore are made from the development repositories, one commit
  per release, by GitHub's no-reply address of the author's account; the refactoring record is published without
  the closed projects' detail and without the build logs (`refactor/README.md`, "Withheld").
- **hcCore `v1.2.1`** in `extern/hcCore` (it was `v1.0.0`): its MIT `LICENSE`; the sink that `PRINTMSG` and `PRINTERR`
  report through (`engine/hcSink`, a new object in the Makefile); the CSP search of its 1.2.0; and the fixes of its
  1.2.1, among them moves of `hcSet` that leave an empty set. `engine/hcTime.cpp` no longer needs Boost; hyperpac
  still does, for the lexical casts of `src/synPhotMagfield.cpp`. hyperpac's own sources and tests are unchanged.
- New units: `engine/hcProgress.h` (what a computation reports, and how it is asked to stop),
  `engine/commandLine.h`; `ConvergenceEstimate` in `src/laplaceSolver`.
- `make check`: 94 binaries, 1763 tests; `make check-asan`: 1719 run under the sanitizers, 44 skip there.

## 0.5 - the side projects extracted (2026-10-13)

The program is unchanged; what leaves is code that was parked, and a base that is now shared.

- **hcCore**, the base hyperpac shares with other projects - `hcConstants`, `hcTools`, `hcTime`, `hcSortedList`,
  `hcSet`, `hcGraph`, `hcCSP` - is a repository of its own; hyperpac takes it as a git subtree in `extern/hcCore`
  (hcCore `v1.0.0`). The includes are unchanged (`-I./extern/hcCore`); hcCore's 147 tests run in hcCore.
- The duty roster solver (`hcTimetable`), the crafting game's item and recipe model (`hcItem`, `hcCraftingRecipe`)
  and the loan schedule (`hcLoan`) left for repositories of their own, with their 194 tests.
- `make check`: 92 binaries, 1697 tests; `make check-asan`: 1670.

## 0.4 - the refactoring run (2026-10-13)

The milestone of the refactoring run, 24 September to 13 October 2026: the code base refactored unit by unit,
bottom-up through its dependency map, test-first, every step recorded under `refactor/` and summarised in
`refactor/report/refactoring-run.pdf`.

- 108 units refactored; the audit score from 6082 to 1192, high-severity findings from 211 to 7.
- From no tests to 2038 in 103 GoogleTest binaries, all of them also run under AddressSanitizer, LeakSanitizer and
  UndefinedBehaviorSanitizer (`make check`, `make check-asan`); GL tests in a headless EGL context.
- The full build's warnings from 923 to 17.
- The bugs found on the way, each fixed with its own test or left with a reason: `refactor/BUGS.md`.
- A resizable window, F11 to maximize and Shift+F11 for full screen.
- Prepared for publication: a README, `THIRD_PARTY.md`, `documentation/data.md`, a data fetcher
  (`tools/fetch_external.sh`), a fresh clone that builds, and the publication's scripts.
- Prepared for extracting the side projects into repositories of their own: the
  vector constants apart from the scalar ones, the loan schedule apart from `engine/testEnv`.

## 0.3 and before

0.2 (2025-08-07) and 0.3 (2026-07-05) predate this changelog; their history is the development repository's, which
is not published.
