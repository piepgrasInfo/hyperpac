# Refactored: engine/hcScene2D

## engine/hcScene2D — before → after

| | before | after |
| --- | ---: | ---: |
| audit score | 23 | 5 |
| high / medium / low | 1 / 3 / 12 | 0 / 0 / 5 |
| public members documented | 11 / 11 | 9 / 9 |
| compiler warnings (target files) | 7 | 0 |
| compiler warnings (other headers) | 14 | 0 |
| clang-tidy diagnostics | 31 | 24 |
| doxygen warnings | 13 | 2 |
| tests referencing the unit | 0 | 1 |

before: 2026-10-01T10:24:59 @ a2b7c5e (dirty tree: 2 files)
after: 2026-10-01T13:51:26 @ 6a6f4eb

### Audit findings by id

| id | before | after |
| --- | ---: | ---: |
| C01 | 1 | 0 |
| C02 | 1 | 1 |
| C05 | 1 | 1 |
| D02 | 0 | 1 |
| D04 | 1 | 0 |
| L03 | 1 | 0 |
| L04 | 1 | 0 |
| L06 | 3 | 0 |
| L09 | 1 | 1 |
| M08 | 1 | 1 |
| S01 | 2 | 0 |
| S06 | 1 | 0 |
| S07 | 1 | 0 |
| T01 | 1 | 0 |

### Compiler warnings in the target files: 7 fixed, 0 new, 0 unchanged

**fixed**
- `engine/hcScene2D.cpp:131` comparison of integer expressions of different signedness: ‘uint’ {aka ‘unsigned int’} and ‘int’ [-Wsign-compare]
- `engine/hcScene2D.cpp:140` conversion to ‘GLuint’ {aka ‘unsigned int’} from ‘int’ may change the sign of the result [-Wsign-conversion]
- `engine/hcScene2D.cpp:154` use of old-style cast to ‘GLvoid*’ {aka ‘void*’} [-Wold-style-cast]
- `engine/hcScene2D.cpp:154` conversion to ‘GLsizei’ {aka ‘int’} from ‘uint’ {aka ‘unsigned int’} may change the sign of the result [-Wsign-conversion]
- `engine/hcScene2D.cpp:172` declaration of ‘objectID’ shadows a global declaration [-Wshadow]
- `engine/hcScene2D.cpp:172` unused parameter ‘objectHit’ [-Wunused-parameter]
- `engine/hcScene2D.cpp:172` unused parameter ‘instanceID’ [-Wunused-parameter]

### clang-tidy by check

| check | before | after |
| --- | ---: | ---: |
| cppcoreguidelines-avoid-magic-numbers | 9 | 9 |
| misc-const-correctness | 8 | 8 |
| cppcoreguidelines-explicit-virtual-functions,modernize-use-override | 4 | 0 |
| misc-unused-parameters | 3 | 0 |
| modernize-use-nodiscard | 0 | 3 |
| cppcoreguidelines-pro-bounds-array-to-pointer-decay | 1 | 1 |
| cppcoreguidelines-special-member-functions | 1 | 1 |
| clang-analyzer-security.ArrayBound | 0 | 2 |
| modernize-deprecated-headers | 1 | 0 |
| performance-no-int-to-ptr | 1 | 0 |
| modernize-use-equals-default | 1 | 0 |
| cppcoreguidelines-pro-type-cstyle-cast | 1 | 0 |
| cppcoreguidelines-narrowing-conversions | 1 | 0 |

### doxygen by category

| category | before | after |
| --- | ---: | ---: |
| config | 2 | 2 |
| incomplete | 10 | 0 |
| undocumented | 1 | 0 |

## What changed, by pass

One class, `hcScene2D`: the 2D scene of the overlays, the menus and scene 0 — drawn every frame.

- **Tests** (`9d142c8`) that draw: into a framebuffer of their own, with a shader that has the 2D shader's uniforms;
  the composed transformation read back from the program, the drawing from a pixel.
- **Decided**, each with a test shown failing first:
  - the order `instance * TFmodel * TFfrag` (`a5c5692`; the gate) — the test that pinned the old order replaced;
  - a hidden fragment not drawn (`5c7db30`; asked after the gate) — and the test that a hidden object is not drawn
    had passed vacuously: appended without a transformation, an object got `identity2D`, zero before the engine has
    started, and nothing was drawn either way;
  - `objectClicked` (`3fe25c7`; parked, refactored) — finds the topmost object and instance whose triangles hold the
    point, as drawn; `objectHit` a reference to a pointer; the first version counted a triangle without area as
    holding every point — caught by the test that replaced the "always a hit" one.
- **A structure** (`f268fa0`) — the default transformation an identity of its own (not `identity2D`); the empty
  `clear()`, the forwarding `init()` and the empty destructor gone, the base's `init` public by `using`; accessors
  const; `override`.
- **C** (`9962797`) — 7 → 0 warnings. **D** (`4426421`) — one error report, not two; `PRINTERR`; unoccupied instances
  skipped, as 3D; dead includes. **E** (`8918f99`) — doxygen 13 → 0; a wrong comment on prepareDraw replaced.
  **F** (`6a6f4eb`) — the default placement drawn, the topmost hit, static_asserts. 10 tests.

## API changes and the call sites updated

- `objectClicked(pos, hcDObject2D *&objectHit, uint &hitSlot, uint &hitInstance)` — the object handed back by
  reference; no caller.
- `appendObject`'s default argument an identity of its own; its matrix parameter the base's type (every caller's
  `Matrix3x3` binds).
- `init` the base's, by `using`; accessors const.

## Behaviour changes (each one deliberate)

- The order of transformations: as decided; no 2D object in use has a model transformation that does not commute
  with its fragments' — checked on screen with hcScene3D's.
- A hidden fragment is not drawn; an unoccupied instance is not drawn (none exists in 2D).
- An object appended without a transformation is at the identity before the engine has started too (tests).
- `objectClicked` computes its hit instead of printing and returning true.

## Deliberately left, with reason

- **clang-analyzer ArrayBound 2** — in hcSceneND::appendObject: the arrays grow inside the virtual `expand` that
  `appendElement` calls, which the analyzer does not follow (SN3's test covers the growth under ASan).
- **misc-const-correctness 8**, **nodiscard 3**, **magic numbers 9** — the uniform locations (const in the
  residue), the accessors' results, GL constants.

## Verification

- full build: `make -j16 all test`, 0 errors; the pair at 0 warnings.
- tests: `make check` — 54 of 54 binaries; `test_hcScene2D` 10/10.
- sanitizers: `make check-asan` — 54 of 54 passed, no report.
- doxygen: 0 (the two left are the Doxyfile's config notices).
- frame time: after the level.

## Commits

- tests `9d142c8` · order `a5c5692` · hidden fragment `5c7db30` · objectClicked `3fe25c7`
- passes: A `f268fa0` · C `9962797` · D `4426421` · E `8918f99` · F `6a6f4eb` · residue `7124292`
