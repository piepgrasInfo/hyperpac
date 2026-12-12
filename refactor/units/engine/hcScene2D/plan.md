# Refactoring plan: engine/hcScene2D

Files: `engine/hcScene2D.h`, `engine/hcScene2D.cpp`. Classes: hcScene2D.
Snapshot `before` taken 2026-10-01T10:24:59 @ a2b7c5e (dirty tree: 2 files).

| | before |
| --- | ---: |
| audit score (high / medium / low) | 23 (1 / 3 / 12) |
| public members documented | 11 / 11 |
| compiler warnings in the target files | 7 |
| clang-tidy diagnostics | 31 |
| doxygen warnings | 13 |
| tests referencing the unit | none |

Call sites: Overlay derives from it (every overlay and the menus), scene 0 (`test2Dapp`) holds one; drawfunc.h
names it. objectClicked has no caller (parked).

## Findings that decide the plan

- **T01** — no test: tests that draw, into a framebuffer of their own, with a shader of their own that has the 2D
  shader's uniforms; the composed transformation read back from the "transformation" uniform, the drawing from a
  pixel.
- **The order** `instance * TFfrag * TFmodel` (decided: `instance * TFmodel * TFfrag`).
- **2D visible** — `draw` never reads a fragment's `drawOptions.visible` (BUGS.md, from hcDrawOptions; decided
  after the gate: skipped, as in 3D).
- **objectClicked** (parked, decided: refactored) — prints the point in each object's space and returns true; its
  `hcDObject2D *objectHit` is taken by value, so it can hand nothing back.
- `frag.texturePointer == -1` compares a uint (never true); `clear()` empty; `init()` forwards; the error of a
  failed append printed twice (here and in the base).

## Decided at the gate (2026-10-01, one gate for hcSceneND, hcScene2D, hcScene3D)

- **Asked after it, for this unit:** a fragment whose `drawOptions.visible` is false is skipped, as in 3D.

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
