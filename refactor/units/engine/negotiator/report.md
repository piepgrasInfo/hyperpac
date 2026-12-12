# Refactored: engine/negotiator - round two, the unit dissolved

Round one (2026-09-25, `round1-report.md`): the bugs, the dead code and the duplicated contour map, in place; the
engine-state object deferred as a design decision. Round two (2026-10-12) is that object. The plan is `plan.md`.

## engine/negotiator - before → after

| | before (round two) | after |
| --- | ---: | ---: |
| the pair | engine/negotiator.{h,cpp}, 41 includers | **gone** |
| audit score (high / medium / low) | 16 (0 / 4 / 8) | - (the parts in their units) |
| compiler warnings in the pair, strict set | 28 | 0 in every pair its code went to |
| clang-tidy diagnostics | 270 | - |
| public members documented | 0 / 2 (no `\file`: Doxygen saw none of its globals) | every moved member documented; doxygen 0 in each pair |
| tests | tests/test_negotiator.cpp, 8 | moved with their subjects; test_hcWindowState and test_glDebug new |

before: `before/` at 4f7b769. There is no after-snapshot of the pair: it no longer exists. The pairs its parts went to
were checked one by one (`tu.py check --werror`, `doxy_check.py`), below.

## Where each part went

| part | before | now |
| --- | --- | --- |
| the window's size and shape | six reference globals into the global engine (main.cpp), the pixel scales set by initGlobals() | **engine/hcWindowState** (new): one value type, the engine's current (hcEngine::state, made current at its start), windowState() reaching it - the program's defaults (1024 x 1024, aspect 1, scales 512) before an engine runs and in the tests |
| the relative/pixel conversions | free functions over the globals | hcWindowState's members |
| the engine | a global made during static initialisation, its window opened before main() | made in main() |
| the standard light | one global every 3D scene pointed at, rewritten by every scene's init() | each hcScene3D its own (fix, `8459569`) |
| the standard camera | a global default camera | a default camera where a scene starts |
| origin3D, origin4D, drawScale | globals, drawScale const | constants in hcConstants |
| identity3D, identity2D, minusZdir, identityProjection4D, identityCamera4D | made by initGlobals(), zero before | identity2D local to its one user, minusZdir hcDVector3D's default (-z), identityCamera4D() in hcCamera; identity3D read nowhere - gone |
| mouseSensitivity, zoomSensitivity, speedConstant | set by initGlobals(), 0 before | hcCamera3D::mouseSensitivity (constexpr, 0.001f); the global zoomSensitivity was shadowed by hcCamera3D's own and speedConstant read nowhere - gone |
| initGlobals() | called by main() and nine tests | gone |
| checkOGLError, printAllUniforms + the GLSL type table (kept on request, round one) | here | **engine/glDebug** (new) |
| isBitSet, the byte-order helpers (kept on request) | here | hcTools |
| parkerBackmapping | here | solarRotation, beside the other Parker functions |
| createWSOlikeContourMap (parked) | here | hcImageFITS |
| the drawables' kinds (objectIdentifier) | here | textureContainer, their one user |
| debugTriang | here | the Delaunay unit |
| tests/support/globals.cpp | the window references for the tests | gone: nothing left to define |

## What changed, by pass

- **Gate** (`2730cce`'s plan): one window state with one accessor; the engine in main(); the header dissolved, each
  part home; each 3D scene its own light. Corrected on reading, told in the commits: the enum's home is
  textureContainer, not hcScene2D; the contour map is parked (its one declaration is commented out).
- **Tests** (`2730cce`): what initGlobals() set, the standard camera's projection (aspect 1, as the run logs show), the
  shared light - a scene made later reset the light of every scene, seen through the light's uniforms.
- **Fix** (`8459569`): each 3D scene is lit by a light of its own.
- **A** (`2d5a0ad`): engine/hcWindowState, the engine owning it, the twelve readers on windowState(), the tests' globals
  file gone. (`41502d8`): the engine made in main().
- **D** (`fffefc5`): the helpers home. (`67bf8e0`): the constants constant, the defaults where they are used,
  initGlobals() gone. (`74cf253`): the header gone, its 40 includers naming what they use, its tests moved, the moved
  code brought to the strict warning set - the contour map characterized first (a 4 x 4 map worked out by hand).

## API changes and the call sites updated

- `windowWidth`, `windowHeight`, `aspectRatio`, `framebufferWidth/Height`, `viewAspectRatio`, `widthPixelScale`,
  `heightPixelScale` → `windowState().width`, ... (camera, projection, menus, overlays, fragments, scenes,
  applications, the main loop, pfss and their tests).
- `getPixelWidth()` ... `getRelLength()` → `windowState().pixelWidth()` ... `relLength()`.
- `hcEngine::windowWidth` ... → `hcEngine::state`; `extern hcEngine hyperpac` gone.
- `stdCamera3D` → `hcCamera3D()`; `stdLight` gone; `identityCamera4D` → `identityCamera4D()`; `mouseSensitivity` →
  `hcCamera3D::mouseSensitivity`; `initGlobals()` gone.
- `#include "engine/negotiator.h"` → the headers each of 40 files uses.

## Behaviour changes (each one deliberate)

- **Each 3D scene its own light** (decided at the gate): a scene no longer resets another's, and a light given to one
  is not every scene's. The program's pictures are unchanged.
- **The window opens in main()**, not during static initialisation: "main: started" is printed before "engine
  started"; a failed start is reported from main() with the same status.
- **Before an engine runs - in the tests - the window has the program's defaults**, not zeros: the pixel scales 512,
  the mouse's sensitivity 0.001 (it was 0 there: the mouse did nothing), the 2D/4D identities the identity, -z the
  vector's default. The program saw these values all along (main() called initGlobals() first).
- **The contour map** reports a missing map on stderr (PRINTERR), and a mapNo other than 0 or 1 draws the coronal
  contours where it left its tables unset - folded into its strict-warnings rewrite rather than fixed as its own item
  (BUGS.md says so).

## Deliberately left, with reason

- **The window state is a global access point** (windowState()): one object instead of eight globals, as decided; a
  state passed to every consumer was the alternative not taken.
- **GL still reaches the scene graph**: hcDFragmentND.h includes engine/glDebug.h, because the fragments are GL objects
  (VAOs, buffers) and check GL's errors. What left the scene graph's include path is the engine's state, which is
  now GL-free.
- **The pixel scales do not follow a resize**: the overlays' textures keep the resolution they were made at, as before
  (documented in hcWindowState).
- **hcTools' four strict warnings** (`char2RGBA8`'s unpacking, `computationTimeEstimate`) are its own, recorded when it
  was done; hcCamera.cpp's three from hcVec/hcMatrix templates are there without the new code too.

## Verification

| check | result |
| --- | --- |
| `make -j16` | exit 0 |
| `make check` | **100** binaries (test_negotiator gone, test_hcWindowState and test_glDebug new), **2035** tests passed (2022 before the round: +3 characterization, +2 contour map, +4 glDebug, +4 from splitting the moved tests) |
| `make check-asan` | 100 binaries, **2008** passed, no report |
| `tu.py check --werror` | 0 in hcWindowState, glDebug, hcEngine, hcScene3D, hcCamera, solarRotation, hcImageFITS, textureContainer, delaunayTriangulationUtils, hcConstants, main.cpp (their other headers as before) |
| `doxy_check.py` | 0 in each of those pairs besides the Doxyfile's two notices |
| `genmakedeps.py --check` | up to date (hcWindowState.o and glDebug.o added, negotiator.o removed) |
| screens | scenes 2 and 3 and scene 2 with a solution byte-identical to the references; scene 1 the turning cubes (14,196 pixels, median 1 of 255); GL error 0 |
| the program's end | Escape through the shim at 6 s: exit 0 through the static destructors |
| frame time | A/B against 4f7b769 (60 s runs after two-minute cool-downs, medians): scene 2 58, 59 → 59, 58 fps; scene 1 98, 99 → 101, 96 - unchanged |

## Commits

`2730cce` plan and characterization, `8459569` own light, `2d5a0ad` the window state, `41502d8` the engine in main(),
`fffefc5` the helpers home, `67bf8e0` the constants, `74cf253` the header gone, `5fea1d2` glDebug tested.
