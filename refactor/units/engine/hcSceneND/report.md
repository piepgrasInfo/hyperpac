# Refactored: engine/hcSceneND

## engine/hcSceneND — before → after

| | before | after |
| --- | ---: | ---: |
| audit score | 35 | 16 |
| high / medium / low | 1 / 7 / 16 | 1 / 3 / 5 |
| public members documented | 13 / 17 | 18 / 18 |
| compiler warnings (target files) | 14 | 0 |
| compiler warnings (other headers) | 0 | 0 |
| clang-tidy diagnostics | 81 | 20 |
| doxygen warnings | 17 | 2 |
| tests referencing the unit | 1 | 2 |

before: 2026-10-01T10:24:56 @ a2b7c5e
after: 2026-10-01T12:50:01 @ 259de54

### Audit findings by id

| id | before | after |
| --- | ---: | ---: |
| C02 | 1 | 1 |
| C04 | 1 | 0 |
| C05 | 1 | 1 |
| D01 | 1 | 0 |
| D02 | 1 | 1 |
| D04 | 1 | 0 |
| L03 | 1 | 0 |
| L04 | 1 | 0 |
| L06 | 6 | 0 |
| M01 | 1 | 1 |
| M02 | 1 | 1 |
| M03 | 2 | 0 |
| M04 | 1 | 0 |
| S01 | 1 | 1 |
| S06 | 1 | 1 |
| S07 | 1 | 1 |
| S08 | 1 | 0 |
| S09 | 1 | 1 |

### Compiler warnings in the target files: 8 fixed, 0 new, 0 unchanged

**fixed**
- `engine/hcSceneND.h:153` use of old-style cast to ‘class hcDirectionalLS**’ [-Wold-style-cast]
- `engine/hcSceneND.h:155` use of old-style cast to ‘class MatrixNxN<(dim + 1), float>**’ [-Wold-style-cast]
- `engine/hcSceneND.h:156` use of old-style cast to ‘bool**’ [-Wold-style-cast]
- `engine/hcSceneND.h:159` use of old-style cast to ‘using uint = unsigned int*’ {aka ‘unsigned int*’} [-Wold-style-cast]
- `engine/hcSceneND.h:198` use of old-style cast to ‘bool*’ [-Wold-style-cast]
- `engine/hcSceneND.h:185` declaration of ‘i’ shadows a previous local [-Wshadow]
- `engine/hcSceneND.h:258` conversion to ‘uint’ {aka ‘unsigned int’} from ‘int’ may change the sign of the result [-Wsign-conversion]
- `engine/hcSceneND.h:240` conversion to ‘int’ from ‘uint’ {aka ‘unsigned int’} may change the sign of the result [-Wsign-conversion]

### clang-tidy by check

| check | before | after |
| --- | ---: | ---: |
| cppcoreguidelines-owning-memory | 26 | 18 |
| cppcoreguidelines-no-malloc | 18 | 0 |
| modernize-use-nullptr | 9 | 0 |
| cppcoreguidelines-pro-type-cstyle-cast | 6 | 0 |
| misc-const-correctness | 3 | 1 |
| cppcoreguidelines-avoid-magic-numbers | 4 | 0 |
| bugprone-multi-level-implicit-pointer-conversion | 4 | 0 |
| bugprone-inc-dec-in-conditions | 2 | 0 |
| cppcoreguidelines-special-member-functions | 1 | 1 |
| cppcoreguidelines-prefer-member-initializer | 1 | 0 |
| modernize-use-auto | 1 | 0 |
| cppcoreguidelines-init-variables | 1 | 0 |
| cppcoreguidelines-narrowing-conversions | 1 | 0 |
| cppcoreguidelines-macro-usage | 1 | 0 |
| cppcoreguidelines-explicit-virtual-functions,modernize-use-override | 1 | 0 |
| cppcoreguidelines-pro-type-member-init | 1 | 0 |
| clang-analyzer-unix.MallocSizeof | 1 | 0 |

### doxygen by category

| category | before | after |
| --- | ---: | ---: |
| config | 2 | 2 |
| incomplete | 10 | 0 |
| undocumented | 5 | 0 |

## What changed, by pass

One class template, `hcSceneND<dim, vboDim>`: the base of hcScene2D and hcScene3D, so of every scene drawn — the
objects, each object's instances in public raw arrays, the light source. Header-only. Its warnings are measured
where it is instantiated (its test): the header alone instantiated everything through the explicit instantiations
pass A removed, so the "after" snapshot's 0 compiles no template body — the strict set on the test does, and gives 0.

- **Gate** (one for the three scene units, recorded in each plan): SN1–SN4 fixed; the scenes' transformation order
  changed (hcScene2D, hcScene3D); their parked parts refactored; the arrays kept as they are.
- **Fixes**, each test shown failing first:
  - SN1 more instance room kept the instances' flags only as row pointers — every old instance came out occupied
    (`3dc1253`).
  - SN2 the free-instance search read rows, and new room was not counted free: the second instance overwrote the
    first (`e8b8f6a`).
  - SN3 the arrays grow with the set — the 257th object wrote past them (`c83b298`; ASan heap-buffer-overflow,
    a segmentation fault plainly). `expand` overridden.
  - SN4 a removed object's slot starts afresh (`baaa3e8`; 11 instances and 8 free where 1 and 0 belong).
    `removeElement` overridden; hcScene3D::removeObject, which called hcSet's by name, calls the scene's.
  - **Found in pass F, my own:** SN4's override ran during `init()`, after the arrays were freed — re-initialising a
    scene holding objects read a null array (`8b7237a`).
- **A structure** (`d56666e`) — the explicit instantiation definitions out of the header (the ODR); the default
  world transformation an identity of the scene's dimension, not negotiator.h's `identity3D` (a 4 × 4 for any
  scene, an identity only once the engine has started); default member initializers instead of `initNULL()`.
- **B memory** (`23120f9`) — malloc/realloc/free and new[]/delete[] mixed: all new[]/delete[], types kept; one
  growth helper; the larger instance rows built directly.
- **C** (`f376fe4`) — the sign conversions between the set's int slots and the arrays' indices; `isAppended` const.
- **D** (`242cdc2`) — a `#define` leaking from inside a function a class constant; the stale TODO banners gone;
  `PRINTERR`; negotiator.h no longer included (the Makefile's lists regenerated).
- **E** (`96a60d4`) — the file and the class: objects by address, what each array holds, how they grow, why they
  are raw. doxygen 17 → 0.
- **F** (`259de54`) — a stranger not removed; a grown scene emptied; static_asserts. 11 tests.

## API changes and the call sites updated

- `removeElement` overridden (resets the slot); `expand` overridden (private). `engine/hcScene3D.cpp:223`
  (`removeObject`) calls the scene's `removeElement`.
- `appendObject`'s default argument an identity of the scene's dimension; `isAppended` const.
- The explicit instantiations gone: nothing linked against them (the template is instantiated where used).

## Behaviour changes (each one deliberate)

- SN1–SN4 as decided; the re-initialisation fix.
- An object appended without a transformation is at the identity even before the engine has started (tests).

## Deliberately left, with reason

- **The raw arrays (M01, M02, owning-memory 18, S01)** — decided: physicsWrapper takes pointers to them; to become
  vectors with it (BUGS.md). The class doc warns that growing the set invalidates those pointers. **Done since** (2026-10-01, `578c5aa`), as decided at
  physicsWrapper's gate once the world held no pointers into them: `instances[i]` per slot (transformation and
  occupied flag), `firstFreeInstance`, `numFreeInstances` and `lightsources` as vectors.
- **S07 `init()`** — public: the derived scenes re-initialise with it.
- **S06 `dump()`** — the first virtual `dump` of the hierarchy (hcSet's is not virtual).

## Verification

- full build: `make -j16 all test`, 0 errors; the template at 0 warnings with the strict set (through its test).
- tests: `make check` — 53 of 53 binaries; `test_hcSceneND` 11/11.
- sanitizers: `make check-asan` — 53 of 53 passed, no report.
- doxygen: 0 (the two left are the Doxyfile's config notices).
- frame time: after the level (the user's decision).

## Commits

- tests `7acf721` · SN1 `3dc1253` · SN2 `e8b8f6a` · SN3 `c83b298` · SN4 `baaa3e8` · re-init `8b7237a`
- passes: A `d56666e` · B `23120f9` · C `f376fe4` · D `242cdc2` · E `96a60d4` · F `259de54`
