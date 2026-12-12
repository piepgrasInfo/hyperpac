# Refactoring plan: engine/hcConstants

Files: `engine/hcConstants.h`, `engine/hcConstants.cpp` (25 lines together). Classes: none.
Snapshot `before` taken 2026-09-24 @ 6c01918 (clean tree apart from untracked files).

| | before |
| --- | ---: |
| audit score (high / medium / low) | 8 (1 / 1 / 1) |
| public members documented | 0 / 0 (no doc comment anywhere in the file) |
| compiler warnings in the target files | 0 (15 in the headers it pulls in) |
| clang-tidy diagnostics | 11 |
| doxygen warnings | 0 (2 config notices) |
| tests referencing the unit | none |

Call sites (`usages.py`): every symbol is used project-wide — `PI` in 37 files (347 lines), `r_sol` in 31 files (268 lines), `deg2rad` 14, `AU` 8, `rad2deg` 5, `overlayNumTheta/Phi` 3, `e3x/e3y/e3z` 2–4, `eclipObliquity` 2, `solarSiderialRotSpeed` 1. The header is included, directly or through `negotiator.h`, by most of the engine.

## What is in this unit

| symbol | declared as | value | unit (undocumented today) | uses |
| --- | --- | --- | --- | ---: |
| `r_sol` | `#define` (`hcConstants.h:7`) | 6.955E8 | m (older value; IAU 2015 nominal is 6.957E8) | 31 files |
| `PI` | `const double` (`:8`) | π to 67 digits | — | 37 files |
| `AU` | `const double` (`:9`) | 149597870700 | m | 8 |
| `solarSiderialRotSpeed` | `const double` (`:10`) | 14.713·π/180 | **rad per day**, not per second — the name does not say | 1 |
| `deg2rad`, `rad2deg` | `const double` (`:11–12`) | | | 14, 5 |
| `eclipObliquity` | `const double` (`:13`) | 84381.448″ → rad | rad, J2000 (Laskar 1986) | 2 |
| `overlayNumTheta`, `overlayNumPhi` | `const uint` (`:15–16`) | 100, 200 | grid size of the overlay renderer — not a natural constant | 3 |
| `e3x`, `e3y`, `e3z` | `extern Vec3D` (`:18`, defined `hcConstants.cpp:3–5`) | unit vectors | — | 4 |

## Findings that decide the plan

- [x] **C04 medium** `hcConstants.h:7` — confirmed. `r_sol` is the only macro among the constants; it has no type, no scope, and cannot be shadowed safely. `inline constexpr double r_sol = 6.955E8;` is source-compatible with all 268 uses (none is inside a preprocessor condition: `grep -rn "#if.*r_sol"` is empty).
- [x] **D04 low** `hcConstants.h:1` — confirmed; nothing in the file is documented, and the units are exactly what a reader needs here.
- [x] **T01 high** — confirmed; the natural test is compile-time (`static_assert`).
- [x] **S10 / L18 (heuristics missed it; tidy `cppcoreguidelines-avoid-non-const-global-variables` ×6, `bugprone-throwing-static-initialization` ×3)** `hcConstants.h:18`, `hcConstants.cpp:3–5` — `e3x/e3y/e3z` are *mutable* globals with dynamic initialisation in one translation unit. Any other global that uses them during its own static initialisation (the engine keeps several: `negotiator.cpp:21–29`) reads them before or after construction depending on link order — the static-initialisation-order problem. Fix: `inline const Vec3D e3x{1.0, 0.0, 0.0};` in the header (C++17 inline variable, one definition, constant-initialised if `Vec`'s constructor becomes `constexpr` — that is a one-line change in `hcVec.h`, otherwise still initialised before any dynamic initialiser in the same TU uses it).
- [x] **C04 (missed): `const double` is not a constant expression for device code.** `src/cuda_laplaceSolver.cu:80` redefines `const hcFloat PI = 3.1415926535897` (13 digits, different value) because a namespace-scope `const double` cannot be used in `__device__` code. `constexpr double PI` can (scalar constexpr variables are usable in device code when not ODR-used). The duplicate then goes away. `modernize-use-std-numbers` (tidy) suggests `std::numbers::pi` (C++20) — use it as the initialiser, keep the name `PI` for the 347 uses.
- [x] **Duplicated literals elsewhere** — `src/instrument.cpp:1749` `99.1/6.955E8` (should be `r_sol`); `86400` (seconds per day) hand-written in 12 places (`engine/hcTools.cpp:369–382`, `engine/hcOrbit.cpp:89–108`, `src/carRotInfo.cpp:402`, `src/flares.cpp:343,354`, `src/XuBorovskyCompare.cpp:1647,1655`, `engine/hcTrajectory.cpp:87–88`, `engine/testEnv.cpp:140,1233`); `25.38` (Carrington period, days) `src/carRotInfo.cpp:402`; `27.2753` (synodic period) `engine/testEnv.cpp:140`; `24.47` (rotation period used for constant-speed backmapping) `engine/hcTools.cpp:457`. These belong here as named constants — cross-unit, deferred (each replacement touches the owning unit's tests).
- [x] **Misplaced constants** — `overlayNumTheta/Phi` are rendering parameters of the overlay unit (3 users: check `engine/overlay.*`), not natural constants; `Vec3D` is included only for three unit vectors, which makes every user of a physical constant pull in the whole vector header.
- [x] **`uint` in `:15` comes from `hcVec.h`'s typedef** — the file does not declare what it uses (the include pass kept the include for that reason).

## What a portfolio reviewer would notice first

- A `#define` for the solar radius next to `const double` for π — two styles in ten lines.
- No units anywhere; `solarSiderialRotSpeed` is per day and nothing says so.
- Mutable global vectors for the coordinate axes.
- A second π in a `.cu` file because this one could not be used there.

## Plan

| # | Findings | Change | Behaviour | API / call sites | Pass |
| --- | --- | --- | --- | --- | --- |
| 1 | T01 | `tests/test_hcConstants.cpp`: `static_assert`s on values and types (`r_sol == 6.955e8`, `deg2rad * 180 == PI`, `rad2deg * deg2rad == 1` within eps, `AU` in m), `e3x·e3y == 0`, `|e3z| == 1`; runtime check that the `.cu` π equals `PI` until item 4 removes it | — | — | tests |
| 2 | C04 | `r_sol` macro → `inline constexpr double r_sol = 6.955E8;`; all `const double` → `inline constexpr double`; `PI` initialised from `std::numbers::pi_v<double>` | preserved (same values; `PI` gains 1 ulp of accuracy vs the literal? — no: the literal already exceeds double precision) | none (names unchanged) — 37 files recompile | C |
| 3 | S10 | `e3x/e3y/e3z` → `inline const Vec3D` in the header; `hcConstants.cpp` becomes empty and is removed from the Makefile (`H_hcConstants` stays); make `Vec<dim,T>`'s constructors `constexpr` in `hcVec.h` if that compiles under nvcc, else leave `const` | preserved | `hcConstants.o` removed from `OBJECTS` (Makefile) | A/B |
| 4 | C04 | `src/cuda_laplaceSolver.cu:80`: delete the local `PI` once `PI` is constexpr | preserved (values agree to 13 digits; the local one was less precise — say so in the report) | 1 call site | C |
| 5 | D04, D01 | `\file` block; one line per constant with value source, unit and reference (IAU 2015 for AU; Laskar 1986 for the obliquity; the origin of 6.955E8 — the user knows) | — | — | E |
| 6 | — | Named constants for the duplicated literals: `secondsPerDay`, `carringtonRotationPeriodDays = 25.38`, `solarSynodicPeriodDays = 27.2753`, `solarRotationPeriodDays = 24.47` — *declared here now*, uses migrated when each owning unit is refactored | preserved | none until migration | C |
| 7 | (misplaced) | Move `overlayNumTheta/Phi` to the overlay unit — deferred to that unit; note here | — | 3 files | deferred |

## Test strategy

Compile-time only: a test translation unit of `static_assert`s (item 1) that is compiled as part of `make check`. The unit vectors need one runtime check if `Vec`'s constructor is not `constexpr`. Nothing here needs a fixture.

## Behaviour changes proposed

- none. In particular **not** updating `r_sol` to the IAU 2015 value (6.957E8 m): it changes every mapping result by 0.03 % and belongs to a scientific decision, not a refactoring. Listed under questions.

## Deferred, with reason

- Migration of the twelve `86400` and the period literals (item 6): each lives in another unit and is covered by that unit's tests.
- A namespace (`hc::constants` or `hyperpac::`) for these names: the project has no namespaces at all; introducing one here alone would be inconsistent. Project-wide decision (question).
- `overlayNumTheta/Phi` relocation (item 7).

## Questions for the user

1. Keep `r_sol = 6.955E8` (and document its source), or move to the IAU 2015 nominal 6.957E8 in a separate, flagged change?
2. Start using namespaces (`hc::`) — for the whole project, or not at all?
3. Keep the names (`r_sol`, `PI`, `AU`) as they are? They are used in 300+ lines; renaming for style is not worth the churn unless a namespace comes anyway.

## Risks

- `constexpr` vectors require `Vec`'s constructor to be `constexpr` under both g++ and nvcc (`__host__ __device__ constexpr` is allowed); if nvcc objects, fall back to `inline const`.
- Any code that took the address of `e3x` (`&e3x`) keeps working with `inline const`; a `Vec3D&` non-const reference to them would stop compiling — `usages.py e3x` shows only value uses (4 lines).

## Size estimate

**S** — an hour including the test file and the Makefile line. Touches `engine/math/hcVec.h` (constexpr constructor, optional), `src/cuda_laplaceSolver.cu` (one deletion), the Makefile (one object). Every other level01 unit that uses `PI`/`r_sol` merely recompiles.

---

## Decisions taken — execution session, 2026-09-24

Re-baselined at `500e547` (the tests commit); audit score 5 (0 high / 1 medium / 3 low),
0 warnings in the target files, 11 clang-tidy diagnostics, 2 doxygen config notices.
`tests/test_hcConstants.cpp` already exists (6 tests, green plain and under ASan/UBSan),
so plan item 1 is done — it is extended in pass F rather than written from scratch.

Project-wide, agreed with the user and written to `NOTES.md`: **no namespaces**;
**`r_sol` stays 6.955E8**; **`hcTimetable` is kept** and refactored last; **one commit
per pass**.

### Corrections to the plan above

* **Item 3 is reduced.** `inline constexpr Vec3D` would require `constexpr` constructors
  and destructors on `Vec<dim,T>` and `Vec3D` in `engine/math/hcVec.h` — another unit, a
  template header that nvcc also compiles. Rule 2 forbids it. Instead: `extern const Vec3D`
  in the header, `const Vec3D` in the source. All four call sites
  (`hcCamera.cpp:104,433,436,441`, `hcProjection.cpp:89,92,100`, `hcStarSystem.cpp:88`) use
  only `Vec3D::cp` and `Vec3D::isNullVector`, both `const` (`hcVec.h:795,801,151`), so the
  change is source-compatible. `hcConstants.cpp` therefore **stays**, and the Makefile is
  **not** touched. This clears the 6 `cppcoreguidelines-avoid-non-const-global-variables`
  diagnostics; the 3 `bugprone-throwing-static-initialization` ones survive and are
  deferred to the `hcVec` unit with that reason.
* **Item 7 was wrong about the owner.** `overlayNumTheta/Phi` are not referenced by
  `engine/overlay.*` at all. Their real users are `src/helioMagfield.cpp:284` and
  `src/interpMagField.cpp:638,639,677,1629,1630` — they are the default resolution of the
  magnetic-mapping output images. Deferred to that unit, not to overlay; documented here
  as such in pass E.
* **Item 6 is concrete.** `secondsPerDay` is declared `int`, not `double`: of its twelve
  sites, `hcTools.cpp:369–382` rely on integer division into `uint`, while
  `hcOrbit.cpp:89,100,108` and `hcTime.cpp:718` are double arithmetic. An `int` constant
  preserves both; a `double` one would silently turn the first group into floating-point
  division. Names, with the literal each replaces later:
  `secondsPerDay` (86400), `solarEquatorialRotPeriodDays` (24.47, `hcTools.cpp:457`),
  `carringtonSiderealPeriodDays` (25.38, `carRotInfo.cpp:402`),
  `carringtonSynodicPeriodDays` (27.2753, `testEnv.cpp:140`).
* **`solarSiderialRotSpeed` → `solarSiderealRotSpeed`** (spelling). It has **no production
  call site** — `usages.py` and grep find only `tests/test_hcConstants.cpp:39,40`. The unit
  (radians per *day*) and the frame (equatorial; it is the A term of the Snodgrass law at
  `hcTools.cpp:400`, and 24.47 d is its rounded reciprocal — exact value 24.4681 d) go into
  the doc comment rather than the name.
* **`PI` is initialised from `std::numbers::pi_v<double>`.** nvcc 13.4 compiles `<numbers>`
  at its default standard (verified with a probe TU), so the header stays usable from
  `.cu` files. `tests/test_hcConstants.cpp:19` already asserts the two are bit-identical.

### Behaviour change, accepted

`src/cuda_laplaceSolver.cu:80` — the kernel-local `const hcFloat PI = 3.1415926535897`
is deleted so the kernel reads the global `constexpr double PI`. `hcFloat` is
`-DhcFloat=double` (`Makefile:16`), so this is a double of 14 significant digits being
replaced by one of full precision: grid spacings at `:122,125,126` shift by ~2 ulps.
An accuracy improvement, but a real numerical change, and **verified by compilation only**
— there is no GPU test harness in this project.

### Pass assignment (one commit each)

| pass | content |
| --- | --- |
| C — const | `r_sol` macro → `inline constexpr`; all `const double` → `inline constexpr`; `PI` from `std::numbers`; `e3x/e3y/e3z` → `extern const`; rename `solarSiderialRotSpeed`; the four new constants; delete the CUDA duplicate; test file updated to match |
| E — docs | `\file` block, one documented line per constant with value, unit, frame and source |
| F — tests | `static_assert`s now that the constants are constant expressions; the new constants pinned; the deferred items named |

Passes A, B and D are empty for this unit: there is no class, no owning pointer and no
`using namespace`, commented-out code or C header in the pair.
