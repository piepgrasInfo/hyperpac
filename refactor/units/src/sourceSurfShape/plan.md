# Refactoring plan: src/sourceSurfShape

Files: `src/sourceSurfShape.h`, `src/sourceSurfShape.cpp`. Classes: PFSS_surfaceShape, PFSS_ellipsoidShape, PFSS_sphericalShape.
Snapshot `before` taken 2026-10-04T14:28:08 @ 3219f75.

| | before |
| --- | ---: |
| audit score (high / medium / low) | 78 (2 / 18 / 32) |
| public members documented | 6 / 36 |
| compiler warnings in the target files | 20 |
| clang-tidy diagnostics | 1861 |
| doxygen warnings | 32 |
| tests referencing the unit | none |

Call sites: **parked, nearly all of it.** DPFSSsolution holds a `PFSS_surfaceShape dSurfaceShape` (`DPFSSsolution.h:73`)
that it never sets up - made and destroyed with each solution drawn, never computed; its copy constructor makes a new
one. The ellipsoid and the spherical shape are made nowhere; laplaceSolver.h only includes the header. So the marching
cubes never run in the program.

## Findings that decide the plan

Run in a scratch probe before the gate (a 9x22x45 grid, a headless GL context for the drawing).

- **SS1, the derived shapes are computed before their parameters are set** (`cpp:657-663`, `:729-733`): `init` calls the
  base's, which evaluates `isInside` over the grid and draws the lookup, then sets `a2, b2, c2` or `radius`. The
  spherical shape of 1.5 r_sol: 0 points inside for 3960; the ellipsoid (2, 2, 1.2 r_sol): 0 for 4770 - the shapes
  drawn are empty; `isInside` afterwards says 3960.
- **SS2, the spherical copy takes its own radius** (`cpp:704`, `this->radius = radius`): the copy's radius is what
  its storage held (-2.5e-98 for 1.04e9). The copies recompute the lookup in the base's copy, where `isInside` is the
  base's (false): a copy's lookup is empty.
- **SS3, copying a default shape dies** (`cpp:43-55`): the copy recomputes the lookup through a null grid. DPFSSsolution
  does not copy its shape, so nothing in the program does this.
- **SS4, an edge across the seam is drawn across the Sun** (`cpp:83-93`): a vertex is the mean of two points'
  spherical coordinates, so between phi = 6.14 and phi = 0 it lands at phi = 3.07 - the probe's at x = -0.92 for points
  at x = +0.92.
- **SS5, the normals are not the triangles'** (`cpp:529-551`, read): each normal is the cross product of three
  consecutive edge vertices, not of a triangle's (the triangles index the twelve through triTable), unused edges are
  zero vectors, and nothing is normalised. Lighting is off for the shape, so nothing shows it.
- **The vertex buffer is eight times too large** (`cpp:419`): numGridPoints x 96 records of 36 bytes - 1.84 GB on the
  35x87x175 grid - where 12 per cube are written. Pass B sizes it by the cubes; nothing it holds changes.
- **The console:** `init` prints three progress lines; every `dump` prints "TODO!".

**Structure:** initNULL/init/clear; raw `malloc`/`free` and `new[]`; a hand-written copy and assignment that recompute
instead of copying; `printf`; a 290-line function with its tables inside; a `/*°<` comment that is no doc comment.
20 warnings, 32 doxygen, 1861 clang-tidy diagnostics (the tables' magic numbers).

## Decided at the gate (2026-10-04)

- **Refactored, all of it**, though parked.
- **Fixed**, each its own commit with its test failing first: the shapes' parameters before their evaluation (SS1);
  the copies - the spherical radius, the lookup copied rather than recomputed, a default shape copyable (SS2, SS3);
  the seam's vertices and the triangles' normals (SS4, SS5); the console - init's progress lines out, dump() telling
  the shape (asked as "Console").

## Plan

| # | Findings | Change | Behaviour | API / call sites | Pass |
| --- | --- | --- | --- | --- | --- |
| 1 | T01 | characterization tests: the lookups, isInside, the copies, the seam, the drawing's size (headless GL) | - | - | tests |
| 2 | asked | the fixes chosen at the gate, each its own commit, test first | changed | - | fix |
| 3 | S01, S07 | rule of zero (the lookup a vector), constructors that construct, override | per the gate | pair only | A |
| 4 | M | vectors for the buffers, sized by the cubes | preserved | - | B |
| 5 | C | const | preserved | - | C |
| 6 | L | the tables out of the function (constexpr), printf, the commented copy | per the gate | - | D |
| 7 | D01 | the classes, the lookup's meaning, units | - | - | E |
| 8 | T | the contract | - | - | F |

## Questions for the user

- Refactor or go; which fixes - asked and decided.
