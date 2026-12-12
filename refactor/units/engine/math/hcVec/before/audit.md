# Audit: engine/math/hcVec.h + engine/math/hcVec.cpp

Score **64** (high 0 · medium 18 · low 28 · info 0) · classes: Vec, Vec2D, Vec3D, Vec4D, Vec5D · public API documented 43% (39/89) · tests: tests/test_hcConstants.cpp:102, tests/test_negotiator.cpp:97, tests/test_solarRotation.cpp:45

Project conventions: build `make` (+CUDA) · C++20 · docs `qt` · guards `ifndef` · null `NULL` · indent `mixed` · float alias `hcFloat` · errors `mixed (16 throw, 552 error returns)`

## Structure (21)
- **S01 medium** `engine/math/hcVec.h:24` Vec — rule of five incomplete: user-defined dtor; missing copy_assign/copy_ctor/move_assign/move_ctor — the class owns no resource: remove or `= default` the user-provided ones so copy and move are generated (rule of zero).
- **S01 medium** `engine/math/hcVec.h:540` Vec2D — rule of five incomplete: user-defined copy_assign/copy_ctor/dtor; missing move_assign/move_ctor — the class owns no resource: remove or `= default` the user-provided ones so copy and move are generated (rule of zero).
- **S02 medium** `engine/math/hcVec.h:559` Vec2D — constructor `Vec2D(const Vec<2, S> &other)` is callable with one argument and not `explicit`: `Vec2D x = other;` compiles silently.
- **S01 medium** `engine/math/hcVec.h:610` Vec3D — rule of five incomplete: user-defined copy_assign/copy_ctor/dtor; missing move_assign/move_ctor — the class owns no resource: remove or `= default` the user-provided ones so copy and move are generated (rule of zero).
- **S02 medium** `engine/math/hcVec.h:623` Vec3D — constructor `Vec3D(const Vec<3, S> &other)` is callable with one argument and not `explicit`: `Vec3D x = other;` compiles silently.
- **S01 medium** `engine/math/hcVec.h:834` Vec4D — rule of five incomplete: user-defined copy_assign/copy_ctor/dtor; missing move_assign/move_ctor — the class owns no resource: remove or `= default` the user-provided ones so copy and move are generated (rule of zero).
- **S02 medium** `engine/math/hcVec.h:850` Vec4D — constructor `Vec4D(const Vec3D &other)` is callable with one argument and not `explicit`: `Vec4D x = other;` compiles silently.
- **S02 medium** `engine/math/hcVec.h:852` Vec4D — constructor `Vec4D(const Vec<4, S> &other)` is callable with one argument and not `explicit`: `Vec4D x = other;` compiles silently.
- **S01 medium** `engine/math/hcVec.h:913` Vec5D — rule of five incomplete: user-defined dtor; missing copy_assign/copy_ctor/move_assign/move_ctor — the class owns no resource: remove or `= default` the user-provided ones so copy and move are generated (rule of zero).
- **S08 low** `engine/math/hcVec.h:28` Vec — 1 fundamental/pointer member(s) without default member initializer (content): `T x{};` / `T* p = nullptr;` makes every constructor safe by construction.
- **S09 low** `engine/math/hcVec.h:28` Vec — 1 public data member(s) (content) next to 15 member functions that maintain them: invariants cannot hold. Make them private with accessors — or, if this is a plain value type, say so in the class doc and keep it a struct. *(verify)*
- **S02 low** `engine/math/hcVec.h:34` Vec — converting constructor from another `Vec<...>` specialisation is implicit: intended (element-type promotion) or should it be `explicit`? *(verify)*
- **S05 low** `engine/math/hcVec.h:43` Vec — 5 class(es) derive from Vec but nothing is virtual: fine for value-type inheritance as long as nothing is deleted through a base pointer — say so in the class doc, or make the destructor protected. *(verify)*
- **S01 low** `engine/math/hcVec.h:43` Vec — empty user-provided destructor: it suppresses implicit move operations — `= default` or remove it.
- **S05 low** `engine/math/hcVec.h:568` Vec2D — 1 class(es) derive from Vec2D but nothing is virtual: fine for value-type inheritance as long as nothing is deleted through a base pointer — say so in the class doc, or make the destructor protected. *(verify)*
- **S01 low** `engine/math/hcVec.h:568` Vec2D — empty user-provided destructor: it suppresses implicit move operations — `= default` or remove it.
- **S05 low** `engine/math/hcVec.h:638` Vec3D — 2 class(es) derive from Vec3D but nothing is virtual: fine for value-type inheritance as long as nothing is deleted through a base pointer — say so in the class doc, or make the destructor protected. *(verify)*
- **S01 low** `engine/math/hcVec.h:638` Vec3D — empty user-provided destructor: it suppresses implicit move operations — `= default` or remove it.
- **S05 low** `engine/math/hcVec.h:867` Vec4D — 1 class(es) derive from Vec4D but nothing is virtual: fine for value-type inheritance as long as nothing is deleted through a base pointer — say so in the class doc, or make the destructor protected. *(verify)*
- **S01 low** `engine/math/hcVec.h:867` Vec4D — empty user-provided destructor: it suppresses implicit move operations — `= default` or remove it.
- **S01 low** `engine/math/hcVec.h:920` Vec5D — empty user-provided destructor: it suppresses implicit move operations — `= default` or remove it.

## Memory (5)
- **M05 low** `engine/math/hcVec.cpp:38` hcVec.cpp — 2 C-style cast(s) (L38, L42): static_cast / narrowing made visible; a cast in numeric code often hides a type choice. *(verify)*
- **M06 low** `engine/math/hcVec.h:28` Vec — raw fixed-size array member(s) (content[dim]): std::array<T, N> gives value semantics, bounds-checked at(), and iterators; in device-visible classes std::array needs `--expt-relaxed-constexpr` — otherwise keep the raw array and document it.
- **M05 low** `engine/math/hcVec.h:434` hcVec.h — 1 C-style cast(s) (L434): static_cast / narrowing made visible; a cast in numeric code often hides a type choice. *(verify)*
- **M09 low** `engine/math/hcVec.h:505` hcVec.h — 2 byte-reinterpreting cast(s) for binary I/O (L505, L516): static_assert(std::is_trivially_copyable_v<T>), document the on-disk format and endianness, and version it.
- **M08 low** `engine/math/hcVec.h:795` Vec3D — 1 raw pointer parameter(s) in the public API (cp(Vec3D *res)): document ownership and nullability, or use references / std::span / std::vector&.

## Const-correctness (6)
- **C04 medium** `engine/math/hcVec.h:17` hcVec.h — `#define num_eps 1E-7`: an untyped macro — `inline constexpr <type> num_eps = 1E-7;` (in a namespace, typed, scoped, debuggable).
- **C01 medium** `engine/math/hcVec.h:84` Vec — 5 member function(s) look const-correct but are not declared const (verify each): operator- (L84, body reads only), isAlmostEqual (L94, body reads only), dist (L125, body reads only), exportBinary (L158, body reads only), importBinary (L160, body reads only).
- **C01 medium** `engine/math/hcVec.h:731` Vec3D — 2 member function(s) look const-correct but are not declared const (verify each): convVecCart2Spher (L731, body reads only), dumpSphericalCoords (L817, body reads only).
- **C05 low** `engine/math/hcVec.h:94` Vec — 8 function(s) whose result is the point of calling them lack `[[nodiscard]]` (isAlmostEqual, sp, sp_double, length, isNullVector, isValid, exportBinary, importBinary) — e.g. a dropped `bool` from an I/O function is a silent failure.
- **C02 low** `engine/math/hcVec.h:675` Vec3D — 7 class-type parameter(s) passed by value (stereoProjUnitSphere(Vec2D tangent), convCoordCart2Cart(Vec3D e1x), convCoordCart2Cart(Vec3D e1y), convCoordCart2Cart(Vec3D e1z), convCoordCart2Cart(Vec3D e2x), convCoordCart2Cart(Vec3D e2y)): `const T&` unless the function stores/moves it (verify: enums are fine by value).
- **C05 low** `engine/math/hcVec.h:696` Vec3D — 17 function(s) whose result is the point of calling them lack `[[nodiscard]]` (convCoordSpher2Cart, convCoordCart2Spher, convCoordCart2Ell, convCoordEll2Cart, convCoordSpher2Ell, convCoordEll2Spher, convVecSpher2Cart, convCoordCart2Cart …) — e.g. a dropped `bool` from an I/O function is a silent failure.

## Cleanup (8)
- **L03 low** `engine/math/hcVec.cpp:5` hcVec.cpp — 3 C / quoted standard header include(s) (L5, L6, L7): `<cstdio>`, `<cmath>` … in angle brackets.
- **L05 low** `engine/math/hcVec.cpp:18` hcVec.cpp — commented-out code L18–L21: delete it (git remembers).
- **L10 low** `engine/math/hcVec.cpp:351` Vec3D::convCoordCart2Cart — 6 parameters: group them in a struct (options object).
- **L02 low** `engine/math/hcVec.h:1` hcVec.h — include guard `vectors_h` does not contain the file name `hcVec`: collisions are silent.
- **L03 low** `engine/math/hcVec.h:4` hcVec.h — 1 C / quoted standard header include(s) (L4): `<cstdio>`, `<cmath>` … in angle brackets.
- **L08 low** `engine/math/hcVec.h:14` hcVec.h — 1 typedef(s): `using X = ...;` (L14).
- **L04 low** `engine/math/hcVec.h:239` hcVec.h — 4 write(s) to std streams outside dump/print functions (L239, L251, L401, L520): route errors through one logging function or return/throw them; library code should not decide where messages go.
- **L10 low** `engine/math/hcVec.h:736` Vec3D::convCoordCart2Cart — 6 parameters: group them in a struct (options object).

## Documentation (6)
- **D04 medium** `engine/math/hcVec.h:1` hcVec.h — no `\file` block although the header declares 1 free function(s) (getSphericGradientVectors): without it Doxygen documents none of the file's free functions.
- **D01 medium** `engine/math/hcVec.h:48` Vec — 16/28 public members undocumented: operator() (L48), operator[] (L53), operator*= (L64), operator/= (L69), operator+= (L74), operator-= (L79), operator- (L84), operator== (L89), normalize (L100), loadZeroes (L105), loadHom (L110), sp_double (L120) ….
- **D01 medium** `engine/math/hcVec.h:548` Vec2D — 5/9 public members undocumented: Vec2D (L548), operator= (L573), operator= (L575), rotate (L581), set (L587).
- **D01 medium** `engine/math/hcVec.h:629` Vec3D — 19/37 public members undocumented: Vec3D (L629), operator= (L643), operator= (L645), convCoordSpher2Cart (L696), convCoordCart2Spher (L701), convCoordCart2Ell (L706), convCoordEll2Cart (L711), convCoordSpher2Ell (L716), convCoordEll2Spher (L721), convVecSpher2Cart (L726), convVecCart2Spher (L731), convVecSpher2Ell (L742) ….
- **D01 medium** `engine/math/hcVec.h:858` Vec4D — 6/11 public members undocumented: Vec4D (L858), operator= (L872), operator= (L874), set (L880), setPos (L886), setTex (L892).
- **D01 medium** `engine/math/hcVec.h:916` Vec5D — 4/4 public members undocumented: Vec5D (L916), Vec5D (L918), ~Vec5D (L920), set (L922).

Next: `tu.py check` (compiler warnings), `tu.py tidy` (misc-const-correctness for locals, modernize-*), `doxy_check.py` (the real Doxygen warnings), `usages.py` before any signature change.
