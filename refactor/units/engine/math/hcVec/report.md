# Refactored: engine/math/hcVec

## engine/math/hcVec — before → after

| | before | after |
| --- | ---: | ---: |
| audit score | 64 | 16 |
| high / medium / low | 0 / 18 / 28 | 0 / 4 / 8 |
| public members documented | 39 / 89 | 72 / 72 |
| compiler warnings (target files) | 55 | 0 |
| compiler warnings (other headers) | 77 | 5 |
| clang-tidy diagnostics | 104 | 10 |
| doxygen warnings | 221 | 2 |
| tests referencing the unit | 3 | 4 |

before: 2026-09-26T16:05:40 @ 06bc5c8 (dirty tree: 2 files)
after: 2026-09-26T17:28:23 @ 0c06f78 (dirty tree: 3 files)

### Audit findings by id

| id | before | after |
| --- | ---: | ---: |
| C01 | 2 | 1 |
| C02 | 1 | 1 |
| C04 | 1 | 0 |
| C05 | 2 | 0 |
| D01 | 5 | 0 |
| D04 | 1 | 0 |
| L02 | 1 | 0 |
| L03 | 2 | 0 |
| L04 | 1 | 1 |
| L05 | 1 | 0 |
| L08 | 1 | 0 |
| L10 | 2 | 2 |
| M05 | 2 | 0 |
| M06 | 1 | 1 |
| M08 | 1 | 0 |
| M09 | 1 | 1 |
| S01 | 10 | 0 |
| S02 | 5 | 4 |
| S05 | 4 | 0 |
| S08 | 1 | 0 |
| S09 | 1 | 1 |

### Compiler warnings in the target files: 8 fixed, 0 new, 0 unchanged

**fixed**
- `engine/math/hcVec.h:434` use of old-style cast to ‘double’ [-Wold-style-cast]
- `engine/math/hcVec.h:495` use of old-style cast to ‘float’ [-Wold-style-cast]
- `engine/math/hcVec.cpp:600` conversion from ‘long double’ to ‘double’ may change value [-Wfloat-conversion]
- `engine/math/hcVec.cpp:42` use of old-style cast to ‘double’ [-Wold-style-cast]
- `engine/math/hcVec.cpp:42` useless cast to type ‘double’ [-Wuseless-cast]
- `engine/math/hcVec.cpp:329` unused variable ‘sol’ [-Wunused-variable]
- `engine/math/hcVec.h:344` conversion from ‘double’ to ‘float’ may change value [-Wfloat-conversion]
- `engine/math/hcVec.h:261` conversion from ‘long double’ to ‘double’ may change value [-Wfloat-conversion]

### clang-tidy by check

| check | before | after |
| --- | ---: | ---: |
| misc-const-correctness | 36 | 0 |
| modernize-use-nodiscard | 19 | 0 |
| modernize-use-equals-default | 10 | 0 |
| cppcoreguidelines-narrowing-conversions | 10 | 0 |
| cppcoreguidelines-avoid-magic-numbers | 6 | 3 |
| google-explicit-constructor | 5 | 4 |
| cppcoreguidelines-special-member-functions | 5 | 0 |
| modernize-deprecated-headers | 3 | 0 |
| readability-inconsistent-declaration-parameter-name | 3 | 0 |
| modernize-avoid-c-arrays | 1 | 1 |
| modernize-return-braced-init-list | 0 | 2 |
| modernize-use-bool-literals | 2 | 0 |
| performance-unnecessary-value-param | 1 | 0 |
| cppcoreguidelines-macro-usage | 1 | 0 |
| modernize-use-using | 1 | 0 |
| clang-analyzer-deadcode.DeadStores | 1 | 0 |

### doxygen by category

| category | before | after |
| --- | ---: | ---: |
| config | 2 | 2 |
| incomplete | 83 | 0 |
| stale-doc | 29 | 0 |
| undocumented | 107 | 0 |

**Comparability.** Two numbers in the "before" column were corrected during the unit, not after: the
compiler row (55, not the 0 the first snapshot printed — `tu.py` ran the nvcc command with g++ warning
flags, fixed in the skill `78402be`/`0534d46`), and clang-tidy (the file was parsed as C++17; it is
C++20). The audit's docs count in the "after" column uses the doc-attachment fix `d5c7bf0`; the
pre-refactor code, re-audited with it in a worktree at `06bc5c8`, is unchanged at 64 and 39/89. The
member count falls from 89 to 72 because members were removed (the hand-written special members, the
phantom `convVecCart2Ell2`), not because any went undocumented.

1708 → 1678 lines: the header grew by the documentation (997 → 1271), the source shrank (711 → 407).

## What changed, by pass

- **Tests first** (`0cfe7da`) — 30 characterization tests on the unchanged code, values from the
  formulas: right-handed rotations from `hcMatrix.cpp`'s matrices, spherical conversions at the poles,
  the origin and the φ wrap, the gradient basis on the equator in solar radii (`RSCALE`), round trips
  where the code is its own reference. Pinned as found: V3's NaN, V4's element-0 fallback, and
  `transformSphericalCoordSystemBack` as an inverse only with negated angles.
- **Fixes** — V1 (`4854aa8`), the source did not compile without `-DCUDA`; V3 (`67db25c`), `getAngle`
  of parallel vectors was NaN.
- **A structure** (`184e44d`) — rule of zero on all five classes, which makes them trivially copyable
  for the first time; `T content[dim]{}` and `constexpr` component constructors in the header, which
  let `hcConstants`' axes become `constinit`; `explicit Vec4D(const Vec3D&)`; V5 (phantom), V6
  (unreachable operators), V7 (49 instantiations in the header), V8 (uncallable `setPos`/`setTex`).
- **B memory** (`13a2bc6`) — `cp`'s out-parameter a reference, alias-safe; the binary I/O by
  `sizeof(T)` (V2) over `std::ostream`/`std::istream`, `static_assert`ed trivially copyable.
- **C const** (`b8e332d`) — seven members const (two of them defined in `hcCoordTransform.cpp`),
  `[[nodiscard]]` on the pure functions, `num_eps` an `inline constexpr hcFloat`, 37 locals const.
- **D cleanup** (`7da0802`) — `hcTime.h` replaced by a forward declaration: **`hcVec.h` is a leaf
  header**; unused includes out of the source; the `<math.h>` → `<cmath>` switch kept the `long double`
  overloads by qualifying `std::fabs`/`std::sin`/`std::cos`; the narrowing from `long double` made
  explicit; guard `HCVEC_H`, `using`, commented-out code gone. 55 → 0 strict-set warnings.
- **E docs** (`5cf3f6b`) — a `\file` block with the coordinate conventions and the CUDA rules, which
  existed nowhere; class docs; every member. 221 → 0.
- **F tests** (`0c06f78`) — the on-disk format read as the old code wrote it; `isValid` at a finite
  value beyond float range; the implicit conversions; the dumps. 39 tests.

## API changes and the call sites updated

| change | call sites |
| --- | --- |
| `Vec3D::cp(const Vec3D&, Vec3D *res)` → `Vec3D &res` (decided) | **21 in 7 files**: `engine/hcCamera.cpp` (9), `engine/hcProjection.cpp` (5), `engine/hcDFragment3D.cpp` (2), `src/delaunayTriangulationSpherical.cpp` (2), `engine/math/hcPlane.cpp`, `src/sourceSurfShape.cpp`, `src/delaunayVertex.cpp` (`this` → `*this`). The question said 10 in 3; the grep behind it missed pointer variables and one pattern. Corrected in the plan and the commit. |
| `explicit Vec4D(const Vec3D&)` | 0 — built across the tree with it before planning |
| `exportBinary`/`importBinary` take `std::ostream&`/`std::istream&` | 0 — every `ofstream`/`ifstream` argument still binds |
| `convVecHAE2GSE`, `convVecGSE2HAE` const | their definitions in `engine/math/hcCoordTransform.cpp` (2 lines) |
| `e3x`/`e3y`/`e3z` `constinit` | `engine/hcConstants.cpp` (3 lines), the `\todo` in `engine/hcConstants.h` resolved |
| `hcVec.h` no longer includes `hcTime.h` or `<fstream>` | 0 for `hcTime.h`; **9 sources** in `src/` used `std::ofstream`/`ifstream` without including `<fstream>` and now do, per the standard-header rule in NOTES.md |
| removed: `convVecCart2Ell2`, the unreachable `Vec2D/3D/4D` operators, the explicit instantiations in the header | 0 |

## Behaviour changes (each one deliberate)

| id | what changed | commit | test |
| --- | --- | --- | --- |
| V1 | the source compiles without `-DCUDA` (build only) | `4854aa8` | compiled with the project's flags minus `-DCUDA` |
| V3 | `getAngle` of parallel/antiparallel vectors is 0/π instead of NaN; a null vector still NaN | `67db25c` | `GetAngleOfParallelVectors` (NaN on the old code) |
| V2 | binary I/O by `sizeof(T)` — **no change for any existing caller** (all `Vec3D`, `T = hcFloat`) | `13a2bc6` | `BinaryIOUsesTheElementSize` |
| — | the types are trivially copyable; `cp(v, res)` is right when `res` aliases an operand | `184e44d`, `13a2bc6` | `static_assert`s; `CrossProductIntoOneOfItsOperands` |

Output only: the out-of-range message says `n:` where it said `i:`.

## Deliberately left, with reason

- **The eleven `Vec3D` members defined in `src/ellipticalGrid.cpp` and `hcCoordTransform.cpp`** — an
  engine type with members defined in the science code; making them free functions changes their
  callers across `src/`. For those units. Documented where declared.
- **V4, out-of-range access** answers component 0 — device-callable, cannot throw. Pinned, documented.
- **The binary I/O returns `true` without checking the stream** — reporting the stream state is a
  behaviour change nobody asked for; documented, open in BUGS.md.
- **S02 ×3 medium** — the implicit conversions from `Vec<n,S>`: intended, documented in the class doc,
  `static_assert`ed. **C01** on `importBinary` is a false positive (it writes `content`). **C02**:
  `convCoordCart2Cart` normalises its by-value copies. **M06**: the raw array, for device code.
  **M09**: the casts are the format, now `static_assert`ed and documented. **L04**: `printf` in
  device-callable members; the one `std::cerr` stays to keep the header free of `hcTools.h`.
- **tidy, 10 left** — 4 `google-explicit-constructor` (the conversions above), 3 magic numbers
  (`1E-10`, `1E-6`, `2`), 2 `return-braced-init-list` (style), 1 `avoid-c-arrays` (M06).
- **`zero()`/`loadZeroes()`, `scale()`/`operator*=`** — duplicates with 35 and 33 uses.
- **The `#ifdef __NVCC__` blocks** — the project's convention (269 of them in 9 headers), kept. A
  proposal for NOTES.md: one `HC_HOST_DEVICE` macro, adopted project-wide in one pass.

## Verification

- full build: `make -j16` clean, 0 errors, nvcc included. Full clean build **894 → 902** warnings
  (`refactor/build/2026-09-26T172845.log`): **+8 `-Wunused-but-set-variable`, all `Vec3D` locals that
  are computed and never read** — `src/laplaceSolver.cpp:630`, `src/synPhotMagfield.cpp:620`,
  `engine/hcTrajectory.cpp:543, 551, 634, 642`, `src/magline.cpp:307`, `src/XuBorovskyCompare.cpp:1225`.
  Not introduced: GCC could not see them while `Vec3D` had user-provided copy and destructor, which
  counted as a use. Dead code in other units, listed below. No other file's count moved.
- `tu.py check` on the pair: **0** warnings on the strict set (55 before); 5 from other headers (77).
- `doxy_check.py`: 0 (2 configuration notices), private members included.
- tests: `make check` — **12 suites**, 339 tests, green; 39 in `test_hcVec`.
- sanitizers: `make check SANITIZE=1` — clean.
- the source compiles with and without `-DCUDA`; the header alone; `genmakedeps.py --check` clean.
- project audit 5494 → 5455.

## Next

- **The 8 dead `Vec3D` locals above** — for their units. Careful: `hcTrajectory.cpp`'s `posHAED_c`
  is the result of a SPICE transform; removing the variable removes the call.
- **Level02 continues bottom-up**: `engine/math/hcMatrix` (73, built directly on `Vec`, 115 more
  `#ifdef __NVCC__` blocks), then `hcLine`, `hcCircle`, `hcPlane`, `hcSphere`, `hcQuaternion`.
- The `HC_HOST_DEVICE` decision, before `hcMatrix`, since it has the most of them.

## Commits

`e9ab6a9` plan · `0cfe7da` tests · `4854aa8` V1 · `67db25c` V3 · `184e44d` A · `13a2bc6` B ·
`b8e332d` C · `7da0802` D · `5cf3f6b` E · `0c06f78` F. In the skills repository: `78402be`,
`0534d46` (nvcc translation), `d5c7bf0` (doc attachment).

## Addendum, 2026-09-26 — host-only members

After `hcMatrix`'s pass D removed the device annotation from its long-double members, the same finding
showed here: fourteen `hcVec` declarations were annotated `HC_HOST_DEVICE` and compute in long double,
which CUDA does not have — the 66 nvcc warnings left in `hcVec.cpp`. The annotation was removed round by
round, each round rebuilding every nvcc object, until no warning named a `Vec` member (two rounds). nvcc
builds every kernel throughout, so no kernel called any of them. nvcc warnings a build: 67 → 16, none in
`hcVec.cpp`; the 15 that remain sit in `hcLine3D` and `EllipticalGrid` members that call these, and are
recorded for those units. The `\file` block says which members are host only. No host behaviour changed;
all suites green, doxygen and the strict set still at zero for the pair.
