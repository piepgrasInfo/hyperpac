# Refactoring plan: engine/hcSSObjects

Files: `engine/hcSSObjects.h`, `engine/hcSSObjects.cpp`. Classes: hcSSobject, hcPlanet.
Snapshot `before` taken 2026-10-02T01:52:58 @ 74babb0.

| | before |
| --- | ---: |
| audit score (high / medium / low) | 53 (1 / 12 / 24) |
| public members documented | 27 / 50 |
| compiler warnings in the target files | 37 |
| clang-tidy diagnostics | 111 |
| doxygen warnings | 51 |
| tests referencing the unit | none |

Call sites (`usages.py`): 10 files outside the unit.
- **Live:** hcStarSystem makes the ten bodies as `hcPlanet`s (sun to Pluto) and owns them through `appendObject`;
  their textures through `addTexture`; `update()` every frame places, scales and turns them.
- **Live:** hcDSpacecraft derives from hcSSobject (Ulysses in scene 2): the 4-argument constructor, `update`,
  `radius` in its `appendModel`.
- **Live (scene 1's field):** HelioMagfield derives from hcPlanet and assigns itself a new "Sun_h"
  (`hcPlanet::operator=(hcPlanet(...))`), then `update` and `addTexture`; DPFSSsolution holds an `hcPlanet&`.
- **Parked:** DEUVdata (src/euv) derives from hcPlanet and calls `hcPlanet::init(...)` itself; nothing outside
  euv.cpp makes one. `plotParkerSpiral` has no caller.

## Findings that decide the plan

Confirmed by a probe under ASan where marked.
- **SO1** hcPlanet's copy constructor copies the hcSSobject part but not `rotAxis`: a copied Uranus turns about the
  default axis, the pole at the vernal equinox, once an hour (probe). The assignment copies it. Latent: the live
  code assigns, it does not copy.
- **SO2** `char name[1000]` written with `sprintf("%s")`: a name of 1000 characters or more overflows it (probe:
  stack-buffer-overflow in `setName`). Latent: the names are short.
- **SO3** `update()` with a camera divides by the radius: a body of radius 0 gets NaN in its model and coordinate
  system transformations (probe). Latent: every live body has a radius.
- **SO4** `setActiveTexture(id)` reads `texContainer.occupied[id]` without checking `id` against the container: past
  it, undefined (probe: the checked build aborts). Also `compoundFragments[0]` unchecked there. Latent: the live
  ids come from `addTexture`.
- **SO5** `hcPlanet::plotTrajectory` is hcOrbit's `createDrawableOrbit`, written out again: the same 100 points,
  closed, colour and scale. For a body without motion (the Sun, Sun_h, the EUV spheres) it converts the infinite
  period to int128, which is OR3's undefined behaviour, at every start, for a line of 101 points at the origin.
- **SO6** `update()` prints "ERROR!" every frame for an empty model, orbit-line or coordinate-system slot: a
  spacecraft without trajectory points, every frame.
- **Two-phase:** `initNULL()`, `clear()` and `init()` are public. The hcPlanet constructor runs `init` twice over
  (its base's, then its own, each clearing). euv.cpp calls `hcPlanet::init`; HelioMagfield re-makes itself by
  assignment instead.
- **Declared, never defined:** `getMass()`, `getRadius()`. **Never read:** the `orientation` member.
- The rest (`before/audit.md`, 37 warnings): `new` handed to the compound (its API takes ownership of `new`'d
  objects), `sprintf`, `printf("ERROR! ...")` to stdout, NULL, commented-out code, the class comment written as a
  trailing one (`/*!<`), docs 27/50.

## Decided at the gate (2026-10-02)

- **Fixed, each its own commit and test:** SO1 (the copy's axis), SO2 (the name, as a std::string), SO3 (radius 0:
  scaled by drawScale alone), SO4 (the texture id and the model checked).
- **SO5/SO6:** the orbit line is hcOrbit's `createDrawableOrbit`: the same line for moving bodies, none for a body
  without motion; the orbit slot is optional and `update()` silent about it.
- **Constructors only:** `initNULL()`, `clear()` and `init()` go. euv.cpp's one call becomes an assignment of a new
  hcPlanet, as HelioMagfield does.
- **The Parker spiral: refactor both.** `plotParkerSpiral` kept and cleaned. The commented-out variant for the Sun's
  differential rotation is restored as a parameter (`parkerBackmapHAE_c`'s last argument).
- **And, beyond this unit, the deferred findings of the two units before it, as their pages propose:**
  - OR5: the obliquity of the ecliptic from hcConstants, and every other ecliptic computation on the same
    constants;
  - OR1/OR2, OR3, OR6 (hcOrbit);
  - TR6 and TR14 (hcTrajectory).

  These come first, since this unit builds on hcOrbit; each is its own commit with its test failing first.

## Decided after the characterization tests (2026-10-02)

- **SO7, fixed:** `update()` scaled the position to the drawing only when given a camera. Without one, the model
  was scaled by drawScale but translated by the position in metres. The live code always passes the camera; the
  fix changes nothing live.
- Found while writing the tests, not a bug: `addTexture(hcTextureStruct&)` hands the texture to the container,
  which deletes it, so it must come from `new`. Pass E documents it.
