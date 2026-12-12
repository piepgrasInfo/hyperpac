# Refactoring plan: engine/hcImage

Files: `engine/hcImage.h`, `engine/hcImage.cpp`. Classes, base first: `hcImage<T>`; `hcImageRGBA`, `hcImageFloat`,
`hcImageVec3D`, `hcImageInt`, `hcImageBool`; `hcScribble`; `hcScribbleVertLine`, `hcScribbleDot`. Plus nine free
functions (`getMaxSinLat`, `bordertest`, `setBackgroundColor`, `insertSubimage`, `interpolateRectangularImage_orig`,
`createLogPlot`, `createOneSidedLogPlot`, and file-local `nearestPowerOfTwo`, `sortBubble`).
Snapshot `before` taken 2026-09-27T19:12:10 @ a2b4526. Level 4 (Imaging) of the dependency map, base of
`engine/hcImageFITS`.

| | before |
| --- | ---: |
| audit score (high / medium / low) | 138 (1 / 43 / 47) |
| public members documented | 63 / 123 |
| compiler warnings in the target files | 333 |
| clang-tidy diagnostics | 491 |
| doxygen warnings | 222 |
| tests referencing the unit | none (only `tests/support/globals.cpp` defines checkbox statics) |

Call sites (`usages.py`): 19 files outside the unit name `hcImage`/`hcImageRGBA` (hcMenu, overlay, fonthandler,
textureContainer, hcImageFITS, main, the magnetic-field code); `hcImageFloat` 5, `hcImageBool` 4, `hcScribble` 5,
`hcScribbleDot` 4, `hcScribbleVertLine` 1. **`hcImageVec3D` and `hcImageInt`: none.** The header is included by
`src/cuda_laplaceSolver.cu`: it must stay compilable by nvcc (C++17, no C++20 in the header).

Members with **no caller outside the pair** (parked, not dead): `extractSubimage` (both), `pushToArray`,
`magDiff`, `numNotBlackPixels`, `reldiffImage`, `diffImage`, `absMean`, `meanSquaredDiff`, `meanFilter`,
`medianFilter`, `createLogPlot`, `createOneSidedLogPlot`, `bordertest`; `interpolateRectangularImage_orig` is
used only by `interpolateRectangularImage`. Used from outside: `interpolateRectangularImage` (hcMenu — menu
images, checkboxes; scribbles), `loadFromArray`, `shiftXdirection`, `getMaxSinLat`, the three noise functions
(`synPhotMagfield`, `pfssSolution`), `getData` (hcMenu), `init`/`clear` (25 call sites: resize-and-zero, fill).

## Findings that decide the plan

- **M01 high** `h:33` `T *data` — confirmed. Owned, `new[]`/`delete[]` by hand; the copy uses `memcpy`, which is
  wrong for any `T` that is not trivially copyable. `std::unique_ptr<T[]>`, not `std::vector<T>`: `hcImage<bool>`
  needs addressable elements (`getData()`, `operator()` returning `T&`).
- **S01 medium** ×9 — confirmed: every class writes its own copy constructor, assignment and destructor, none
  owns anything beyond the base's buffer. The base gets the five (copy-and-swap, `noexcept` moves that leave the
  source empty — a defaulted move would leave its width and height behind); every derived class, rule of zero.
- **S07 medium** ×9 — confirmed: `initNULL()`/`init()`/`clear()`. `initNULL` goes (internal only). `init(w, h)`
  and `clear()` stay public: 25 callers use them as "reallocate, zeroed" and "empty"; the constructors delegate.
- **M02 medium** ×2, **M03** ×1 — confirmed: the interpolation's four temporary buffers, `shiftXdirection`'s,
  `pushToArray`'s returned array, SOIL's `free()`. `std::vector` / a `unique_ptr` with SOIL's deleter.
- **M05 medium** — 14 C-style casts: `static_cast`, several of them useless.
- **C01 medium** — `getData`: confirmed (a `const` overload); `absMean`: confirmed; **`meanFilter`,
  `medianFilter`: dismissed** — both assign to `*this` at the end.
- **D01/D04 medium** — confirmed: no `\file`, no class blocks, 60 of 123 public members undocumented.
- **Read, not audited:**
  - the free-function declarations `h:584–602` sit **after the include guard's `#endif`**;
  - `bordertest`, `medianFilter`: variable-length arrays (a GCC extension);
  - a `#define max($1, $2)` in the middle of the source, with `$` identifiers;
  - `load`/`save` in the base return `true` doing nothing;
  - errors go through `printf`/`cerr` — the project's `PRINTERR`;
  - `hcScribbleVertLine`/`hcScribbleDot::clear()` override `hcScribble::clear()` with a no-op (nobody calls
    either from outside; rule of zero removes them).

### Bugs found while reading (each its own item, test first — the gate decides)

| id | where | what |
| --- | --- | --- |
| IM1 | `cpp:182`, `cpp:606` | `interpolateRectangularImage` and `_orig`: when rounding the input to a power of two already brings the scale below 2, the halving loop never runs — the data is not replaced but the scale factors are recomputed for the rounded size. 90 → 45 pixels reads only the left 64 columns. |
| IM2 | `cpp:1121-1146` | `meanFilter` divides by `(w+1)²` but sums `(2⌊w/2⌋+1)²` pixels: for an odd window (the usual kind) the mean is too small — 9 pixels over 16 for w = 3. |
| IM3 | `cpp:1171-1201` | `medianFilter`: the same miscount, so for an odd window 7 uninitialised values are sorted in with the 9 real ones; and the median is picked the wrong way round — two elements averaged for an odd count, one for an even count. |
| IM4 | `cpp:374, 408` | `createLogPlot`/`createOneSidedLogPlot` convert floats up to 256 to `char`: undefined; at saturation (value 1) red comes out 0 instead of 255. |
| IM5 | `h:389-391` | `extractSubimage(x, y, w, h)` checks bounds against its own `w`/`h`, which shadow the image's — reads outside the image, or skips pixels inside it. |
| IM6 | `cpp:1392-1406` | `hcScribble::operator=` sets `original = other` — the scaled scribble, not `other.original` — and leaves `canvas`, `relPosX/Y`, `canvasOrig` behind. |
| IM7 | `cpp:1031-1047`, `h:66-69` | `hcImageFloat::save/load` print "Not implemented yet!" and return `true`; the base's `load`/`save` return `true` doing nothing. |
| IM8 | `h:331-355` | `operator()`/`content()` out of range print and return `data[0]` — which on an empty image dereferences null. |
| IM9 | `h:400`, `cpp:563` | found by the tests: `extractSubimage(x, y, image)` and `hcImageRGBA::setBackgroundColor` compare an `int` position with an `unsigned` bound, so a region starting left of or above the image does nothing at all. |
| IM10 | `cpp:347`, `cpp:785` | found by the tests: the interpolated channels are truncated, not rounded — 16 → 45 px turns alpha 255 into 254, 90 → 2 turns 30 into 29. |
| IM11 | `cpp:807-814` | found reading `save` for the round-trip test: the `RGBQUAD`'s alpha byte is never set, so saved 32-bit BMPs carry uninitialised memory there. |
| IM12 | `cpp:316-322` (`_orig`) | found fixing IM10: `interpolateRectangularImage_orig` reads a pixel's right and lower neighbours only while they exist and leaves them black at the last column and row, where the bilinear weights still use them — an upscale darkens the right and bottom edges (16 → 45: to about two thirds); the power-of-two rounding is such an upscale for sizes like 100 → 128. |
| IM13 | `cpp:834-835` (`load`) | found by the load test (15 s): when SOIL cannot decode a file, `load` calls `init()` with the width and height SOIL never set — whatever the stack held (4 billion × 32765 in the test). |
| IM14 | `cpp:156-158`, `cpp:590-595` | found checking the after-snapshot: the alpha blend both `insertSubimage`s share truncates as the interpolation did (IM10) — a colour drawn over itself loses a unit for 687 of the 65 536 (alpha, value) pairs (alpha 65 over grey 24 gives 23), and 49 % of all blends come out a unit darker than rounded. |

## Plan

| # | Findings | Change | Behaviour | API / call sites | Pass |
| --- | --- | --- | --- | --- | --- |
| 1 | T01 | characterization tests for all nine classes and the free functions; run green plain and under ASan/UBSan; the bugs pinned as they are, then as fixed | — | — | tests |
| 2 | IM1–IM13 | as the gate decides, each its own commit with its test | changed (decided) | none | fix |
| 3 | M01, S01, S07 | base: `unique_ptr<T[]>`, default member initializers, the five; `initNULL` gone; derived and scribbles: rule of zero, delegating constructors, `using` for the base `init` | preserved | none (`initNULL` had no outside caller) | A |
| 4 | M02, M03, VLAs | vectors for the temporaries, `pushToArray`, `shiftXdirection`; SOIL's buffer owned; VLAs gone; `NULL` → `nullptr` | preserved | `pushToArray` (parked) returns its copy | B |
| 5 | C01, M05 | `const` members and parameters (`meanSquaredDiff`, `magDiff`, `insertSubimage`'s source, the free functions' inputs), `getData() const`, `[[nodiscard]]`; casts made visible; tidy's const pass | preserved | const added only | C |
| 6 | cleanup | declarations inside the guard; `\#define max` → `std::max`; `printf`/`cerr` errors → `PRINTERR`; `nearestPowerOfTwo`, `sortBubble` file-local (`std::sort`); SOIL and FreeImage included by the source only; C headers → C++ headers | preserved | none | D |
| 7 | D01, D04 | `\file`, class blocks (row-major, origin, ownership, value type), every public member | — | — | E |
| 8 | — | contract tests: `static_assert`s (moves `noexcept`), moved-from images are empty, self-assignment | — | — | F |

## Behaviour changes proposed

- IM1–IM8 fixed, subject to the gate; IM8 either throws `std::out_of_range` (as `hcSortedList::operator[]`) or
  keeps reporting without the null dereference.
- IM9–IM13, found on the way, asked as they came (decisions 5 and 6).
- IM14 (the blend's truncation): rounding, as IM10 did for the interpolation — asked after the run.

## Deferred, with reason

- `width`/`height` stay public if the gate says so (reading them is what 19 files do); the class documentation
  says they are changed only through `init()`.
- The float/`hcFloat` mix in `hcImageFloat` (`float` parameters and results on `double` pixels) — a numeric
  choice the magnetogram code depends on; documented, not changed.
- `hcImageFITS` (level 4's second unit) — its own run next.

## Decisions (asked 2026-09-27, answered)

1. Fix all of IM1–IM7, each its own commit with its own test.
2. IM8: `operator()`/`content()` throw `std::out_of_range`, as `hcSortedList::operator[]`.
3. The parked code is refactored with the rest; the commented-out `rescale()` (which calls a function that does
   not exist) is deleted.
4. `width`/`height` stay public, documented as changed only through `init()`/`clear()`.
5. IM9–IM11, found while writing the tests, asked separately: fix all three. IM7 covers `hcImageRGBA::save` too, which ignored `FreeImage_Save`'s result.
6. IM12 and IM13, found while fixing IM10 and by the load test, asked separately: fix both.
7. IM14, found checking the after-snapshot: pinned by a skipped test (`BlendingAColourOverItselfKeepsIt`),
   asked with engine/hcImageFITS's gate (2026-09-27): fix — rounded with `channel()`.

## Risks

- `interpolateRectangularImage` shapes every menu image and checkbox: tests pin exact pixel values before any
  edit, and IM1's fix is tested on both sides of the power-of-two boundary.
- nvcc compiles the header (C++17): the full build is the check, after every pass.
