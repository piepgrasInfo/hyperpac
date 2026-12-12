# Audit: engine/math/hcVec.h + engine/math/hcVec.cpp

Score **16** (high 0 · medium 4 · low 8 · info 0) · classes: Vec, Vec2D, Vec3D, Vec4D, Vec5D · public API documented 100% (72/72) · tests: tests/test_hcConstants.cpp:102, tests/test_hcVec.cpp:24, tests/test_negotiator.cpp:97, tests/test_solarRotation.cpp:45

Project conventions: build `make` (+CUDA) · C++20 · docs `qt` · guards `ifndef` · null `NULL` · indent `mixed` · float alias `hcFloat` · errors `mixed (18 throw, 555 error returns)`

## Structure (5)
- **S02 medium** `engine/math/hcVec.h:697` Vec2D — constructor `Vec2D(const Vec<2, S> &other)` is callable with one argument and not `explicit`: `Vec2D x = other;` compiles silently.
- **S02 medium** `engine/math/hcVec.h:768` Vec3D — constructor `Vec3D(const Vec<3, S> &other)` is callable with one argument and not `explicit`: `Vec3D x = other;` compiles silently.
- **S02 medium** `engine/math/hcVec.h:1127` Vec4D — constructor `Vec4D(const Vec<4, S> &other)` is callable with one argument and not `explicit`: `Vec4D x = other;` compiles silently.
- **S09 low** `engine/math/hcVec.h:64` Vec — 1 public data member(s) (content) next to 15 member functions that maintain them: invariants cannot hold. Make them private with accessors — or, if this is a plain value type, say so in the class doc and keep it a struct. *(verify)*
- **S02 low** `engine/math/hcVec.h:73` Vec — converting constructor from another `Vec<...>` specialisation is implicit: intended (element-type promotion) or should it be `explicit`? *(verify)*

## Memory (2)
- **M06 low** `engine/math/hcVec.h:64` Vec — raw fixed-size array member(s) (content[dim]): std::array<T, N> gives value semantics, bounds-checked at(), and iterators; in device-visible classes std::array needs `--expt-relaxed-constexpr` — otherwise keep the raw array and document it.
- **M09 low** `engine/math/hcVec.h:634` hcVec.h — 2 byte-reinterpreting cast(s) for binary I/O (L634, L647): static_assert(std::is_trivially_copyable_v<T>), document the on-disk format and endianness, and version it.

## Const-correctness (2)
- **C01 medium** `engine/math/hcVec.h:275` Vec — 1 member function(s) look const-correct but are not declared const (verify each): importBinary (L275, body reads only).
- **C02 low** `engine/math/hcVec.h:948` Vec3D — 6 class-type parameter(s) passed by value (convCoordCart2Cart(Vec3D e1x), convCoordCart2Cart(Vec3D e1y), convCoordCart2Cart(Vec3D e1z), convCoordCart2Cart(Vec3D e2x), convCoordCart2Cart(Vec3D e2y), convCoordCart2Cart(Vec3D e2z)): `const T&` unless the function stores/moves it (verify: enums are fine by value).

## Cleanup (3)
- **L10 low** `engine/math/hcVec.cpp:217` Vec3D::convCoordCart2Cart — 6 parameters: group them in a struct (options object).
- **L04 low** `engine/math/hcVec.h:375` hcVec.h — 4 write(s) to std streams outside dump/print functions (L375, L387, L536, L651): route errors through one logging function or return/throw them; library code should not decide where messages go.
- **L10 low** `engine/math/hcVec.h:948` Vec3D::convCoordCart2Cart — 6 parameters: group them in a struct (options object).

Next: `tu.py check` (compiler warnings), `tu.py tidy` (misc-const-correctness for locals, modernize-*), `doxy_check.py` (the real Doxygen warnings), `usages.py` before any signature change.
