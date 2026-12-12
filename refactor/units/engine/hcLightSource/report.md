# Refactored: engine/hcLightSource

## engine/hcLightSource — before → after

| | before | after |
| --- | ---: | ---: |
| audit score | 20 | 2 |
| high / medium / low | 1 / 4 / 7 | 0 / 0 / 2 |
| public members documented | 0 / 11 | 9 / 9 |
| compiler warnings (target files) | 7 | 0 |
| compiler warnings (other headers) | 0 | 0 |
| clang-tidy diagnostics | 11 | 6 |
| doxygen warnings | 14 | 2 |
| tests referencing the unit | 0 | 1 |

before: 2026-09-28T10:56:07 @ 44ba8a3
after: 2026-09-28T11:26:34 @ 7b7b5e0 (dirty tree: 1 files)

### Audit findings by id

| id | before | after |
| --- | ---: | ---: |
| D01 | 4 | 0 |
| D04 | 1 | 0 |
| L02 | 1 | 0 |
| L04 | 1 | 0 |
| S01 | 1 | 0 |
| S08 | 1 | 0 |
| S09 | 2 | 2 |
| T01 | 1 | 0 |

### Compiler warnings in the target files: 4 fixed, 0 new, 0 unchanged

**fixed**
- `engine/hcLightSource.cpp:9` conversion from ‘double’ to ‘float’ changes value from ‘1.0000000000000001e-1’ to ‘1.00000001e-1f’ [-Wfloat-conversion]
- `engine/hcLightSource.cpp:9` conversion from ‘double’ to ‘float’ changes value from ‘-1.0000000000000001e-1’ to ‘-1.00000001e-1f’ [-Wfloat-conversion]
- `engine/hcLightSource.cpp:13` unused parameter ‘other’ [-Wunused-parameter]
- `engine/hcLightSource.cpp:33` declaration of ‘pos’ shadows a member of ‘hcDirectionalLS’ [-Wshadow]

### clang-tidy by check

| check | before | after |
| --- | ---: | ---: |
| cppcoreguidelines-avoid-magic-numbers | 6 | 6 |
| cppcoreguidelines-pro-type-member-init | 2 | 0 |
| bugprone-copy-constructor-init | 1 | 0 |
| misc-unused-parameters | 1 | 0 |
| cppcoreguidelines-special-member-functions | 1 | 0 |

### doxygen by category

| category | before | after |
| --- | ---: | ---: |
| config | 2 | 2 |
| undocumented | 12 | 0 |

## What changed, by pass

Two classes: `hcLS` (a position) and `hcDirectionalLS` on it (colour, two intensities, the shadow camera).

- **tests** — 7 characterization tests, no GL: the default light and its shadow camera's frustum, `setPos`
  moving light and camera together, the shadow camera turned at the origin as the applications do,
  `setColor`; 5 green plain and with the pair instrumented, LS1 and LS2 skipped (`dbe0f3c`).
- **fixes** — LS2 (`2489283`), LS1 (`03471d1`), each with a test that fails without it.
- **A structure** — rule of zero: LS1's fix removed the hand-written copies, nothing else was left.
- **B memory** — nothing: no owned memory.
- **C const** — the shadow camera's frustum in float literals (the same floats), `setPos`'s parameter no longer
  shadowing `pos` (`b1ca380`). 7 warnings → 0.
- **D cleanup** — the include guard `HCLIGHTSOURCE_H` (`499b3c8`).
- **E docs** — `\file`, both classes, every member (`da87047`). doxygen 14 → 0.
- **F tests** — `static_assert`s: both classes trivially copyable (`7b7b5e0`). 7 tests.

## API changes and the call sites updated

- The hand-written copy constructor and assignment are the compiler's (same signatures). Parameter name only:
  `setPos(position)`. No call site changed.

## Behaviour changes (each one deliberate)

- LS1, LS2 (decided): a copied or assigned light is a whole copy, without the "not implemented" message;
  a new light's intensities are 0. Nothing copied a light or read the intensities, so nothing on screen
  changes.

## Deliberately left, with reason

- `hcLS::setPos(x, y, z)` is hidden in `hcDirectionalLS` by its `setPos(Vec3D)`, which also moves the shadow
  camera — calling the base one would leave the camera behind; documented, unused.
- `ambientIntensity` and `diffuseIntensity` stay, unread: parked for the shaders; documented.
- `hcSceneND.h:153` allocates its light pointers with `malloc(sizeof(hcLS*))` into `hcDirectionalLS**` — the
  scene graph's unit.
- **clang-tidy 6**: `avoid-magic-numbers` — the shadow camera's frustum, 0.1 and 50, documented. **The audit's
  2**: S09 — the public members, which the applications and scenes set and read (`pos`, `color`,
  `shadowCam.lookat()`).

## Verification

- full build: `make -j all test`, 0 errors; the pair at 0 warnings on `tu.py check --werror`;
  `tools/genmakedeps.py --check` up to date.
- tests: `make check` — 37 binaries, all passed; `test_hcLightSource` 7/7.
- sanitizers: `make check-asan` — 37 binaries, clean; the pair itself built with `-fsanitize=address,undefined`: clean.
- doxygen: 0 for the pair (the two left are the Doxyfile's config notices).

## Commits

- plan `59ab85b` · tests `dbe0f3c`
- fixes: LS2 `2489283` · LS1 `03471d1`
- passes: C `b1ca380` · D `499b3c8` · E `da87047` · F `7b7b5e0` (A and B: nothing left, above)
