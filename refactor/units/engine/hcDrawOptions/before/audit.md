# Audit: engine/hcDrawOptions.h + engine/hcDrawOptions.cpp

Score **22** (high 1 · medium 3 · low 11 · info 0) · classes: hcDrawOptions · public API documented 26% (4/15) · tests: none

Project conventions: build `make` (+CUDA) · C++20 · docs `qt` · guards `ifndef` · null `mixed` · indent `mixed` · float alias `hcFloat` · errors `mixed (24 throw, 605 error returns)`

## Structure (4)
- **S01 medium** `engine/hcDrawOptions.h:19` hcDrawOptions — rule of five incomplete: user-defined copy_assign/copy_ctor; missing dtor/move_assign/move_ctor — the class owns no resource: remove or `= default` the user-provided ones so copy and move are generated (rule of zero).
- **S08 low** `engine/hcDrawOptions.h:22` hcDrawOptions — 9 fundamental/pointer member(s) without default member initializer (depthTest, backfaceCulling, useTexColor, monoColorTexture, computeLighting, useBlending, seamlessTextures, visible …): `T x{};` / `T* p = nullptr;` makes every constructor safe by construction.
- **S09 low** `engine/hcDrawOptions.h:22` hcDrawOptions — 10 public data member(s) (depthTest, backfaceCulling, useTexColor, monoColorTexture, computeLighting, useBlending …) next to 1 member functions that maintain them: invariants cannot hold. Make them private with accessors — or, if this is a plain value type, say so in the class doc and keep it a struct. *(verify)*
- **S04 low** `engine/hcDrawOptions.h:34` hcDrawOptions — copy constructor delegates to operator=: the assignment must then cope with an unconstructed object. Initialise members in the initializer list instead.

## Const-correctness (2)
- **C01 medium** `engine/hcDrawOptions.h:40` hcDrawOptions — 1 member function(s) look const-correct but are not declared const (verify each): dump (L40, body reads only).
- **C02 low** `engine/hcDrawOptions.h:35` hcDrawOptions — 1 class-type parameter(s) passed by value (hcDrawOptions(GLuint renderingMode)): `const T&` unless the function stores/moves it (verify: enums are fine by value).

## Cleanup (6)
- **L03 low** `engine/hcDrawOptions.cpp:6` hcDrawOptions.cpp — 1 C / quoted standard header include(s) (L6): `<cstdio>`, `<cmath>` … in angle brackets.
- **L10 low** `engine/hcDrawOptions.cpp:37` hcDrawOptions::hcDrawOptions — 10 parameters: group them in a struct (options object).
- **L11 low** `engine/hcDrawOptions.cpp:37` hcDrawOptions::hcDrawOptions — 7 bool parameters (depthTest, backfaceCulling, useTexColor, monoColorTexture, computeLighting, seamlessTextures, visible): call sites read `f(true, false)`; an enum class per flag.
- **L08 low** `engine/hcDrawOptions.h:5` hcDrawOptions.h — 1 typedef(s): `using X = ...;` (L5).
- **L10 low** `engine/hcDrawOptions.h:35` hcDrawOptions::hcDrawOptions — 10 parameters: group them in a struct (options object).
- **L11 low** `engine/hcDrawOptions.h:35` hcDrawOptions::hcDrawOptions — 7 bool parameters (depthTest, backfaceCulling, useTexColor, monoColorTexture, computeLighting, seamlessTextures, visible).

## Documentation (2)
- **D01 medium** `engine/hcDrawOptions.h:22` hcDrawOptions — 11/15 public members undocumented: depthTest (L22), backfaceCulling (L23), useTexColor (L24), monoColorTexture (L25), computeLighting (L26), useBlending (L27), seamlessTextures (L28), renderingMode (L31), hcDrawOptions (L35), operator= (L38), dump (L40).
- **D04 low** `engine/hcDrawOptions.h:1` hcDrawOptions.h — no `\file` block: without it Doxygen documents none of the file's free functions.

## Tests (1)
- **T01 high** `engine/hcDrawOptions.h:1` hcDrawOptions — no test file references hcDrawOptions (project test framework: gtest; installed: gtest, gtest_main, boost).

Next: `tu.py check` (compiler warnings), `tu.py tidy` (misc-const-correctness for locals, modernize-*), `doxy_check.py` (the real Doxygen warnings), `usages.py` before any signature change.
