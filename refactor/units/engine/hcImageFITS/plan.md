# Refactoring plan: engine/hcImageFITS

Files: `engine/hcImageFITS.h`, `engine/hcImageFITS.cpp`. Classes: `hcImageFITS` (derives from `hcImageFloat`,
engine/hcImage — done), plus six free functions (`printerror`, `rescaleImage`, `rescaleSinLatGrid`, `getMean` ×2,
`getPercentiles`).
Snapshot `before` taken 2026-09-27T21:01:12 @ 2d2817c. Level 4 (Imaging) of the dependency map, its second unit.

| | before |
| --- | ---: |
| audit score (high / medium / low) | 32 (0 / 7 / 18) |
| public members documented | 15 / 28 |
| compiler warnings in the target files | 46 |
| clang-tidy diagnostics | 251 |
| doxygen warnings | 36 |
| tests referencing the unit | none (`tests/support/globals.cpp` defines the mutex) |

Call sites (`usages.py`): 17 files outside the unit name `hcImageFITS` — `SynPhotMagfield` derives from it
(`src/synPhotMagfield.h:53`) and calls `hcImageFITS::load`/`save` ×9; `pfssSolution`, `instrument`,
`laplaceSolver`, `magMapping`, `textureContainer`, `main.cpp`; `src/cuda_laplaceSolver.cu` includes the header
(nvcc, C++17). Used from outside: `load`/`save`, the key readers and writers (`readKeyFloat` 11,
`writeKeyFloat` 26, `writeKeyString` 16, `readKeyString` 4, `writeKeyComment` 4), `rescale` and
`getHistogramMaximum` (`src/pfssSolution.cpp:677-853`), `getImageStatistics`, `normalize`, `rescaleImage`,
`rescaleSinLatGrid` (`src/synPhotMagfield.cpp:737-738`), `getMean`, `filename` (read by `pfssSolution`,
`DPFSSsolution`), `mutexFits` and `initStaticMembers` (defined and called in `main.cpp:74,86`, defined in
`tests/support/globals.cpp:60`). **No caller outside the pair (parked):** `dumpAllKeys`, `crosscor`, `fft`,
`fft_inv`, `printerror`, `getPercentiles(img, perc)`; `filePtr` is not touched outside.

## Findings that decide the plan

- **S01 medium** `h:21` — confirmed, but the audit's reason is wrong: the class *does* own a resource, the open
  `fitsfile *filePtr`, closed in `clear()`. A copy must not share it (two closes): the copy is the pixels,
  without the file — as today, where the copy sets `filePtr` null. So all five: copy without the file, moves
  that take the file, the handle in a `unique_ptr` whose deleter closes it under the lock.
- **S02 medium** `h:31` — confirmed: `hcImageFITS(const std::string &)` becomes `explicit` (every call site
  constructs directly; the build confirms).
- **S07 medium** `h:36` — confirmed: `initNULL()` goes (internal; `SynPhotMagfield::initNULL` is its own).
  `clear()` stays: it closes the file (the destructor's job) and leaves the pixels — documented, since the
  base's `clear()` empties the pixels.
- **M02 medium** — confirmed: 12 `new`/11 `delete` plus `fftw_malloc` and two `FIBITMAP`s never unloaded (FT14):
  vectors, `unique_ptr`s with `fftw_free` / `FreeImage_Unload`.
- **L13 medium** — confirmed: `exit(1)` in `load` (`cpp:186`) and in two branches of `rescaleSinLatGrid`
  (`cpp:893`, `cpp:939`, the cases the author marked "not working", with unreachable code after them).
- **D01/D04 medium** — confirmed: no `\file`, 13 of 28 public members undocumented, one `/*<` that is no
  doc comment (`h:61`).
- **Read, not audited:** `mutexFits` is a public `static pthread_mutex_t` assigned `PTHREAD_MUTEX_INITIALIZER`
  at run time by `initStaticMembers()` (the macro is for static initialisation) and locked/unlocked by hand
  on every path — the source of FT5, FT7, FT9; `#define MAX/MIN` inside `rescaleSinLatGrid`, leaking into the
  rest of the file; `printerror` a global name for a file-local helper; `gsl/gsl_fft_real.h`, `engine/hcTime.h`
  included and unused; the header includes `src/imageStatistics.h` (engine depending on src) for
  `ImageStatistics`; `typedef unsigned int uint` repeated.

### Bugs found while reading (each its own item, test first — the gate decides)

| id | where | what |
| --- | --- | --- |
| FT1 | `cpp:84` | `initNULL()` "clears" the name with `filename[0] = '\0'`: the string keeps its length with a NUL in front — after `clear()` or an assignment `"abc.fits"` is `"\0bc.fits"`. |
| FT2 | `cpp:88-97` | assignment onto an image with an open file sets `filePtr` null without closing it: the CFITSIO handle and its file descriptor leak. |
| FT3 | `cpp:116`, `:140` | the open retries never retry: CFITSIO returns at once when `*status` is non-zero on entry, and `status` is not reset between attempts — ten identical failures. |
| FT4 | `cpp:183-187` | `load` calls `exit(1)` on any failure after the file-exists check (not a FITS file, no `NAXIS`, unreadable data) — the nine `if(!hcImageFITS::load(...))` in `SynPhotMagfield` are never reached; so does the constructor from a file name. |
| FT5 | `cpp:136` | `load`'s "try again" path calls `clear()` while holding `mutexFits`; `clear()` locks it again: a self-deadlock. |
| FT6 | `cpp:128`, `:163` | `NAXIS1`/`NAXIS2` are read without checking how many were found: a one-dimensional FITS file leaves `numAxes[1]` uninitialised and `init()` allocates a garbage size (the IM13 pattern). |
| FT7 | `cpp:395-396` | `save` returns `false` with `mutexFits` still locked when creating the file or the image fails: every later FITS call in the process deadlocks. |
| FT8 | `cpp:379-382` | `save` under a new name overwrites `filePtr` with the new file without closing the open one: a leaked handle. |
| FT9 | `cpp:334-339` | `writeKeyString` returns `false` with `mutexFits` locked when the key cannot be written: deadlock, as FT7. |
| FT10 | `cpp:230-241` | `readKeyString` assigns its 1000-char buffer to the result even when the key was not found — uninitialised memory, read up to the first zero byte, possibly past the buffer. **Dismissed by the test:** CFITSIO's string-key reader writes an empty string into the buffer before parsing, found or not; `ReadingAMissingStringKeyGivesNothing` passes on the unchanged code, plain and under ASan (which fills new memory with 0xbe). |
| FT11 | `cpp:432-446` | `getHistogramMaximum`: the bins span 0 … the 90th percentile, which is a pixel's value (`fromSortedSamples` picks a sample), and that pixel's bin is `numBins` — one past the array. A heap overflow on every call with data: checked for 100 000 random maxima, all of them. `pfssSolution` calls it for every EUV analysis. |
| FT12 | `cpp:493` | `getPercentiles` never frees its sample array: a leak on every call, and `getImageStatistics` calls it. |
| FT13 | `cpp:610-677` | `fft`/`fft_inv`: FFTW's 2-D real transforms store width × (height/2 + 1) complex values; the code indexes them with stride `height`, so `fft` returns scrambled coefficients and uninitialised memory, and `fft_inv` feeds FFTW the wrong layout. No caller. |
| FT14 | `cpp:697-713` | `rescaleImage` never unloads its two `FIBITMAP`s: every rescale leaks both bitmaps (`pfssSolution` rescales five EUV images per analysis). |

## Plan

| # | Findings | Change | Behaviour | API / call sites | Pass |
| --- | --- | --- | --- | --- | --- |
| 1 | T01 | characterization tests on temporary FITS files: save/load round trip, keys, statistics, histogram, normalize, rescales, the copies; the bugs pinned as skipped tests; plain and ASan/UBSan | — | — | tests |
| 2 | FT1–FT14, L13 | as the gate decides, each its own commit with its test | changed (decided) | none | fix |
| 3 | S01, S02, S07, S08, S10 | `filePtr` → private `unique_ptr` closing under the lock; copy without the file, moves with it; `explicit`; `initNULL` gone; `override`; the mutex as decided (moved here from D: the handle's deleter needs it) | preserved | `filePtr` private (no outside use); `mutexFits`, `initStaticMembers` gone (`main.cpp`, `tests/support/globals.cpp`) | A |
| 4 | M02, M03, M07 | vectors for the pixel and key buffers, `unique_ptr`s for FFTW's and FreeImage's allocations, `std::copy` for `memcpy`; `NULL` → `nullptr` | preserved | none | B |
| 5 | C05, const | `const` members and inputs (`getHistogramMaximum`, `crosscor`, `getPercentiles(const&)`, `getMean(const hcFloat *)`), `[[nodiscard]]` on queries; casts; tidy's const pass | preserved | const added only | C |
| 6 | L04, L05, cleanup | errors through `PRINTERR`; `printerror` file-local; the `MAX`/`MIN` macros → `std::min`; commented-out code deleted; unused includes out | preserved | `printerror` (no outside use) | D |
| 7 | D01, D04 | `\file`, class block (the file handle, the copy without it, the global lock, units), every public member | — | — | E |
| 8 | — | contract tests: moves `noexcept`, a copy has no file, a moved image takes the file | — | — | F |

## Behaviour changes proposed

- FT1–FT14 fixed, subject to the gate.
- `exit(1)` in `load` and `rescaleSinLatGrid` → `false` with the error reported (the callers test the result).

## Deferred, with reason

- `filename` stays public: `pfssSolution` and `DPFSSsolution` read it.
- The header's `src/imageStatistics.h` include (engine → src): `ImageStatistics` is the return type of a
  public member; moving the struct is a cross-unit change.
- `SynPhotMagfield`'s copy constructor and assignment `exit(1)` — its own unit (src/synPhotMagfield).

## Questions for the user (asked together with the open IM14 of engine/hcImage — answered below)

1. Which bugs to fix: the locking group (FT3, FT5, FT7, FT9), the memory and handle group (FT1, FT2, FT6, FT8,
   FT10, FT11, FT12, FT14), the FFT layout (FT13); and IM14.
2. `exit(1)` → `return false` with `PRINTERR`, throw, or keep.
3. The mutex: `inline static std::mutex`, private, locked with RAII (the definitions in `main.cpp` and
   `tests/support/globals.cpp` and the `initStaticMembers()` call go), or keep the pthread mutex behind an RAII
   guard inside the pair.
4. The parked members (`dumpAllKeys`, `crosscor`, `fft`, `fft_inv`): refactor with the rest, or go.

## Decisions (asked 2026-09-27, answered)

1. Fix all of FT1–FT14 — the locking group, the memory and handle group and the FFT layout — each its own
   commit with its own test. (IM14 of engine/hcImage, asked in the same gate: fixed, `3dee79a`.)
2. `exit(1)` in `load` and `rescaleSinLatGrid` → report through `PRINTERR` and return `false`.
3. The mutex becomes a private `inline static std::mutex` locked with RAII; the definitions in `main.cpp` and
   `tests/support/globals.cpp` and the `initStaticMembers()` call go.
4. The parked members (`dumpAllKeys`, `crosscor`, `fft`, `fft_inv`) are refactored with the rest.

## Risks

- Every magnetogram and EUV image goes through `load`: the round trip against a file written by the old
  `save` is the first test, and a FITS file written by CFITSIO directly is the second.
- The lock is global: the tests run single-threaded; a failure path that leaves it locked hangs the test
  binary — those tests are skipped until their fix lands.
- nvcc compiles the header (C++17): the full build after every pass.
