# Refactored: engine/hcVecVertexData

## engine/hcVecVertexData — before → after

| | before | after |
| --- | ---: | ---: |
| audit score | 35 | 0 |
| high / medium / low | 1 / 10 / 10 | 0 / 0 / 0 |
| public members documented | 11 / 48 | 26 / 26 |
| compiler warnings (target files) | 21 | 0 |
| compiler warnings (other headers) | 0 | 0 |
| clang-tidy diagnostics | 81 | 30 |
| doxygen warnings | 50 | 2 |
| tests referencing the unit | 0 | 1 |

before: 2026-09-28T22:50:43 @ 2a52bbd
after: 2026-09-28T23:28:01 @ ae63293 (dirty tree: 1 files)

### Audit findings by id

| id | before | after |
| --- | ---: | ---: |
| D01 | 6 | 0 |
| D04 | 1 | 0 |
| L02 | 1 | 0 |
| S01 | 8 | 0 |
| S06 | 4 | 0 |
| T01 | 1 | 0 |

### Compiler warnings in the target files: 2 fixed, 0 new, 0 unchanged

**fixed**
- `engine/hcVecVertexData.cpp:239` conversion from ‘double’ to ‘float’ may change value [-Wfloat-conversion]
- `engine/hcVecVertexData.cpp:255` conversion from ‘uint’ {aka ‘unsigned int’} to ‘unsigned char’ may change value [-Wconversion]

### clang-tidy by check

| check | before | after |
| --- | ---: | ---: |
| cppcoreguidelines-avoid-magic-numbers | 32 | 27 |
| cppcoreguidelines-explicit-virtual-functions,modernize-use-override | 21 | 0 |
| modernize-use-equals-default | 11 | 0 |
| cppcoreguidelines-narrowing-conversions | 9 | 0 |
| readability-inconsistent-declaration-parameter-name | 2 | 2 |
| cppcoreguidelines-special-member-functions | 4 | 0 |
| bugprone-derived-method-shadowing-base-method | 1 | 1 |
| clang-analyzer-optin.cplusplus.VirtualCall | 1 | 0 |

### doxygen by category

| category | before | after |
| --- | ---: | ---: |
| config | 2 | 2 |
| incomplete | 4 | 0 |
| undocumented | 44 | 0 |

## What changed, by pass

Four types: the base `VecVertexData<dim, vboDim>` the fragments keep their vertices as, and the vertices of the
2D (x, y, u, v, colour), 3D (x, y, z, u, v, nx, ny, nz, colour) and 4D (x, y, z, w, u, v, colour) fragments.

- **tests** — 8 characterization tests: every setter's slot in the three layouts, the colour's bits in its float
  slot, the `(x, y, u, v)` constructor, `dump()`, copies; VV1 and VV2 skipped (`581cc18`).
- **fixes** — VV1 (`ea870b2`) and VV2 (`d8820b0`), as decided: the `setTex(const Vec3D &)` of the 2D and the 4D
  vertex wrote the wrong slots, over the colour and over w. No caller either.
- **A structure** — as decided, the base's six virtual setters, empty and never called through the base, are
  gone, and with them the vtable pointer in every vertex: the base is a `Vec<vboDim, float>` named for its
  dimension, the vertices are trivially copyable, a 3D vertex 36 bytes instead of 48. Rule of zero for all four
  (the copies and destructors only forwarded). The six undefined operators of `VecVertexData2D` removed, as
  decided (`5f752ef`).
- **C const** — the colour's bits into and out of its float slot through `std::bit_cast` instead of
  `*reinterpret_cast<float*>` (type punning); the channel overload truncates to 8 bits explicitly; the `Vec3D`
  components `static_cast` into float slots (`217d378`). 21 warnings → 0.
- **D cleanup** — the misspelt include guard; commented-out code; `<assimp/vector3.h>` for all of
  `<assimp/scene.h>`; `<cstdio>` (`dfb0752`).
- **E docs** — `\file`, each type with its layout and which slots `hcDFragmentND`'s vertex-array setup binds — the
  2D colour is never read, the 3D colour is read as four unsigned bytes, 4D vertices are projected on the CPU —
  and every member (`2d82231`). doxygen 50 → 0.
- **F tests** — the contract: trivially copyable, not polymorphic, exactly their floats in size and the same size
  as the base (`ae63293`).
- **residue** — `setPos`'s parameter named as in the header (`dfe9112`).

## API changes and the call sites updated

- The base template's virtual setters removed (never called through the base); the derived setters are no longer
  virtual — every call names its type, so no call changes.
- Copy constructors, assignments, destructors: the compiler's. The six undefined operators removed.
- No call site changed; the whole project builds.

## Behaviour changes (each one deliberate)

- VV1, VV2 (decided): the two overloads write their layouts' texture slots. No caller.
- Vertices lose their vtable pointer: 48 → 36 bytes in 3D, 32 → 20 in 2D, 40 → 28 in 4D. What reaches the GPU
  is unchanged (the fragments copy the floats out, `hcDFragmentND.h:374`).

## Deliberately left, with reason

- **The `(x, y, u, v)` constructor and `VecVertexData3D::dump()`** — no caller; kept, refactored, as decided.
- **clang-tidy 30** — `avoid-magic-numbers` 27: the slot numbers, which are the layouts (documented per type);
  `derived-method-shadowing` 1: `VecVertexData3D::dump()` hides `Vec::dump()` on purpose — it prints the slots by
  meaning.
- **hcDFragment4D's downcast of base vertices** — recorded in BUGS.md for that unit; UBSan no longer sees it now
  the type has no vtable.

## Verification

- full build: `make -j all test`, 0 errors; the pair at 0 warnings on `tu.py check --werror`.
- tests: `make check` — 43 binaries, all passed; `test_hcVecVertexData` 8/8.
- sanitizers: `make check-asan` — 43 binaries, all passed, no report.
- frame time, scene 2 (headless, 60 s): no change. The first run after the unit read 146.9 fps: it ran straight after the sanitizer builds, on a hot CPU. Measured again against the state before the unit, alternately after a cool-down: medians 158 and 158 fps before, 156 and 158 after (the 156 run had seven seconds of someone else's load); means 157.4 before, 157.7 after in the clean pair.
- doxygen: 0 for the pair (the two left are the Doxyfile's config notices).

## Commits

- tests `581cc18` · fixes VV1 `ea870b2` · VV2 `d8820b0`
- passes: A `5f752ef` · C `217d378` · D `dfb0752` · E `2d82231` · F `ae63293` · residue `dfe9112`
