# Audit: engine/application.h + engine/application.cpp

Score **29** (high 0 · medium 0 · low 29 · info 1) · classes: Application, test2Dapp, test3Dapp, TurningCube3D, TurningCube4D, TurningCube5D, starSystemApp, Delaunay · public API documented 100% (103/103) · tests: tests/test_application.cpp:11, tests/test_applicationManager.cpp:6, tests/test_drawfunc.cpp:37

Project conventions: build `make` (+CUDA) · C++20 · docs `qt` · guards `ifndef` · null `mixed` · indent `mixed` · float alias `hcFloat` · errors `mixed (24 throw, 648 error returns)`

## Structure (5)
- **S09 low** `engine/application.h:51` Application — 4 public data member(s) (title, initialized, programID, window) next to 5 member functions that maintain them: invariants cannot hold. Make them private with accessors — or, if this is a plain value type, say so in the class doc and keep it a struct. *(verify)*
- **S09 low** `engine/application.h:124` test2Dapp — 21 public data member(s) (origin, hyperbolicplane, v6, v5, v7, testkreis …) next to 4 member functions that maintain them: invariants cannot hold. Make them private with accessors — or, if this is a plain value type, say so in the class doc and keep it a struct. *(verify)*
- **S09 low** `engine/application.h:211` test3Dapp — 25 public data member(s) (scene, objects, sphere, cubeSimple, cube, cylinder …) next to 4 member functions that maintain them: invariants cannot hold. Make them private with accessors — or, if this is a plain value type, say so in the class doc and keep it a struct. *(verify)*
- **S09 low** `engine/application.h:338` starSystemApp — 4 public data member(s) (tfMat, perspective, camera, starSystem) next to 5 member functions that maintain them: invariants cannot hold. Make them private with accessors — or, if this is a plain value type, say so in the class doc and keep it a struct. *(verify)*
- **S09 low** `engine/application.h:433` Delaunay — 16 public data member(s) (testmat, perspective, camera, test3D, testlight, gridVis …) next to 4 member functions that maintain them: invariants cannot hold. Make them private with accessors — or, if this is a plain value type, say so in the class doc and keep it a struct. *(verify)*

## Memory (4)
- **M08 low** `engine/application.h:152` test2Dapp — 1 raw pointer parameter(s) in the public API (exemplar(GLFWwindow *appWindow)): document ownership and nullability, or use references / std::span / std::vector&.
- **M08 low** `engine/application.h:270` test3Dapp — 1 raw pointer parameter(s) in the public API (exemplar(GLFWwindow *appWindow)): document ownership and nullability, or use references / std::span / std::vector&.
- **M08 low** `engine/application.h:349` starSystemApp — 1 raw pointer parameter(s) in the public API (exemplar(GLFWwindow *appWindow)): document ownership and nullability, or use references / std::span / std::vector&.
- **M08 low** `engine/application.h:455` Delaunay — 1 raw pointer parameter(s) in the public API (exemplar(GLFWwindow *appWindow)): document ownership and nullability, or use references / std::span / std::vector&.

## Const-correctness (7)
- **C02 low** `engine/application.h:63` Application — 1 class-type parameter(s) passed by value (Application(GLuint program)): `const T&` unless the function stores/moves it (verify: enums are fine by value).
- **C05 low** `engine/application.h:91` Application — 1 function(s) whose result is the point of calling them lack `[[nodiscard]]` (handle) — e.g. a dropped `bool` from an I/O function is a silent failure.
- **C02 low** `engine/application.h:152` test2Dapp — 2 class-type parameter(s) passed by value (exemplar(GLuint program), test2Dapp(GLuint program)): `const T&` unless the function stores/moves it (verify: enums are fine by value).
- **C02 low** `engine/application.h:270` test3Dapp — 2 class-type parameter(s) passed by value (exemplar(GLuint program), test3Dapp(GLuint program)): `const T&` unless the function stores/moves it (verify: enums are fine by value).
- **C02 low** `engine/application.h:349` starSystemApp — 2 class-type parameter(s) passed by value (exemplar(GLuint program), starSystemApp(GLuint program)): `const T&` unless the function stores/moves it (verify: enums are fine by value).
- **C05 low** `engine/application.h:375` starSystemApp — 1 function(s) whose result is the point of calling them lack `[[nodiscard]]` (handle) — e.g. a dropped `bool` from an I/O function is a silent failure.
- **C02 low** `engine/application.h:455` Delaunay — 2 class-type parameter(s) passed by value (exemplar(GLuint program), Delaunay(GLuint program)): `const T&` unless the function stores/moves it (verify: enums are fine by value).

## Cleanup (8)
- **L09 low** `engine/application.cpp:121` test3Dapp::init — 148-line function.
- **L04 low** `engine/application.cpp:146` application.cpp — 3 write(s) to std streams outside dump/print functions (L146, L151, L613): route errors through one logging function or return/throw them; library code should not decide where messages go.
- **L06 low** `engine/application.cpp:489` application.cpp — marker: TODO: here double instead of int
- **L06 low** `engine/application.cpp:618` application.cpp — marker: TODO: here end comment//*/
- **L05 low** `engine/application.cpp:633` application.cpp — commented-out code L633–L634: delete it (git remembers).
- **L05 low** `engine/application.cpp:672` application.cpp — commented-out code L672–L676: delete it (git remembers).
- **L06 low** `engine/application.cpp:677` application.cpp — marker: TODO: here end comment
- **L01 info** `engine/application.cpp:15` application.cpp — `using namespace std` at file scope in a source file (acceptable; keep it out of headers).

## Documentation (6)
- **D03 low** `engine/application.h:64` Application — Application: \param names ['appTitle', 'appWindow', 'program'] vs signature ['other'].
- **D02 low** `engine/application.h:174` test2Dapp — 2 non-public member(s) undocumented.
- **D02 low** `engine/application.h:292` test3Dapp — 2 non-public member(s) undocumented.
- **D02 low** `engine/application.h:378` starSystemApp — 2 non-public member(s) undocumented.
- **D02 low** `engine/application.h:477` Delaunay — 1 non-public member(s) undocumented.
- **D05 low** `engine/application.h:488` Delaunay — 3 doc comment(s) without \brief while AUTOBRIEF is off in the Doxyfile: they render with an empty summary line (Delaunay, morePoints, fewerPoints).

Next: `tu.py check` (compiler warnings), `tu.py tidy` (misc-const-correctness for locals, modernize-*), `doxy_check.py` (the real Doxygen warnings), `usages.py` before any signature change.
