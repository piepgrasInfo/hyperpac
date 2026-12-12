# Audit: engine/hcLightSource.h + engine/hcLightSource.cpp

Score **2** (high 0 · medium 0 · low 2 · info 0) · classes: hcLS, hcDirectionalLS · public API documented 100% (9/9) · tests: tests/test_hcLightSource.cpp:9

Project conventions: build `make` (+CUDA) · C++20 · docs `qt` · guards `ifndef` · null `NULL` · indent `mixed` · float alias `hcFloat` · errors `mixed (22 throw, 595 error returns)`

## Structure (2)
- **S09 low** `engine/hcLightSource.h:15` hcLS — 1 public data member(s) (pos) next to 1 member functions that maintain them: invariants cannot hold. Make them private with accessors — or, if this is a plain value type, say so in the class doc and keep it a struct. *(verify)*
- **S09 low** `engine/hcLightSource.h:34` hcDirectionalLS — 4 public data member(s) (color, ambientIntensity, diffuseIntensity, shadowCam) next to 2 member functions that maintain them: invariants cannot hold. Make them private with accessors — or, if this is a plain value type, say so in the class doc and keep it a struct. *(verify)*

Next: `tu.py check` (compiler warnings), `tu.py tidy` (misc-const-correctness for locals, modernize-*), `doxy_check.py` (the real Doxygen warnings), `usages.py` before any signature change.
