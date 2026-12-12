# Refactored: engine/hcImageFITS

## engine/hcImageFITS — before → after

| | before | after |
| --- | ---: | ---: |
| audit score | 32 | 5 |
| high / medium / low | 0 / 7 / 18 | 0 / 0 / 5 |
| public members documented | 15 / 28 | 23 / 23 |
| compiler warnings (target files) | 46 | 0 |
| compiler warnings (other headers) | 0 | 0 |
| clang-tidy diagnostics | 251 | 45 |
| doxygen warnings | 36 | 2 |
| tests referencing the unit | 1 | 2 |

before: 2026-09-27T21:01:12 @ 2d2817c
after: 2026-09-27T22:44:32 @ 22452f7 (dirty tree: 6 files)

### Audit findings by id

| id | before | after |
| --- | ---: | ---: |
| C05 | 1 | 1 |
| D01 | 1 | 0 |
| D04 | 1 | 0 |
| D05 | 1 | 0 |
| L01 | 1 | 1 |
| L04 | 1 | 1 |
| L05 | 4 | 0 |
| L06 | 1 | 0 |
| L08 | 1 | 0 |
| L13 | 1 | 0 |
| M02 | 1 | 0 |
| M03 | 1 | 0 |
| M04 | 1 | 0 |
| M05 | 1 | 0 |
| M07 | 1 | 0 |
| M08 | 0 | 1 |
| S01 | 1 | 0 |
| S02 | 1 | 0 |
| S04 | 1 | 0 |
| S06 | 1 | 0 |
| S07 | 1 | 0 |
| S08 | 1 | 0 |
| S09 | 1 | 1 |
| S10 | 1 | 1 |

### Compiler warnings in the target files: 21 fixed, 0 new, 0 unchanged

**fixed**
- `engine/hcImageFITS.cpp:40` base class ‘class hcImageFloat’ should be explicitly initialized in the copy constructor [-Wextra]
- `engine/hcImageFITS.cpp:47` declaration of ‘height’ shadows a member of ‘hcImageFITS’ [-Wshadow]
- `engine/hcImageFITS.cpp:47` declaration of ‘width’ shadows a member of ‘hcImageFITS’ [-Wshadow]
- `engine/hcImageFITS.cpp:368` declaration of ‘filename’ shadows a member of ‘hcImageFITS’ [-Wshadow]
- `engine/hcImageFITS.cpp:107` conversion from ‘double’ to ‘float’ changes value from ‘9.9999999999999995e-21’ to ‘9.99999968e-21f’ [-Wfloat-conversion]
- `engine/hcImageFITS.cpp:163` use of old-style cast to ‘class hcImageFloat*’ [-Wold-style-cast]
- `engine/hcImageFITS.cpp:163` conversion from ‘long int’ to ‘uint’ {aka ‘unsigned int’} may change value [-Wconversion]
- `engine/hcImageFITS.cpp:695` conversion from ‘double’ to ‘float’ may change value [-Wfloat-conversion]
- `engine/hcImageFITS.cpp:285` unused variable ‘val’ [-Wunused-variable]
- `engine/hcImageFITS.cpp:334` use of old-style cast to ‘void*’ [-Wold-style-cast]
- `engine/hcImageFITS.cpp:334` useless cast to type ‘void*’ [-Wuseless-cast]
- `engine/hcImageFITS.cpp:388` conversion from ‘long int’ to ‘int’ may change value [-Wconversion]
- `engine/hcImageFITS.cpp:445` conversion from ‘double’ to ‘uint’ {aka ‘unsigned int’} may change value [-Wfloat-conversion]
- `engine/hcImageFITS.cpp:576` use of old-style cast to ‘float’ [-Wold-style-cast]
- `engine/hcImageFITS.cpp:554` unused parameter ‘i’ [-Wunused-parameter]
- `engine/hcImageFITS.cpp:554` unused parameter ‘j’ [-Wunused-parameter]
- `engine/hcImageFITS.cpp:654` use of old-style cast to ‘double (*)[2]’ [-Wold-style-cast]
- `engine/hcImageFITS.cpp:706` conversion to ‘int’ from ‘uint’ {aka ‘unsigned int’} may change the sign of the result [-Wsign-conversion]
- `engine/hcImageFITS.cpp:1014` use of old-style cast to ‘int’ [-Wold-style-cast]
- `engine/hcImageFITS.cpp:1022` conversion to ‘uint’ {aka ‘unsigned int’} from ‘int’ may change the sign of the result [-Wsign-conversion]
- `engine/hcImageFITS.cpp:753` unused parameter ‘debug’ [-Wunused-parameter]

### clang-tidy by check

| check | before | after |
| --- | ---: | ---: |
| misc-const-correctness | 91 | 14 |
| cppcoreguidelines-avoid-magic-numbers | 42 | 14 |
| cppcoreguidelines-owning-memory | 23 | 0 |
| bugprone-implicit-widening-of-multiplication-result | 7 | 7 |
| cppcoreguidelines-narrowing-conversions | 12 | 0 |
| modernize-use-nullptr | 11 | 0 |
| modernize-use-auto | 9 | 0 |
| bugprone-inc-dec-in-conditions | 4 | 4 |
| readability-make-member-function-const | 5 | 0 |
| cert-err33-c | 5 | 0 |
| cppcoreguidelines-pro-bounds-array-to-pointer-decay | 5 | 0 |
| modernize-avoid-c-arrays | 3 | 2 |
| cppcoreguidelines-pro-type-member-init | 4 | 0 |
| misc-unused-parameters | 4 | 0 |
| cppcoreguidelines-explicit-virtual-functions,modernize-use-override | 3 | 0 |
| modernize-use-nodiscard | 2 | 1 |
| google-build-using-namespace | 1 | 1 |
| bugprone-derived-method-shadowing-base-method | 1 | 1 |
| cppcoreguidelines-macro-usage | 2 | 0 |
| cppcoreguidelines-pro-type-cstyle-cast | 2 | 0 |
| bugprone-string-literal-with-embedded-nul | 2 | 0 |
| cppcoreguidelines-init-variables | 2 | 0 |
| clang-analyzer-deadcode.DeadStores | 1 | 0 |
| clang-analyzer-cplusplus.NewDeleteLeaks | 1 | 0 |
| performance-unnecessary-copy-initialization | 1 | 0 |
| clang-analyzer-security.ArrayBound | 1 | 0 |
| clang-analyzer-optin.cplusplus.VirtualCall | 1 | 0 |
| readability-inconsistent-declaration-parameter-name | 1 | 0 |
| modernize-use-using | 1 | 0 |
| bugprone-unused-return-value | 0 | 1 |
| bugprone-copy-constructor-init | 1 | 0 |
| google-explicit-constructor | 1 | 0 |
| cppcoreguidelines-special-member-functions | 1 | 0 |
| readability-container-size-empty | 1 | 0 |

### doxygen by category

| category | before | after |
| --- | ---: | ---: |
| config | 2 | 2 |
| incomplete | 17 | 0 |
| other | 1 | 0 |
| stale-doc | 1 | 0 |
| undocumented | 15 | 0 |

## What changed, by pass

One class, `hcImageFITS` (on `hcImageFloat`, engine/hcImage), and six free functions; `SynPhotMagfield`
(src/synPhotMagfield) derives from it.

- **tests** — 36 characterization tests on temporary FITS files written by `save()` and by CFITSIO directly,
  21 green plain and under ASan/UBSan on the unchanged code, 15 skipped with a bug's id (`7606218`). A seam
  in the test binary stands in for three CFITSIO calls (`ffopentest`, `ffgknj`, `ffuky`): it keeps CFITSIO's
  contract — a call made with an error pending does nothing — fails on request, and forwards through
  `dlsym(RTLD_NEXT)`; it is how the retry and failure paths of `load()` and `writeKeyString()` are reached.
- **fixes** — FT1–FT9, FT11–FT14, thirteen commits, each with a test that fails (or hangs, or ends the
  binary) without it; FT10 dismissed by its test (below).
- **A structure** — the open file is a private `unique_ptr<fitsfile, FileCloser>` whose deleter closes it
  under the lock; the public `fitsfile *filePtr` goes. Copies are the pixels without the file, moves take the
  file; `initNULL()` goes; the constructor from a file name is `explicit`; `override` on load/save. The
  mutex, as decided: a private `inline static std::mutex`, every lock a `lock_guard` — no path can return
  holding it — its definitions in `main.cpp` and `tests/support/globals.cpp` and `initStaticMembers()` gone
  (pulled forward from the plan's pass D: the deleter needs it) (`c71752b`).
- **B memory** — vectors for the pixel, bin, FFT and rescale buffers; `fftw_malloc` in a `unique_ptr` with
  `fftw_free`, FreeImage bitmaps with `FreeImage_Unload`; `memcpy` → `std::copy_n`; the key buffers are
  `std::array`s of CFITSIO's sizes; `nullptr` (`635fd78`).
- **C const** — the key readers, `dumpAllKeys`, `getHistogramMaximum`, `crosscor`, `fft` const; the inputs of
  `fft_inv`, `rescaleImage`, `rescaleSinLatGrid`, `getMean`, `getPercentiles` const; `[[nodiscard]]` on the
  statistics; every conversion spelled out; the const sweep (`7b4dad5`). 41 warnings → 0.
- **D cleanup** — errors through `PRINTERR` and a file-local `reportFitsError()` that adds CFITSIO's own
  explanation at the caller's line; the global `printerror()`, the `MAX`/`MIN` macros and the commented-out
  code go; unused includes out of the header (`hcTime.h`, `gsl_fft_real.h`), the repeated `uint` typedef;
  Makefile dependencies regenerated (`afc7a10`).
- **E docs** — `\file`, the class block, every member and free function; the source's TODO block becomes two
  `\todo` (`25a2700`). doxygen 36 → 0.
- **F tests** — `static_assert`s (moves `noexcept`, `explicit`, virtual destructor); a move takes the open
  file, a move assignment closes the target's, self-assignment keeps it (`c497e1a`). 41 tests.

## API changes and the call sites updated

- `fitsfile *filePtr` private (as `file`), `initNULL()`, `initStaticMembers()` and the public
  `static pthread_mutex_t mutexFits` removed; `printerror()` file-local. Outside the pair: `main.cpp` lost the
  mutex definition and the `initStaticMembers()` call, `tests/support/globals.cpp` the definition
  (decision 3). Nothing else named them.
- `hcImageFITS(const std::string &)` is `explicit`; move constructor and assignment added.
- `const` added (members and parameters above); callers compile unchanged — `SynPhotMagfield`, the EUV and
  PFSS code among them.
- The header no longer includes `engine/hcTime.h` and `gsl/gsl_fft_real.h`; nothing relied on them.

## Behaviour changes (each one deliberate)

- FT1–FT9, FT11–FT14 as decided (plan, decision 1; `refactor/BUGS.md`, Fixed): three deadlocks on the FITS
  mutex (FT5, FT7, FT9); retries that retry (FT3); `exit(1)` → `false` in `load` and `rescaleSinLatGrid` (FT4,
  decision 2) — a failed load leaves the pixels and closes what it opened; one-dimensional files rejected
  (FT6); the histogram's heap overflow (FT11); leaks of samples, bitmaps and file handles (FT12, FT14, FT2,
  FT8); the file name `clear()` mangled (FT1); the Fourier transforms (FT13).
- Images move now (the hand-written copy suppressed the implicit move): a moved image takes the open file.
- Error messages go through `PRINTERR`, with CFITSIO's explanation; `dumpAllKeys` still prints to stdout.
- Engine-wide (engine/hcImage, after its run): IM14, the alpha blend rounds (`3dee79a`, asked in this gate).

## Deliberately left, with reason

- **FT10, dismissed** — `readKeyString` hands an uninitialised buffer to the result when the key is missing;
  CFITSIO empties the buffer first, so the result is empty. The test passes on the unchanged code, plain
  and under ASan (whose allocator fills with 0xbe) (`bb19077`); pass B zeroes the buffer anyway.
- `filename` stays public: `pfssSolution` and `DPFSSsolution` read it.
- `clear()` keeps its meaning — closes the file, keeps the pixels — though the base's `clear()` empties the
  pixels: renaming it changes every caller's reading; documented instead.
- The unfinished regridding cases stay after their early `return false` (parked; the plan's decision 4
  covers the unit's parked code) — `\todo`.
- `crosscor`'s offsets and the rescales' `debug` flags: unnamed, kept for the callers' signatures.
- `src/imageStatistics.h` in the header (engine → src): `ImageStatistics` is a public return type; moving it
  is a cross-unit change.
- `SynPhotMagfield`'s copy constructor and assignment still `exit(1)` — src/synPhotMagfield's run.
- `[[nodiscard]]` on the status `bool`s: 26 `writeKeyFloat` and 16 `writeKeyString` calls ignore them.
- `clear()` shadows `hcImage::clear()` with another meaning (tidy: derived-method-shadowing): kept, above.
- **clang-tidy 45**: `misc-const-correctness` 14 (inside `PRINTERR`, as in every unit);
  `avoid-magic-numbers` 14 (the no-data 1e-20 / 1e-6 in `holdsData`, the ten open attempts, the 79-character
  card, the grid's halves — named where they appear); `implicit-widening` 7 (`uint` sizes multiplied in
  `uint`, as in engine/hcImage); `inc-dec-in-conditions` 4 (the search loops `while(… && ++n < N);` of the
  regridding, two of them parked — `&&` sequences them); `avoid-c-arrays` 2 (`fftw_complex` is FFTW's
  `double[2]`); `use-nodiscard` 1 (`dumpAllKeys`, a printer); `using-namespace` 1 (allowed in a source);
  `derived-method-shadowing` 1 (`clear()`, above); `unused-return-value` 1 (`(void)file.release()` after the
  file was closed — the check does not accept the cast).
- The audit's five lows: `filename` public (S09, above); the static mutex (S10: private, CFITSIO's one
  lock, by decision); `FileCloser`'s pointer (M08: unique_ptr's deleter interface); the status bools (C05,
  above); `reportFitsError`'s `cerr` (L04: it is the logging helper, `PRINTERR`'s formatter at the caller's
  line); `using namespace std` (L01, info).

## Verification

- full build: `make -j all test`, 0 errors (nvcc compiles the header through `src/cuda_laplaceSolver.cu`);
  `track.py build` — 830 warnings in the whole build (836 at `build/2026-09-27T205444`: hcImageFITS.cpp's 6),
  `refactor/build/2026-09-27T225221`;
  the pair at 0 warnings on `tu.py check --werror`; `tools/genmakedeps.py --check` up to date.
- tests: `make check` — 34 binaries, all passed; `test_hcImageFITS` 41/41, `test_hcImage` 67/67.
- sanitizers: `make check-asan` — 34 binaries, clean. **`make check-asan` instruments only the test code**: the
  engine objects it links are the plain ones, so ASan cannot see an overflow inside `engine/*.cpp` (FT11
  passed it). Every pass was therefore also run with the pair itself built with `-fsanitize=address,undefined`
  (`tu.py build --sanitize`, the Makefile's link line with the instrumented objects): 41/41 clean, LSan on.
- bit-identical: a temporary hash over every numeric output (the regridding in 16 configurations, three
  FreeImage filters, statistics, histogram, crosscorrelation, FFT round trips, a saved file's bytes and
  keys) matched after passes A–E; the file was never committed.
- doxygen: 0 for the pair (the two left are the Doxyfile's config notices).

## Commits

- tests `7606218` · plan `c76440b`
- fixes: FT4 `1d628eb` · FT3 `ff12c28` · FT5 `3152524` · FT7 `797ec2c` · FT9 `b4f19e8` · FT10 dismissed
  `bb19077` · FT6 `7ea582c` · FT11 `ae60472` · FT12 `51c7dd5` · FT14 `2d1b013` · FT1 `3bbf6ce` · FT2 `db3fb57` ·
  FT8 `3a53740` · FT13 `a21490f`
- passes: A `c71752b` · B `635fd78` · C `7b4dad5` · D `afc7a10` · E `25a2700` · F `c497e1a` · residue `22452f7`
- engine/hcImage, in the same gate: IM14 `3dee79a`
