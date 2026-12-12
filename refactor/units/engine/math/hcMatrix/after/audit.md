# Audit: engine/math/hcMatrix.h + engine/math/hcMatrix.cpp

Score **21** (high 0 · medium 4 · low 13 · info 0) · classes: Matrix, MatrixNxN, Matrix2x2, Matrix3x3, Matrix4x4, Matrix5x5 · public API documented 100% (80/80) · tests: tests/test_hcMatrix.cpp:22

Project conventions: build `make` (+CUDA) · C++20 · docs `qt` · guards `ifndef` · null `NULL` · indent `mixed` · float alias `hcFloat` · errors `mixed (18 throw, 555 error returns)`

## Structure (7)
- **S02 medium** `engine/math/hcMatrix.h:925` Matrix2x2 — constructor `Matrix2x2(const MatrixNxN<2, S> &other)` is callable with one argument and not `explicit`: `Matrix2x2 x = other;` compiles silently.
- **S02 medium** `engine/math/hcMatrix.h:978` Matrix3x3 — constructor `Matrix3x3(const MatrixNxN<3, S> &other)` is callable with one argument and not `explicit`: `Matrix3x3 x = other;` compiles silently.
- **S02 medium** `engine/math/hcMatrix.h:1097` Matrix4x4 — constructor `Matrix4x4(const MatrixNxN<4, S> &other)` is callable with one argument and not `explicit`: `Matrix4x4 x = other;` compiles silently.
- **S02 medium** `engine/math/hcMatrix.h:1230` Matrix5x5 — constructor `Matrix5x5(const MatrixNxN<5, S> &other)` is callable with one argument and not `explicit`: `Matrix5x5 x = other;` compiles silently.
- **S09 low** `engine/math/hcMatrix.h:58` Matrix — 1 public data member(s) (content) next to 13 member functions that maintain them: invariants cannot hold. Make them private with accessors — or, if this is a plain value type, say so in the class doc and keep it a struct. *(verify)*
- **S02 low** `engine/math/hcMatrix.h:67` Matrix — converting constructor from another `Matrix<...>` specialisation is implicit: intended (element-type promotion) or should it be `explicit`? *(verify)*
- **S02 low** `engine/math/hcMatrix.h:704` MatrixNxN — converting constructor from another `MatrixNxN<...>` specialisation is implicit: intended (element-type promotion) or should it be `explicit`? *(verify)*

## Memory (1)
- **M06 low** `engine/math/hcMatrix.h:58` Matrix — raw fixed-size array member(s) (content[rows * cols]): std::array<T, N> gives value semantics, bounds-checked at(), and iterators.

## Const-correctness (3)
- **C05 low** `engine/math/hcMatrix.h:195` Matrix — 1 function(s) whose result is the point of calling them lack `[[nodiscard]]` (solveSLE) — e.g. a dropped `bool` from an I/O function is a silent failure.
- **C02 low** `engine/math/hcMatrix.h:1069` Matrix3x3 — 1 class-type parameter(s) passed by value (rotateAroundAxis(Vec3D axis)): `const T&` unless the function stores/moves it (verify: enums are fine by value).
- **C03 low** `engine/math/hcMatrix.h:1199` Matrix4x4 — 1 member function(s) use no instance state (translate (L1199)): make them static or free functions (verify).

## Cleanup (6)
- **L06 low** `engine/math/hcMatrix.cpp:342` hcMatrix.cpp — marker: TODO M5, left open by decision: the last row is written to indices 12 to 16 — the 4x4 layout — i.e.
- **L04 low** `engine/math/hcMatrix.h:416` hcMatrix.h — 8 write(s) to std streams outside dump/print functions (L416, L546, L601, L606, L607, L610 … (+2)): route errors through one logging function or return/throw them; library code should not decide where messages go.
- **L06 low** `engine/math/hcMatrix.h:590` hcMatrix.h — marker: TODO M2, left open by decision: the last block is not bounded by cols, so a width that does not divi
- **L06 low** `engine/math/hcMatrix.h:636` hcMatrix.h — marker: TODO M6, kept by decision: this is lhs / rhs as rhs / lhs, the matrix divided by the scalar
- **L06 low** `engine/math/hcMatrix.h:939` hcMatrix.h — marker: TODO M7, kept by decision: declared, defined nowhere — a call does not link
- **L06 low** `engine/math/hcMatrix.h:1291` hcMatrix.h — marker: TODO M7, kept by decision: declared, defined nowhere — a call does not link

Next: `tu.py check` (compiler warnings), `tu.py tidy` (misc-const-correctness for locals, modernize-*), `doxy_check.py` (the real Doxygen warnings), `usages.py` before any signature change.
