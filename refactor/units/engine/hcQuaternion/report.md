# Refactored: engine/hcQuaternion

## engine/hcQuaternion — before → after

| | before | after |
| --- | ---: | ---: |
| audit score | 12 | 0 |
| high / medium / low | 0 / 4 / 4 | 0 / 0 / 0 |
| public members documented | 7 / 13 | 6 / 6 |
| compiler warnings (target files) | 4 | 0 |
| compiler warnings (other headers) | 0 | 0 |
| clang-tidy diagnostics | 17 | 5 |
| doxygen warnings | 14 | 2 |
| tests referencing the unit | 1 | 2 |

before: 2026-09-27T01:22:16 @ 9a35e1f
after: 2026-09-27T01:49:33 @ ee5fc40 (dirty tree: 4 files)

### Audit findings by id

| id | before | after |
| --- | ---: | ---: |
| C01 | 1 | 0 |
| D01 | 1 | 0 |
| D04 | 1 | 0 |
| L06 | 1 | 0 |
| S01 | 2 | 0 |
| S02 | 1 | 0 |
| S09 | 1 | 0 |

### Compiler warnings in the target files: 4 fixed, 0 new, 0 unchanged

**fixed**
- `engine/hcQuaternion.cpp:23` declaration of ‘w’ shadows a member of ‘hcQuaternion’ [-Wshadow]
- `engine/hcQuaternion.cpp:23` declaration of ‘z’ shadows a member of ‘hcQuaternion’ [-Wshadow]
- `engine/hcQuaternion.cpp:23` declaration of ‘y’ shadows a member of ‘hcQuaternion’ [-Wshadow]
- `engine/hcQuaternion.cpp:23` declaration of ‘x’ shadows a member of ‘hcQuaternion’ [-Wshadow]

### clang-tidy by check

| check | before | after |
| --- | ---: | ---: |
| cppcoreguidelines-avoid-magic-numbers | 6 | 5 |
| cppcoreguidelines-init-variables | 4 | 0 |
| misc-const-correctness | 4 | 0 |
| modernize-use-equals-default | 1 | 0 |
| cppcoreguidelines-special-member-functions | 1 | 0 |
| google-explicit-constructor | 1 | 0 |

### doxygen by category

| category | before | after |
| --- | ---: | ---: |
| config | 2 | 2 |
| incomplete | 5 | 0 |
| stale-doc | 1 | 0 |
| undocumented | 6 | 0 |

## What changed, by pass

- **Tests first** (`da564aa`) — 15 characterization tests: components, slerp (halfway, the short way, the linear
  branch), the rotation matrix; the defects pinned as they were.
- **Q4** (`17858ca`) — the Bullet constructor's definition under the `#ifdef GUI` its declaration has: the file
  did not compile without `-DGUI`.
- **Q2** (`1050342`) — the default is the identity (0, 0, 0, 1), as decided; it was the null vector.
- **A structure** (`a22e622`) — the four public **reference members** `x, y, z, w`, bound to `content[0..3]`, are
  gone: they made the implicit copy wrong, so the copy had been written by hand — and it normalised (Q1). With
  them went the copy constructor, assignment and the empty destructor: rule of zero, trivially copyable, the
  size of a `Vec4D` (was twice that). The Bullet constructor is `explicit`. 4 `-Wshadow` gone.
- **B memory** — nothing to do.
- **C + D** (`d4fabc2`) — `interpolate()` resolves its own `TODO: change var names etc.`: named, initialised,
  `const` locals, the 1E-4 threshold named and explained, `std::` math, `sp()` for the dot product. `toMatrix()`'s
  locals `const`. `[[nodiscard]]` on the free operators, as on `Vec`'s. Bit-identical: old and new hash the same
  over 20000 random inputs through both branches.
- **E docs** (`60f7463`) — `\file`; the class (component order — Bullet's, not Assimp's —, a `Vec4D` with a
  rotation's operations, value type, unit expected and not enforced); every member and free operator, including
  that `*` of two is the dot product. 7/13 → 6/6 (the class has fewer members now).
- **F tests** (`ee5fc40`) — the documented contract: the matrix against Rodrigues' formula, the norm-squared
  scaling, extrapolation, the dot product as the half-angle cosine. 18 tests.

## API changes and the call sites updated

- The public reference members `x, y, z, w` are removed: 0 uses outside the class (`usages.py`, and the full
  build). The components are `q[0..3]`, as for every `Vec4D`.
- The Bullet constructor is `explicit`: its one caller, `engine/physicsWrapper.cpp:318`, initialises directly.
- The copy constructor, assignment and destructor are the implicit ones.

## Behaviour changes (each one deliberate)

- **Q1** (decided) — copies copy. `q * 2`, `2 * q`, `q / 2`, `a + b`, `a - b` return what they say instead of
  unit quaternions; copying the null quaternion no longer prints an error; `interpolate()` no longer normalises
  its end (`skeleton.cpp:620` normalises the result).
- **Q2** (decided) — the default is the identity. Observable in `skeleton.cpp:69`: a node with no rotation keys
  keeps its shape instead of collapsing to a point.

## Deliberately left, with reason

- `operator*` of two quaternions stays the dot product: what `*` of two `Vec`s means throughout the project. A
  Hamilton product would be a feature; nothing asks for one.
- tidy's 5: the matrix indices in `toMatrix()`, row-major and commented.
- `skeleton.cpp:487` sets the keys through `((Vec4D*)(&valueRotKeys[i]))->set(...)` — a C cast to the base, no
  longer needed; for the skeleton unit.

## Verification

- full build: `make -k -j16 all`, 0 errors; `bin/hcQuaternion.o` rebuilt by nvcc, 0 warnings.
- tests: 19 suites green (`make check`); `test_hcQuaternion` 18.
- sanitizers: `make check-asan`, 19 suites green.
- `tu.py check --werror` on the pair: 0. `doxy_check.py`: 0 besides the Doxyfile's 2 config notices.
- The skill's audit had C01 wrong for `set()` (a `Vec4D::set()` call read as "body reads only"); fixed in the
  skill (skills repo `0c64b6e`), and the after-snapshot retaken with it: 2 → 0.

## Commits

`da564aa` tests · `83ac74d` plan · `17858ca` Q4 · `1050342` Q2 · `a22e622` A (Q1) · `d4fabc2` C + D · `60f7463` E ·
`ee5fc40` F
