# Refactored: src/sourceSurfShape

## src/sourceSurfShape — before → after

| | before | after |
| --- | ---: | ---: |
| audit score | 78 | 7 |
| high / medium / low | 2 / 18 / 32 | 0 / 0 / 7 |
| public members documented | 6 / 36 | 21 / 21 |
| compiler warnings (target files) | 20 | 0 |
| compiler warnings (other headers) | 0 | 0 |
| clang-tidy diagnostics | 1861 | 38 |
| doxygen warnings | 32 | 2 |
| tests referencing the unit | 0 | 1 |

before: 2026-10-04T14:28:08 @ 3219f75
after: 2026-10-04T16:45:46 @ 0b3b683 (dirty tree: 1 files)

### Audit findings by id

| id | before | after |
| --- | ---: | ---: |
| C01 | 1 | 0 |
| C05 | 3 | 0 |
| D01 | 6 | 0 |
| D02 | 3 | 0 |
| D04 | 1 | 0 |
| L01 | 0 | 1 |
| L04 | 1 | 0 |
| L05 | 1 | 0 |
| L06 | 6 | 1 |
| L09 | 1 | 1 |
| M01 | 1 | 0 |
| M02 | 1 | 0 |
| M03 | 2 | 0 |
| M04 | 1 | 0 |
| M08 | 3 | 1 |
| S01 | 5 | 0 |
| S02 | 1 | 0 |
| S04 | 2 | 0 |
| S06 | 3 | 1 |
| S07 | 3 | 0 |
| S08 | 3 | 0 |
| S09 | 3 | 3 |
| T01 | 1 | 0 |

### Compiler warnings in the target files: 11 fixed, 0 new, 0 unchanged

**fixed**
- `src/sourceSurfShape.cpp:18` base class ‘class hcDObject3D’ should be explicitly initialized in the copy constructor [-Wextra]
- `src/sourceSurfShape.cpp:57` declaration of ‘grid’ shadows a member of ‘PFSS_surfaceShape’ [-Wshadow]
- `src/sourceSurfShape.cpp:85` declaration of ‘drawScale’ shadows a global declaration [-Wshadow]
- `src/sourceSurfShape.cpp:85` conversion from ‘double’ to ‘float’ changes value from ‘9.585430146177809e-10’ to ‘9.58543023e-10f’ [-Wfloat-conversion]
- `src/sourceSurfShape.cpp:420` use of old-style cast to ‘using uint = unsigned int*’ {aka ‘unsigned int*’} [-Wold-style-cast]
- `src/sourceSurfShape.cpp:456` conversion from ‘uint’ {aka ‘unsigned int’} to ‘unsigned char’ may change value [-Wconversion]
- `src/sourceSurfShape.cpp:525` conversion from ‘double’ to ‘float’ may change value [-Wfloat-conversion]
- `src/sourceSurfShape.cpp:558` conversion to ‘uint’ {aka ‘unsigned int’} from ‘int’ may change the sign of the result [-Wsign-conversion]
- `src/sourceSurfShape.cpp:657` declaration of ‘grid’ shadows a member of ‘PFSS_ellipsoidShape’ [-Wshadow]
- `src/sourceSurfShape.cpp:729` declaration of ‘radius’ shadows a member of ‘PFSS_sphericalShape’ [-Wshadow]
- `src/sourceSurfShape.cpp:729` declaration of ‘grid’ shadows a member of ‘PFSS_sphericalShape’ [-Wshadow]

### clang-tidy by check

| check | before | after |
| --- | ---: | ---: |
| cppcoreguidelines-avoid-magic-numbers | 1745 | 26 |
| bugprone-signed-bitwise | 20 | 2 |
| cppcoreguidelines-init-variables | 18 | 3 |
| cppcoreguidelines-owning-memory | 12 | 0 |
| misc-const-correctness | 12 | 0 |
| cppcoreguidelines-explicit-virtual-functions,modernize-use-override | 8 | 1 |
| cppcoreguidelines-pro-type-member-init | 7 | 0 |
| cppcoreguidelines-no-malloc | 5 | 0 |
| modernize-avoid-c-arrays | 2 | 3 |
| modernize-use-auto | 4 | 0 |
| readability-simplify-boolean-expr | 2 | 2 |
| modernize-use-nullptr | 4 | 0 |
| cppcoreguidelines-special-member-functions | 3 | 0 |
| cppcoreguidelines-prefer-member-initializer | 3 | 0 |
| cppcoreguidelines-pro-type-cstyle-cast | 2 | 0 |
| modernize-use-equals-default | 2 | 0 |
| clang-analyzer-cplusplus.NewDeleteLeaks | 2 | 0 |
| cppcoreguidelines-narrowing-conversions | 2 | 0 |
| bugprone-derived-method-shadowing-base-method | 2 | 0 |
| google-build-using-namespace | 0 | 1 |
| bugprone-implicit-widening-of-multiplication-result | 1 | 0 |
| readability-make-member-function-const | 1 | 0 |
| readability-non-const-parameter | 1 | 0 |
| clang-analyzer-core.UndefinedBinaryOperatorResult | 1 | 0 |
| bugprone-copy-constructor-init | 1 | 0 |
| google-explicit-constructor | 1 | 0 |

### doxygen by category

| category | before | after |
| --- | ---: | ---: |
| config | 2 | 2 |
| incomplete | 2 | 0 |
| undocumented | 28 | 0 |

## What changed, by pass

**PFSS_surfaceShape**, **PFSS_ellipsoidShape**, **PFSS_sphericalShape**: a source surface drawn by marching cubes over a
grid - parked: the shapes are made nowhere, DPFSSsolution's base shape is never set up.

- **Gate** (in `e829c1d`'s plan): refactored, all of it; SS1, SS2 + SS3, SS4 + SS5 and the console fixed.
- **Tests** (`e829c1d`), 0 -> 9, in a GL context without a display: the shapes' isInside (counted here), the marching
  cubes of an assigned sphere (945 cubes, derived), the edge vertices; the findings pinned for their fixes. Writing them
  found SS6 (a leak), suppressed by its finding until its fix.
- **SS6** (`e881671`, after the gate, told): an empty drawing's arrays freed.
- **SS1** (`94f39ce`): parameters before the evaluation. **SS2, SS3** (`cb03fa7`): copies take the shape as it is.
  **SS4, SS5** (`a1ddfda`): the seam unwrapped, the triangles' normals. **Console** (`5601a09`): init quiet, the dumps
  tell the shape.
- **A** (`079ce5f`): the lookup a vector, the copies generated, constructors that construct; initNULL, clear, the inits
  out. **B** (`7ab3ddb`): the buffers grown per cube (1.84 GB -> what is drawn), unique_ptrs to the fragment.
  **C** (`cdcca77`): const. **D** (`3d1126e`): the tables constexpr at namespace scope, one loop over the edges - the
  drawing hashed the same.
- **E** (`29dc552`), the strict warnings (`b7fa535`), **F** (`0b3b683`): every class and member documented; the
  parameters renamed; the contract, 13 tests - the drawing the fixed code's byte for byte.

## API changes and the call sites updated

- **The constructors** are explicit (the base's), take the parameters by value as before; `initNULL`, `clear`, `init`
  and the derived `init`s went, the copies and the destructor are generated - no caller outside the pair. The lookup is
  a `std::vector<uint>`; `create3Dmodel(const uint *)` takes it read-only; `isInside` and
  `interpolateVertexPositionOnEdge` are const. DPFSSsolution's default-constructed member compiles unchanged.

## Behaviour changes (each one deliberate)

- **SS1-SS6 and the console**, as listed in BUGS.md.
- **The vertex buffer** is no longer allocated for 96 vertices per grid point; what is drawn is the same.

## Deliberately left, with reason

- **clang-tidy's magic numbers** in the marching-cubes tables: they are Bourke's tables.
- **A drawn shape's copy needs the GL context** (its fragment gets GL objects of its own): hcDFragmentND's design,
  documented.
- **DPFSSsolution's never-set-up shape:** DPFSSsolution's unit.

## Verification

- full build: `make -j16`, 0 errors; the pair 0 warnings with the strict set (20 before); doxygen 0 but the
  Doxyfile's 2 config notices (32 before).
- tests: test_sourceSurfShape 13, plain and under ASan/UBSan (the GL context available under both), the whole log
  grepped.
- the drawn fragments hashed after the fixes (`5601a09`), after pass C, D and the strict warnings: the same.
- `make check`: 81 of 81 binaries, 1708 tests; `make check-asan`: 81 of 81, 1691, no report (the whole log grepped) -
  at `0b3b683`.
- `tools/genmakedeps.py --check`: up to date.
- scene 2 smoke run: the frame byte for byte level 11's end.

## Commits

`e829c1d` tests and the plan, `e881671` SS6, `94f39ce` SS1, `cb03fa7` SS2/SS3, `a1ddfda` SS4/SS5, `5601a09` console,
`079ce5f` A, `7ab3ddb` B, `cdcca77` C, `3d1126e` D, `29dc552` E, `b7fa535` strict warnings, `0b3b683` F, and the record.
