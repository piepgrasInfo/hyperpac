# Refactored: engine/math/hcMatrix

## engine/math/hcMatrix — before → after

| | before | after |
| --- | ---: | ---: |
| audit score | 73 | 21 |
| high / medium / low | 1 / 19 / 30 | 0 / 4 / 13 |
| public members documented | 42 / 99 | 80 / 80 |
| compiler warnings (target files) | 200 | 0 |
| compiler warnings (other headers) | 0 | 0 |
| clang-tidy diagnostics | 172 | 101 |
| doxygen warnings | 208 | 2 |
| tests referencing the unit | 0 | 1 |

before: 2026-09-26T18:46:06 @ f3cc27b
after: 2026-09-26T20:29:04 @ f4a0ede (dirty tree: 3 files)

### Audit findings by id

| id | before | after |
| --- | ---: | ---: |
| C01 | 3 | 0 |
| C02 | 2 | 1 |
| C03 | 0 | 1 |
| C05 | 1 | 1 |
| D01 | 7 | 0 |
| D04 | 1 | 0 |
| L02 | 1 | 0 |
| L03 | 2 | 0 |
| L04 | 1 | 1 |
| L05 | 5 | 0 |
| L06 | 1 | 5 |
| M05 | 2 | 0 |
| M06 | 1 | 1 |
| S01 | 12 | 0 |
| S02 | 6 | 6 |
| S05 | 2 | 0 |
| S08 | 1 | 0 |
| S09 | 1 | 1 |
| T01 | 1 | 0 |

### Compiler warnings in the target files: 7 fixed, 0 new, 0 unchanged

**fixed**
- `engine/math/hcMatrix.h:699` use of old-style cast to ‘double’ [-Wold-style-cast]
- `engine/math/hcMatrix.cpp:652` conversion from ‘long double’ to ‘double’ may change value [-Wfloat-conversion]
- `engine/math/hcMatrix.cpp:170` unused variable ‘r’ [-Wunused-variable]
- `engine/math/hcMatrix.cpp:394` unused variable ‘theta1’ [-Wunused-variable]
- `engine/math/hcMatrix.cpp:455` use of old-style cast to ‘class Matrix<4, 4, double>*’ [-Wold-style-cast]
- `engine/math/hcMatrix.h:204` conversion from ‘long double’ to ‘double’ may change value [-Wfloat-conversion]
- `engine/math/hcMatrix.h:823` conversion from ‘double’ to ‘float’ may change value [-Wfloat-conversion]

### clang-tidy by check

| check | before | after |
| --- | ---: | ---: |
| cppcoreguidelines-avoid-magic-numbers | 102 | 94 |
| misc-const-correctness | 21 | 0 |
| cppcoreguidelines-narrowing-conversions | 16 | 0 |
| google-explicit-constructor | 6 | 6 |
| modernize-use-equals-default | 10 | 0 |
| cppcoreguidelines-special-member-functions | 6 | 0 |
| clang-analyzer-deadcode.DeadStores | 3 | 0 |
| readability-avoid-const-params-in-decls | 2 | 0 |
| modernize-avoid-c-arrays | 1 | 1 |
| modernize-deprecated-headers | 2 | 0 |
| cppcoreguidelines-init-variables | 1 | 0 |
| readability-inconsistent-declaration-parameter-name | 1 | 0 |
| modernize-use-nodiscard | 1 | 0 |

### doxygen by category

| category | before | after |
| --- | ---: | ---: |
| config | 2 | 2 |
| incomplete | 119 | 0 |
| stale-doc | 23 | 0 |
| undocumented | 64 | 0 |

The member count falls from 99 to 80 because members were removed — the hand-written special members
of six classes and twelve scalar overloads merged into three templates — not because any went
undocumented. 1815 → 1800 lines: the header grew by the documentation, the source lost 71 explicit
instantiations and the special members.

**nvcc**, which the table does not show: **350 → 67 warnings a build** over the two units (`track.py build`
counts them since `d9e73d6`). `hcMatrix.cpp` alone went 239 → 0, `hcMatrix.h` 32 + 6 → 0. What remains is
`hcVec.cpp`'s own long double math (below) and one note in `src/cuda_laplaceSolver.cu`.

## What changed, by pass

- **The macro pass first** (`f3cc27b`, decided by the user) — the 253 three-line `#ifdef __NVCC__`
  annotations of nine headers, 115 of them in this one, are `HC_HOST_DEVICE`. Proved inert: all 102
  objects' symbol tables identical, nvcc's diagnostics unchanged.
- **Tests first** (`89aa634`) — the unit had none. 31 characterization tests, hand-computed products,
  determinants and inverses, and invariants where the code is its own reference. Pinned: M1, M3, M6, M8.
  Found writing them: M10.
- **Fixes** — M1 (`3eb5a90`), `solveSLE`'s `fabs` of a comparison, which nvcc had reported in every build
  as `std::fabs<bool>`; M3 (`da2cfc6`), `rotateAtoB`'s half-turn axis for antiparallel vectors; M4
  (`9f15e47`), `scaleAxis`'s off-by-one write.
- **A structure** (`7ba3d23`) — rule of zero on six classes (and the end of nvcc's 32 × #20012 on a
  defaulted, annotated `operator=`); `content{}`, which fixes M8; `static_assert`s for M8's column counts
  and M9's `det`; conversions, assignments and small templates into the header, which fixes M10 and
  removes `translate`'s C-style cast; twelve scalar overloads → three constrained templates.
- **B + C** (`53f1011`) — `rotateAtoB` by `const&`; const members and a const accessor; `[[nodiscard]]`.
- **D cleanup** (`abea3a7`) — **17 members annotated device-callable that are not**: CUDA has no long
  double math, and nvcc said so 239 times a build. The annotation is gone from exactly those; the whole
  tree still builds under nvcc, so no kernel called one. Five `Vec3D` members that call them lost theirs
  too — the change this one forces. Narrowing made explicit (73 assignments), guard, headers, 11 lines of
  commented-out debug code, a dead product. 200 → 0 strict-set warnings.
- **E docs** (`5c57f01`) — conventions (row-major, column vectors, right-handed, premultiplying),
  every member, the Euler matrix identified as the passive transformation of Fränz & Harper (2002).
- **F tests** (`d67dde3`) — const use, a byte-wise copy, the inverse of a rigid transform. 39 tests.

## API changes and the call sites updated

| change | call sites |
| --- | --- |
| rule of zero, `constexpr` default and conversions | 0 |
| scalar `*` and `/` as constrained templates | 0 — every existing call resolves as before; `M * 2` and `M / 2.0L` now compile and link |
| `const` members, a `const` `operator()(i, j)` | 0 — additive |
| `rotateAtoB(const Vec3D&, const Vec3D&)` | 0 — was by value |
| `HC_HOST_DEVICE` removed from 17 host-only `hcMatrix` members | 0 — nvcc builds every kernel |
| `HC_HOST_DEVICE` removed from `Vec3D::rotateX/Y/Z`, `transformSphericalCoordSystem(Back)` | `engine/math/hcVec.h`, 5 declarations — forced: they call the members above |

## Behaviour changes (each one deliberate)

| id | what changed | commit | test |
| --- | --- | --- | --- |
| M1 | an inconsistent system with a negative right-hand side returns 0, not 2 | `3eb5a90` | `SolveSLEWithNoSolutionAndANegativeRightHandSide` |
| M3 | `rotateAtoB` of antiparallel vectors off the axes maps a onto -a | `da2cfc6` | `RotateAtoBForAntiparallelVectorsOffTheAxes` |
| M4 | `scaleAxis(dim, s)` is refused instead of writing past the array | `9f15e47` | `ScaleAxisRefusesAnAxisThatDoesNotExist` |
| M8 | the column constructors zero further columns instead of leaving them unset | `7ba3d23` | `TheColumnConstructorsZeroFurtherColumns` |
| M10 | `Matrix4x4::scalez` links for `double` | `7ba3d23` | `Matrix4x4ScalezTakesADouble` |

## Left open, by decision or for other units

- **M2** `subdump` over-reads for widths not divisible by 4; **M5** 5x5 `loadTFMatrix` writes the wrong
  rows — both kept with their functions, as decided, and marked where they live.
- **M6** `scalar / Matrix` is `Matrix / scalar`; **M7** four declarations with no definition — kept as
  found, as decided (the `Matrix / long double` one is defined by the scalar template now).
- **Callers that ignore a status** — `invert()` at `engine/hcCamera.cpp:89, 387, 421`,
  `engine/hcDObject3D.cpp:97`, `engine/application.cpp:431`, `engine/hcScene2D.cpp:190`; `solveSLE()` at
  `src/ellipticalGrid.cpp:825`. For their units; `[[nodiscard]]` would have forced the change on them.
- **`hcLine<3>::intersectsL`** calls `solveSLE` on a 3x3 matrix that is not an augmented system
  (`engine/math/hcLine.h:174`): its 3D answers are wrong. The next unit of the module.
- **hcVec's host-only members** — `getSphericGradientVectors`, `convCoordSpher2Cart`,
  `convCoordCart2Spher` use long double math under a device annotation: the 66 nvcc warnings left in
  `hcVec.cpp`. The same treatment as here, for a short follow-up to that unit.

## Deliberately left, with reason

- **S02 ×4** — the implicit conversions from any `MatrixNxN` of the same size: `a * b` returns
  `MatrixNxN`, and `Matrix4x4 m = a * b;` needs them. Documented, `static_assert`ed.
- **tidy, 101 left** — 94 magic numbers, almost all row-major indices (`content[5]`) in the rotation
  matrices, i.e. the layout itself; 6 `google-explicit-constructor` (the conversions above); 1 raw array
  (device code).
- **`<assimp/scene.h>` in the header**, for `Matrix4x4::set(const aiMatrix4x4&)` — an API change for its
  callers; noted in the plan.
- **The long double trigonometry** — kept; double would move the last bits of every rotation.

## Verification

- full build: clean, 0 errors; full clean build **902 → 902** host warnings, no file's count moved, and
  **67 nvcc warnings** (350 before the two units) — `refactor/build/2026-09-26T203140.log`.
- `tu.py check` on the pair: **0** strict-set warnings (200). `doxy_check.py`: 0 (2 config notices).
- tests: `make check` — 13 suites, 378 tests, green; 39 in `test_hcMatrix`. Sanitizers: clean.
- `genmakedeps.py --check` clean. Project audit 5455 → 5409.

## Commits

`aa0830a` plan · `89aa634` tests · `3eb5a90` M1 · `da2cfc6` M3 · `9f15e47` M4 · `7ba3d23` A · `53f1011` B+C ·
`abea3a7` D · `5c57f01` E · `d67dde3` F · `f4a0ede` tidy. Before them: `f3cc27b` the macro pass. In the
skills repository: `9daecf4` (the parser blanks annotation macros), `d9e73d6` (nvcc warnings in the build
record).
