# Refactored: engine/negotiator

## engine/negotiator — before → after

| | before | after |
| --- | ---: | ---: |
| audit score | 22 | 16 |
| high / medium / low | 0 / 6 / 10 | 0 / 4 / 8 |
| public members documented | 0 / 2 | 0 / 2 |
| compiler warnings (target files) | 38 | 28 |
| compiler warnings (other headers) | 36 | 36 |
| clang-tidy diagnostics | 416 | 257 |
| doxygen warnings | 2 | 2 |
| tests referencing the unit | 1 | 2 |

before: 2026-09-25T16:04:35 @ fb2b9ee · pre-refactor @fb2b9ee
after: 2026-09-25T16:27:10 @ 0a2c7e9 (dirty tree: 13 files) · after negotiator bugs and dead code

### Audit findings by id

| id | before | after |
| --- | ---: | ---: |
| D01 | 2 | 2 |
| D04 | 1 | 1 |
| L01 | 1 | 1 |
| L03 | 1 | 0 |
| L04 | 1 | 1 |
| L05 | 1 | 1 |
| L07 | 2 | 2 |
| L08 | 1 | 1 |
| L13 | 1 | 0 |
| M03 | 4 | 3 |
| M04 | 1 | 1 |
| M07 | 1 | 0 |

### Compiler warnings in the target files: 1 fixed, 0 new, 10 unchanged

**fixed**
- `engine/negotiator.cpp:445` unused variable ‘contourMapOut’ [-Wunused-variable]

### clang-tidy by check

| check | before | after |
| --- | ---: | ---: |
| cppcoreguidelines-avoid-magic-numbers | 240 | 132 |
| cppcoreguidelines-avoid-non-const-global-variables | 41 | 37 |
| cppcoreguidelines-init-variables | 24 | 13 |
| cppcoreguidelines-owning-memory | 20 | 12 |
| cppcoreguidelines-no-malloc | 18 | 10 |
| cppcoreguidelines-narrowing-conversions | 12 | 10 |
| bugprone-throwing-static-initialization | 9 | 9 |
| cppcoreguidelines-pro-type-cstyle-cast | 11 | 6 |
| cppcoreguidelines-pro-bounds-array-to-pointer-decay | 8 | 5 |
| misc-const-correctness | 6 | 6 |
| readability-redundant-declaration | 5 | 4 |
| modernize-avoid-c-arrays | 4 | 3 |
| readability-non-const-parameter | 3 | 2 |
| modernize-use-using | 2 | 2 |
| cert-err33-c | 2 | 1 |
| clang-analyzer-core.CallAndMessage | 2 | 1 |
| modernize-deprecated-headers | 2 | 0 |
| modernize-use-nullptr | 1 | 1 |
| google-build-using-namespace | 1 | 1 |
| modernize-loop-convert | 1 | 1 |
| performance-enum-size | 1 | 1 |
| clang-analyzer-security.insecureAPI.strcpy | 2 | 0 |
| clang-analyzer-core.BitwiseShift | 1 | 0 |

### doxygen by category

| category | before | after |
| --- | ---: | ---: |
| config | 2 | 2 |

## Scope: bugs and dead code only, by decision

This unit is **not refactored**. You chose the narrowest of the three options: fix the bugs, delete
what nothing uses, and stop. The restructuring the plan describes — the 20 mutable globals into a
state object owned by the engine, `negotiator.h` dissolved, GL out of the scene graph's include
path, the contour code deduped, `constexpr` for the tables, documentation — is **deferred**, and the
unit's ledger row says `deferred`, not `done`, for that reason.

Three commits.

| commit | what |
| --- | --- |
| `1e61533` | three bugs, and the unit's first tests |
| `943da56` | six dead symbols, and 150 lines of duplication with them |
| `0a2c7e9` | the coronal contour map's missing level |

### Four bugs fixed

| where | what | test |
| --- | --- | --- |
| `negotiator.cpp:300-304` | the output filename was built with two `strcat` calls into `char newfilename[1000]`, from a filename the caller supplies | `std::string`; no test — see below |
| `negotiator.cpp:146` | `checkOGLError` called **`exit(1)`** on any GL error: a helper ending the process, with no stack and no way for a caller to react | throws `std::runtime_error`; needs a GL context to test |
| `negotiator.cpp:426` | `isBitSet` computed `i & (1 << k)` — a **signed** shift, so already undefined at k = 31 — and the guard above it only printed, about the "float range", which is not what an unsigned int's 32 bits are | `IsBitSetReadsTheBitsOfAnUnsignedInt`, `IsBitSetRefusesABitThatDoesNotExist` |
| `negotiator.cpp:216-217` | the coronal contour table's entries 9 and 10 repeated ±10 exactly, while their colours continued the progression to a **darker** shade — so the darker pair overdrew the ±10 contour and the level they were meant for was never drawn | none possible — see below |

Nothing caught exceptions anywhere in the program, so `checkOGLError` throwing needed somewhere to
land: `main.cpp` now wraps the draw loop, reports through `PRINTERR`, and returns 1. That is what
the `exit(1)` used to do, from six levels down.

### Six dead symbols, and the duplication that went with them

`debugMenu`, `nanCheckLaplaceSolver`, `relPosToPixPos`, `parseStringOption` (declared, never
defined), `checkBit` (defined, never declared), and the duplicate second declaration of
`getRelLength` forty lines below the first.

The sixth is the one that matters: **`createWSOlikeContourMap_inMem` was 150 lines of the file
version's body, copied** — same contour tables, same algorithm, eleven `malloc`s and seven `free`s —
differing only in taking a float array instead of a FITS file. It had no caller, so the unit's
largest piece of duplication went away by deletion rather than by unification. The pair drops from
705 lines to 542.

Kept on request, and still unused: `printAllUniforms` with its 63-entry GLSL type table, as a
shader-debugging tool, and `changeEndian` / `getInt` / `getIntLE` for reading big-endian data by hand.

### The first tests this unit has had

`tests/test_negotiator.cpp`, six tests over what runs without a GL context or a FITS file: the bit
helper, the pixel/relative conversions against set scales, and the one worth having —
**`negotiator::parkerBackmapping`'s angle is exactly the angle `hcTools::parkerBackmapHGC_s` computes
internally** with the differential rotation law. That equivalence is what would justify deleting one
of the two, and it is now pinned. The scalar form stays: its six callers in
`src/interpMagField.cpp` want the angle, not a position.

Writing them corrected an assumption of my own: `getRelLength` returns the *smaller* of the width
and height ratios, so on an 800×600 window a 300-pixel length is 0.375 of the width, not 0.5 of the
height.

**What cannot be tested here, and why.** `checkOGLError` needs a live GL context. The contour map
reads a FITS file and writes a BMP through SOIL, so exercising it needs a fixture this project has
no infrastructure for — which is also why the ±20 fix has no test. Extracting the contour table so
that it *could* be tested is part of the restructuring this unit did not do.

## Behaviour changes (each one deliberate)

- **Every coronal contour map changes.** The ±10 contour gets its intended pure blue/red back, and a
  ±20 contour appears in the darker shade.
- A GL error raises an exception instead of calling `exit(1)`. The program still stops, but through
  `main`, with the error code and tag in the message, and with exit status 1 rather than an exit from
  inside a helper.
- `isBitSet(i, k)` for k > 31 reports and returns false where it was undefined.

## Deliberately left, with reason

| left | reason |
| --- | --- |
| the 20 mutable globals, `initGlobals()`, `extern hcEngine hyperpac` | The scope decision. This is the finding that shapes the unit, and fixing it is an engine design change across 20+ files with no tests on the scene graph to catch a mistake. |
| GL headers reaching every includer | Only removable after the above. It is why the whole scene graph cannot be compiled or tested headless. |
| `malloc`/`free` and C casts in the remaining contour function | 11 `malloc`s, 7 `free`s, 11 C-style casts. Part of the restructuring. |
| the contour tables as `malloc`ed float arrays | They are compile-time constants; `static constexpr std::array` would also make them testable. Part of the restructuring. |
| no documentation (`D01`, `D04`; 0/2 documented, no `\file`) | The unit is invisible to Doxygen — 21 free functions and 18 globals with no `\file` block. Documenting state that is about to move would be work done twice. |
| `parkerBackmapping` duplicating `hcTools` | Kept, with the equivalence now pinned by a test; the scalar form is what its six callers want. Resolving it belongs with the deferred move of the solar physics out of the engine. |
| `src/pfss.cpp` reading `widthPixelScale` | Science code reading a rendering global. Belongs to the pfss unit. |

## Verification

| check | result |
| --- | --- |
| `make clean && make -j16` | exit 0, **920 warnings, 0 errors, 104 s** — one fewer than the 921 baseline, from the deleted code |
| `make check` | **109 tests across six suites, all passing, none skipped** — six of them new here |
| `make check SANITIZE=1` | green, no sanitizer report |
| `tu.py check` on the pair | 38 → **28** strict warnings |
| `tu.py tidy` | 416 → **257** |
| `genmakedeps.py --check` | clean |

Audit score 22 → 16. Project audit score **5804 → 5801**, and the project now has 22 pairs with
tests rather than 21.

## Next candidates

`engine/hcTimetable` (XL, audit 175) is the last level01 unit, kept by decision.

The deferred work from this unit — the engine-state object that dissolves `negotiator.h` — is the
one item that would let GL leave the scene graph's include path and make the scene graph testable
at all. It is worth its own step.

Two project-wide steps remain queued in `NOTES.md`: the standard-header include pass and the
`hcTools` split by theme.
