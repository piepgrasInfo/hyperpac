# Refactored: engine/hcScene3D

## engine/hcScene3D — before → after

| | before | after |
| --- | ---: | ---: |
| audit score | 59 | 11 |
| high / medium / low | 2 / 13 / 23 | 0 / 3 / 5 |
| public members documented | 9 / 18 | 17 / 17 |
| compiler warnings (target files) | 27 | 0 |
| compiler warnings (other headers) | 17 | 3 |
| clang-tidy diagnostics | 131 | 49 |
| doxygen warnings | 24 | 2 |
| tests referencing the unit | 0 | 1 |

before: 2026-10-01T10:25:03 @ a2b7c5e (dirty tree: 3 files)
after: 2026-10-01T14:38:23 @ b1fc8d4 (dirty tree: 4 files)

### Audit findings by id

| id | before | after |
| --- | ---: | ---: |
| C01 | 1 | 1 |
| C02 | 1 | 1 |
| C04 | 3 | 0 |
| C05 | 1 | 1 |
| D01 | 2 | 0 |
| D02 | 1 | 1 |
| D04 | 1 | 0 |
| L04 | 1 | 0 |
| L05 | 3 | 0 |
| L06 | 9 | 0 |
| L09 | 1 | 1 |
| L13 | 1 | 0 |
| M01 | 1 | 0 |
| M03 | 3 | 0 |
| M04 | 1 | 0 |
| M07 | 1 | 0 |
| S01 | 1 | 1 |
| S02 | 1 | 0 |
| S06 | 1 | 0 |
| S07 | 1 | 1 |
| S08 | 1 | 0 |
| S09 | 1 | 1 |
| T01 | 1 | 0 |

### Compiler warnings in the target files: 18 fixed, 0 new, 0 unchanged

**fixed**
- `engine/hcScene3D.cpp:12` declaration of ‘physicsEnabled’ shadows a member of ‘hcScene3D’ [-Wshadow]
- `engine/hcScene3D.cpp:79` use of old-style cast to ‘bool*’ [-Wold-style-cast]
- `engine/hcScene3D.cpp:81` use of old-style cast to ‘GLuint*’ {aka ‘unsigned int*’} [-Wold-style-cast]
- `engine/hcScene3D.cpp:82` use of old-style cast to ‘int*’ [-Wold-style-cast]
- `engine/hcScene3D.cpp:83` use of old-style cast to ‘float*’ [-Wold-style-cast]
- `engine/hcScene3D.cpp:119` declaration of ‘shadowProgramID’ shadows a member of ‘hcScene3D’ [-Wshadow]
- `engine/hcScene3D.cpp:161` conversion from ‘double’ to ‘btScalar’ {aka ‘float’} changes value from ‘1.6666666666666666e-2’ to ‘1.66666675e-2’ [-Wfloat-conversion]
- `engine/hcScene3D.cpp:194` conversion to ‘int’ from ‘uint’ {aka ‘unsigned int’} may change the sign of the result [-Wsign-conversion]
- `engine/hcScene3D.cpp:533` use of old-style cast to ‘GLvoid*’ {aka ‘void*’} [-Wold-style-cast]
- `engine/hcScene3D.cpp:533` conversion to ‘GLsizei’ {aka ‘int’} from ‘uint’ {aka ‘unsigned int’} may change the sign of the result [-Wsign-conversion]
- `engine/hcScene3D.cpp:385` declaration of ‘i’ shadows a previous local [-Wshadow]
- `engine/hcScene3D.cpp:357` conversion from ‘double’ to ‘GLfloat’ {aka ‘float’} may change value [-Wfloat-conversion]
- `engine/hcScene3D.cpp:359` conversion from ‘double’ to ‘GLfloat’ {aka ‘float’} changes value from ‘1.4999999999999999e-1’ to ‘1.50000006e-1’ [-Wfloat-conversion]
- `engine/hcScene3D.cpp:408` declaration of ‘j’ shadows a previous local [-Wshadow]
- `engine/hcScene3D.cpp:417` declaration of ‘k’ shadows a previous local [-Wshadow]
- `engine/hcScene3D.cpp:486` comparison of integer expressions of different signedness: ‘uint’ {aka ‘unsigned int’} and ‘int’ [-Wsign-compare]
- `engine/hcScene3D.cpp:495` conversion to ‘GLuint’ {aka ‘unsigned int’} from ‘int’ may change the sign of the result [-Wsign-conversion]
- `engine/hcScene3D.cpp:343` variable ‘uni_bones’ set but not used [-Wunused-but-set-variable=]

### clang-tidy by check

| check | before | after |
| --- | ---: | ---: |
| cppcoreguidelines-avoid-magic-numbers | 36 | 33 |
| misc-const-correctness | 23 | 5 |
| cppcoreguidelines-pro-bounds-array-to-pointer-decay | 7 | 4 |
| cppcoreguidelines-owning-memory | 10 | 0 |
| cppcoreguidelines-no-malloc | 10 | 0 |
| cppcoreguidelines-narrowing-conversions | 9 | 0 |
| modernize-use-nullptr | 7 | 1 |
| cppcoreguidelines-pro-type-cstyle-cast | 7 | 0 |
| modernize-use-nodiscard | 3 | 4 |
| cppcoreguidelines-explicit-virtual-functions,modernize-use-override | 4 | 0 |
| cppcoreguidelines-macro-usage | 3 | 0 |
| cppcoreguidelines-special-member-functions | 1 | 1 |
| performance-no-int-to-ptr | 2 | 0 |
| readability-make-member-function-const | 1 | 1 |
| bugprone-inc-dec-in-conditions | 2 | 0 |
| modernize-avoid-c-arrays | 2 | 0 |
| google-explicit-constructor | 1 | 0 |
| cppcoreguidelines-pro-type-member-init | 1 | 0 |
| clang-analyzer-core.uninitialized.Assign | 1 | 0 |
| cert-err33-c | 1 | 0 |

### doxygen by category

| category | before | after |
| --- | ---: | ---: |
| config | 2 | 2 |
| incomplete | 15 | 0 |
| undocumented | 7 | 0 |

## What changed, by pass

One class, `hcScene3D`: the 3D scene of the star system, the field views and scene 1 — drawn every frame. The last
unit of level 6. 649 → 536 lines, the header's documentation included.

- **Tests** (`c1c1790`) that draw into a framebuffer of their own, with shaders that keep the 3D shaders' uniforms
  in use; the matrices a draw sets read back from the programs.
- **Decided at the gate**, each test shown failing first:
  - the order `instance * TFmodel * TFfrag` (`9d21dc6`) — the test that pinned the old order replaced;
  - shadows (parked): both passes from one model-world transformation (`4ae5add`; the depth pass had left out
    `TFmodel`, the lookup `TFfrag`);
  - physics (parked): the constructor's flag honoured, stepping without physics a no-op instead of a crash, the
    physics instance room made once through a virtual `createNewInstanceSlots`; hcScene3D's copy of `appendInstance`
    (with SN2's bug) gone for the base's (`445e0bd`).
- **A** (`817ef28`) — an identity default of its own (not `identity3D`), default member initializers, `explicit`,
  `override`. **B** (`85d3739`) — five unused bone buffers gone; 100 bone-uniform lookups with `snprintf` every frame
  gone; the shadow map's GL objects deleted. **C** (`b320b4c`) — 13 → 0 warnings (27 at the start). **D** (`7dbd47a`)
  — no exit in `enableShadows`; one failure report; the colour texture bound with unit 0 active (with shadows, the
  shadow map's bind left unit 1 active for every later fragment); commented code gone. **E** (`97e11fd`) — doxygen
  24 → 0. **F** (`5960d4c`) — the default placement, a second instance, shadows on and off. 10 tests.
  **residue** (`b1fc8d4`) — `draw()` (238 lines) in named parts: `drawShadowMap()`, `applyDrawOptions()`,
  `shadowBias()`; its locals const.

## API changes and the call sites updated

None outside the pair needed a change.
- `appendInstance` is the base's, public by `using`; `createNewInstanceSlots` overrides the base's, now virtual
  (`engine/hcSceneND.h`).
- The constructor `explicit`; `appendObject`'s default an identity of its own, its matrix the base's type (every
  caller's `Matrix4x4` binds); `isAppended` const; `enableShadows`' parameter renamed.

## Behaviour changes (each one deliberate)

- The order of transformations, as decided — checked on screen for scenes 0, 1 and 2 (the level's verification).
- Shadows and physics (parked), as decided; `enableShadows` reports and leaves shadows off instead of exiting.
- An object appended without a transformation is at the identity before the engine has started too (tests).

## Deliberately left, with reason

- **`fragmentAt` in the main pass** — the deferred O3D1 (`refactor/units/engine/hcDObject3D/fragmentAt-downcast.pdf`).
- **S01/S07 `init()`/`clear()`** — the derived scenes re-initialise; the destructor deletes GL objects.
- **S09 `camera`** — public: the apps and the star system place it.
- **C01 `stepPhysicalWorld` const** — it steps the physics world.
- **magic numbers 33** — GL constants, the shadow map's size, the light's intensities.

## Verification

- full build: `make -j16 all test`, 0 errors; the pair at 0 warnings (3 in other headers, unchanged).
- tests: `make check` — 55 of 55 binaries; `test_hcScene3D` 10/10; `test_hcStarSystem` green.
- sanitizers: `make check-asan` — 55 of 55 passed, no report (at pass F; the residue's binary again: clean).
- doxygen: 0 (the two left are the Doxyfile's config notices).
- frame time: the level's A/B (NOTES.md).

## Commits

- tests `c1c1790` · order `9d21dc6` · shadows `4ae5add` · physics `445e0bd`
- passes: A `817ef28` · B `85d3739` · C `b320b4c` · D `7dbd47a` · E `97e11fd` · F `5960d4c` · residue `b1fc8d4`
