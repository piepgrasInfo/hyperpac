# Audit: src/visMagfield.h + src/visMagfield.cpp

Score **12** (high 0 · medium 0 · low 12 · info 0) · classes: VisMagfield · public API documented 100% (53/53) · tests: tests/test_visMagfield.cpp:11

Project conventions: build `make` (+CUDA) · C++20 · docs `qt` · guards `ifndef` · null `nullptr` · indent `mixed` · float alias `hcFloat` · errors `mixed (30 throw, 721 error returns)`

## Structure (1)
- **S09 low** `src/visMagfield.h:46` VisMagfield — 39 public data member(s) (testlight, path, date, crInfo, surfaceShape, surfaceShapeID …) next to 12 member functions that maintain them: invariants cannot hold. Make them private with accessors — or, if this is a plain value type, say so in the class doc and keep it a struct. *(verify)*

## Memory (1)
- **M08 low** `src/visMagfield.h:163` VisMagfield — 1 raw pointer parameter(s) in the public API (control(GLFWwindow *window)): document ownership and nullability, or use references / std::span / std::vector&.

## Const-correctness (2)
- **C02 low** `src/visMagfield.h:149` VisMagfield — 2 class-type parameter(s) passed by value (draw(GLuint programID), draw(GLuint programID)): `const T&` unless the function stores/moves it (verify: enums are fine by value).
- **C05 low** `src/visMagfield.h:169` VisMagfield — 2 function(s) whose result is the point of calling them lack `[[nodiscard]]` (handle, initMaglines) — e.g. a dropped `bool` from an I/O function is a silent failure.

## Cleanup (8)
- **L05 low** `src/visMagfield.cpp:51` visMagfield.cpp — commented-out code L51–L52: delete it (git remembers).
- **L05 low** `src/visMagfield.cpp:396` visMagfield.cpp — commented-out code L396–L401: delete it (git remembers).
- **L05 low** `src/visMagfield.cpp:423` visMagfield.cpp — commented-out code L423–L424: delete it (git remembers).
- **L05 low** `src/visMagfield.cpp:579` visMagfield.cpp — commented-out code L579–L580: delete it (git remembers).
- **L05 low** `src/visMagfield.cpp:582` visMagfield.cpp — commented-out code L582–L587: delete it (git remembers).
- **L05 low** `src/visMagfield.cpp:589` visMagfield.cpp — commented-out code L589–L594: delete it (git remembers).
- **L05 low** `src/visMagfield.h:119` visMagfield.h — commented-out code L119–L121: delete it (git remembers).
- **L05 low** `src/visMagfield.h:123` visMagfield.h — commented-out code L123–L127: delete it (git remembers).

Next: `tu.py check` (compiler warnings), `tu.py tidy` (misc-const-correctness for locals, modernize-*), `doxy_check.py` (the real Doxygen warnings), `usages.py` before any signature change.
