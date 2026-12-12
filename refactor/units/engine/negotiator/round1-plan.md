# Refactoring plan: engine/negotiator

Files: `engine/negotiator.h`, `engine/negotiator.cpp` (704 lines together). Classes: `glsl_type_set` (a struct); otherwise globals and free functions.
Snapshot `before` taken 2026-09-24 @ 6c01918.

| | before |
| --- | ---: |
| audit score (high / medium / low) | 32 (2 / 6 / 10) |
| public members documented | 0 / 2 |
| compiler warnings in the target files | 38 (`-Wsign-conversion` ×13, `-Wold-style-cast` ×11, `-Wfloat-conversion` ×8, `-Wconversion` ×5, unused variable) |
| clang-tidy diagnostics | 415 (magic numbers ×240 — the contour tables and colours; non-const globals ×41; `init-variables` ×24; owning-memory ×20; `no-malloc` ×18; C-style casts ×11; `bugprone-throwing-static-initialization` ×9; …) |
| doxygen warnings | 0 (2 config notices) — but only because nothing is documented *and* there is no `\file`, so Doxygen sees no free functions at all |
| tests referencing the unit | none |

Call sites (files outside the unit): the header is included by `hcDFragmentND.h`/`hcDObjectND.h`, i.e. by the whole scene graph and everything drawing. Per symbol: `drawScale` 14, `windowWidth` 11, `windowHeight` 10, `aspectRatio` 9, `origin3D` 7, `checkOGLError` 6, `hyperpac` 4, `speedConstant` 4, `debugTriang` 4, `createWSOlikeContourMap` 2 (`src/pfss.h`, `engine/application.cpp`), `initGlobals` 1 (`main.cpp`), `objectID` 2 (`hcScene2D`), pixel↔relative conversions 1 each (`engine/hcMenu.cpp`), `isBitSet` 1, `parkerBackmapping` 1 (`src/interpMagField.cpp`), `widthPixelScale`/`heightPixelScale` 2 (`engine/overlay.cpp`, **`src/pfss.cpp`**), `stdCamera3D` 2, the other cameras/lights/matrices 1–2 each. **Zero uses**: `debugMenu`, `nanCheckLaplaceSolver`, `printAllUniforms`, `type_set`, `changeEndian`, `getInt` (×2), `getIntLE`, `relPosToPixPos`, `getRelLength`, `createWSOlikeContourMap_inMem`, `parseStringOption` (declared `:96`, never defined), `checkBit` (defined `negotiator.cpp:383`, never declared).

## What this unit is

The engine's global state and its junk drawer. (1) **Globals**: references to the engine object's window size (`main.cpp:40` binds `windowWidth` to `hyperpac.windowWidth`), pixel scales, identity matrices, a standard camera, light and projection, mouse/zoom/speed sensitivities, three debug flags, `drawScale = 1/(1.5·r_sol)` (`negotiator.cpp:13`) — all defined in this TU, several with dynamic initialisers (`identityProjection4D(-1,1,…)` `:26`, the matrices and cameras `:21–29`), and patched up at runtime by `initGlobals()` (`:312–325`) because static initialisation order across TUs cannot be relied on. (2) **GL diagnostics**: `checkOGLError` (`exit(1)` on any GL error, `:139–148`), `printAllUniforms` and the 63-entry GLSL type table (`:35–99`, unused). (3) **Contour maps**: `createWSOlikeContourMap` (file → BMP via SOIL, `:158–310`) and `createWSOlikeContourMap_inMem` (`:440–582`) — the same 150 lines twice, with `malloc`/`free`, a `strcat` into `char newfilename[1000]` (`:300–304`), and a contour table where entries 9 and 10 repeat 7 and 8 (`:216–217`, `:490–491` — `±10` twice; `±20` intended?). (4) **Byte order / bits**: `changeEndian`, `getInt`, `getIntLE`, `isBitSet`, `checkBit` — unused except `isBitSet`. (5) **Pixel ↔ relative coordinates** for the menu (`:327–355`). (6) `parkerBackmapping` — a second Parker back-mapping next to `hcTools`' three (`hcTools.cpp:415–462`), with a different convention (always differential rotation). (7) The `objectIdentifier` enum of drawable kinds (`:64–71`), used by `hcScene2D` only.

GL (`<GL/glew.h>`, `<GLFW/glfw3.h>`) enters every includer through this header under `#ifdef GUI`; the whole scene graph therefore cannot be compiled or tested without the GUI toolchain.

## Findings that decide the plan

- [x] **L01 high** `negotiator.h:26` — confirmed (`using namespace std` under `#ifdef WIN32`; wrong on every platform, dead on this one). Remove.
- [x] **M03 medium** `negotiator.cpp:178–239`, `:452–509` (malloc ×11, free ×7), `:302–303` (strcat into a 1000-byte buffer from an arbitrary filename — overflow) — confirmed.
- [x] **L13 medium** `:146` `exit(1)` in `checkOGLError` — confirmed; a GL error kills the process without a stack.
- [x] **D04 medium**, **D01** — confirmed; 21 free functions and 20 globals, none documented, no `\file` — the unit is invisible to Doxygen today.
- [x] **T01 high** — confirmed.
- [x] **S10 / L18 (heuristics under-reported; tidy `avoid-non-const-global-variables` ×41, `throwing-static-initialization` ×9)**: 20 mutable globals with cross-TU dynamic initialisation; `initGlobals()` exists to work around the order problem. This is the finding that decides the shape of the plan.
- [x] **Duplication (L09)**: the two contour functions differ only in input (FITS file vs float array) and output (BMP vs array); one implementation with the file variant calling it.
- [x] **Dead code**: 13 symbols with zero external uses (list above), a declared-never-defined function (`parseStringOption`, `:96`), a defined-never-declared one (`checkBit`), a duplicate declaration (`getRelLength`, `:104` and `:112`), a 63-entry table for an unused printer.
- [x] **Misplaced**: `parkerBackmapping` (physics, duplicate of `hcTools`), the contour maps (imaging), byte-order helpers (I/O), `objectID` (scene graph), `widthPixelScale` used by `src/pfss.cpp` (science code reading a rendering global — a dependency the map's "engine ← src" edge count already flags).
- [x] **M05**: C casts `(float*)malloc(...)`, `(uint*)` ×11.
- [x] `isBitSet` (`:424–429`) returns `i & (1<<k)` as `bool` after a `printf` warning that says "float range" — wrong message; `1<<k` for k ≥ 31 is UB (`bugprone` `BitwiseShift`).

## What a portfolio reviewer would notice first

- Twenty mutable globals, a function called `initGlobals()`, and an `extern hcEngine hyperpac;` — the engine is a global variable.
- 150 lines duplicated with `malloc`, C casts and `strcat` into a fixed buffer.
- `exit(1)` on a GL error.
- A 63-line table and a dozen functions that nothing calls.

## Plan

Option A (recommended, the honest one): **dissolve the unit.** The globals become a struct owned by the engine (`hcEngine`/`Application` already exists) and are reached through it; the helpers go to where they belong; `negotiator.h` disappears. That is XL in call sites (everything drawing includes it) and is a design change of the engine — it needs the user's go-ahead and its own step. Option B (this step, M): make the unit honest in place — remove dead code, dedupe, replace `malloc`, `constexpr` what is constant, document what is left, tests for the pure parts — so that option A later is a move, not a rewrite.

| # | Findings | Change | Behaviour | API / call sites | Pass |
| --- | --- | --- | --- | --- | --- |
| 1 | T01 | tests for the pure parts: byte-order helpers (before deleting them, to decide), `isBitSet`, pixel↔relative conversions with set scales, `parkerBackmapping` against `hcTools::parkerBackmapHGC_s` (do they agree? if not, which is right), contour map in-memory on a 4×4 synthetic field (expected colours per cell) | — | — | tests |
| 2 | dead code | delete `debugMenu`, `nanCheckLaplaceSolver`, `printAllUniforms` + `type_set`, `changeEndian`, `getInt`×2, `getIntLE`, `checkBit`, `relPosToPixPos`, the second `getRelLength` declaration, `parseStringOption`; keep `isBitSet` (1 use) | none | 0 external files | D |
| 3 | L09 M03 M05 | one `createWSOlikeContourMap` over `std::vector<uint32_t>`, the file version = load FITS → call it → save; contour tables as `static constexpr std::array` with the `±10` duplicate resolved (question); colours via `char2RGBA8` in a `constexpr` table | preserved (same pixels — pinned by the 4×4 test); the duplicate contour entries change *nothing* today and stay unless the user says `±20` | `src/pfss.h`, `engine/application.cpp` (same signature) | B/D |
| 4 | S10 | constants that are constants: `drawScale` → `inline constexpr`; identity matrices/origins → `inline const` in `hcConstants` next to `e3x` (or `constexpr` once `Vec`/`Matrix` constructors are); the *mutable* ones (`widthPixelScale`, sensitivities, `stdCamera3D`, `stdLight`) grouped into `struct hcEngineState { … }` with one `extern hcEngineState engineState;` and `initGlobals()` becoming its constructor — the same names reachable as `engineState.mouseSensitivity` | preserved | mutable globals: ~20 files for the renames — do only if the user takes option A; otherwise this item is limited to the constants (0 renames) | A |
| 5 | L13 | `checkOGLError` → throws `std::runtime_error` (or returns the error and the caller decides); `exit` gone | changed: a GL error is an exception (caught in the engine loop, which then exits with the message) | 6 call sites unchanged | D |
| 6 | (misplaced) | `parkerBackmapping` → delete, its one caller (`src/interpMagField.cpp`) uses `hcTools`' `parkerBackmapHGC_s` with `constRotSpeed = false` (**verify equivalence in item 1 first**); `objectID` → `enum class` in `hcScene2D`; byte-order helpers gone (item 2) | preserved if the equivalence test passes | 3 files | D |
| 7 | L01 L03 | `using namespace std` out; `"string.h"` → `<cstring>` (then unneeded); `<stdio.h>` gone with `printf` | — | includers relying on the WIN32-only directive: none on Linux | D |
| 8 | C | `const`/`constexpr` on every table and local (`init-variables` ×24, `misc-const-correctness` ×6 in tidy); `[[nodiscard]]` on the conversions | preserved | none | C |
| 9 | D04 D01 | `\file` (what the unit is *for*, and that it is the engine's global state — honestly), every remaining global with its owner and its initialisation point, every function | — | — | E |
| 10 | F | sanitizer run; `static_assert`s on the constants | — | — | F |

## Test strategy

Everything not touching GL is testable: the contour algorithm on a synthetic 4×4 array (both signs, both `mapNo` tables), conversions with `widthPixelScale = 400`, bit helpers, the Parker comparison. `checkOGLError`/`printAllUniforms` need a GL context — not testable headless; `printAllUniforms` is deleted, `checkOGLError` becomes three lines. The globals' initialisation order is *not* testable in a unit test; the fix (item 4) is the test.

## Behaviour changes proposed

- `checkOGLError`: `exit(1)` → exception (item 5).
- If the user confirms the contour table typo (`±10` twice), the second pair becomes `±20` — a visible change in every coronal contour map; otherwise unchanged.
- `parkerBackmapping` replaced by the `hcTools` function only if the item 1 test shows identical results.

## Deferred, with reason

- Option A (the engine state struct, `negotiator.h` removed): 20+ files, an engine design decision — the handoff asks for it explicitly.
- Removing the GL headers from the scene graph's include path: only possible after option A.
- `src/pfss.cpp` reading `widthPixelScale`: belongs to the pfss unit's refactoring (science code must not read rendering state).

## Questions for the user

1. Option A now (engine state struct, dissolve the header) or option B first?
2. Contour table: is `contours[9,10] = ±10` (`negotiator.cpp:216–217`) a typo for `±20`?
3. Is any of the dead code (`changeEndian`, `getInt*`, `printAllUniforms`) kept for planned work, or may it go?
4. Should a GL error throw, or should the engine keep the exit-on-error policy (then at least with a message and without `exit` inside a library function)?

## Risks

- The scene graph and every drawable include this header: any rename recompiles the project (100 s clean build — acceptable) and the tests of the scene graph do not exist yet, so option A has no safety net except the full build and the sanitizer run of the application.
- The Parker replacement (item 6) changes science results if the two functions disagree — hence the test first, and the change only on equality.

## Size estimate

**M** for option B (a day with tests); **XL** for option A (engine state object, 20+ files, a design step of its own). Touches `hcConstants` (constants move there), `hcTools` (Parker functions), `hcEngine`/`main.cpp` (`initGlobals`, the `hyperpac` global).
