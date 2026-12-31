# hyperpac

An OpenGL engine and the solar physics built on it: a **potential-field source-surface (PFSS) model of the Sun's
coronal magnetic field** with CPU and CUDA solvers, field-line tracing and magnetic mappings, spacecraft trajectories
and instruments, and a solar-system scene to show them in - plus the engine's own demos (a maze chase in the hyperbolic plane, 2D/3D/4D/5D
objects, a spherical Delaunay triangulation, menus). Written by Dr. Martin A. Kruse during and after his doctorate at Kiel
University (IEAP); C++23, about 75 000 lines.

It is a **collection of projects**: some run as scenes of the program, others - analyses of a former study, a physics
sandbox - are *parked*, reachable by uncommenting a line in `main.cpp`. Parked code is kept and
maintained, not deleted.

**Refactored in 2026**, unit by unit, test-first, with every step recorded: `refactor/` holds the plans, reports,
before/after measurements and the bug ledger, and `refactor/report/refactoring-run.pdf` summarises the run on ten
pages - 108 units, the audit score from 6082 to 1192, from no tests to 2037, the build's warnings from 923 to 17.

**How it was made.** The engine, the physics and the numerical methods are the author's own work, written from 2010
on. The work since September 2026 - the tests, the refactoring, the documentation, and what a first start needs:
the download script, the start views, the computation in the background - was carried out by an AI coding agent,
directed by the author. The author chose the method (bottom-up through the dependency map, one unit at a time, tests
before every edit) and decided the questions the agent brought up unit by unit: what an interface becomes, which
behaviour is a bug, what stays parked. `refactor/` is the agent's working record of that run: each unit's plan and
report, the measurements before and after, the defects found in the old code, and what the agent itself broke and
repaired on the way - a frame-time regression among them.

![The Sun with the field lines of the PFSS solution of Carrington rotation 2066](documentation/images/scene2_solution.png)

*Scene 2 as it starts once a solution is computed: the Sun with the PFSS solution of Carrington rotation 2066 - open
field lines traced from the source surface in red and blue by polarity, closed ones from the photosphere in cyan,
the source surface's polarity and the photosphere's open field in the overlay. Magnetogram courtesy of SOHO/MDI
consortium (SOHO is a project of international cooperation between ESA and NASA). Rendered headless with
`tools/perf/`.*

![A cube turning in every basic plane of 3D, 4D and 5D space](documentation/images/scene1_demo.png)

*Scene 1 as it starts: a cube turning in each basic plane of its space - the 3 of 3D, the 6 of 4D, the 10 of 5D, the
higher ones projected into 3D.*

## Setup

Linux, GCC 13 or newer (C++23), GNU make. From a fresh clone:

```sh
./setup.sh                          # packages, downloads, build - and the demo's PFSS solution, if you want it now
cd bin && ./hyperpac
```

`setup.sh` checks the compiler and the libraries and names what is missing; with apt (Debian, Ubuntu), pacman (Arch)
or dnf (Fedora) it offers to install it, through `sudo`. It then fetches what the repository does not redistribute -
NASA NAIF's CSPICE toolkit, the SPICE kernels, the planet textures and SOHO/MDI's magnetogram of Carrington rotation
2066, about 250 MB -, builds `bin/hyperpac`, and offers to compute the PFSS solution of that magnetogram (15 minutes
with CUDA; without, it advises against it). Run again, it keeps what is there. `./setup.sh --help` lists its options:
`--yes` installs without asking, `--no-install` only names the packages, `--compute` / `--no-compute`, `--check` runs
the tests, `CUDA=0` builds without CUDA.

### By hand

The packages on Debian/Ubuntu (Arch and Fedora have the same libraries; `setup.sh` knows their names):

```sh
sudo apt install build-essential libglfw3-dev libglew-dev libglu1-mesa-dev libx11-dev libxrandr-dev libxi-dev \
    libxinerama-dev libxcursor-dev libxxf86vm-dev libfreetype-dev libfreeimage-dev libcfitsio-dev libfftw3-dev \
    libgsl-dev libbullet-dev libassimp-dev libboost-dev libgtest-dev
tools/fetch_external.sh demo        # CSPICE, SPICE kernels, planet textures, SOHO/MDI's map of rotation 2066
make -j"$(nproc)"                   # bin/hyperpac - with the CUDA solvers if nvcc is found, without them if not
make CUDA=0 -j"$(nproc)"            # without CUDA in any case; CUDA=1 insists on it (CUDA from /opt/cuda)
```

The build's last lines say which it was - *built WITH CUDA* or *WITHOUT CUDA* -, and so does the program when it
starts: with CUDA the PFSS solver runs on the GPU, without it on the CPU.

GLFW 3.4 or newer is needed for the tests' headless GL context (GLFW's null platform); with an older one the GL
tests skip. The build is `-O0` with debug information, as the project has always been built.

## Running

```sh
cd bin && ./hyperpac                # runs from bin/: data is ../data, configuration ../config
./hyperpac --scene 1                # another scene first: here the turning 3D/4D/5D cubes
./hyperpac --compute                # compute the PFSS solution without a window, then end
./hyperpac --help
```

Four scenes; the solar system (2) shows first. **The first time it has no PFSS solution to show** and says so:
**X** computes one from the downloaded magnetogram while the program stays usable - a progress bar shows the step,
its share and the time left. It takes about 15 minutes a map in a build with CUDA (measured on a laptop's GeForce
MX550). **Without CUDA it takes a very long time, possibly several hours a map**: the solver runs on the CPU there,
in a build that is `-O0` - the build's last line, the program's start and the scene's notice warn of it. Quitting
stops the computation where it can leave off; what is
finished is kept, and the next **X** (or `--compute`) goes on from there. When it is done - and at every later
start - the scene shows the Sun close up with its field lines. Each scene has a start view; **Home** returns to it.

The program opens with a welcome that lists the basic keys: any key or click closes it, **H** shows it again.

| key | does |
| --- | --- |
| **F1** | the application menu: pick a scene with its digit, **D** shows or hides it |
| **Alt + 0-3** | show that scene alone; **Alt + Shift + digit** stacks it over the others |
| **Tab** | hands the camera to the mouse (it turns with it) or frees the mouse again; free at the start |
| **Home** | the scene's start view (scenes 1 and 2) |
| **W A S D**, **Space**, **Ctrl** | move the camera; **Q** / **E** roll it; the wheel zooms |
| **F11** / **Shift + F11** | maximize / full screen; the window can be resized by its edges |
| **H** | the welcome with the basic keys |
| **Esc** | end |
| scene 0: **Enter** | start a game of the maze chase in the hyperbolic plane |
| scene 0: **arrows** or **W A S D** | steer by the screen; the way is kept until the maze lets it be taken |
| scene 0: **P**, **V**, **G**, **T** | pause; follow the player or show the whole maze; the tiling under the floor; the first test figures |
| scene 0: **+** / **-**, the wheel, **Home** | zoom out to see the distant regions, back in; the closest view, the one at the start |
| scene 2: **X** | compute the PFSS solutions of the maps in `data/PFSS/input/`, in the background; they are loaded when done |
| scene 2: **I** | load the solutions computed so far (the start does that too) |
| scene 2: **F10** / **F11** | the field lines traced from the source surface / from the photosphere |
| scene 2: **P**, **Insert** / **Delete** | let time run or stop it; faster / slower |
| **F2** | the 2D overlay: the frame rate in the top right corner, and scene 2's maps |
| scene 3: **Page Up** | the Delaunay triangulation's next points |

`documentation/data.md` says what the program reads, where to get it, and which magnetograms it understands (WSO,
GONG, KPVT, SOHO/MDI, SDO/HMI).

## Tests

```sh
make check            # 97 GoogleTest binaries, about 1810 tests; GL tests in a headless EGL context
make check-asan       # the same under AddressSanitizer, LeakSanitizer and UndefinedBehaviorSanitizer
```

Tests that need data the repository does not ship skip and say so; `make CUDA=0 check` leaves out the five test
binaries that call the CUDA runtime. `tests/README.md` describes the conventions. `tools/perf/` runs the program
without a display: screenshots read back from the framebuffer, and frame-time A/B comparisons between commits.

## Repository

| | |
| --- | --- |
| `engine/` | the engine: math, images, scene graph, cameras and shaders, menus, the main loop |
| `src/` | the solar physics: grids, PFSS model and solvers, field lines and mappings, instruments, triangulation |
| `main.cpp` | the program's entry point (and its parked programs) |
| `tests/` | the GoogleTest suites, one per unit |
| `extern/` | `hcCore`, the base hyperpac shares with other projects (a release of its own repository: constants, tools, a logging sink, time, containers, graph, CSP); bundled third-party code (SOIL, Triangle); CSPICE is fetched into it |
| `tools/` | dependency map and Makefile dependency generators, data fetcher, perf tools |
| `refactor/` | the refactoring record |
| `documentation/` | the Doxyfile (`make doc` writes the pages into `documentation/html`), `data.md`, images |

## Third-party code and data

`THIRD_PARTY.md` lists everything the author did not make - bundled code, linked libraries, fonts, images, data -
with its terms, the credit it asks for, and how the repository handles it. Two linked libraries, FFTW and GSL, are
GPL: no binaries are distributed.

## Contributing

Bug reports and questions are welcome as issues; pull requests are not taken in - `CONTRIBUTING.md` says why.

## Licence

Copyright (C) 2010-2026 Dr. Martin A. Kruse.

hyperpac is free software: you can redistribute it and/or modify it under the terms of the GNU General Public
License as published by the Free Software Foundation, either version 3 of the License, or (at your option) any later
version. It is distributed in the hope that it will be useful, but WITHOUT ANY WARRANTY; without even the implied
warranty of MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE. The licence's text is in `LICENSE`.

`extern/hcCore`, the author's base library, is a project of its own under the MIT licence. The bundled third-party
code keeps its own terms, as `THIRD_PARTY.md` lists: SOIL (`extern/soil/`, public domain),
the Roboto font (Apache-2.0), and Triangle (`extern/triangle/`), which is *not* under the GPL - free for private,
research and institutional use, its distribution in a commercial system only by arrangement with its author.
