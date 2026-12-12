# Audit: engine/hcCamera.h + engine/hcCamera.cpp

Score **49** (high 1 · medium 10 · low 24 · info 0) · classes: hcCameraND, hcCamera3D, hcCamera4D · public API documented 76% (29/38) · tests: none

Project conventions: build `make` (+CUDA) · C++20 · docs `qt` · guards `ifndef` · null `NULL` · indent `mixed` · float alias `hcFloat` · errors `mixed (22 throw, 595 error returns)`

## Structure (10)
- **S01 medium** `engine/hcCamera.h:24` hcCameraND — rule of five incomplete: user-defined copy_assign/copy_ctor; missing dtor/move_assign/move_ctor — the class owns no resource: remove or `= default` the user-provided ones so copy and move are generated (rule of zero).
- **S01 medium** `engine/hcCamera.h:117` hcCamera3D — rule of five incomplete: user-defined copy_assign/copy_ctor; missing dtor/move_assign/move_ctor — the class owns no resource: remove or `= default` the user-provided ones so copy and move are generated (rule of zero).
- **S02 medium** `engine/hcCamera.h:126` hcCamera3D — constructor `hcCamera3D(const hcPerspectiveProjection3D &proj=hcPerspectiveProjection3D(), const Vec3D &pos=origin3D)` is callable with one argument and not `explicit`: `hcCamera3D x = proj;` compiles silently.
- **S01 medium** `engine/hcCamera.h:165` hcCamera4D — rule of five incomplete: user-defined copy_assign/copy_ctor; missing dtor/move_assign/move_ctor — the class owns no resource: remove or `= default` the user-provided ones so copy and move are generated (rule of zero).
- **S02 medium** `engine/hcCamera.h:173` hcCamera4D — constructor `hcCamera4D(const hcPerspectiveProjection4D &proj = hcPerspectiveProjection4D(), const Vec<4, float> &pos=Vec4D(0.0, 0.0, 0.0, 0.0))` is callable with one argument and not `explicit`: `hcCamera4D x = proj;` compiles silently.
- **S02 medium** `engine/hcCamera.h:177` hcCamera4D — constructor `hcCamera4D(const hcPerspectiveProjection4D &proj)` is callable with one argument and not `explicit`: `hcCamera4D x = proj;` compiles silently.
- **S09 low** `engine/hcCamera.h:28` hcCameraND — 3 public data member(s) (pos, orientation, inv_orientation) next to 3 member functions that maintain them: invariants cannot hold. Make them private with accessors — or, if this is a plain value type, say so in the class doc and keep it a struct. *(verify)*
- **S09 low** `engine/hcCamera.h:122` hcCamera3D — 3 public data member(s) (projection, up, right) next to 10 member functions that maintain them: invariants cannot hold. Make them private with accessors — or, if this is a plain value type, say so in the class doc and keep it a struct. *(verify)*
- **S04 low** `engine/hcCamera.h:130` hcCamera3D — copy constructor delegates to operator=: the assignment must then cope with an unconstructed object. Initialise members in the initializer list instead.
- **S09 low** `engine/hcCamera.h:168` hcCamera4D — 4 public data member(s) (projection, up, right, over) next to 4 member functions that maintain them: invariants cannot hold. Make them private with accessors — or, if this is a plain value type, say so in the class doc and keep it a struct. *(verify)*

## Memory (2)
- **M05 low** `engine/hcCamera.cpp:90` hcCamera.cpp — 3 C-style cast(s) (L90, L100, L423): static_cast / narrowing made visible; a cast in numeric code often hides a type choice. *(verify)*
- **M08 low** `engine/hcCamera.h:153` hcCamera3D — 1 raw pointer parameter(s) in the public API (control(GLFWwindow *window)): document ownership and nullability, or use references / std::span / std::vector&.

## Const-correctness (4)
- **C01 medium** `engine/hcCamera.h:38` hcCameraND — 1 member function(s) look const-correct but are not declared const (verify each): update (L38, body reads only).
- **C01 medium** `engine/hcCamera.h:156` hcCamera3D — 1 member function(s) look const-correct but are not declared const (verify each): dump (L156, body reads only).
- **C01 medium** `engine/hcCamera.h:186` hcCamera4D — 1 member function(s) look const-correct but are not declared const (verify each): lookat (L186, body reads only).
- **C02 low** `engine/hcCamera.h:143` hcCamera3D — 1 class-type parameter(s) passed by value (lookat(Vec3D upDir)): `const T&` unless the function stores/moves it (verify: enums are fine by value).

## Cleanup (14)
- **L03 low** `engine/hcCamera.cpp:5` hcCamera.cpp — 1 C / quoted standard header include(s) (L5): `<cstdio>`, `<cmath>` … in angle brackets.
- **L06 low** `engine/hcCamera.cpp:61` hcCamera.cpp — marker: TODO: are two normalizations necesary?
- **L05 low** `engine/hcCamera.cpp:292` hcCamera.cpp — commented-out code L292–L293: delete it (git remembers).
- **L06 low** `engine/hcCamera.cpp:307` hcCamera.cpp — marker: TODO: this should be active, though something nasty happens with the camera
- **L05 low** `engine/hcCamera.cpp:309` hcCamera.cpp — commented-out code L309–L310: delete it (git remembers).
- **L06 low** `engine/hcCamera.cpp:324` hcCamera.cpp — marker: TODO: this should be active, though something nasty happens with the camera
- **L06 low** `engine/hcCamera.cpp:337` hcCamera.cpp — marker: TODO should be active
- **L06 low** `engine/hcCamera.cpp:363` hcCamera.cpp — marker: TODO: here something has to be thought of
- **L06 low** `engine/hcCamera.cpp:368` hcCamera.cpp — marker: TODO: are two normalizations necesary?
- **L06 low** `engine/hcCamera.cpp:396` hcCamera.cpp — marker: TODO: here something has to be thought of
- **L06 low** `engine/hcCamera.cpp:401` hcCamera.cpp — marker: TODO: are two normalizations necesary?
- **L06 low** `engine/hcCamera.cpp:427` hcCamera.cpp — marker: TODO
- **L02 low** `engine/hcCamera.h:1` hcCamera.h — include guard `CAMERA_H` does not contain the file name `hcCamera`: collisions are silent.
- **L08 low** `engine/hcCamera.h:8` hcCamera.h — 1 typedef(s): `using X = ...;` (L8).

## Documentation (4)
- **D01 medium** `engine/hcCamera.h:120` hcCamera3D — 6/17 public members undocumented: zoomSensitivity (L120), operator= (L132), yaw (L146), pitch (L147), roll (L148), dump (L156).
- **D04 low** `engine/hcCamera.h:1` hcCamera.h — no `\file` block: without it Doxygen documents none of the file's free functions.
- **D01 low** `engine/hcCamera.h:36` hcCameraND — 2/9 public members undocumented: operator= (L36), dump (L44).
- **D01 low** `engine/hcCamera.h:180` hcCamera4D — 1/12 public members undocumented: operator= (L180).

## Tests (1)
- **T01 high** `engine/hcCamera.h:1` hcCameraND, hcCamera3D, hcCamera4D — no test file references hcCameraND, hcCamera3D, hcCamera4D (project test framework: gtest; installed: gtest, gtest_main, boost).

Next: `tu.py check` (compiler warnings), `tu.py tidy` (misc-const-correctness for locals, modernize-*), `doxy_check.py` (the real Doxygen warnings), `usages.py` before any signature change.
