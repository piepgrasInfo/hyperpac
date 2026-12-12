# Audit: engine/hcCamera.h + engine/hcCamera.cpp

Score **15** (high 0 · medium 3 · low 9 · info 0) · classes: hcCameraND, hcCamera3D, hcCamera4D · public API documented 100% (30/30) · tests: tests/test_hcCamera.cpp:13

Project conventions: build `make` (+CUDA) · C++20 · docs `qt` · guards `ifndef` · null `NULL` · indent `mixed` · float alias `hcFloat` · errors `mixed (22 throw, 595 error returns)`

## Structure (3)
- **S09 low** `engine/hcCamera.h:35` hcCameraND — 3 public data member(s) (pos, orientation, inv_orientation) next to 3 member functions that maintain them: invariants cannot hold. Make them private with accessors — or, if this is a plain value type, say so in the class doc and keep it a struct. *(verify)*
- **S09 low** `engine/hcCamera.h:104` hcCamera3D — 1 public data member(s) (projection) next to 11 member functions that maintain them: invariants cannot hold. Make them private with accessors — or, if this is a plain value type, say so in the class doc and keep it a struct. *(verify)*
- **S09 low** `engine/hcCamera.h:184` hcCamera4D — 1 public data member(s) (projection) next to 7 member functions that maintain them: invariants cannot hold. Make them private with accessors — or, if this is a plain value type, say so in the class doc and keep it a struct. *(verify)*

## Memory (1)
- **M08 low** `engine/hcCamera.h:164` hcCamera3D — 1 raw pointer parameter(s) in the public API (control(GLFWwindow *window)): document ownership and nullability, or use references / std::span / std::vector&.

## Const-correctness (3)
- **C01 medium** `engine/hcCamera.h:41` hcCameraND — 1 member function(s) look const-correct but are not declared const (verify each): update (L41, body reads only).
- **C01 medium** `engine/hcCamera.h:133` hcCamera3D — 3 member function(s) look const-correct but are not declared const (verify each): yaw (L133, body reads only), pitch (L138, body reads only), roll (L143, body reads only).
- **C01 medium** `engine/hcCamera.h:213` hcCamera4D — 1 member function(s) look const-correct but are not declared const (verify each): lookat (L213, body reads only).

## Cleanup (5)
- **L06 low** `engine/hcCamera.cpp:231` hcCamera.cpp — marker: TODO: here something has to be thought of
- **L06 low** `engine/hcCamera.cpp:236` hcCamera.cpp — marker: TODO: are two normalizations necesary?
- **L06 low** `engine/hcCamera.cpp:264` hcCamera.cpp — marker: TODO: here something has to be thought of
- **L06 low** `engine/hcCamera.cpp:269` hcCamera.cpp — marker: TODO: are two normalizations necesary?
- **L06 low** `engine/hcCamera.cpp:292` hcCamera.cpp — marker: TODO

Next: `tu.py check` (compiler warnings), `tu.py tidy` (misc-const-correctness for locals, modernize-*), `doxy_check.py` (the real Doxygen warnings), `usages.py` before any signature change.
