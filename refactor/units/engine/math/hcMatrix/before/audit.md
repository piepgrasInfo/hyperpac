# Audit: engine/math/hcMatrix.h + engine/math/hcMatrix.cpp

Score **73** (high 1 · medium 19 · low 30 · info 0) · classes: Matrix, MatrixNxN, Matrix2x2, Matrix3x3, Matrix4x4, Matrix5x5 · public API documented 42% (42/99) · tests: none

Project conventions: build `make` (+CUDA) · C++20 · docs `qt` · guards `ifndef` · null `NULL` · indent `mixed` · float alias `hcFloat` · errors `mixed (18 throw, 555 error returns)`

## Structure (22)
- **S01 medium** `engine/math/hcMatrix.h:27` Matrix — rule of five incomplete: user-defined dtor; missing copy_assign/copy_ctor/move_assign/move_ctor — the class owns no resource: remove or `= default` the user-provided ones so copy and move are generated (rule of zero).
- **S01 medium** `engine/math/hcMatrix.h:613` MatrixNxN — rule of five incomplete: user-defined dtor; missing copy_ctor/move_assign/move_ctor — the class owns no resource: remove or `= default` the user-provided ones so copy and move are generated (rule of zero).
- **S01 medium** `engine/math/hcMatrix.h:829` Matrix2x2 — rule of five incomplete: user-defined copy_assign/copy_ctor/dtor; missing move_assign/move_ctor — the class owns no resource: remove or `= default` the user-provided ones so copy and move are generated (rule of zero).
- **S02 medium** `engine/math/hcMatrix.h:836` Matrix2x2 — constructor `Matrix2x2(const MatrixNxN<2, S> &other)` is callable with one argument and not `explicit`: `Matrix2x2 x = other;` compiles silently.
- **S01 medium** `engine/math/hcMatrix.h:863` Matrix3x3 — rule of five incomplete: user-defined copy_assign/copy_ctor/dtor; missing move_assign/move_ctor — the class owns no resource: remove or `= default` the user-provided ones so copy and move are generated (rule of zero).
- **S02 medium** `engine/math/hcMatrix.h:870` Matrix3x3 — constructor `Matrix3x3(const MatrixNxN<3, S> &other)` is callable with one argument and not `explicit`: `Matrix3x3 x = other;` compiles silently.
- **S01 medium** `engine/math/hcMatrix.h:922` Matrix4x4 — rule of five incomplete: user-defined copy_assign/copy_ctor/dtor; missing move_assign/move_ctor — the class owns no resource: remove or `= default` the user-provided ones so copy and move are generated (rule of zero).
- **S02 medium** `engine/math/hcMatrix.h:929` Matrix4x4 — constructor `Matrix4x4(const MatrixNxN<4, S> &other)` is callable with one argument and not `explicit`: `Matrix4x4 x = other;` compiles silently.
- **S01 medium** `engine/math/hcMatrix.h:989` Matrix5x5 — rule of five incomplete: user-defined copy_assign/copy_ctor/dtor; missing move_assign/move_ctor — the class owns no resource: remove or `= default` the user-provided ones so copy and move are generated (rule of zero).
- **S02 medium** `engine/math/hcMatrix.h:996` Matrix5x5 — constructor `Matrix5x5(const MatrixNxN<5, S> &other)` is callable with one argument and not `explicit`: `Matrix5x5 x = other;` compiles silently.
- **S08 low** `engine/math/hcMatrix.h:31` Matrix — 1 fundamental/pointer member(s) without default member initializer (content): `T x{};` / `T* p = nullptr;` makes every constructor safe by construction.
- **S09 low** `engine/math/hcMatrix.h:31` Matrix — 1 public data member(s) (content) next to 13 member functions that maintain them: invariants cannot hold. Make them private with accessors — or, if this is a plain value type, say so in the class doc and keep it a struct. *(verify)*
- **S02 low** `engine/math/hcMatrix.h:35` Matrix — converting constructor from another `Matrix<...>` specialisation is implicit: intended (element-type promotion) or should it be `explicit`? *(verify)*
- **S05 low** `engine/math/hcMatrix.h:43` Matrix — 1 class(es) derive from Matrix but nothing is virtual: fine for value-type inheritance as long as nothing is deleted through a base pointer — say so in the class doc, or make the destructor protected. *(verify)*
- **S01 low** `engine/math/hcMatrix.h:43` Matrix — empty user-provided destructor: it suppresses implicit move operations — `= default` or remove it.
- **S02 low** `engine/math/hcMatrix.h:620` MatrixNxN — converting constructor from another `MatrixNxN<...>` specialisation is implicit: intended (element-type promotion) or should it be `explicit`? *(verify)*
- **S05 low** `engine/math/hcMatrix.h:624` MatrixNxN — 7 class(es) derive from MatrixNxN but nothing is virtual: fine for value-type inheritance as long as nothing is deleted through a base pointer — say so in the class doc, or make the destructor protected. *(verify)*
- **S01 low** `engine/math/hcMatrix.h:624` MatrixNxN — empty user-provided destructor: it suppresses implicit move operations — `= default` or remove it.
- **S01 low** `engine/math/hcMatrix.h:839` Matrix2x2 — empty user-provided destructor: it suppresses implicit move operations — `= default` or remove it.
- **S01 low** `engine/math/hcMatrix.h:876` Matrix3x3 — empty user-provided destructor: it suppresses implicit move operations — `= default` or remove it.
- **S01 low** `engine/math/hcMatrix.h:932` Matrix4x4 — empty user-provided destructor: it suppresses implicit move operations — `= default` or remove it.
- **S01 low** `engine/math/hcMatrix.h:999` Matrix5x5 — empty user-provided destructor: it suppresses implicit move operations — `= default` or remove it.

## Memory (3)
- **M05 low** `engine/math/hcMatrix.cpp:455` hcMatrix.cpp — 1 C-style cast(s) (L455): static_cast / narrowing made visible; a cast in numeric code often hides a type choice. *(verify)*
- **M06 low** `engine/math/hcMatrix.h:31` Matrix — raw fixed-size array member(s) (content[rows * cols]): std::array<T, N> gives value semantics, bounds-checked at(), and iterators.
- **M05 low** `engine/math/hcMatrix.h:683` hcMatrix.h — 2 C-style cast(s) (L683, L699): static_cast / narrowing made visible; a cast in numeric code often hides a type choice. *(verify)*

## Const-correctness (6)
- **C01 medium** `engine/math/hcMatrix.h:93` Matrix — 3 member function(s) look const-correct but are not declared const (verify each): solveSLE (L93, body reads only), transpose (L99, body reads only), subdump (L104, body reads only).
- **C01 medium** `engine/math/hcMatrix.h:630` MatrixNxN — 1 member function(s) look const-correct but are not declared const (verify each): det (L630, body reads only).
- **C01 medium** `engine/math/hcMatrix.h:975` Matrix4x4 — 1 member function(s) look const-correct but are not declared const (verify each): translate (L975, body reads only).
- **C05 low** `engine/math/hcMatrix.h:69` Matrix — 1 function(s) whose result is the point of calling them lack `[[nodiscard]]` (getElement) — e.g. a dropped `bool` from an I/O function is a silent failure.
- **C02 low** `engine/math/hcMatrix.h:909` Matrix3x3 — 1 class-type parameter(s) passed by value (rotateAroundAxis(Vec3D axis)): `const T&` unless the function stores/moves it (verify: enums are fine by value).
- **C02 low** `engine/math/hcMatrix.h:972` Matrix4x4 — 2 class-type parameter(s) passed by value (rotateAtoB(const Vec3D a), rotateAtoB(const Vec3D b)): `const T&` unless the function stores/moves it (verify: enums are fine by value).

## Cleanup (10)
- **L03 low** `engine/math/hcMatrix.cpp:2` hcMatrix.cpp — 2 C / quoted standard header include(s) (L2, L3): `<cstdio>`, `<cmath>` … in angle brackets.
- **L02 low** `engine/math/hcMatrix.h:1` hcMatrix.h — include guard `MATRICES_H` does not contain the file name `hcMatrix`: collisions are silent.
- **L03 low** `engine/math/hcMatrix.h:11` hcMatrix.h — 1 C / quoted standard header include(s) (L11): `<cstdio>`, `<cmath>` … in angle brackets.
- **L05 low** `engine/math/hcMatrix.h:200` hcMatrix.h — commented-out code L200–L201: delete it (git remembers).
- **L04 low** `engine/math/hcMatrix.h:282` hcMatrix.h — 8 write(s) to std streams outside dump/print functions (L282, L435, L488, L493, L494, L497 … (+2)): route errors through one logging function or return/throw them; library code should not decide where messages go.
- **L05 low** `engine/math/hcMatrix.h:344` hcMatrix.h — commented-out code L344–L345: delete it (git remembers).
- **L05 low** `engine/math/hcMatrix.h:390` hcMatrix.h — commented-out code L390–L391: delete it (git remembers).
- **L05 low** `engine/math/hcMatrix.h:670` hcMatrix.h — commented-out code L670–L671: delete it (git remembers).
- **L05 low** `engine/math/hcMatrix.h:675` hcMatrix.h — commented-out code L675–L676: delete it (git remembers).
- **L06 low** `engine/math/hcMatrix.h:986` hcMatrix.h — marker: TODO: not tested

## Documentation (8)
- **D01 medium** `engine/math/hcMatrix.h:45` Matrix — 4/27 public members undocumented: operator= (L45), addRow (L84), dump (L102), subdump (L104).
- **D01 medium** `engine/math/hcMatrix.h:829` Matrix2x2 — class Matrix2x2 has no Doxygen block: say what it models, its invariants, ownership and thread-safety.
- **D01 medium** `engine/math/hcMatrix.h:839` Matrix2x2 — 7/10 public members undocumented: ~Matrix2x2 (L839), operator= (L841), operator= (L843), operator= (L846), scalex (L849), scaley (L852), scale (L855).
- **D01 medium** `engine/math/hcMatrix.h:866` Matrix3x3 — 17/18 public members undocumented: Matrix3x3 (L866), Matrix3x3 (L868), Matrix3x3 (L870), Matrix3x3 (L873), ~Matrix3x3 (L876), operator= (L878), operator= (L880), convertSphericalToCartesian (L883), convertCartesianToSpherical (L885), scaley (L891), scalez (L894), scale (L897) ….
- **D01 medium** `engine/math/hcMatrix.h:934` Matrix4x4 — 14/19 public members undocumented: operator= (L934), operator= (L936), set (L943), loadTFMatrix (L946), scalex (L948), scaley (L951), scalez (L954), scalew (L957), scale (L960), rotatex (L963), rotatey (L966), rotatez (L969) ….
- **D01 medium** `engine/math/hcMatrix.h:992` Matrix5x5 — 14/14 public members undocumented: Matrix5x5 (L992), Matrix5x5 (L994), Matrix5x5 (L996), ~Matrix5x5 (L999), operator= (L1001), operator= (L1003), loadTFMatrix (L1006), rotateXY (L1008), rotateXZ (L1011), rotateYZ (L1014), rotateXW (L1017), rotateYW (L1020) ….
- **D04 low** `engine/math/hcMatrix.h:1` hcMatrix.h — no `\file` block: without it Doxygen documents none of the file's free functions.
- **D01 low** `engine/math/hcMatrix.h:651` MatrixNxN — 1/11 public members undocumented: dump (L651).

## Tests (1)
- **T01 high** `engine/math/hcMatrix.h:1` Matrix, MatrixNxN, Matrix2x2, Matrix3x3, Matrix4x4, Matrix5x5 — no test file references Matrix, MatrixNxN, Matrix2x2, Matrix3x3, Matrix4x4, Matrix5x5 (project test framework: gtest; installed: gtest, gtest_main, boost).

Next: `tu.py check` (compiler warnings), `tu.py tidy` (misc-const-correctness for locals, modernize-*), `doxy_check.py` (the real Doxygen warnings), `usages.py` before any signature change.
