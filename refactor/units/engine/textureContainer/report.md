# Refactored: engine/textureContainer

## engine/textureContainer — before → after

| | before | after |
| --- | ---: | ---: |
| audit score | 64 | 19 |
| high / medium / low | 1 / 16 / 27 | 0 / 4 / 11 |
| public members documented | 25 / 48 | 38 / 39 |
| compiler warnings (target files) | 50 | 0 |
| compiler warnings (other headers) | 0 | 0 |
| clang-tidy diagnostics | 144 | 64 |
| doxygen warnings | 48 | 2 |
| tests referencing the unit | 1 | 2 |

before: 2026-09-28T13:55:59 @ 8dceedb
after: 2026-09-28T15:41:53 @ 040b611 (dirty tree: 4 files)

### Audit findings by id

| id | before | after |
| --- | ---: | ---: |
| C01 | 2 | 1 |
| C05 | 1 | 1 |
| D01 | 3 | 2 |
| D04 | 1 | 0 |
| D05 | 1 | 0 |
| L03 | 1 | 0 |
| L04 | 2 | 0 |
| L05 | 7 | 0 |
| L06 | 3 | 0 |
| L10 | 2 | 2 |
| L11 | 4 | 4 |
| L13 | 1 | 0 |
| M01 | 1 | 0 |
| M02 | 2 | 1 |
| M03 | 1 | 1 |
| M04 | 1 | 0 |
| M05 | 2 | 0 |
| S01 | 2 | 1 |
| S02 | 1 | 0 |
| S04 | 2 | 0 |
| S07 | 2 | 1 |
| S08 | 1 | 0 |
| S09 | 1 | 1 |

### Compiler warnings in the target files: 24 fixed, 0 new, 0 unchanged

**fixed**
- `engine/textureContainer.h:44` declaration of ‘FITSfile’ shadows a global declaration [-Wshadow]
- `engine/textureContainer.h:83` declaration of ‘width’ shadows a member of ‘hcTextureStruct’ [-Wshadow]
- `engine/textureContainer.h:84` declaration of ‘height’ shadows a member of ‘hcTextureStruct’ [-Wshadow]
- `engine/textureContainer.h:143` use of old-style cast to ‘unsigned char’ [-Wold-style-cast]
- `engine/textureContainer.cpp:406` conversion to ‘GLuint’ {aka ‘unsigned int’} from ‘int’ may change the sign of the result [-Wsign-conversion]
- `engine/textureContainer.cpp:423` use of old-style cast to ‘unsigned char*’ [-Wold-style-cast]
- `engine/textureContainer.cpp:114` declaration of ‘scienceData’ shadows a member of ‘hcTextureStruct’ [-Wshadow]
- `engine/textureContainer.cpp:232` declaration of ‘mipmap’ shadows a member of ‘hcTextureStruct’ [-Wshadow]
- `engine/textureContainer.cpp:114` declaration of ‘depth’ shadows a member of ‘hcTextureStruct’ [-Wshadow]
- `engine/textureContainer.cpp:235` declaration of ‘height’ shadows a member of ‘hcTextureStruct’ [-Wshadow]
- `engine/textureContainer.cpp:234` declaration of ‘width’ shadows a member of ‘hcTextureStruct’ [-Wshadow]
- `engine/textureContainer.cpp:128` conversion to ‘int’ from ‘GLuint’ {aka ‘unsigned int’} may change the sign of the result [-Wsign-conversion]
- `engine/textureContainer.cpp:153` declaration of ‘FITSfile’ shadows a global declaration [-Wshadow]
- `engine/textureContainer.cpp:183` conversion to ‘uint’ {aka ‘unsigned int’} from ‘int’ may change the sign of the result [-Wsign-conversion]
- `engine/textureContainer.cpp:181` comparison of integer expressions of different signedness: ‘uint’ {aka ‘unsigned int’} and ‘int’ [-Wsign-compare]
- `engine/textureContainer.cpp:279` conversion from ‘double’ to ‘unsigned char’ may change value [-Wfloat-conversion]
- `engine/textureContainer.cpp:344` unused variable ‘newHeight’ [-Wunused-variable]
- `engine/textureContainer.cpp:362` use of old-style cast to ‘unsigned int’ [-Wold-style-cast]
- `engine/textureContainer.cpp:362` conversion from ‘double’ to ‘uint’ {aka ‘unsigned int’} may change value [-Wfloat-conversion]
- `engine/textureContainer.cpp:418` use of old-style cast to ‘float*’ [-Wold-style-cast]
- `engine/textureContainer.cpp:422` conversion to ‘GLsizei’ {aka ‘int’} from ‘uint’ {aka ‘unsigned int’} may change the sign of the result [-Wsign-conversion]
- `engine/textureContainer.cpp:466` use of old-style cast to ‘GLuint*’ {aka ‘unsigned int*’} [-Wold-style-cast]
- `engine/textureContainer.cpp:583` unused parameter ‘mipmap’ [-Wunused-parameter]
- `engine/textureContainer.cpp:669` unused variable ‘retval’ [-Wunused-variable]

### clang-tidy by check

| check | before | after |
| --- | ---: | ---: |
| cppcoreguidelines-avoid-magic-numbers | 40 | 36 |
| misc-const-correctness | 25 | 21 |
| cppcoreguidelines-init-variables | 15 | 0 |
| cppcoreguidelines-owning-memory | 13 | 1 |
| modernize-use-auto | 10 | 2 |
| cppcoreguidelines-narrowing-conversions | 9 | 0 |
| clang-analyzer-cplusplus.NewDeleteLeaks | 4 | 1 |
| cppcoreguidelines-pro-type-cstyle-cast | 4 | 0 |
| bugprone-derived-method-shadowing-base-method | 3 | 0 |
| cppcoreguidelines-special-member-functions | 2 | 1 |
| modernize-deprecated-headers | 3 | 0 |
| modernize-use-nullptr | 3 | 0 |
| readability-inconsistent-declaration-parameter-name | 3 | 0 |
| cppcoreguidelines-pro-type-member-init | 2 | 0 |
| clang-analyzer-deadcode.DeadStores | 2 | 0 |
| modernize-avoid-c-arrays | 0 | 1 |
| cppcoreguidelines-explicit-virtual-functions,modernize-use-override | 1 | 0 |
| bugprone-implicit-widening-of-multiplication-result | 1 | 0 |
| readability-make-member-function-const | 1 | 0 |
| misc-unused-parameters | 1 | 0 |
| cppcoreguidelines-no-malloc | 1 | 0 |
| bugprone-unused-return-value | 0 | 1 |
| google-explicit-constructor | 1 | 0 |

### doxygen by category

| category | before | after |
| --- | ---: | ---: |
| config | 2 | 2 |
| incomplete | 26 | 0 |
| param-mismatch | 1 | 0 |
| undocumented | 19 | 0 |

## What changed, by pass

Two classes: `hcTextureStruct` — one texture, its texels in memory and its GL texture — and `TextureContainer`,
the owning slot set of them every drawable object keeps; the free function `getTextureFromGPU`.

- **tests** — 13 characterization tests in the headless GL context (`tests/support/headlessGL.h`), every
  texture read back from the GPU: mono, image and range textures, copies, image files, the colour padding,
  the alpha, the container's slots, copying between containers, the standard textures; 9 green, TC3, TC4,
  TC5, TC8 skipped (`ff992e6`).
- **fixes** — TC3 (`d9710fa`), TC4 (`106acf0`), TC5 (`ce2b3b5`), TC8 (`65bd7dd`), each with its test.
- **A structure** — default member initializers replace `initNULL()`; `hcTextureStruct` keeps all five
  special members, because a copy is a new GL texture: copies push their own, moves take the texture and
  leave the source empty, copy-and-swap assignment, the destructor releases and `clear()` swaps with an empty
  struct. `TextureContainer` rule of zero over `hcSetStorage`; its constructor `explicit`; the four members
  declared and defined nowhere removed, as decided (`1ab226d`).
- **B memory** — the texels a `std::vector<uint>`; the greyscale conversion's buffer a vector;
  `getTextureFromGPU` returns its texels instead of a `new[]` buffer through a `uint**`; SOIL's image in a
  `unique_ptr` with `SOIL_free_image_data`; the container's new textures `unique_ptr`s until one helper,
  `adopt()`, hands them to the set (`dc94e9f`).
- **C const** — the source images by const reference, read through `hcImage::content`; parameters no longer
  shadow the members or CFITSIO's `FITSfile`; every conversion spelled out; the GL calls take the texels
  without casts; a science texel is copied from its pixel with `memcpy` (TC1's bits, without reading a
  double through a `uint*`); `load()` reads 3- and 4-channel images in one loop; locals const (`c8a60c9`).
  50 warnings → 0.
- **D cleanup** — errors through `PRINTERR`; the commented-out code gone (old loops, a switched-off FITS
  normalisation, debug prints, a read-back after every push); includes trimmed; Makefile dependencies
  regenerated (`48b637c`).
- **E docs** — `\file`, both classes (the two kinds of texture, the texel order, the invariants, ownership and
  the GL context, the container's slots and what an add does on failure) and every member; TC1, TC2, TC6,
  TC7 named where they show; the source's doc blocks gone (`60a1c34`). doxygen 48 → 0.
- **F tests** — the contract: moves `noexcept`, taking the texture; the GL texture deleted with the struct,
  by `clear()` and by assignment; 24- and 32-bit image files; `getTextureFromGPU` (`46960d8`). Then what the
  after-snapshot still showed: `TextureContainer::init` was `hcSet::init` twice over — removed, pinned first by
  `InitStartsTheContainerAgain`; locals initialised, parameter names matched (`040b611`). 18 tests.

## API changes and the call sites updated

- `TextureContainer`: copy constructor, assignment, destructor, `initNULL()`, `clear()` and `init(uint)` removed —
  the base's own, which callers now reach (`overlay.cpp`, `hcDObjectND.h`: unchanged, recompiled); the
  undefined `clear(uint)`, `initArrays()`, `freeArrays()`, `pushToGPU()` removed (no caller could exist).
  Constructor `explicit` (no implicit use).
- `hcTextureStruct`: `initNULL()` removed (no outside use); move constructor added, assignment by value;
  `texture_data` a `std::vector<uint>` (no outside use); `initTexture2D`, `initFITSTexture2D`, `addTexture2D`
  take `const` images (callers unchanged). Parameter names only: `init`, `load`.
- `getTextureFromGPU(glID, width, height)` returns the texels (was a `uint**` out-parameter); no caller.
- No call site changed.

## Behaviour changes (each one deliberate)

- TC3, TC4, TC5, TC8 (decided): a file that is not an image is reported, not read through null; `setAlpha`
  and `loadStdTex` write the right texels; a file that does not load leaks nothing, and `getTextureFrom` no
  longer ends the program.
- Messages: through `PRINTERR`, on stderr with file and line, instead of `printf` on stdout.
- New texels start at 0 rather than indeterminate (every path writes them all before the push).
- Everything else bit for bit: a temporary test hashing every texel of every kind of texture — colour,
  science, the padded science texture, the container's, and from pass C on 24- and 32-bit image files —
  matched after passes A, B, C, D and E; it was never committed.

## Deliberately left, with reason

- **TC1, TC2, TC6, TC7** — open by decision (`refactor/BUGS.md`): the science textures' bits, the padding's
  reads and leak (contained: `tests/sanitizer.supp`, the padding test left out of the instrumented runs), the
  unconverted "converted" FITS texture, the ignored `mipmap`. **TC9**, found in pass E: the parked greyscale
  conversion divides by zero for a constant image — recorded, not asked (no caller reaches it).
- `setAlpha` and `sphericalPadding` make a new GL texture (a new id) and `setAlpha` drops the mipmaps, as
  before; documented.
- `hcImageFITS.h` stays in the header, commented: `engine/hcTrajectory.cpp` takes FreeImage's `TRUE`/`FALSE`
  through it. Next candidate for that unit: `true`/`false`, then the include moves to the source.
- **clang-tidy 64**: `avoid-magic-numbers` 36 (the standard colours, 255, GL's constants); `misc-const-correctness`
  21 (inside `PRINTERR`); `modernize-use-auto` 2, `owning-memory` 1, `NewDeleteLeaks` 1 (TC2's `new hcFloat`,
  kept); `special-member-functions` 1 (copy-and-swap: one assignment for both); `avoid-c-arrays` 1
  (`unique_ptr<unsigned char[]>`, SOIL's buffer); `unused-return-value` 1 (`release()` into the set, cast to
  void). **The audit's**: S07 — `init()`/`clear()`: making a texture needs GL and can fail, and the empty
  struct is a valid state; S01 — the special members own a GL texture; S09 — the public members are read by
  the scenes, the decision written in the class doc; C01 — `sphericalPadding(θ, θ)` and `pushToGPU` change the
  texture; C05 — the container adds textures whatever `init…` returns, by design; L10/L11 — `init`'s and
  `load`'s flags, a signature change for another day; M02 — TC2; M03 — the `memcpy` is TC1's, asserted
  trivially copyable; D01 — `SoilImageDeleter` is file-local.

## Verification

- full build: `make -j all test`, 0 errors; the pair at 0 warnings on `tu.py check --werror`;
  `tools/genmakedeps.py --check` up to date.
- tests: `make check` — 40 binaries, all passed, exit 0; `test_textureContainer` 18/18.
- sanitizers: `make check-asan` — 40 binaries, all passed, no sanitizer report, exit 0; `textureContainer.cpp` itself built with
  `-fsanitize=address,undefined` and linked into the test: 17/17 clean (the padding test left out, TC2).
- bit-identical: the temporary texel hash, above.
- doxygen: 0 for the pair (the two left are the Doxyfile's config notices).

## Commits

- plan `98f146a` · tests `ff992e6`
- fixes: TC3 `d9710fa` · TC4 `106acf0` · TC5 `ce2b3b5` · TC8 `65bd7dd`
- passes: A `1ab226d` · B `dc94e9f` · C `c8a60c9` · D `48b637c` · E `60a1c34` · F `46960d8` · residue `040b611`
