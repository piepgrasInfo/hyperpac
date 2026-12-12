# Refactoring plan: engine/math/hcVec

Files: `engine/math/hcVec.h`, `engine/math/hcVec.cpp`. Classes: Vec, Vec2D, Vec3D, Vec4D, Vec5D.
Snapshot `before` taken 2026-09-26T16:05:40 @ 06bc5c8 (dirty tree: 2 files).

| | before |
| --- | ---: |
| audit score (high / medium / low) | 64 (0 / 18 / 28) |
| public members documented | 39 / 89 |
| compiler warnings in the target files | 55 |
| clang-tidy diagnostics | 104 |
| doxygen warnings | 221 |
| tests referencing the unit | tests/test_hcConstants.cpp:102, tests/test_negotiator.cpp:97, tests/test_solarRotation.cpp:45 |

Call sites (`usages.py`): **about 60 files outside the pair**, three of them CUDA (`src/cuda_grids.cu`,
`src/cuda_laplaceSolver.cu`, `engine/cuda_testEnv.cu`). The most-used type in the project. 997 + 711 lines.

The baseline's compiler row is 55, not the 0 the first snapshot printed: `hcVec.cpp` is compiled by
`nvcc -x cu -rdc=true`, and `tu.py` ran that command with g++'s warning flags, which nvcc rejects —
exit 1, nothing parsed, "0 warnings". Fixed in the skill (`78402be`, `0534d46` in the skills repo);
clang-tidy was likewise parsing the file as C++17 (10 `clang-diagnostic-error`), it is C++20.

## What this unit is

`Vec<dim, T>`: a fixed-size mathematical vector, `T content[dim]` and arithmetic, templated and
defined in the header. `Vec2D` to `Vec5D` derive from `Vec<n, hcFloat>` and add constructors from
components, rotations, and — `Vec3D` above all — **coordinate conversions**: spherical ↔ cartesian,
cartesian ↔ elliptical (for `EllipticalGrid`), heliocentric-ecliptic ↔ geocentric frames.

**It is CUDA-visible.** 87 `__host__ __device__` annotations; `hcVec.cpp` is built by nvcc with
relocatable device code so kernels in `src/cuda_*.cu` call its out-of-line members. Every change keeps:
the layout (`content[dim]`, nothing else), device-callability (no standard containers, no host-only
calls, no exceptions in device-callable members), and — newly guaranteed — trivial copyability.

## Findings, confirmed or dismissed

- [x] **S01 ×5 medium/low** — confirmed. `Vec` has an empty user-provided destructor; `Vec2D`, `Vec3D`,
      `Vec4D` hand-write copy constructor, copy assignment (with a self-assignment check) and an empty
      destructor; `Vec5D` an empty destructor. None owns anything. **Rule of zero** for all five, which
      has a consequence worth having: the types become **trivially copyable**, which they are not today
      — and `src/grids.cpp:641` already `reinterpret_cast`s a file straight into `Vec<3,float>[]`, and the
      CUDA code copies arrays of them with `cudaMemcpy`. Both are formally undefined today and defined
      after; `static_assert`ed.
- [x] **S02 ×4** — split verdict.
      * `Vec2D/3D/4D(const Vec<n,S>&)` **stay implicit, deliberately**: every arithmetic operator returns
        the base `Vec<n,hcFloat>`, so `Vec3D c = a + b;` needs exactly this conversion. Documented and
        `static_assert`ed as intended.
      * `Vec4D(const Vec3D&)` — the *homogeneous* conversion, which silently appends w = 1 — becomes
        **explicit**. Built with `explicit` across the whole tree: **0 call sites** rely on it.
- [x] **S05, S09** — value-type inheritance with public `content`: kept, said in the class doc.
      `VecVertexData` (engine/hcVecVertexData.h) derives from `Vec<n,float>` *and* has virtual functions;
      nothing deletes through a `Vec*`, so no virtual destructor — which would also break trivial copy.
- [x] **M06** raw `T content[dim]` — **kept**: `std::array::operator[]` is not device-callable without
      `--expt-relaxed-constexpr`, which the build does not pass. Documented.
- [x] **M09** binary I/O by `reinterpret_cast` — confirmed, and **a latent defect** (V2 below).
- [x] **M08** `cp(const Vec3D&, Vec3D *res)` — confirmed: 10 call sites in 3 files. **Question 1.**
- [x] **C01 ×7** — confirmed: `operator-()`, `isAlmostEqual`, `dist`, `exportBinary`,
      `convVecCart2Spher`, `dumpSphericalCoords` read only. `importBinary` is a false positive (writes
      `content` through `reinterpret_cast`).
- [x] **C04** `#define num_eps 1E-7` — confirmed; 9 files use it and nothing else defines it:
      `inline constexpr hcFloat num_eps`. Scalar `constexpr` variables are usable in device code.
- [x] **C05** — `[[nodiscard]]` on the pure functions (the `conv*` family, `sp`, `length`, `cp`,
      `getAngle`…), not on `normalize()` which returns `*this` for chaining.
- [x] **L03, L08, L02, L05** — `"stdio.h"` → `<cstdio>`, `typedef` → `using`, guard `vectors_h` →
      `HCVEC_H` (the `HCCONSTANTS_H` spelling; nothing tests the old name), commented-out code.
- [x] **D04, D01** — no `\file`, 39/89 documented, 221 doxygen warnings.

## Defects found by reading

| id | where | what |
| --- | --- | --- |
| **V1** | `cpp:9-13` | **The file does not compile without `-DCUDA`.** It uses `r_sol`, `PI` and `cyclicPhi` unconditionally but includes `hcConstants.h` and `hcMath.h` only inside `#ifdef CUDA`. The Makefile has a `CUDA=0` path (`Makefile:340`), and it is broken. The shape `hcTools.cpp` had with `-DGUI` (fixed `317a0d2`). Build-only. |
| **V2** | `h:502-524` | `exportBinary`/`importBinary` move `sizeof(hcFloat)` bytes per element **whatever `T` is**: on a `Vec<n,float>` with `hcFloat = double` that reads 8 bytes out of each 4-byte element (a heap/stack over-read) and writes garbage. **Latent**: every caller today is a `Vec3D` (`src/instrumentsACE.cpp`, `instrumentsSTEREO.cpp`), whose `T` *is* `hcFloat`. Fix: `sizeof(T)` — identical bytes for every existing caller. |
| **V3** | `cpp:493` | `getAngle` is `acos(a·b / (|a||b|))` with no clamp; for parallel vectors rounding puts the argument just above 1 and the angle is **NaN** — for (1,1,1) with itself, 3 / 2.9999999999999996. Used by `DelPoint::isLeftOf` (`src/delaunayTriangulationUtils.cpp:120`, the angle between two plane normals — parallel for collinear points), `hcPlane3D`, `hcSSObjects`, `rotateAtoB`. To be pinned by a test first. **Question 2.** |
| **V4** | `h:233-254` | `operator()` and `operator[]` out of range print an error and return **element 0** — `operator()` returns a *reference* to it, so an out-of-range write silently lands in `content[0]`. Device-callable, so no exception is possible. Pinned and documented, **left** (see deferred). |
| **V5** | `h:764`, nowhere | `convVecCart2Ell2` is declared and **defined nowhere**; 0 callers. A phantom. |
| **V6** | `cpp:90-106, 173-184, 573-584` | `Vec2D/3D/4D operator+/-` and `Vec2D operator*` are defined in the source and **declared nowhere**, so no other file can call them; every `a + b` in the tree resolves to the template in the header. Dead code. |
| **V7** | `h:929-988` | 49 explicit instantiation **definitions in a header**, so every one of ~80 translation units defines them — an ODR violation the linker happens to tolerate. The templates are defined in the header; the instantiations buy nothing. |

## The plan

| # | findings | change | behaviour | API change | pass |
| --- | --- | --- | --- | --- | :-: |
| 1 | T | characterization tests `tests/test_hcVec.cpp`: arithmetic, `sp`/`length`/`dist`/`normalize`, spherical↔cartesian round trips at known points (poles, origin, φ wrap), rotations, `cp`, `getAngle`/`getAngle2` on parallel vectors, `transformSphericalCoordSystem` and back, binary I/O through a file, out-of-range access | — | — | tests |
| 2 | V1 | `hcConstants.h`/`hcMath.h` out of `#ifdef CUDA`; check with `CUDA=0` flags | build only | 0 | fix |
| 3 | S01, S08 | rule of zero on all five; `T content[dim]{}` with `Vec() = default`; the component constructors move to the header as `constexpr`, which lets the carried-over **`e3x/e3y/e3z` become `inline constexpr`** in `hcConstants.h` (its `\todo`, BUGS.md) | preserved | 0 (hcConstants: 2 files) | A |
| 4 | S02 | `explicit Vec4D(const Vec3D&)`; the other converting constructors stay implicit, documented, `static_assert`ed | preserved | 0 call sites | A |
| 5 | V5, V6, V7 | the phantom, the unreachable operators and the header instantiations removed | preserved | 0 | A |
| 6 | M08 | `cp(const Vec3D&, Vec3D *res)` → per **question 1** | preserved | 10 sites / 3 files | B |
| 7 | V2, M09 | binary I/O: `sizeof(T)`, `std::ostream&`/`std::istream&` instead of `ofstream&`/`ifstream&` (every caller still binds), `static_assert` trivially copyable, the format documented | preserved for every caller | source-compatible | B |
| 8 | C01, C02, C05 | const members, `const&` for `stereoProjUnitSphere`, `[[nodiscard]]`, locals via tidy | preserved | source-compatible | C |
| 9 | C04 | `num_eps` → `inline constexpr hcFloat` | preserved | 9 files, unchanged | C |
| 10 | V3 | per **question 2** | per answer | 0 | fix |
| 11 | L03, L08, L02, L05, 49× -Wfloat-conversion | C headers, `using`, guard, commented-out code and the `TEST THIS!` marker; the narrowing from `long double` math made explicit | preserved | 0 | D |
| 12 | — | `hcTime.h` → `class hcDate;` forward declaration: the math foundation stops pulling in the time module. **Built across the tree: 83 TUs, 0 errors**, every user of `hcDate` includes `hcTime.h` itself | preserved | 0 | D |
| 13 | D04, D01 | `\file` (conventions: spherical = (r, θ polar from +z, φ ∈ [0, 2π)), units, CUDA rules), class docs, every member including the 11 defined in other files | — | — | E |
| 14 | F | contract `static_assert`s: trivially copyable, `sizeof == dim·sizeof(T)`, `constexpr` construction, implicit/explicit conversions; I/O round trip through a `stringstream` | — | — | F |

## Deferred, with reason

- **The eleven `Vec3D` members defined outside the pair** — eight elliptical conversions in
  `src/ellipticalGrid.cpp`, three frame conversions in `engine/math/hcCoordTransform.cpp`. An engine type
  whose member functions are defined in the science code is the "engine reaches into src" seam from the
  dependency map, inverted. Making them free functions of their own modules changes their call sites
  across `src/`; it belongs to those units. Documented in the header as what they are.
- **V4, out-of-range access** — a device-callable accessor cannot throw, and an `assert` would change
  release behaviour nowhere and debug behaviour everywhere. Pinned by a test, documented, left.
- **`zero()` vs `loadZeroes()`, `scale()` vs `operator*=`** — duplicates, 14 + 21 and 33 uses. API churn
  across the tree for no gain in this unit.
- **`convCoordCart2Cart`'s six parameters** (L10) — a frame struct is a design change to its callers.
- **`convVecCart2Spher` drops `solveSLE`'s result** — kept as found; `getSphericGradientVectors`
  substitutes unit vectors at the origin and poles, so the system is not singular in practice. Noted.
- **`importBinary`'s `std::cerr`** stays rather than `PRINTERR`: routing it would make the math
  foundation include `hcTools.h`, the dependency item 12 removes for `hcTime.h`.

## Questions (asked once, together)

1. `cp(const Vec3D&, Vec3D *res)`: to `Vec3D &res` (10 call sites, `&x` → `x`), or keep and document.
2. V3 `getAngle` NaN for parallel vectors: clamp the cosine to [-1, 1] (NaN → 0 or π; changes what
   `isLeftOf`, `hcPlane3D`, `hcSSObjects` see in that case), or leave it open.

## Risks

- **The blast radius is the whole tree**, three CUDA files included. Every pass ends with the *full*
  build (nvcc and g++) and all eleven test suites, not just the pair.
- **No GPU at test time**: the device side is verified by compilation only (`-rdc` link included).
- Rule of zero changes which special members exist; `VecVertexData`'s hand-written copy constructor
  calls `Vec<n,float>`'s copy constructor explicitly and must keep compiling.

## Size estimate

**L.** The class itself is simple; the cost is the reach — 60 files, CUDA, and 89 members to document.

## Decided, 2026-09-26

1. **`cp` takes `Vec3D &res`**; the 10 call sites in `engine/hcDFragment3D.cpp`, `engine/hcProjection.cpp`
   and `engine/hcCamera.cpp` change from `&x` to `x`.
   **Correction, pass B:** the count was wrong. The grep behind it matched only `&name` arguments on one
   pattern; the compiler found **21 call sites in 7 files** — the three above plus `engine/math/hcPlane.cpp`,
   `src/delaunayTriangulationSpherical.cpp` (2), `src/sourceSurfShape.cpp` and `src/delaunayVertex.cpp`,
   which passes `this` (a `DelVert*`, derived from `Vec3D`). The same mechanical change throughout.
2. **V3 is fixed**: `getAngle` clamps the cosine to [-1, 1], in its own commit with its own test.
