# Refactored: engine/hcImage

## engine/hcImage — before → after

| | before | after |
| --- | ---: | ---: |
| audit score | 138 | 27 |
| high / medium / low | 1 / 43 / 47 | 0 / 7 / 13 |
| public members documented | 63 / 123 | 78 / 78 |
| compiler warnings (target files) | 333 | 0 |
| compiler warnings (other headers) | 0 | 0 |
| clang-tidy diagnostics | 491 | 107 |
| doxygen warnings | 222 | 2 |
| tests referencing the unit | 1 | 2 |

before: 2026-09-27T19:12:10 @ a2b4526
after: 2026-09-27T20:54:00 @ 37fb130 (dirty tree: 3 files)

### Audit findings by id

| id | before | after |
| --- | ---: | ---: |
| C01 | 2 | 2 |
| C03 | 2 | 0 |
| C05 | 4 | 4 |
| D01 | 18 | 0 |
| D02 | 1 | 0 |
| D04 | 1 | 0 |
| L01 | 1 | 1 |
| L03 | 1 | 0 |
| L04 | 2 | 1 |
| L05 | 1 | 0 |
| L06 | 5 | 0 |
| L08 | 1 | 0 |
| L09 | 1 | 0 |
| M01 | 1 | 0 |
| M02 | 2 | 0 |
| M03 | 2 | 0 |
| M04 | 2 | 0 |
| M05 | 2 | 0 |
| M08 | 6 | 5 |
| S01 | 9 | 0 |
| S04 | 10 | 0 |
| S06 | 5 | 1 |
| S07 | 9 | 5 |
| S08 | 2 | 0 |
| S09 | 2 | 2 |

### Compiler warnings in the target files: 68 fixed, 0 new, 0 unchanged

**fixed**
- `engine/hcImage.h:435` declaration of ‘height’ shadows a member of ‘hcImage<T>’ [-Wshadow]
- `engine/hcImage.h:435` declaration of ‘width’ shadows a member of ‘hcImage<T>’ [-Wshadow]
- `engine/hcImage.h:326` use of old-style cast to ‘void*’ [-Wold-style-cast]
- `engine/hcImage.h:425` use of old-style cast to ‘int’ [-Wold-style-cast]
- `engine/hcImage.cpp:47` ISO C++ forbids variable length array ‘dist2’ [-Wvla]
- `engine/hcImage.cpp:49` ISO C++ forbids variable length array ‘pos2’ [-Wvla]
- `engine/hcImage.cpp:51` ISO C++ forbids variable length array ‘size2’ [-Wvla]
- `engine/hcImage.cpp:53` ISO C++ forbids variable length array ‘res2’ [-Wvla]
- `engine/hcImage.cpp:53` unused variable ‘res2’ [-Wunused-variable]
- `engine/hcImage.cpp:1480` conversion from ‘double’ to ‘float’ may change value [-Wfloat-conversion]
- `engine/hcImage.cpp:785` conversion from ‘float’ to ‘unsigned char’ may change value [-Wfloat-conversion]
- `engine/hcImage.cpp:596` conversion from ‘uint’ {aka ‘unsigned int’} to ‘unsigned char’ may change value [-Wconversion]
- `engine/hcImage.cpp:168` use of old-style cast to ‘unsigned int’ [-Wold-style-cast]
- `engine/hcImage.cpp:1183` use of old-style cast to ‘int’ [-Wold-style-cast]
- `engine/hcImage.cpp:170` useless cast to type ‘int’ [-Wuseless-cast]
- `engine/hcImage.cpp:688` use of old-style cast to ‘float’ [-Wold-style-cast]
- `engine/hcImage.cpp:1480` conversion from ‘uint’ {aka ‘unsigned int’} to ‘float’ may change value [-Wconversion]
- `engine/hcImage.cpp:684` conversion from ‘double’ to ‘unsigned char’ may change value [-Wfloat-conversion]
- `engine/hcImage.cpp:1482` conversion from ‘double’ to ‘int’ may change value [-Wfloat-conversion]
- `engine/hcImage.cpp:1197` conversion to ‘uint’ {aka ‘unsigned int’} from ‘int’ may change the sign of the result [-Wsign-conversion]
- `engine/hcImage.cpp:321` this ‘if’ clause does not guard... [-Wmisleading-indentation]
- `engine/hcImage.cpp:408` conversion from ‘float’ to ‘char’ may change value [-Wfloat-conversion]
- `engine/hcImage.cpp:412` conversion to ‘unsigned char’ from ‘char’ may change the sign of the result [-Wsign-conversion]
- `engine/hcImage.cpp:431` base class ‘class hcImage<unsigned int>’ should be explicitly initialized in the copy constructor [-Wextra]
- `engine/hcImage.cpp:868` declaration of ‘height’ shadows a member of ‘hcImageRGBA’ [-Wshadow]
- `engine/hcImage.cpp:868` declaration of ‘width’ shadows a member of ‘hcImageRGBA’ [-Wshadow]
- `engine/hcImage.cpp:511` variable ‘count’ set but not used [-Wunused-but-set-variable=]
- `engine/hcImage.cpp:1188` comparison of integer expressions of different signedness: ‘int’ and ‘uint’ {aka ‘unsigned int’} [-Wsign-compare]
- `engine/hcImage.cpp:1004` conversion to ‘int’ from ‘uint’ {aka ‘unsigned int’} may change the sign of the result [-Wsign-conversion]
- `engine/hcImage.cpp:1188` conversion to ‘unsigned int’ from ‘int’ may change the sign of the result [-Wsign-conversion]
- `engine/hcImage.cpp:802` unused variable ‘inRowBytes’ [-Wunused-variable]
- `engine/hcImage.cpp:901` base class ‘class hcImage<double>’ should be explicitly initialized in the copy constructor [-Wextra]
- `engine/hcImage.cpp:1049` declaration of ‘height’ shadows a member of ‘hcImageFloat’ [-Wshadow]
- `engine/hcImage.cpp:1049` declaration of ‘width’ shadows a member of ‘hcImageFloat’ [-Wshadow]
- `engine/hcImage.cpp:1018` comparison of integer expressions of different signedness: ‘int’ and ‘const uint’ {aka ‘const unsigned int’} [-Wsign-compare]
- `engine/hcImage.cpp:1031` unused parameter ‘filename’ [-Wunused-parameter]
- `engine/hcImage.cpp:1113` unused variable ‘ind’ [-Wunused-variable]
- `engine/hcImage.cpp:1176` ISO C++ forbids variable length array ‘sortArray’ [-Wvla]
- `engine/hcImage.cpp:1237` base class ‘class hcImage<Vec3D>’ should be explicitly initialized in the copy constructor [-Wextra]
- `engine/hcImage.cpp:1264` declaration of ‘height’ shadows a member of ‘hcImageVec3D’ [-Wshadow]
- … +28 more

### clang-tidy by check

| check | before | after |
| --- | ---: | ---: |
| cppcoreguidelines-narrowing-conversions | 127 | 0 |
| cppcoreguidelines-avoid-magic-numbers | 77 | 33 |
| cppcoreguidelines-init-variables | 64 | 42 |
| misc-const-correctness | 91 | 11 |
| bugprone-derived-method-shadowing-base-method | 17 | 8 |
| cppcoreguidelines-owning-memory | 15 | 0 |
| cppcoreguidelines-explicit-virtual-functions,modernize-use-override | 14 | 0 |
| modernize-avoid-c-arrays | 9 | 4 |
| modernize-use-nullptr | 11 | 0 |
| cppcoreguidelines-special-member-functions | 9 | 1 |
| bugprone-implicit-widening-of-multiplication-result | 7 | 3 |
| bugprone-copy-constructor-init | 8 | 0 |
| cppcoreguidelines-pro-type-member-init | 5 | 0 |
| cppcoreguidelines-slicing | 1 | 4 |
| readability-non-const-parameter | 5 | 0 |
| readability-simplify-boolean-expr | 4 | 0 |
| clang-analyzer-core.uninitialized.Assign | 3 | 0 |
| clang-analyzer-optin.cplusplus.VirtualCall | 3 | 0 |
| misc-unused-parameters | 3 | 0 |
| google-build-using-namespace | 1 | 1 |
| clang-analyzer-core.CallAndMessage | 2 | 0 |
| bugprone-macro-parentheses | 2 | 0 |
| modernize-use-nodiscard | 2 | 0 |
| cppcoreguidelines-no-malloc | 2 | 0 |
| clang-analyzer-deadcode.DeadStores | 2 | 0 |
| clang-analyzer-core.UndefinedBinaryOperatorResult | 2 | 0 |
| modernize-use-using | 1 | 0 |
| cppcoreguidelines-macro-usage | 1 | 0 |
| clang-analyzer-security.ArrayBound | 1 | 0 |
| clang-analyzer-core.NonNullParamChecker | 1 | 0 |
| cppcoreguidelines-pro-bounds-array-to-pointer-decay | 1 | 0 |

### doxygen by category

| category | before | after |
| --- | ---: | ---: |
| config | 2 | 2 |
| incomplete | 127 | 0 |
| undocumented | 93 | 0 |

## What changed, by pass

Nine classes, base first: `hcImage<T>`; `hcImageRGBA`, `hcImageFloat`, `hcImageVec3D`, `hcImageInt`,
`hcImageBool`; `hcScribble`; `hcScribbleVertLine`, `hcScribbleDot`; plus the seven free functions. The
public-member count fell from 123 to 78 because the hand-written copies, assignments, destructors,
`initNULL()`s and the scribbles' `clear()`s are gone — all 78 that remain are documented.

- **tests** — 41 characterization tests on the unchanged code, green plain and under ASan/UBSan, with the
  defects as skipped tests (`8ad88c7`); no GL context needed (FreeImage saves, SOIL loads).
- **fixes** — IM1–IM13, thirteen commits, each with a test that fails without it (below).
- **A structure** — `hcImage<T>` owns its pixels in a `std::unique_ptr<T[]>` (not a vector: `hcImage<bool>`
  hands out `T&`/`T*`), with the five written out: a deep copy with `std::copy_n` (the `memcpy` was wrong
  for any `T` not trivially copyable), `noexcept` moves that leave the source 0 × 0, copy-and-swap. Every
  derived class and scribble is rule of zero: inherited or delegating constructors, `using` for the base's
  `init`; `hcScribble` got the constructor its `init()` was. The three `dump()`s declared and never
  defined are defined (`d4f6fbe`).
- **B memory** — the interpolation's six hand-managed buffers are vectors; SOIL's decoded image is owned
  with `SOIL_free_image_data`; the GSL generators come from one `seededGenerator()` that frees them; the
  VLAs of `bordertest` and `medianFilter` are vectors; `pushToArray(T **, uint &, uint &)` is `pixels()`
  (`5ec735a`).
- **C const** — `const` inputs and members, a `const getData()`, `[[nodiscard]]` on the queries; the 117
  conversions of the strict warning set (and 12 more in the header under `--werror`) spelled out;
  `hcImageRGBA::interpolateRectangularImage`, a 190-line copy of `_orig`, calls it; one `blend()`, one
  `neighbour()`, one `scaledSize()` (`132068b`). Checked bit for bit with a temporary hash over every
  numeric output of the unit, which caught `absMean` summing in `float` — restored to `double`.
- **D cleanup** — the free functions' declarations inside the include guard; errors through `PRINTERR`;
  the commented-out `rescale()` and three other remnants deleted, as decided; SOIL and FreeImage included by
  the source only; `using uint` (`cb8c59c`). `override` on the load/save overrides and the dump's "Widht"
  followed (`e567f53`), `index()`'s `[[nodiscard]]` and the SOIL marker as a `\todo` (`37fb130`).
- **E docs** — a `\file` block, class blocks (row-major, the RGBA rows bottom-up, ownership, the
  width/height invariant, thread-safety, the scribbles' coordinates and non-owned canvas), every public
  member and free function with its parameters, return and throws; doxygen 0 for the pair (`2807fa0`).
- **F tests** — the value-type contract: `static_assert`s (every kind moves `noexcept` and copies; a
  virtual destructor), a move takes the buffer itself and leaves an empty, reusable image, self-move,
  `swap`, `save()` through a base reference (`48eca45`). 66 tests.

## API changes and the call sites updated

- `initNULL()` removed everywhere, and the scribbles' `clear()` overrides — no caller outside the pair.
- `pushToArray(T **, uint &, uint &)` → `std::vector<T> pixels() const` — no caller.
- `const` added: `getData() const` (new overload), `extractSubimage` ×2, `absMean`, `meanSquaredDiff`,
  the sources of `magDiff` and `insertSubimage`, the input arrays of `loadFromArray` ×2 and the free
  functions. Callers compile unchanged.
- `hcScribble(double, double, double, hcImageRGBA *)` added; `init()` delegates to it.
- The header no longer includes `SOIL.h`, `FreeImage.h`, `<cstring>`, `<iostream>`: `engine/hcImageFITS.h`
  includes `FreeImage.h` (it uses `FREE_IMAGE_FILTER`), `engine/hcImageFITS.cpp` `<cstring>`; the Makefile's
  dependency lists regenerated (`cb8c59c`).
- `src/synPhotMagfield.cpp:767-773` (`cropPolesFromImage`) replaced the protected buffer with `init()`,
  `delete[]` and an assignment; it moves a `unique_ptr` in (`d4f6fbe`).

## Behaviour changes (each one deliberate)

- IM1–IM13, as decided (plan, decisions 1–6; `refactor/BUGS.md`, Fixed): the interpolation's scale band
  just over two (IM1), its rounding (IM10) and its edges (IM12) — every menu image and checkbox; the mean
  and median filters (IM2, IM3); the log plots' saturation (IM4); `extractSubimage` by value (IM5) and at
  negative positions, with `setBackgroundColor` (IM9) — a scribble at the canvas's edge is erased when it
  moves; a copied scribble (IM6); load/save report failure (IM7, IM13) and write the alpha (IM11); a pixel
  outside the image throws `std::out_of_range` (IM8).
- Images move now: `std::move` of an image leaves it 0 × 0 where it used to copy (the hand-written copy
  suppressed the implicit move). The only `std::move` of image data outside the pair is the new one in
  `cropPolesFromImage`.
- `shiftXdirection` on an empty image returns; it divided by zero.
- Error reports go to `PRINTERR` (stderr, with file and line) instead of `printf`/`cerr`; `reldiffImage`'s
  names itself, not `diffImage`; `hcScribble::dump` prints its signed positions with `%d`, the base's dump
  "Width".

## Deliberately left, with reason

- **IM14, fixed after the run** — `blend()` truncated: 687 of 65 536 (alpha, value) pairs changed a colour
  drawn over itself, 49 % of blends were a unit darker than rounded. Found checking the after-snapshot,
  pinned by a skipped test, asked with engine/hcImageFITS's gate and fixed with IM10's `channel()`
  (`BlendingAColourOverItselfKeepsIt`, 67 tests).
- **S07 ×5** (`init()`/`clear()` public): 25 callers use them as "resize, zeroed" and "empty"; every
  constructor constructs and an empty image is a valid state, so no two-phase initialisation remains.
- **S09** `hcImage` width/height public: decision 4, documented as changed only through `init()`, `clear()`
  and assignment. **S09** `hcScribble`'s ten public members: `engine/hcMenu.cpp:677` empties `canvasOrig`,
  `src/flares.cpp:113-114` and `src/interpMagField.cpp:720` set `newRelPosX/Y` to move a scribble —
  accessors are an API change for those units' runs.
- **S06** the noise functions are `virtual` without `override`: they are the first declarations;
  `src/synPhotMagfield.h:99-105` overrides them. The audit misreads it.
- **M08** raw pointers: `loadFromArray`'s array (length documented; `std::span` is C++20, and nvcc compiles
  the header as C++17 through `src/cuda_laplaceSolver.cu`); the scribbles' `target` (non-owning, nullable,
  documented).
- **C01** `getData`, `hcImageRGBA::insertSubimage`: false positives — the `const` overload exists; the
  blend writes `data` (`engine/hcImage.cpp:496`).
- **C05** `[[nodiscard]]` on the status `bool`s: `insertSubimage`, `loadFromArray` and `extractSubimage`
  always return `true`; `load`, `save` and the scribbles' `draw()` are called for effect outside the pair —
  marking them makes warnings in other units' files. For those units' runs.
- **L04** `bordertest`'s 17 `printf`s are what it is for — a diagnostic printer. **L01** `using namespace
  std` in the source: allowed (NOTES.md, conventions).
- **clang-tidy 107**: `init-variables` 42 (the `unsigned char r, g, b, a;` that `RGBA82char` fills on the
  next line); `avoid-magic-numbers` 33 (255, 0.5, the plots' 64/192 ramp — the colour arithmetic);
  `misc-const-correctness` 11 (inside `PRINTERR`, as in every unit); `derived-method-shadowing` 8 (each
  class's `dump()`, non-virtual, calls its base's); `avoid-c-arrays` 4 (`unique_ptr<T[]>`, decision M01);
  `slicing` 4 (the implicit derived assignments pass their base part to copy-and-swap's by-value
  parameter — nothing is lost: the image classes add no data, the scribble assigns its own members);
  `implicit-widening` 3 (`uint` sizes multiplied in `uint`: the API is `uint` throughout, and an image of
  2³² pixels is out of scope); `special-member-functions` 1 (one by-value `operator=` is both
  assignments); `using-namespace` 1.
- Also left: the `float`/`hcFloat` mix in `hcImageFloat` (a numeric choice the magnetogram code depends on);
  `getData()` (hcMenu hands the pixels to GL); the `_orig` name (the free function hcMenu does not call);
  `nearestPowerOfTwo`'s `1u << i` beyond 2³¹ (same scope as the widening).

## Verification

- full build: `make -j all test`, 0 errors; `track.py build` — 836 warnings in the whole build (900 at
  `refactor/build/2026-09-27T155340`: the 64 were hcImage's, 50 in the source and 14 in the header),
  `refactor/build/2026-09-27T205444`; nvcc compiles the header.
- the pair: `tu.py check --werror` 0 warnings; `doxy_check.py` 0 (the 2 left are the Doxyfile's config
  notices); `tools/genmakedeps.py --check` up to date.
- tests: `make check` — 33 binaries, all passed; `test_hcImage` 66 passed, 1 skipped (IM14).
- sanitizers: `make check-asan` — all 33 clean after pass F; `test_hcImage_asan` clean before the first
  edit and after the last. `make check-asan` instruments only the test code (found in engine/hcImageFITS's
  run, NOTES.md): the 67 tests were run again after IM14 with `hcImage.cpp` itself built with
  `-fsanitize=address,undefined` — clean.
- bit-identical: a temporary hash over every numeric output (both interpolations over 56 sizes, plots,
  blends, filters, noise, shifts, scribbles) matched after passes C, D and E; the file was never committed.

## Commits

- tests `8ad88c7` · plan `4322218`
- fixes: IM1 `8f05e44` · IM2 `90ee970` · IM3 `1cb98e0` · IM4 `cfe3f32` · IM5 `e3d0014` · IM9 `d6446d4` ·
  IM6 `641d062` · IM7 `292c8f5` · IM8 `9dd483b` · IM10 `065bbe6` · IM11 `6247487` · IM13 `54e48b9` ·
  IM12 `590dddf` · IM14 `3dee79a` (after the run)
- passes: A `d4f6fbe` · B `5ec735a` · C `132068b` · D `cb8c59c` · E `2807fa0` · `e567f53` · F `48eca45` ·
  `37fb130`
