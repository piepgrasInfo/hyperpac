# Audit: engine/hcDrawOptions.h + engine/hcDrawOptions.cpp

Score **6** (high 0 · medium 0 · low 6 · info 0) · classes: hcDrawOptions · public API documented 100% (12/12) · tests: tests/test_hcDrawOptions.cpp:8

Project conventions: build `make` (+CUDA) · C++20 · docs `qt` · guards `ifndef` · null `mixed` · indent `mixed` · float alias `hcFloat` · errors `mixed (24 throw, 605 error returns)`

## Structure (1)
- **S09 low** `engine/hcDrawOptions.h:34` hcDrawOptions — 10 public data member(s) (depthTest, backfaceCulling, useTexColor, monoColorTexture, computeLighting, useBlending …) next to 1 member functions that maintain them: invariants cannot hold. Make them private with accessors — or, if this is a plain value type, say so in the class doc and keep it a struct. *(verify)*

## Const-correctness (1)
- **C02 low** `engine/hcDrawOptions.h:64` hcDrawOptions — 1 class-type parameter(s) passed by value (hcDrawOptions(GLuint mode)): `const T&` unless the function stores/moves it (verify: enums are fine by value).

## Cleanup (4)
- **L10 low** `engine/hcDrawOptions.cpp:17` hcDrawOptions::hcDrawOptions — 10 parameters: group them in a struct (options object).
- **L11 low** `engine/hcDrawOptions.cpp:17` hcDrawOptions::hcDrawOptions — 8 bool parameters (depth, culling, texColor, monoColor, lighting, blending, seamless, shown): call sites read `f(true, false)`; an enum class per flag.
- **L10 low** `engine/hcDrawOptions.h:64` hcDrawOptions::hcDrawOptions — 10 parameters: group them in a struct (options object).
- **L11 low** `engine/hcDrawOptions.h:64` hcDrawOptions::hcDrawOptions — 8 bool parameters (depth, culling, texColor, monoColor, lighting, blending, seamless, shown).

Next: `tu.py check` (compiler warnings), `tu.py tidy` (misc-const-correctness for locals, modernize-*), `doxy_check.py` (the real Doxygen warnings), `usages.py` before any signature change.
