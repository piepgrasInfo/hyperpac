# Refactoring plan: engine/hcDrawOptions

Files: `engine/hcDrawOptions.h`, `engine/hcDrawOptions.cpp`. Classes: hcDrawOptions.
Snapshot `before` taken 2026-09-28T22:22:23 @ 1d55c7b.

| | before |
| --- | ---: |
| audit score (high / medium / low) | 22 (1 / 3 / 11) |
| public members documented | 4 / 15 |
| compiler warnings in the target files | 10 |
| clang-tidy diagnostics | 29 |
| doxygen warnings | 15 |
| tests referencing the unit | none |

Call sites (`usages.py`): 11 files outside the unit, all of them the scene graph — every fragment holds one
(`hcDFragmentND::drawOptions`), the fragment makers default-construct one (`hcDrawOptions draw;`, 20 places) and set
fields; the renderers read them per fragment per frame (`hcScene3D.cpp:294-533`, `hcScene2D.cpp:100-154`). **No
caller** of the ten-argument constructor or of `dump()`: both are parked. Level 6 (Scene Graph), its first unit.

## Findings that decide the plan

- [x] **S01 medium** — confirmed: the copy constructor (through `operator=`, S04) and the assignment copy every member,
  which is what the compiler's do. Rule of zero; the defaults become default member initializers.
- [x] **C01 medium** — `dump()` reads only: `const` (if kept).
- [x] **D01 medium** — confirmed: 11 of 15 undocumented. What each flag does is in the renderers: `visible` skips the
  fragment, `backfaceCulling` / `depthTest` / `useBlending` switch `GL_CULL_FACE` / `GL_DEPTH_TEST` / `GL_BLEND`,
  `useTexColor` binds the fragment's texture, `monoColorTexture` / `computeLighting` / `seamlessTextures` become the
  3D shader's uniforms (`monoColorTexture` only in 2D), `renderingMode` is `glDrawElements`' primitive, `color` the
  mono texture an object makes for a fragment (`hcDObjectND.h:248`).
- [x] **T01 high** — no tests: characterization tests first.
- Also: the ten-argument constructor's parameters shadow every member (the 10 compiler warnings); `typedef` (L08);
  `negotiator.h` included and unused; `dump()` prints "computeLightning".

## Plan

| # | Findings | Change | Behaviour | API / call sites | Pass |
| --- | --- | --- | --- | --- | --- |
| 1 | T01 | characterization tests: defaults, the ten-argument constructor, copies, `dump()`'s lines | — | — | tests |
| 2 | S01, S04, S08 | rule of zero; default member initializers | preserved | none | A |
| 3 | parked | the ten-argument constructor and `dump()`: as decided (question 1) | preserved | none: no callers | A/D |
| 4 | C01, L08, L03 | `dump() const`; `using uint`; `<cstdio>` | preserved | none | C/D |
| 5 | — | `negotiator.h` out | preserved | — | D |
| 6 | D01, D04 | `\file`, the class and every member, from the renderers' use | — | — | E |
| 7 | — | contract: trivially copyable, `static_assert`s | — | — | F |

## Behaviour changes proposed

- `dump()`'s "computeLightning" becomes "computeLighting" — output of a function nobody calls.

## Deferred, with reason

- The flags stay public data: the fragment makers set them field by field (20 places) and the renderers read them;
  the class is a plain value, documented as such.

## Questions for the user

1. The ten-argument constructor and `dump()` have no caller. Keep or remove? Without any user-declared constructor
   the class is an aggregate, and C++20 designated initializers (`hcDrawOptions{.depthTest = false}`) would replace the
   eight-bool constructor readably — but they skip the defaults of the fields they don't name only if every field
   has a default member initializer, which pass A gives them.

## Decisions (asked 2026-09-28, answered)

1. **Keep both, refactored**: the ten-argument constructor stays, its parameters renamed so they no longer shadow the
   members (a member initializer list); `dump()` stays, `const`, its label fixed (DO1: "computeLightning").

Scene 2 before the unit: 158.3 fps, 6.3 ms a frame (`<perf>`, headless, 60 s).

## Risks

- None for behaviour: a value type of ten fields. The scene graph copies it per fragment; trivially copyable after
  pass A, so no slower (scene 2's frame time is measured before and after, as for every level-6 unit).
