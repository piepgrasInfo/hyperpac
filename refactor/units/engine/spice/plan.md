# Refactoring plan: src/spice

Files: `src/spice.h`, `src/spice.cpp`. Classes: Spicer.
Snapshot `before` taken 2026-10-03T09:15:59 @ cd731e7.

| | before |
| --- | ---: |
| audit score (high / medium / low) | 22 (0 / 8 / 6) |
| public members documented | 7 / 14 |
| compiler warnings in the target files | 2 |
| clang-tidy diagnostics | 180 |
| doxygen warnings | 24 |
| tests referencing the unit | tests/test_hcCoordTransform.cpp:22, tests/test_hcOrbit.cpp:15, tests/test_hcStarSystem.cpp:15, tests/test_hcTrajectory.cpp:19, tests/support/globals.cpp:23 |

Call sites:
- `main()` calls `Spicer::initialize()`, which loads the kernels from `../data/kernels/` (relative to bin/);
- engine/math/hcCoordTransform reaches it through a global `Spicer spicer` (defined in main.cpp and
  tests/support/globals.cpp): 11 `transformFrame`, `getPos`, `getPosHAE_J2000` calls;
- engine/hcTrajectory makes a local `Spicer` and loads kernels itself;
- the tests of hcCoordTransform, hcTrajectory, hcOrbit and hcStarSystem initialise it; the kernels are in
  data/kernels.
These are two of the map's engine → src edges (Math → Observations, World → Observations).

## Findings that decide the plan

- **No state:** every member could be static. Yet it is used through objects, a global among them, and its copy
  assignment prints "Spicer::ass op not implemented!" with nothing to copy.
- **SP1, names cut silently** (`src/spice.cpp:78-92`): `getPos` copies the frame's name into `SpiceChar ref[15]`
  (`snprintf(ref, 15, ...)`, `:80-82`), the target's and observer's into 48-byte buffers (`WORD_SIZE`, `:86-92`).
  A frame name longer than 14 characters, or a body name longer than 47, reaches SPICE shortened, and SPICE then
  looks up another name, or none. `getHGCpos` does the same (`:114-125`). Today's names all fit: frames up to
  10 characters ("ECLIPJ2000"), bodies such as "EARTH" or a spacecraft's name. SPICE takes the strings as they
  are (`ConstSpiceChar *`), so the buffers can go.
- ~~**SP2, `getHGCpos` keeps its error to itself**~~ — **withdrawn after the gate, a misreading:** its error is
  reported, by SPICE's own error output and by `checkError()`'s message. It lacks only `getPos()`'s extra line
  naming the observer and frame. Checked with an unknown body.
- **Unused:** `getPosHAE_ofDate`, `getHGCpos`, `HAE2HGC`; `testfunc()`, SPICE's interactive tutorial program.
- **The rest:** three `#define`s (one unused), `sprintf` in the tutorial, non-const references to names, reports
  on `cerr`, no class documentation.

## Decided at the gate (2026-10-03)

- **Static members:** the class is not instantiated; callers write `Spicer::...`. The global `spicer` and its
  extern, and hcTrajectory's local, go.
- **Moved to engine/** (engine/spice.{h,cpp}): two engine → src edges closed.
- **SP1 and SP2 deferred**, to be read first (this plan, BUGS.md). SP1 was selected but asked to be deferred,
  taken as deferred: no behaviour change in this unit. SP2 was withdrawn after the gate (above).
- **Kept, refactored:** every unused part (nothing was selected to go).

## Plan

| # | Findings | Change | Behaviour | API / call sites | Pass |
| --- | --- | --- | --- | --- | --- |
| 1 | T | tests/test_spice.cpp: positions against known values, frame round trips, an unknown body reported, the kernels loaded | — | — | tests |
| 2 | S01, the decision | static members, not instantiable | the copy's message gone | hcCoordTransform 11, hcTrajectory 2, the globals | A |
| 3 | C | const references, `[[nodiscard]]` | preserved | — | C |
| 4 | M03, C04, L04, the place | to engine/; `#define`s typed or gone; PRINTERR; `snprintf` | preserved, SP1/SP2 kept | the includes, Makefile, the map | D |
| 5 | D | `\file`, the class, every member | — | — | E |
| 6 | T | the contract | — | — | F |

## Deferred, with reason

- **SP1:** as decided, BUGS.md. SP2 withdrawn.
- **The kernels' path relative to the working directory** (`initialize()`): the program's convention (bin/), as
  the font's (BUGS.md, project-wide).
