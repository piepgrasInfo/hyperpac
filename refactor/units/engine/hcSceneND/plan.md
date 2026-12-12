# Refactoring plan: engine/hcSceneND

Files: `engine/hcSceneND.h`. Classes: hcSceneND.
Snapshot `before` taken 2026-10-01T10:24:56 @ a2b7c5e.

| | before |
| --- | ---: |
| audit score (high / medium / low) | 35 (1 / 7 / 16) |
| public members documented | 13 / 17 |
| compiler warnings in the target files | 14 |
| clang-tidy diagnostics | 81 |
| doxygen warnings | 17 |
| tests referencing the unit | tests/test_hcDObjectND.cpp:81 |

Call sites: hcScene2D and hcScene3D derive from it (privately) and draw through its instance arrays; Overlay,
hcStarSystem, PFSS_visualization and VisMagfield derive from those; physicsWrapper (parked) takes pointers to the
arrays; DPFSSsolution keeps an object's `containingScene`. Header-only template, instantiated for <2, 5> and <3, 9>.

## Findings that decide the plan

- **T01** — only hcDObjectND's tests touch it: characterization tests through a scene that draws nothing.
- **SN1** `createNewInstanceSlots`: `oldInstanceOccupied[i] = instanceOccupied[i]` copies row i's pointer (true)
  where `instanceOccupied[slotNumber][i]` was meant: every old instance comes out occupied.
- **SN2** `appendInstance`: the free-instance search reads `instanceOccupied[k]` (rows, always non-null), and the
  new room is not added to `numFreeInstances`: the second instance overwrites the first.
- **SN3** the instance arrays are allocated for the set's first 256 slots; `hcSet::expand` grows the set alone —
  the 257th object writes past them (the header's own "WARNING").
- **SN4** `removeElement` (hcScene3D::removeObject; the star system's EUV images) leaves the slot's instances,
  flags and counters for the next object there; `numFreeInstances` underflows.
- **SN5** `template class hcSceneND<2, 5>; …` — explicit instantiation definitions in a header, defined again by
  every includer (the ODR; removed elsewhere before). No behaviour.
- The default world transformation is negotiator.h's global `identity3D` — for any dimension, and an identity only
  once the engine has started. A `#define` inside a function leaks into every includer. malloc/free and new/delete
  mixed for the arrays; `lightsources` a malloc'd array of one pointer.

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
| 1 | T01 | characterization tests; SN1–SN4 skipped | — | — | tests |
| 2 | gate | SN1/SN2, SN3 (`expand` overridden), SN4 (`removeElement` overridden) | as decided | — | fixes |
| 3 | S, SN5 | the explicit instantiations out; the default transformation an identity of the scene's dimension; constructors that construct | the default no longer depends on the engine having started | — | A |
| 4 | M | the arrays' allocation one way (`new[]`), types kept as decided | preserved | — | B |
| 5 | C, L, D | warnings, the macro a constant, docs | — | — | C–E |
| 6 | — | contract | — | — | F |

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
