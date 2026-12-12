# Audit: engine/hcLightSource.h + engine/hcLightSource.cpp

Score **20** (high 1 · medium 4 · low 7 · info 0) · classes: hcLS, hcDirectionalLS · public API documented 0% (0/11) · tests: none

Project conventions: build `make` (+CUDA) · C++20 · docs `qt` · guards `ifndef` · null `NULL` · indent `mixed` · float alias `hcFloat` · errors `mixed (22 throw, 595 error returns)`

## Structure (4)
- **S01 medium** `engine/hcLightSource.h:14` hcDirectionalLS — rule of five incomplete: user-defined copy_assign/copy_ctor; missing dtor/move_assign/move_ctor — the class owns no resource: remove or `= default` the user-provided ones so copy and move are generated (rule of zero).
- **S09 low** `engine/hcLightSource.h:9` hcLS — 1 public data member(s) (pos) next to 1 member functions that maintain them: invariants cannot hold. Make them private with accessors — or, if this is a plain value type, say so in the class doc and keep it a struct. *(verify)*
- **S09 low** `engine/hcLightSource.h:16` hcDirectionalLS — 4 public data member(s) (color, ambientIntensity, diffuseIntensity, shadowCam) next to 2 member functions that maintain them: invariants cannot hold. Make them private with accessors — or, if this is a plain value type, say so in the class doc and keep it a struct. *(verify)*
- **S08 low** `engine/hcLightSource.h:17` hcDirectionalLS — 2 fundamental/pointer member(s) without default member initializer (ambientIntensity, diffuseIntensity): `T x{};` / `T* p = nullptr;` makes every constructor safe by construction.

## Cleanup (2)
- **L04 low** `engine/hcLightSource.cpp:15` hcLightSource.cpp — 2 write(s) to std streams outside dump/print functions (L15, L23): route errors through one logging function or return/throw them; library code should not decide where messages go.
- **L02 low** `engine/hcLightSource.h:1` hcLightSource.h — include guard `LIGHTSOURCES_H` does not contain the file name `hcLightSource`: collisions are silent.

## Documentation (5)
- **D01 medium** `engine/hcLightSource.h:7` hcLS — class hcLS has no Doxygen block: say what it models, its invariants, ownership and thread-safety.
- **D01 medium** `engine/hcLightSource.h:14` hcDirectionalLS — class hcDirectionalLS has no Doxygen block: say what it models, its invariants, ownership and thread-safety.
- **D01 medium** `engine/hcLightSource.h:16` hcDirectionalLS — 9/9 public members undocumented: color (L16), ambientIntensity (L17), diffuseIntensity (L18), shadowCam (L19), hcDirectionalLS (L21), hcDirectionalLS (L22), operator= (L24), setColor (L26), setPos (L27).
- **D04 low** `engine/hcLightSource.h:1` hcLightSource.h — no `\file` block: without it Doxygen documents none of the file's free functions.
- **D01 low** `engine/hcLightSource.h:9` hcLS — 2/2 public members undocumented: pos (L9), setPos (L11).

## Tests (1)
- **T01 high** `engine/hcLightSource.h:1` hcLS, hcDirectionalLS — no test file references hcLS, hcDirectionalLS (project test framework: gtest; installed: gtest, gtest_main, boost).

Next: `tu.py check` (compiler warnings), `tu.py tidy` (misc-const-correctness for locals, modernize-*), `doxy_check.py` (the real Doxygen warnings), `usages.py` before any signature change.
