# Refactored: engine/hcConstants

## engine/hcConstants — before → after

| | before | after |
| --- | ---: | ---: |
| audit score | 5 | 0 |
| high / medium / low | 0 / 1 / 3 | 0 / 0 / 0 |
| public members documented | 0 / 0 | 0 / 0 |
| compiler warnings (target files) | 0 | 0 |
| compiler warnings (other headers) | 15 | 15 |
| clang-tidy diagnostics | 11 | 3 |
| doxygen warnings | 2 | 2 |
| tests referencing the unit | 2 | 2 |

before: 2026-09-24T21:07:39 @ 500e547 (dirty tree: 3 files) · pre-refactor @500e547
after: 2026-09-24T22:49:59 @ 7e4017e (dirty tree: 8 files) · after hcConstants passes C/E/F (audit heuristics corrected)

### Audit findings by id

| id | before | after |
| --- | ---: | ---: |
| C04 | 1 | 0 |
| D04 | 1 | 0 |
| T02 | 2 | 0 |

### Compiler warnings in the target files: 0 fixed, 0 new, 0 unchanged

### clang-tidy by check

| check | before | after |
| --- | ---: | ---: |
| cppcoreguidelines-avoid-non-const-global-variables | 6 | 0 |
| bugprone-throwing-static-initialization | 3 | 3 |
| cppcoreguidelines-macro-usage | 1 | 0 |
| modernize-use-std-numbers | 1 | 0 |

### doxygen by category

| category | before | after |
| --- | ---: | ---: |
| config | 2 | 2 |

## What changed, by pass

Passes **A (structure)**, **B (memory)** and **D (cleanup)** were empty for this unit and
no edit was made under them: the pair declares no class, owns no pointer, and carried no
`using namespace`, commented-out code, C header or `exit()` to remove.

- **C const** — `r_sol` stopped being a `#define` and joined the others as a typed
  constant (`hcConstants.h:7` before); every `const double` became `inline constexpr`;
  `PI` is now initialised from `std::numbers::pi_v<double>`; `e3x/e3y/e3z` became
  `extern const`, declared one per line; `solarSiderialRotSpeed` → `solarSiderealRotSpeed`;
  four constants were added for literals other units still spell out. Commit `90306d7`.
- **E docs** — a `\file` block plus one documented entry per constant with its value,
  unit, frame and source, and four `\todo`s for what is deferred. Commit `94801b9`.
- **F tests** — 27 `static_assert`s replacing five runtime `TEST`s, plus six runtime
  `TEST`s for what cannot be a constant expression. Commit `26c8878`.

### Why `constexpr` and not `const`

This is the substance of the unit, not a style preference. A namespace-scope
`const double` is a host variable: CUDA device code cannot read it. That is why
`src/cuda_laplaceSolver.cu:80` carried a second, less precise `PI` of its own, and why
`engine/hcConstants.h` was included by `.cu` files that could not use most of what it
declared. `constexpr` makes the values usable in device code and in constant
expressions, which is what pass F's `static_assert`s then rely on.

### Why Doxygen showed none of these constants

The header had no `\file` block, and Doxygen extracts namespace-scope entities only from
a documented file. The generated documentation therefore contained nothing from this
header at all, `EXTRACT_ALL = YES` notwithstanding. The same omission explains
`engine/negotiator`'s 21 free functions, counted as 0 documented in the level01 handoff —
worth knowing before that unit is planned.

## API changes and the call sites updated

| change | call sites | done |
| --- | --- | --- |
| `r_sol` macro → `inline constexpr double` | 268 lines in 31 files; none in a preprocessor condition (`grep -rnE "#(if\|ifdef\|ifndef\|elif\|undef).*r_sol"` empty) | source-compatible, no edit needed |
| `const double` → `inline constexpr double` | 37 files use `PI`, 14 `deg2rad`, 8 `AU`, 5 `rad2deg`, 2 `eclipObliquity` | source-compatible, no edit needed |
| `extern Vec3D` → `extern const Vec3D` | `hcCamera.cpp:104,433,436,441`, `hcProjection.cpp:89,92,100`, `hcStarSystem.cpp:88` | source-compatible: all use only `Vec3D::cp` (`hcVec.h:795,801`) and `Vec3D::isNullVector` (`:151`), all `const`, and `hcCamera.h:143` takes a `const Vec3D&` |
| `solarSiderialRotSpeed` → `solarSiderealRotSpeed` | no production call site; `tests/test_hcConstants.cpp` only | updated in `90306d7` |
| duplicate `PI` deleted | `src/cuda_laplaceSolver.cu:80` | updated in `90306d7` |

Four names were added — `secondsPerDay`, `solarEquatorialRotPeriodDays`,
`carringtonSiderealPeriodDays`, `carringtonSynodicPeriodDays` — with no call site yet.

## Behaviour changes (each one deliberate)

- **`src/cuda_laplaceSolver.cu:80`, kernel `kernel_iterate_spheric`.** The kernel-local
  `const hcFloat PI = 3.1415926535897` is deleted and the kernel now reads the global
  `constexpr double PI`. `hcFloat` is `-DhcFloat=double` (`Makefile:16`), so a double of
  14 significant digits is replaced by one of full precision; the grid spacings computed
  at `:122`, `:125` and `:126` shift by about two ulps. An accuracy improvement, but a
  real numerical change. **Verified by compilation only** — the project has no GPU test
  harness, so no test exercises this kernel.

Nothing else changed behaviour. In particular `r_sol` stays at 6.955E8 m: the IAU 2015
nominal value of 6.957E8 m would move every mapping result by ~0.03 % and is a scientific
decision (user confirmed, `NOTES.md`).

## Deliberately left, with reason

| left | reason |
| --- | --- |
| 3 × `bugprone-throwing-static-initialization` on `e3x/e3y/e3z` | Removing them needs `constexpr` constructors on `Vec<dim,T>` and `Vec3D` in `engine/math/hcVec.h` — another unit, and a template header nvcc also compiles. Recorded as a `\todo` on `e3x` and as the first item for the `hcVec` unit. |
| the 41 `86400` literals in 12 files, and `24.47` / `25.38` / `27.2753` | The constants are declared here; each replacement lives in another unit and is covered by that unit's tests. `\todo`s name the sites. |
| `overlayNumTheta` / `overlayNumPhi` | Not natural constants but the default resolution of the magnetic mapping images (`src/helioMagfield.cpp:284`, `src/interpMagField.cpp:638,639,677,1629,1630`). They belong to that unit. Note: the plan's item 7 wrongly assigned them to `engine/overlay.*`, which does not reference them at all. |
| 2 doxygen warnings | Neither is attributable to this pair, and neither is a project defect: both are artefacts of `doxy_check.py`'s own overrides, which set `GENERATE_HTML = NO` (`doxy_check.py:74`) and `CLASS_DIAGRAMS = NO` (`:76`) so the check writes no output. The real `documentation/Doxyfile` generates HTML correctly. What *is* real there is `EXTRACT_ALL = YES`, 18 obsolete tags, 118 documentation warnings across `engine/`, and `INPUT = ../engine` leaving `src/` and `main.cpp` undocumented — a project-wide item, see `NOTES.md`. |
| 15 compiler warnings from included headers | They come from `engine/math/hcVec.h` and below, unchanged before and after. |
| — | *(the 2 T02 findings that stood here were a false positive and have been fixed in the tool, see below)* |

**On the 5 → 0**: 2 of the 5 before-points were T02 false positives (`Makefile:389` discovers
tests by wildcard, so no test file is ever named literally in a build file; the audit
concluded they could not be run). The check was corrected in `tool-refactor-cpp` after this
unit was finished, so the before-snapshot carries them and the after-snapshot does not.
**Like for like, under the corrected heuristic, this unit went 3 → 0**: `C04` (the `r_sol`
macro, medium) and `D04` (nothing documented, low), both resolved. The project score in the
ledger has the same discontinuity — see `NOTES.md`.

| ~~2 audit T02 findings~~ | **Fixed in the tool, not left.** `Makefile:389` discovers tests with `$(wildcard tests/test_*.cpp)`, so no test file is ever named literally in a build file. The audit's T02 check looks for the filename and concludes the test cannot be run. It can: `make check` builds and runs it. |

## Verification

| check | result |
| --- | --- |
| `make clean && make -j16` | exit 0, **923 warnings, 0 errors, 102 s** — identical warning count to the pre-refactor baseline (`refactor/build/2026-09-24T222711.log` vs `2026-09-24T173358.log`) |
| `make check` | 76 passed, 10 skipped, exit 0 — unchanged from before the unit |
| `make check SANITIZE=1` | 76 passed, 10 skipped, exit 0, no sanitizer report |
| `tu.py check --werror` on the pair | 0 warnings, 0 errors in the target files |
| `tu.py tidy` on the pair | 11 → 3 diagnostics; the 3 are the deferred `hcVec` item |
| `doxy_check.py` on the pair | 0 warnings attributable to the pair (2 Doxyfile config warnings remain) |
| `python3 tools/genmakedeps.py --check` | clean, after the `<numbers>` include was added |
| `git status --short` | only the pair, the test file and `refactor/` |

Project audit score: **6082 → 6014** on the heuristics in force at the time, high findings
211 → 193, pairs with tests 0 → 24 (the tests commit `500e547` plus this unit); the pair
count rose 100 → 106 because the test files are now counted as pairs. Re-ranked immediately
afterwards with the two corrected heuristics the project stands at **6019** (high 196,
21 pairs with tests), and that is the baseline the next unit is measured against.

## Commits

| commit | pass |
| --- | --- |
| `90306d7` | C — constexpr constants, const axis vectors |
| `94801b9` | E — documentation |
| `26c8878` | F — the contract as compile-time assertions |

## Next candidates

`track.py rank`, top of the project: `engine/hcItem` 233, `src/instrument` 232,
`engine/hcMenu` 228, `engine/hcTimetable` 175, `engine/hcDFragment3D` 169.
The level01 order in `HANDOFF.md` continues with **`engine/hcTime`** (L, 57 files include
it, and its leap-second and default-constructor decisions gate every unit that tests
dates), then `hcTools`, `hcSet`, `hcSortedList`, `negotiator`, `hcTimetable`.
