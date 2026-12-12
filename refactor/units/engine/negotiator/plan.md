# Refactoring plan: engine/negotiator

Files: `engine/negotiator.h`, `engine/negotiator.cpp`. Classes: glsl_type_set.
Snapshot `before` taken 2026-10-12T13:53:29 @ 4f7b769 (dirty tree: 20 files).

| | before |
| --- | ---: |
| audit score (high / medium / low) | 16 (0 / 4 / 8) |
| public members documented | 0 / 2 |
| compiler warnings in the target files | 28 |
| clang-tidy diagnostics | 270 |
| doxygen warnings | 2 |
| tests referencing the unit | tests/test_DMagline.cpp:12, tests/test_DPFSSsolution.cpp:14, tests/test_delaunayVertex.cpp:10, tests/test_hcCamera.cpp:14, tests/test_hcDFragment2D.cpp:19, tests/test_hcDFragment5D.cpp:16, tests/test_hcMenu.cpp:19, tests/test_hcProjection.cpp:15, tests/test_interpMagField.cpp:16, tests/test_negotiator.cpp:13, tests/test_overlay.cpp:16, tests/test_textureContainer.cpp:16, tests/test_visMagfield.cpp:15, tests/support/globals.cpp:7 |

Call sites: **41 files include the header**; what they use, by kind:

| kind | symbols | files using them (outside the pair, tests apart) |
| --- | --- | --- |
| window state (the engine changes it) | windowWidth/Height, aspectRatio, framebufferWidth/Height, viewAspectRatio (references into the global engine, main.cpp:44-49), widthPixelScale/heightPixelScale (set by initGlobals()), the pixel/relative conversions | hcCamera, hcProjection, drawfunc, hcMenu, application(.h/.cpp), hcScene3D, hcDFragment2D, overlay, pfss.cpp |
| constants | origin3D/4D, identity3D/2D, minusZdir, identityProjection4D, identityCamera4D (made in initGlobals()), drawScale | origin3D 7 files, drawScale 14, the rest 0-2 |
| defaults and tuning | stdCamera3D, stdLight (hcScene3D::init writes the shared light), mouseSensitivity, zoomSensitivity, speedConstant, debugTriang | hcScene3D, visMagfield, hcCamera, the Delaunay unit |
| helpers living here by accident | checkOGLError (8 files), printAllUniforms + the GLSL type table (kept on request, round 1), createWSOlikeContourMap (1), parkerBackmapping (1), isBitSet, the byte-order helpers (kept on request), pixPosToRelPos, the objectIdentifier enum (hcScene2D) | |

Round one (2026-09-25, `round1-plan.md`, `round1-report.md`): option B - the bugs, the dead code and the duplicated
contour map; the engine-state object (option A) deferred as a design decision. This plan is option A.

## What this unit is now

The engine's global state, reached through reference globals into a global engine that starts - opening a window - during
static initialisation (`main.cpp:43`); a function, initGlobals(), that every user must call before the pixel scales
are anything but 0 (nine tests do; interpMagField's divided by zero without it); constants made at run time; a light
every 3D scene shares and init() rewrites; and helpers that belong elsewhere. The GL headers reach the whole scene graph
through it.

## Findings that decide the plan

- **The global engine** (tidy: throwing-static-initialization; main.cpp's report): the window opens before main(); a
  failed start is reported by a static's constructor.
- **initGlobals()**: the pixel scales and the identity constants are 0 until it runs - an order dependency every
  caller and test has to know.
- **The shared standard light** (`hcScene3D.cpp:45-48`): init() writes stdLight's position and colour and every 3D
  scene points at it.
- **stdCamera3D's projection** reads aspectRatio during static initialisation - today 1.0 (the engine happens to be
  constructed first: no "not set" report in any run log).
- **Helpers by accident**: as the table.

## Answered at the gate (2026-10-12)

- **One object, one accessor**: an hcWindowState the engine owns and keeps current, windowState() reaching it, the
  program's defaults (1024 x 1024, aspect 1) before the engine starts and in tests; initGlobals() and the tests'
  globals file go.
- **The engine constructed in main()**.
- **The header dissolved**, each part to its home (the helpers kept in round one move with it).
- **Each 3D scene its own light**, same values.

## Plan (as proposed at the gate)

| # | Change | Behaviour | API / call sites | Pass |
| --- | --- | --- | --- | --- |
| 1 | characterization: what reads the window state, the defaults the program starts with (1024 x 1024, aspect 1, scales 512), the constants, the shared light | - | - | tests |
| 2 | the engine state: per the gate | preserved | per the gate | A |
| 3 | the engine made in main() | the window opens in main(); same status codes | main.cpp | A |
| 4 | the header dissolved: each part to its home | preserved | the 41 includers | D |
| 5 | each 3D scene its own default light | per the gate | hcScene3D | A |
| 6 | documentation of what remains, tests of the new contract | - | - | E/F |

Checked by: make check / check-asan, scene 1-3 frames and scene 2 with key I byte-identical, an A/B at the end (it
touches per-frame reads).

## Deferred, with reason

- The kept helpers (printAllUniforms and its table, the byte-order helpers) stay, as decided in round one; they move.
- `src/pfss.cpp` reading the pixel scales (PF12, open in pfss): it reads them through the window state afterwards; the
  science code's dependency on the screen is pfss's question.

## Corrected after the gate, on reading (told in the commits)

- The drawables' kinds (objectIdentifier) went to textureContainer, their only user, not to hcScene2D as said.
- The contour map has no live caller (its declaration in src/pfss.h is commented out): parked; it moved to imaging
  as decided and was characterized before its strict-warnings pass.
