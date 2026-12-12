# Refactored: engine/hcDrawOptions

## engine/hcDrawOptions — before → after

| | before | after |
| --- | ---: | ---: |
| audit score | 22 | 6 |
| high / medium / low | 1 / 3 / 11 | 0 / 0 / 6 |
| public members documented | 4 / 15 | 12 / 12 |
| compiler warnings (target files) | 10 | 0 |
| compiler warnings (other headers) | 0 | 0 |
| clang-tidy diagnostics | 29 | 1 |
| doxygen warnings | 15 | 2 |
| tests referencing the unit | 0 | 1 |

before: 2026-09-28T22:22:23 @ 1d55c7b
after: 2026-09-28T22:37:39 @ 01f03e3 (dirty tree: 1 files)

### Audit findings by id

| id | before | after |
| --- | ---: | ---: |
| C01 | 1 | 0 |
| C02 | 1 | 1 |
| D01 | 1 | 0 |
| D04 | 1 | 0 |
| L03 | 1 | 0 |
| L08 | 1 | 0 |
| L10 | 2 | 2 |
| L11 | 2 | 2 |
| S01 | 1 | 0 |
| S04 | 1 | 0 |
| S08 | 1 | 0 |
| S09 | 1 | 1 |
| T01 | 1 | 0 |

### Compiler warnings in the target files: 10 fixed, 0 new, 0 unchanged

**fixed**
- `engine/hcDrawOptions.cpp:38` declaration of ‘renderingMode’ shadows a member of ‘hcDrawOptions’ [-Wshadow]
- `engine/hcDrawOptions.cpp:38` declaration of ‘color’ shadows a member of ‘hcDrawOptions’ [-Wshadow]
- `engine/hcDrawOptions.cpp:38` declaration of ‘visible’ shadows a member of ‘hcDrawOptions’ [-Wshadow]
- `engine/hcDrawOptions.cpp:38` declaration of ‘seamlessTextures’ shadows a member of ‘hcDrawOptions’ [-Wshadow]
- `engine/hcDrawOptions.cpp:38` declaration of ‘useBlending’ shadows a member of ‘hcDrawOptions’ [-Wshadow]
- `engine/hcDrawOptions.cpp:37` declaration of ‘computeLighting’ shadows a member of ‘hcDrawOptions’ [-Wshadow]
- `engine/hcDrawOptions.cpp:37` declaration of ‘monoColorTexture’ shadows a member of ‘hcDrawOptions’ [-Wshadow]
- `engine/hcDrawOptions.cpp:37` declaration of ‘useTexColor’ shadows a member of ‘hcDrawOptions’ [-Wshadow]
- `engine/hcDrawOptions.cpp:37` declaration of ‘backfaceCulling’ shadows a member of ‘hcDrawOptions’ [-Wshadow]
- `engine/hcDrawOptions.cpp:37` declaration of ‘depthTest’ shadows a member of ‘hcDrawOptions’ [-Wshadow]

### clang-tidy by check

| check | before | after |
| --- | ---: | ---: |
| cppcoreguidelines-prefer-member-initializer | 20 | 0 |
| cppcoreguidelines-avoid-magic-numbers | 4 | 1 |
| cppcoreguidelines-special-member-functions | 1 | 0 |
| modernize-use-using | 1 | 0 |
| modernize-deprecated-headers | 1 | 0 |
| cppcoreguidelines-pro-type-member-init | 1 | 0 |
| readability-make-member-function-const | 1 | 0 |

### doxygen by category

| category | before | after |
| --- | ---: | ---: |
| config | 2 | 2 |
| incomplete | 1 | 0 |
| undocumented | 12 | 0 |

## What changed, by pass

One class, `hcDrawOptions`: the ten flags every fragment carries and the renderers apply per frame.

- **tests** — 4 characterization tests: the defaults, the ten-argument constructor field by field (every field
  different from its default, so a swapped pair shows), copy and assignment, `dump()`'s output; the last skipped for
  DO1 (`2775556`).
- **fix** — DO1: `dump()` labelled `computeLighting` "computeLightning" (`5e58534`), as decided.
- **A structure** — rule of zero: the copy constructor (through `operator=`) and the assignment copied every field,
  as the compiler's do. The defaults are default member initializers — the colour the literal `0xFFC8C8C8`, what
  `char2RGBA8(200, 200, 200, 255)` gives, which the test compares with (the header does not include hcTools). The
  ten-argument constructor, kept as decided, uses a member initializer list with parameters that no longer shadow
  the fields (`b0a5aa7`). 10 warnings → 0.
- **B memory** — nothing: ten scalars.
- **C const / D cleanup** — `dump() const`; `using` for the typedef; `<cstdio>`; `negotiator.h` out; Makefile
  dependencies regenerated (`cd6a36c`).
- **E docs** — `\file`, the class, every field as `hcScene3D::draw`, `hcScene2D::draw` and `3DShader.fs` use it
  (`c9000a9`). doxygen 15 → 0.
- **F tests** — the contract: trivially copyable, `noexcept` default construction and copies (`01f03e3`).

## API changes and the call sites updated

- Copy constructor and assignment: the compiler's now — the same semantics. Constructor parameter names only.
- No call site changed.

## Behaviour changes (each one deliberate)

- DO1 (decided): `dump()` prints "computeLighting:". It has no caller.

## Deliberately left, with reason

- **The ten-argument constructor and `dump()`** — no caller; kept, refactored, as decided (question 1 of the plan).
  The audit's L10/L11 (ten parameters, eight bools) are that constructor.
- **S09, public fields** — a plain value, set field by field by the fragment makers (20 places) and read by the
  renderers; the class documentation says so.
- **C02** — `GLuint` by value: an integer, not a class (a false positive of the audit).
- **clang-tidy 1** — `avoid-magic-numbers` on `0xFFC8C8C8`, documented as `char2RGBA8(200, 200, 200, 255)`.
- **`visible` in 2D** — `hcScene2D::draw` ignores it (it asks the object's own `visible`); documented, not changed:
  the scene units are later in this level.

## Verification

- full build: `make -j all test`, 0 errors; the pair at 0 warnings on `tu.py check --werror`;
  `tools/genmakedeps.py --check` up to date.
- tests: `make check` — 42 binaries, all passed; `test_hcDrawOptions` 4/4.
- sanitizers: `make check-asan` (the engine checked since `e212543`) — 42 binaries, all passed, no report.
- frame time, scene 2 (headless, 60 s): 158.3 fps before the unit, 160.3 after (6.3 → 6.2 ms a frame). A first run after the unit dropped to 12–60 fps from its 45th second while other work loaded the machine; its first 44 seconds were 155–167 fps, and the rerun is the number.
- doxygen: 0 for the pair (the two left are the Doxyfile's config notices).

## Commits

- tests `2775556` · fix DO1 `5e58534`
- passes: A `b0a5aa7` · C+D `cd6a36c` · E `c9000a9` · F `01f03e3`
