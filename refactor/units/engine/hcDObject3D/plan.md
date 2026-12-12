# Refactoring plan: engine/hcDObject3D

Files: `engine/hcDObject3D.h`, `engine/hcDObject3D.cpp`. Classes: hcDObject3D, hcDCompoundFragment3D, hcDCompoundObject3D.
Snapshot `before` taken 2026-09-29T18:52:53 @ b60cfd2.

| | before |
| --- | ---: |
| audit score (high / medium / low) | 89 (2 / 20 / 39) |
| public members documented | 24 / 67 |
| compiler warnings in the target files | 43 |
| clang-tidy diagnostics | 233 |
| doxygen warnings | 61 |
| tests referencing the unit | tests/test_flares.cpp:14 |

Call sites: the star system's planets, spacecraft, sun and field views are hcDCompoundObject3D
(`hcSSObjects`, `hcSpacecraft`, `DPFSSsolution`, `interpMagField`, `flares`, `euv`, `DMagMapping`); every 3D scene
object is an hcDObject3D (`hcScene3D` reads each one's `skeleton.active` while drawing); scene 1 wraps each shape
in one. Parked: the mesh pipeline — `loadMesh` is called only by `PFSS_visualization::loadAnimation`, reached only
from the commented-out PFSSanimation2 app (`application.cpp:844-1011`), and by the commented-out bulletWorld
(`:418-563`); `exportObj` only from those comments; `physObj` by `physicsWrapper` (bulletWorld's).

## Findings that decide the plan

**hcDObject3D**
- `TFmodel` is a public *reference member* named like the base's `TFmodel` and bound to it: every `obj.TFmodel`
  is the same matrix either way. It deletes the implicit assignment — the reason for the hand-written copies.
  Gone; rule of zero where the remaining members allow.
- **O3D1** `fragmentAt` `static_cast`s base fragments to `hcDFragment3D` (BUGS.md, UBSan at every star-system
  start; `test_hcStarSystem` skips a test under the sanitizers for it). hcDObjectND already has `fragmentAt`,
  returning `hcDFragmentND<3, 9> &`: removing hcDObject3D's makes it visible. Two call sites bind the old type
  (`hcScene3D.cpp:402`, `flares.cpp:429`); every other caller uses base members only.
- `init()`, `init(uint)`, `init(fragment)`, `clear()`, `initNULL()` forward to the base or do nothing; the default
  constructor's 16 slots (the base's default has none) stay.
- `numBones`, `numAnimations`, `animations` uninitialised; copies skip the skeleton, bones and animations ("TODO!!
  these objects are not considered in assignment op!"); `animations` (malloc + new) never freed — parked data.
- `lastOccSlot()` and `isOccupied()` wrap the base's; kept (callers outside use them), const.

**The parked mesh pipeline** (`loadMesh`, `initFromScene`, `loadMaterials`, `loadFragmentFromMesh`, `exportObj`)
- `exportObj`: `mNumVertices = numIndices` — the loops then read `numIndices` entries of `numVertices`-long arrays
  (a heap overflow for any indexed mesh); `free()` on `new[]` arrays (4 × `-Wmismatched-new-delete`), whose
  elements `delete [] meshes` (aiMesh's destructor) already freed; the model transformation written into the
  fragments' vertices in place (BUGS.md), normals translated (w = 1); the faces' indices not offset by the meshes
  before them; slots counted, then indexed as if without holes; `fopen` unchecked; `char filename2[100]`.
- `loadMesh` exits on a parse error; `loadMaterials` builds paths in `char[1000]` with `strcat`; `animations`
  leak; the fragment's rendering mode is its last face's.

**hcDCompoundFragment3D / hcDCompoundObject3D** (live: every planet and spacecraft)
- **C1** textures: `appendToCompound` copies the object's textures into the compound; `removeFromCompound` never
  takes them out ("TODO: here a texture is copied from object, but it is never deleted"), and the compound's
  assignment copies the other's textures, then appends each copied object — copying them again: duplicates, at
  every star-system start (`hcPlanet::operator=`).
- **C2** the texture map pairs the n-th occupied texture slot with n, not with the slot's number: wrong for an
  object whose textures have holes. Latent.
- **C3** `TFfrag_bu` is not freed when a fragment is appended again: a leak. Latent (no caller re-appends).
- **C4** `isVisible` on a fragment not appended dereferences a null `mapping` (after checking the object's slot 0,
  and `exit(1)` if empty). Latent.
- `update()` copies each fragment's draw options onto itself (the compound holds the same fragments): a no-op.
- The default constructor exits: deleted. `dump()` prints pointers with `%lX` (UB, `-Wformat`).

## Decided at the gate (2026-09-29)

- **O3D1 `fragmentAt`: deferred.** Asked for instead: a 2-page PDF explaining the problem and the proposed fix —
  `fragmentAt-downcast.pdf` (source `.tex`) in this directory. `fragmentAt` stays as it is in this refactoring; the
  BUGS.md entry stays open and points to the PDF. **Implemented** after level 6 at the user's request (2026-10-01,
  `a78d2be`), as proposed.
- **Fixed, each its own commit and test:** C1 (the compound's textures), C2 (the texture map by slot), C3
  (`TFfrag_bu` on a second append), C4 (`isVisible` of a fragment not appended).
- **The parked mesh pipeline: refactored and fixed** — `loadMesh`, `initFromScene`, `loadMaterials`,
  `loadFragmentFromMesh`, `exportObj` and the skeleton/animation data; tested by loading and exporting a small OBJ.
- **hcDObject4D: refactored**, as hcDObject2D, after this unit.

## Found while writing the tests (fixed with the decided ones, reported)

- **C5** `extractCompoundFrag` takes the wrapper out of the set and never deletes it: a leak per extraction (the
  wrapper, its backup transformations). A leak fix, no behaviour to decide.
- **L6** every loaded mesh is coloured by texture 0: the fragments keep `texturePointer` 0 and the materials'
  textures are added after them, `mMaterialIndex` never read. Part of the pipeline to fix.
- **E7** `exportObj` leaves out each fragment's `TFfrag` (a sphere of radius 0.5 is exported as a unit sphere).
  The rewrite exports `TFmodel * TFfrag`, the order `bakeTF()` uses; hcScene3D multiplies the other way round
  (BUGS.md, found in hcDFragment3D).

## Plan

| # | Findings | Change | Behaviour | API / call sites | Pass |
| --- | --- | --- | --- | --- | --- |
| 1 | T01 | characterization tests: objects (default, from a fragment, copies), compounds (append, remove, extract, bake, visibility, assignment, textures), fragmentAt | — | — | tests |
| 2 | gate | as decided | as decided | as decided | fixes |
| 3 | S01, S02, S07 | the reference member gone; rule of zero where it holds; forwarding `init`s, `clear`, `initNULL` gone; the compound fragment's default constructor deleted; `explicit` | preserved | none outside | A |
| 4 | M | owning pointers (`mapping`, `TFfrag_bu`, `object`, `animations`) → vector / unique_ptr as far as the storage decision allows | preserved | — | B |
| 5 | C | warnings 43 → 0, const | preserved | — | C |
| 6 | L | exits, `printf`, commented code, `%lX` | quieter | — | D |
| 7 | D | docs | — | — | E |
| 8 | — | contract | — | — | F |

Frame time: after the level (the user's decision, 2026-09-29).
