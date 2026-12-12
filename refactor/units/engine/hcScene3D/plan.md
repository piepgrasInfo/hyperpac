# Refactoring plan: engine/hcScene3D

Files: `engine/hcScene3D.h`, `engine/hcScene3D.cpp`. Classes: hcScene3D.
Snapshot `before` taken 2026-10-01T10:25:03 @ a2b7c5e (dirty tree: 3 files).

| | before |
| --- | ---: |
| audit score (high / medium / low) | 59 (2 / 13 / 23) |
| public members documented | 9 / 18 |
| compiler warnings in the target files | 27 |
| clang-tidy diagnostics | 131 |
| doxygen warnings | 24 |
| tests referencing the unit | none |

Call sites: hcStarSystem, PFSS_visualization and VisMagfield derive from it (the star system: scene 2); scene 1
(`test3Dapp`) holds one. Parked: shadows (only bulletWorld, commented out, enabled them), physics (the constructor's
flag is ignored; bulletWorld stepped it), `appendInstance`.

## Findings that decide the plan

- **T01** — no test: tests that draw into a framebuffer of their own, with shaders that have the 3D shaders'
  uniforms, read back after the draw.
- **The order** `instance * TFfrag * TFmodel` (decided: `instance * TFmodel * TFfrag`).
- **Shadows** (parked, decided: fixed) — the depth pass sets `tf_DepthMVP` from `frag.TFfrag` alone (`TFmodel`
  assigned and overwritten: "TODO: something is not right here"), the lookup's `tf_DepthBiasMVP` from `TFmodel`
  alone: a shadow drawn where its object is not, whenever either is not the identity. `enableShadows` exits on an
  incomplete framebuffer. "what does this shit do?? breaks the program if deactivated": the shadow sampler on unit
  1, the colour sampler on 0 — two sampler types may not share a unit.
- **Physics** (parked, decided: fixed) — the constructor's `physicsEnabled` is ignored, init() forces it false;
  `stepPhysicalWorld` without physics dereferences a null world; `appendInstance` repeats the base's (with the
  SN2 bug) and makes the physics room twice ("TODO this seems to be done twice"). The wrapper keeps pointers the
  set's growth invalidates — physicsWrapper's unit (BUGS.md).
- **Per frame** — 100 `glGetUniformLocation` calls with `snprintf` and `memset` for bone uniforms nobody sets (the
  upload is commented out); the skeleton branch sets the same 0 either way.
- **Dead data** — `skeletalAnimated`, `bibo`, `bwbo`, `bibo_data`, `bwbo_data`: 128 entries allocated, freed, never
  read.
- `removeObject`'s "WARNING! … This messes up the instance stuff!" (fixed by SN4); `texturePointer == -1` (a uint);
  `#define`s inside functions.

## Decided at the gate (2026-10-01, one gate for hcSceneND, hcScene2D, hcScene3D)

- **hcSceneND, fixed, each its own commit and test:** SN1/SN2 (the instance flags: a row pointer copied where a
  flag was meant; the free-instance search reading rows), SN3 (the instance arrays grow with the set), SN4 (a
  removed object's slot reset).
- **The transformation order:** `instance * TFmodel * TFfrag` in hcScene2D and hcScene3D (model after fragment, as
  bakeTF and exportObj), confirmed by screenshots of scenes 0, 1 and 2.
- **The parked parts — refactored and fixed:** hcScene3D's shadow pass (one model-world transformation in both
  passes), physics hooks, the unused bone buffers gone; hcScene2D::objectClicked computing its hit; appendInstance.
- **The instance storage:** the public raw arrays kept (physicsWrapper takes pointers to them), fixed as above; the
  storage recorded as open, to go with physicsWrapper.

## Plan

| # | Findings | Change | Behaviour | API / call sites | Pass |
| --- | --- | --- | --- | --- | --- |
| 1 | T01 | characterization tests | — | — | tests |
| 2 |  |  | preserved |  | A |

## Behaviour changes proposed

- none / …

## Deferred, with reason

- …

## Questions for the user

- …

## Risks

- …
