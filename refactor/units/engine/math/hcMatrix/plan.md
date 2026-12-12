# Refactoring plan: engine/math/hcMatrix

Files: `engine/math/hcMatrix.h`, `engine/math/hcMatrix.cpp`. Classes: Matrix, MatrixNxN, Matrix2x2, Matrix3x3, Matrix4x4, Matrix5x5.
Snapshot `before` taken 2026-09-26T18:46:06 @ f3cc27b.

| | before |
| --- | ---: |
| audit score (high / medium / low) | 73 (1 / 19 / 30) |
| public members documented | 42 / 99 |
| compiler warnings in the target files | 200 |
| clang-tidy diagnostics | 172 |
| doxygen warnings | 208 |
| tests referencing the unit | none |

Call sites (`usages.py`): **about 40 files outside the pair**, `src/cuda_grids.cu` among them (62
references). 1030 + 785 lines. **No test references any of the six classes.**

## What this unit is

`Matrix<rows, cols, T>`: a fixed-size matrix, `T content[rows*cols]` in row-major order, with
arithmetic, row operations, Gaussian elimination (`solveSLE`) and a transpose, all in the header.
`MatrixNxN<dim, T>` adds the square-matrix operations — determinant (Laplace expansion), inverse
(Gauss–Jordan), identity, homogeneous scaling and translation. `Matrix2x2` … `Matrix5x5` fix `T = hcFloat`
and add transforms: 3x3 rotations, Euler and axis-angle; 4x4 homogeneous rotations, translation,
Rodrigues' `rotateAtoB`, and two assimp/quaternion hooks under `GUI`; 5x5 the six plane rotations of
4D space, used by the tesseract demo (`engine/application.cpp:233`).

**CUDA-visible, like hcVec**: 115 annotations (now `HC_HOST_DEVICE`), `hcMatrix.cpp` built by nvcc with
relocatable device code, `src/cuda_grids.cu` its heaviest user. The same rules apply.

## Findings, confirmed or dismissed

- [x] **S01 ×6** — confirmed: every class hand-writes an empty destructor, and the four fixed-size ones
      a copy constructor and a self-checking copy assignment; `MatrixNxN` declares a defaulted
      `operator=` *with* `HC_HOST_DEVICE`, which nvcc ignores 32 times per build (warning #20012). None
      owns anything: rule of zero, trivially copyable, `constexpr` default construction.
- [x] **S02 ×4** — the conversions from `MatrixNxN<n, S>` **stay implicit, deliberately**, for the reason
      `Vec3D`'s do: `operator*` returns `MatrixNxN<dim, T>`, and `Matrix4x4 m = a * b;` needs it.
- [x] **C01** — `solveSLE`, `transpose`, `det`, `subdump` read only; `operator*(Vec)` too (not flagged).
      `Matrix4x4::translate` is a **false positive**: it modifies the matrix through a C-style cast to the base.
- [x] **T01** — no tests. Item 1.
- [x] **D01** — 42/99 documented; three classes with no class doc.

## Defects found by reading

| id | where | what |
| --- | --- | --- |
| **M1** | `h:371` (pre-macro numbering) | `solveSLE`: `if (fabs(A(i, cols-1) < numeps))` — the parenthesis is misplaced, so it takes `fabs` **of the comparison**. **nvcc says so itself**, in every build: warning #20013 names `std::fabs<bool>`. In a degenerate row, an inconsistent system with a *negative* right-hand side is treated as consistent: `solveSLE` returns 2 ("infinitely many") where it should return 0 ("none"). `hcLine::intersectsL` distinguishes the two. |
| **M2** | `h:480` | `subdump` prints four columns at a time without bounding the last block by `cols`, so for a width not divisible by 4 it **reads past the end of the array** on the last row. No caller. |
| **M3** | `cpp:406-412` | `Matrix4x4::rotateAtoB` for **antiparallel** vectors takes as rotation axis the coordinate axis along which `a` is smallest — but a half-turn maps `a` to `-a` only about an axis *perpendicular* to `a`. Right when `a` lies on a coordinate axis (`hcDFragment3D.cpp:874` rotates from +z); wrong otherwise — (1,1,1) is turned to (-1,-1,1). `src/flares.cpp:406` passes arbitrary vectors. The standard fix: the axis is `a` × that coordinate axis. |
| **M4** | `h:778` | `MatrixNxN::scaleAxis` checks `n > dim` where it means `n >= dim`: `scaleAxis(dim, s)` **writes one row past the array**. All 13 callers pass constant, valid axes. |
| **M5** | `cpp:563-567` | `Matrix5x5::loadTFMatrix` writes its last row to indices `3*4 + k` — the 4x4 layout — i.e. into rows 2 and 3, and never sets row 4. Copied from the 4x4 version. No caller. |
| **M6** | `h:545-563` | `operator/(scalar, Matrix)` returns **`Matrix / scalar`**. Built with the overloads removed: **no call site** uses them. |
| **M7** | `h` | declared, **defined nowhere** — a call would fail to link: `Matrix2x2::operator=(const Matrix<2,2,S>&)`, `Matrix5x5::translate(S,S,S)`, `operator/(Matrix, long double)`, `operator/(long double, Matrix)`. |
| **M8** | `h:165-184` | the column constructors `Matrix(v1, v2)` and `Matrix(v1, v2, v3)` leave every further column **indeterminate** (no zeroing, unlike the default constructor), and write past the row for `cols` < 2 or 3. |
| **M10** | `cpp:737-767` | `Matrix4x4::scalez` is instantiated for `float` only — `scalex`, `scaley` and `scalew` have `double` and `long double` too — so `scalez` with an `hcFloat` does not link. Found by the first test that tried. Pass A moves these templates into the header. |
| **M9** | `h:679` | `MatrixNxN::det()` recurses forever for `dim` = 1 (the minor of a 1x1 is a 1x1). No 1x1 exists; a `static_assert` costs nothing. |

Also noted, not defects of this unit: `hcLine<3>::intersectsL` calls `solveSLE` on a 3x3 matrix that is not
an augmented system (`engine/math/hcLine.h:174`) — for the hcLine unit. `Matrix5x5`'s six rotations do not
share one orientation (XY, YZ, XW turn one way, XZ, YW, ZW the other) — documented, not changed.
`invert` and `solveSLE` test pivots against absolute tolerances (1E-7, 1E-6), so a well-conditioned matrix
of small entries reads as singular — documented.

## The plan

| # | findings | change | behaviour | API change | pass |
| --- | --- | --- | --- | --- | :-: |
| 1 | T01 | `tests/test_hcMatrix.cpp`: construction, row-major access, arithmetic, M·v, M·M, transpose, det (2..5), invert (and a singular one), solveSLE's three outcomes (M1 pinned), rotations checked against `Vec3D`'s, axis-angle, Euler (orthonormal, det 1), `rotateAtoB` (M3 pinned), the 5x5 rotations (orthonormal), scaleAxis, both translates | — | — | tests |
| 2 | M1, M3, M4 (+ per question 2: M2, M5) | per **question 1** | per answer | 0 | fixes |
| 3 | S01, M8, M9 | rule of zero ×6, `T content[rows*cols]{}`, `constexpr` default; the conversions and assignments of the fixed-size classes into the header; `static_assert`s for the column constructors' `cols` and `det`'s `dim` | M8: indeterminate → 0 | 0 | A |
| 4 | M6, M7 | per **questions 2 and 3** | — | — | A |
| 5 | — | the 12 scalar `*` / `/` overloads (float, double, long double × both sides) → one constrained template per operator: any arithmetic scalar, which also defines the `long double` ones M7 lists | preserved | source-compatible | A |
| 6 | M | `Matrix4x4::translate`'s C-style cast → a qualified base call; `rotateAtoB` takes `const Vec3D &` | preserved | source-compatible | B |
| 7 | C01, C05 | const members, a const `operator()(i, j)`, `[[nodiscard]]`, locals | preserved | additive | C |
| 8 | L | guard `MATRICES_H` → `HCMATRIX_H`, C headers, commented-out code and the `solveSLE` debug printfs, the dead `test` matrix in `rotateXY`, three unused locals, 200 strict-set warnings (`long double` narrowing, as in hcVec) | preserved | 0 | D |
| 9 | D01 | `\file`, class docs, every member; the conventions (row-major, column vectors, right-handed, premultiplying transforms) | — | — | E |
| 10 | F | contract `static_assert`s, the new behaviour | — | — | F |

## Deferred, with reason

- **`<assimp/scene.h>` in the header** (under `GUI`) for one member, `Matrix4x4::set(const aiMatrix4x4&)`:
  ~40 files and the CUDA sources parse assimp for it. Moving it out is an API change for its callers.
- **Numerics** — no partial pivoting, absolute tolerances. Documented; changing them changes results.
- **`std::array`** — device code, as in hcVec.

## Questions (asked once, together)

1. Which of the defects in called code to fix: M1, M3, M4.
2. The unused code — `subdump`, both `loadTFMatrix`, `convertSphericalToCartesian`/`…CartesianToSpherical`,
   `loadTransMat`, `scaleAllDim`, `scaleHom`: refactor and keep (fixing M2 and M5 in place), or remove.
3. M6 and M7: the wrong-way `operator/(scalar, Matrix)` and the four declarations with no definition.

## Risks

- As hcVec: the whole tree recompiles, CUDA included; every pass ends with the full build and all suites.
- Rule of zero changes which special members exist; `hcQuaternion::toMatrix`, `hcCamera`, the scene graph
  and `cuda_grids.cu` copy and assign matrices.

## Size estimate

**L** — the largest header of the module, and no tests to start from.

## Decided, 2026-09-26

1. **Fixed**: M1, M3, M4 — each in its own commit, with a test that pins the old behaviour first.
2. **Unused code is kept** — `subdump`, both `loadTFMatrix`, the two spherical/cartesian matrices,
   `loadTransMat`, `scaleAllDim`, `scaleHom` are refactored and documented like the rest, **M2 and M5 stay
   open** in `BUGS.md` and are marked where they live.
3. **M6 and M7 are kept as they are**, documented and recorded open. So item 5 consolidates `*` (both
   sides) and `Matrix / scalar` into constrained templates, and leaves the wrong-way `scalar / Matrix`
   overloads — including the undefined `long double` one — exactly as found. `Matrix / long double`
   gets its definition from the template, as the question said it would.
