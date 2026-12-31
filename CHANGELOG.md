# Changelog

hyperpac's version is `VERSION_MAJOR.VERSION_MINOR.VERSION_PATCH` in the Makefile, and the release tag `vX.Y.Z` that
carries it, as in hcCore; up to 0.7 it had two numbers, and the tags `v0.4` to `v0.7` keep them. The program shows it
on the welcome screen and writes it into the headers of the files it produces (`src/filenames.cpp`,
`src/magMapping.cpp`, `engine/hcTrajectory.cpp`); the Doxygen pages take it from the Makefile too (`make doc`).
Nothing reads it back.

## 0.8.1 - C++23 (2026-12-20)

hyperpac and hcCore are compiled as C++23. The program does what 0.8.0 did.

- **C++23**: the Makefile compiles with `-std=c++23` (it was `-std=c++20`). `setup.sh` checks that the compiler
  knows C++23 and what hcCore uses of it, `std::byteswap()` and `std::string::contains()` - GCC 13 or newer, as
  before -, and `tools/compile_commands.py` hands clangd C++23 for the CUDA sources as well. What nvcc compiles with
  `CUDA=1` keeps nvcc's own standard, as before; the hcCore headers it includes are unchanged. The CUDA build was not
  tried: the machine of this change has no nvcc.
- **hcCore `v1.3.0`** in `extern/hcCore` (it was `v1.2.1`): compiled as C++23 as well; `changeEndian()` is
  `std::byteswap()`, and `strParser()` asks `std::string::contains()` whether a character divides. No signature
  changes.
- Fixed: **`FootpointData`'s comparison operators are `const`**. With a non-const `operator==`, `a == b` was
  ambiguous with its own reversed form, which the standard makes ill-formed since C++20; GCC accepted it with a
  warning, six times in `tests/test_footpointData.cpp`.
- `tests/test_hcImageFITS.cpp`: four loops over pairs of sizes bind them by reference; as C++23, GCC 15 warned that
  each pair was copied.
- The build's warnings: 17 in the program, as in 0.8.0, and 8 in the tests (14 before). `make check` with `CUDA=0`:
  92 binaries, 1688 tests; every test gives the result it gives as C++20, with GCC 15.2 and with GCC 13.4.

## 0.8.0 - the maze chase (2026-12-12)

Scene 0, the 2D test, becomes a game in the hyperbolic plane.

- **Scene 0 is a maze chase in the hyperbolic plane**: eat the pellets, flee four hunters, turn them with a power
  pellet and eat them; three lives, levels that get faster. The maze is cut from the {4,5} tiling - squares with
  corners of 72 degrees, five about each corner - and drawn in the Poincaré disc: the walls' lines are the plane's
  equidistant curves and circle arcs at a distance from the floor, placed by the camera's isometry; the pellets, the
  player and the hunters are drawn round at the plane's scale where they are. The camera follows the player with the
  frame it carries along without a turn, and the arrows (or W A S D) steer by the screen; walked round a corner of the
  tiling, the maze comes back turned by a quarter - the plane's curvature, kept. Enter starts, P pauses, V shows the
  whole maze, G the tiling, T the first test figures again (parked behind the key, not deleted); the score line and
  messages are a 2D overlay that F2 shows or hides with the frame rate. The maze and the characters are the project's
  own: the maze is carved by the program - one-tile corridors from a ring about the hunters' house, symmetric under the
  quarter turn, at every corner the walls one run, no dead ends - and the same every start.
- **A zoom** (+ and -, the keypad's too, the wheel; Home back): the closest view is the Poincaré disc of the start;
  zoomed out, the view is the hyperboloid seen from farther down its axis (`hypProject()`, from (0, 0, -s),
  s = 2 / zoom - 1), down to a zoom of 0.15, where the whole maze about the house is in sight. What is near the player
  shrinks, the distant regions get room outwards - only outwards: across, no view of the plane in a disc can give them
  more than the Poincaré disc does, so they are stretched outwards, the walls as they are; the markers stay round, the
  player and the hunters a little larger the farther the zoom.
- New units: `engine/math/hcHyperbolic` (the hyperboloid model: points, distances, the Poincaré disc and the views from
  farther down, isometries, geodesic segments), `engine/hcHypMaze` (the tiling, the maze, its walls as curves and
  areas), `engine/hcMazeChase` (the game, without GL: it gives layers of vertices to draw), and `hcDMesh2D` in
  `engine/hcDFragment2D` (a mesh given as it is, drawn in order). Their tests: `test_hcHyperbolic`, `test_hcHypMaze`,
  `test_hcMazeChase`, and the mesh's in `test_hcDFragment2D`; `test_application` pins the scene's keys, its zoom and its
  objects.
- **The version has three numbers**, `MAJOR.MINOR.PATCH`, like hcCore's: the Makefile adds `VERSION_PATCH` and
  `VERSION` (`0.8.0`), which the sources get as the string `HYPERPAC_VERSION`. The welcome screen, the build line and
  the headers of the trajectory and magnetic-mapping files show all three; the main header of the PFSS files gains a
  line, `# Patch Version number`. `setup.sh` and the publication script read the three numbers.
- **`make doc`** writes the Doxygen pages into `documentation/html`. The Doxyfile's `PROJECT_NUMBER` was `0.113`,
  a number of its own; it is the Makefile's `VERSION` now, handed over by `make doc` (Doxygen run by hand leaves it
  empty).

## 0.7 - the setup (2026-12-12)

From a fresh clone to a running program in one command, greeted by the basic keys; the frame rate in the window.

- **`setup.sh`** at the root: checks the compiler (C++20, GCC 13 or newer) and every library the build links, names
  what is missing and - with apt, pacman or dnf - offers to install it through `sudo` (`--yes` without asking,
  `--no-install` never); fetches what the repository does not redistribute (`tools/fetch_external.sh demo`: CSPICE,
  the SPICE kernels, the textures, SOHO/MDI's map of rotation 2066); builds, with CUDA where `nvcc` is, telling the
  Makefile where CUDA lies when it is not in `/opt/cuda`; and offers to compute the demo's PFSS solution - yes by
  default with CUDA, no without. `--check` runs the tests as well. Run again, it keeps what is there. Tried on a clean
  Ubuntu 26.04 (GCC 15.2): the packages installed, the downloads, the build and `make check`. The package names for
  Arch and Fedora are not tried.
- **A welcome** over the scene at every start: the version and the basic keys - F1, Alt + digit, Tab, the camera's
  keys, Home, F11, X in scene 2, Esc. Any key or click closes it, and does nothing else (Escape does not end the
  program there, and F1 or Tab do not act on their release); **H** shows it again (`engine/drawfunc`: `welcomeRows()`,
  `welcomeControl()`, `welcomeTable()`). The terminal's line of keys names H.
- **The frame rate in the window's top right corner**, part of the 2D overlay, instead of a line in the terminal each
  second. **F2** shows or hides the whole 2D overlay in every scene: the frame rate and scene 2's maps and labels
  together - F2 is the main loop's key now, not scene 2's, and tells every scene (`Application::showOverlay()`), so
  the two cannot fall out of step. Shown at the start (`engine/drawfunc`: `FrameCounter`, `frameRateText()`,
  `topRight()`); the welcome names F2. `tools/perf`: the shim counts the frames itself (`HYPERPAC_FPS=1`, `shim: 158
  fps`), and `measure.sh` reads its lines only - in an A/B run an older commit's own lines are left out.
- Fixed: **a text of more than about 20 characters lost its end, and could crash the program** with FreeType 2.14
  (Ubuntu 26.04): each glyph was rendered at the pen's whole position, which overflowed FreeType's rasterizer (error
  98, `Raster_Overflow`); the glyph that failed was not measured, and drawing it read a glyph slot without a glyph. A
  glyph is rendered at the pen's fraction of a pixel and placed by its whole pixels now (`engine/fonthandler.cpp`) -
  what rendered before renders byte for byte the same (52 texts, sizes and start positions compared) - and a glyph
  that fails is left out. `ALongTextIsDrawnWhole` crashed before.
- `hcTable::background`: the colour behind a table's cells, the translucent white of before by default; the welcome's
  is a dark one.
- `.gitignore`: `extern/cspice/`, which `tools/fetch_external.sh cspice` unpacks. `tools/genmakedeps.py` and
  `tools/gendepgraph.py` leave it out - with CSPICE fetched, `genmakedeps.py --check` called the Makefile stale.
- Tests without an OpenGL context skip instead of crashing or failing: `hcDTrajectoryWindow` and `VisMagfield_` went on
  after their base's skip and crashed; `hcEngine_` found GLFW's null platform but no EGL driver, and failed.
- The README starts with `setup.sh`; the packages by hand need Boost's headers only (`libboost-dev`).
- New tests: the welcome (8, in `test_drawfunc`), F2 and the frame rate (6, there too), the long text
  (`test_fonthandler`). Without CUDA and without an OpenGL context (`make CUDA=0 check` on Ubuntu 26.04): 89
  binaries, 1129 tests passed, 519 skipped.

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
