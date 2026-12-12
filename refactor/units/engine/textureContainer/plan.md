# Refactoring plan: engine/textureContainer

Files: `engine/textureContainer.h`, `engine/textureContainer.cpp`. Classes: `hcTextureStruct` (one texture: its texels
in memory and its GL texture) and `TextureContainer` (an owning `hcSetStorage` of them); the free function
`getTextureFromGPU`. Snapshot `before` taken 2026-09-28 @ 8dceedb. Level 5 (Rendering / GL), its last unit.

| | before |
| --- | ---: |
| audit score (high / medium / low) | 64 (1 / 16 / 27) |
| public members documented | 25 / 48 |
| compiler warnings in the target files | 50 |
| clang-tidy diagnostics | 144 |
| doxygen warnings | 48 |
| tests referencing the unit | none (`tests/support/globals.cpp` constructs one) |

Callers: every drawable object holds a `TextureContainer` (`hcDObjectND.h`); `addMonoTexture` (21), `rmTexture`
(13), `addTexFromFile` (5: `hcDObject3D`, `hcSSObjects`, `pfss`), `addTexture2D` (the overlay, PFSS labels,
`hcPlanet::addTexture`), `getTextureFrom` (2), `addFITSTexFromFile` (2: `hcSSObjects.cpp:430`, `pfss.cpp:970`),
`load` + `sphericalPadding` (`DPFSSsolution.cpp:290-296`: the photosphere's magnetogram as the Sun's texture).
**No caller:** `loadStdTex`, `setAlpha`, `transformGreyscale2color`, `addFITSTexFromFileConverted`,
`getTextureFromGPU`. Needs a GL context: tests in the headless one (`tests/support/headlessGL.h`), reading the
textures back from the GPU.

## Findings

- **S01/S07** — `hcTextureStruct` owns a `new[]` buffer and a GL texture by hand, `initNULL`/`init`/`clear`; its copy
  makes a new GL texture (correct, needs a context). `TextureContainer`'s copy, assignment, `initNULL` are empty
  shells over `hcSetStorage`.
- **M02** — `new[]`/`delete[]`, `new hcTextureStruct` handed to the owning set, SOIL's `free`.
- **L13** — `exit(1)` in `getTextureFrom`.
- **D01** — 23 of 48 public members undocumented.

| id | where | what |
| --- | --- | --- |
| TC1 | `h:93-100` | `initFITSTexture2D(img, false)` — a science texture (R32F) — stores `*reinterpret_cast<uint*>(&img(x, y))`: for the hcImageFITS images it is used with, the pixel is a double, so the texel is the double's low 32 bits, not its value as a float. The photosphere texture of the Sun (`DPFSSsolution.cpp:290`, `pfss.cpp:970`) is built this way. |
| TC2 | `cpp:305-357` | `sphericalPadding` reads each 4-byte texel of a science texture as an 8-byte double (`*reinterpret_cast<hcFloat*>(&texture_data[i])`): wrong values, and 4 bytes past the array at the last texel; the padding "colour" is read the same way from a 4-byte stack variable; a `new hcFloat` leaks per call. Used on the photosphere texture (`DPFSSsolution.cpp:296`). |
| TC3 | `cpp:163-195` | `load` does not check SOIL's result: a file that is not an image is dereferenced as null; an unsupported channel count returns without freeing SOIL's buffer. |
| TC4 | `cpp:391-396` | `setAlpha` rebuilds the image from texel `y + width + x`, not `y * width + x` — the wrong texels, one past the end for a 1-wide texture. No caller. |
| TC5 | `cpp:628-670` | `loadStdTex` writes pixel (1, 1) of a 1 × 1 image: out of range — since engine/hcImage's IM8 it throws. No caller. |
| TC6 | `cpp:605-616` | `addFITSTexFromFileConverted` loads without conversion — the same as `addFITSTexFromFile`. No caller. |
| TC7 | `cpp:583-590` | `addTexFromFile` ignores its `mipmap` argument. No caller passes one. |
| TC8 | `cpp:545-611` | failure paths: a texture that fails to load or append is leaked; `getTextureFrom` calls `exit(1)` when the append fails. |

## Plan

| # | Change | Behaviour | Pass |
| --- | --- | --- | --- |
| 1 | tests in the headless GL context: RGBA, mono, range textures on the GPU (read back), copies, the container's add/remove, science textures read back as floats, padding; the TCs skipped | — | tests |
| 2 | fixes as decided | changed | fix |
| 3 | `hcTextureStruct`: the texels a `std::vector<uint>`, the GL texture released by the destructor, rule of five kept (a copy is a new GL texture); `initNULL` gone; `TextureContainer`: rule of zero over `hcSetStorage` | preserved | A/B |
| 4 | const, casts (`reinterpret_cast` where the bits are meant), `nullptr` | preserved | C |
| 5 | errors through `PRINTERR`; commented-out code; includes | preserved | D |
| 6 | docs; F contract tests | — | E/F |

## Decisions (asked 2026-09-28, answered)

1. Fixed: TC3 (a file that is not an image), TC4 (`setAlpha`'s index), TC5 (`loadStdTex`'s pixel), TC8 (the
   failure paths' leaks, `getTextureFrom`'s `exit(1)`).
2. **Not fixed, as decided:** TC1 (the science texels' bits), TC2 (`sphericalPadding`'s reads — including the
   4-byte read past the array at the last texel), TC6, TC7. They go to BUGS.md, open; the tests do not pin the
   broken science paths, and the passes keep them computing exactly as now.
3. TC2, asked again after the tests showed it on every call, colour textures included (ASan: a stack-buffer
   overflow at `cpp:330`, an 8-byte leak): **kept, contained** — `tests/sanitizer.supp` names the leak; the
   instrumented runs of this unit leave the padding test out; BUGS.md records both.
