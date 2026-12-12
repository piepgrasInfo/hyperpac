# Audit: engine/application.h + engine/application.cpp

Score **126** (high 9 · medium 18 · low 45 · info 1) · classes: Application, test2Dapp, test3Dapp, TurningCube3D, TurningCube4D, TurningCube5D, starSystemApp, Delaunay · public API documented 25% (26/103) · tests: tests/test_application.cpp:11, tests/test_applicationManager.cpp:6, tests/test_drawfunc.cpp:37

Project conventions: build `make` (+CUDA) · C++20 · docs `qt` · guards `ifndef` · null `mixed` · indent `mixed` · float alias `hcFloat` · errors `mixed (24 throw, 648 error returns)`

## Structure (20)
- **S01 high** `engine/application.h:134` test3Dapp — rule of five incomplete: user-defined copy_ctor; missing copy_assign/dtor/move_assign/move_ctor (no move operations: every return/insert copies the owned buffers) — prefer the rule of zero (std::vector/unique_ptr members, then `= default` or nothing); otherwise declare all five.
- **S01 high** `engine/application.h:162` TurningCube3D — owning raw pointer members (object) with compiler-generated copy: copying double-frees. Use std::vector/std::unique_ptr, or declare copy/move/dtor.
- **S01 high** `engine/application.h:168` TurningCube4D — owning raw pointer members (projection) with compiler-generated copy: copying double-frees. Use std::vector/std::unique_ptr, or declare copy/move/dtor.
- **S01 high** `engine/application.h:174` TurningCube5D — owning raw pointer members (projection) with compiler-generated copy: copying double-frees. Use std::vector/std::unique_ptr, or declare copy/move/dtor.
- **S01 medium** `engine/application.h:29` Application — rule of five incomplete: user-defined dtor; missing move_assign/move_ctor (no move operations: every return/insert copies the owned buffers) — prefer the rule of zero (std::vector/unique_ptr members, then `= default` or nothing); otherwise declare all five.
- **S01 medium** `engine/application.h:70` test2Dapp — rule of five incomplete: user-defined copy_ctor; missing copy_assign/dtor/move_assign/move_ctor — the class owns no resource: remove or `= default` the user-provided ones so copy and move are generated (rule of zero).
- **S01 medium** `engine/application.h:233` starSystemApp — rule of five incomplete: user-defined copy_ctor; missing copy_assign/dtor/move_assign/move_ctor — the class owns no resource: remove or `= default` the user-provided ones so copy and move are generated (rule of zero).
- **S01 medium** `engine/application.h:301` Delaunay — rule of five incomplete: user-defined copy_ctor; missing copy_assign/dtor/move_assign/move_ctor — the class owns no resource: remove or `= default` the user-provided ones so copy and move are generated (rule of zero).
- **S08 low** `engine/application.h:32` Application — 4 fundamental/pointer member(s) without default member initializer (title, initialized, outerCam, window): `T x{};` / `T* p = nullptr;` makes every constructor safe by construction.
- **S09 low** `engine/application.h:32` Application — 5 public data member(s) (title, initialized, programID, outerCam, window) next to 5 member functions that maintain them: invariants cannot hold. Make them private with accessors — or, if this is a plain value type, say so in the class doc and keep it a struct. *(verify)*
- **S09 low** `engine/application.h:73` test2Dapp — 21 public data member(s) (origin, hyperbolicplane, v6, v5, v7, testkreis …) next to 4 member functions that maintain them: invariants cannot hold. Make them private with accessors — or, if this is a plain value type, say so in the class doc and keep it a struct. *(verify)*
- **S06 low** `engine/application.h:103` test2Dapp — 3 virtual function(s) in a derived class without `override` (init, drawFunc, control): verify which ones override a base member and mark them.
- **S09 low** `engine/application.h:137` test3Dapp — 24 public data member(s) (scene, sphere, cubeSimple, cube, cylinder, vector …) next to 4 member functions that maintain them: invariants cannot hold. Make them private with accessors — or, if this is a plain value type, say so in the class doc and keep it a struct. *(verify)*
- **S08 low** `engine/application.h:139` test3Dapp — 15 fundamental/pointer member(s) without default member initializer (sphere, cubeSimple, cube, cylinder, vector, orthotope, plane, projTesseract …): `T x{};` / `T* p = nullptr;` makes every constructor safe by construction.
- **S06 low** `engine/application.h:190` test3Dapp — 3 virtual function(s) in a derived class without `override` (init, drawFunc, control): verify which ones override a base member and mark them.
- **S09 low** `engine/application.h:236` starSystemApp — 4 public data member(s) (tfMat, perspective, camera, starSystem) next to 5 member functions that maintain them: invariants cannot hold. Make them private with accessors — or, if this is a plain value type, say so in the class doc and keep it a struct. *(verify)*
- **S06 low** `engine/application.h:248` starSystemApp — 3 virtual function(s) in a derived class without `override` (init, drawFunc, control): verify which ones override a base member and mark them.
- **S09 low** `engine/application.h:303` Delaunay — 15 public data member(s) (testmat, perspective, camera, test3D, testlight, gridVis …) next to 4 member functions that maintain them: invariants cannot hold. Make them private with accessors — or, if this is a plain value type, say so in the class doc and keep it a struct. *(verify)*
- **S08 low** `engine/application.h:309` Delaunay — 2 fundamental/pointer member(s) without default member initializer (scene3D, numPoints): `T x{};` / `T* p = nullptr;` makes every constructor safe by construction.
- **S06 low** `engine/application.h:324` Delaunay — 3 virtual function(s) in a derived class without `override` (init, drawFunc, control): verify which ones override a base member and mark them.

## Memory (15)
- **M01 high** `engine/application.h:32` Application — owning raw pointer member(s): title (char *). Replace with std::vector / std::array / std::unique_ptr so copy, move and destruction are generated correctly.
- **M01 high** `engine/application.h:139` test3Dapp — owning raw pointer member(s): sphere (hcDSphere3D *), cubeSimple (hcDCubeSimple3D *), cube (hcDCube3D *), cylinder (hcDCylinder3D *), vector (hcDVector3D *), orthotope (hcDOrthotope3D *), plane (hcDPlane3D *), projTesseract (hcDProjected4DObject *), lineSeg (hcDLineSeg3D *), lineStrip (hcDLineStrip3D *), pointCloud (hcDPointCloud3D *), tessi (hcDObject3D *), projPenteract (hcDProjected4DObject *), penteracti (hcDObject3D *). Replace with std::vector / std::array / std::unique_ptr so copy, move and destruction are generated correctly.
- **M01 high** `engine/application.h:164` TurningCube3D — owning raw pointer member(s): object (hcDObject3D *). Replace with std::vector / std::array / std::unique_ptr so copy, move and destruction are generated correctly.
- **M01 high** `engine/application.h:170` TurningCube4D — owning raw pointer member(s): projection (hcDProjected4DObject *). Replace with std::vector / std::array / std::unique_ptr so copy, move and destruction are generated correctly.
- **M01 high** `engine/application.h:177` TurningCube5D — owning raw pointer member(s): projection (hcDProjected4DObject *). Replace with std::vector / std::array / std::unique_ptr so copy, move and destruction are generated correctly.
- **M03 medium** `engine/application.cpp:39` application.cpp — 1 call(s) to malloc (L39): std::vector / std::make_unique.
- **M03 medium** `engine/application.cpp:47` application.cpp — 1 call(s) to free (L47): RAII owner instead.
- **M02 medium** `engine/application.cpp:76` application.cpp — 43 `new` and 7 `delete` expression(s) (L76, L84, L89, L139, L140, L141 … (+44)): each is an ownership decision made by hand — std::vector / std::make_unique / std::array.
- **M02 medium** `engine/application.h:111` application.h — 9 `new` and 0 `delete` expression(s) (L111, L115, L117, L121, L123, L124 … (+3)): each is an ownership decision made by hand — std::vector / std::make_unique / std::array.
- **M03 low** `engine/application.cpp:40` application.cpp — 1 call(s) to strncpy (L40): std::string.
- **M04 low** `engine/application.cpp:390` application.cpp — 1 use(s) of NULL: `nullptr` (L390).
- **M08 low** `engine/application.h:98` test2Dapp — 1 raw pointer parameter(s) in the public API (exemplar(GLFWwindow *window)): document ownership and nullability, or use references / std::span / std::vector&.
- **M08 low** `engine/application.h:185` test3Dapp — 1 raw pointer parameter(s) in the public API (exemplar(GLFWwindow *window)): document ownership and nullability, or use references / std::span / std::vector&.
- **M08 low** `engine/application.h:242` starSystemApp — 1 raw pointer parameter(s) in the public API (exemplar(GLFWwindow *window)): document ownership and nullability, or use references / std::span / std::vector&.
- **M08 low** `engine/application.h:319` Delaunay — 1 raw pointer parameter(s) in the public API (exemplar(GLFWwindow *window)): document ownership and nullability, or use references / std::span / std::vector&.

## Const-correctness (7)
- **C02 low** `engine/application.h:39` Application — 1 class-type parameter(s) passed by value (Application(GLuint programID)): `const T&` unless the function stores/moves it (verify: enums are fine by value).
- **C05 low** `engine/application.h:56` Application — 1 function(s) whose result is the point of calling them lack `[[nodiscard]]` (handle) — e.g. a dropped `bool` from an I/O function is a silent failure.
- **C02 low** `engine/application.h:98` test2Dapp — 2 class-type parameter(s) passed by value (exemplar(GLuint programID), test2Dapp(GLuint programID)): `const T&` unless the function stores/moves it (verify: enums are fine by value).
- **C02 low** `engine/application.h:185` test3Dapp — 2 class-type parameter(s) passed by value (exemplar(GLuint programID), test3Dapp(GLuint programID)): `const T&` unless the function stores/moves it (verify: enums are fine by value).
- **C02 low** `engine/application.h:242` starSystemApp — 2 class-type parameter(s) passed by value (exemplar(GLuint programID), starSystemApp(GLuint programID)): `const T&` unless the function stores/moves it (verify: enums are fine by value).
- **C05 low** `engine/application.h:251` starSystemApp — 1 function(s) whose result is the point of calling them lack `[[nodiscard]]` (handle) — e.g. a dropped `bool` from an I/O function is a silent failure.
- **C02 low** `engine/application.h:319` Delaunay — 2 class-type parameter(s) passed by value (exemplar(GLuint programID), Delaunay(GLuint programID)): `const T&` unless the function stores/moves it (verify: enums are fine by value).

## Cleanup (13)
- **L03 low** `engine/application.cpp:8` application.cpp — 1 C / quoted standard header include(s) (L8): `<cstdio>`, `<cmath>` … in angle brackets.
- **L09 low** `engine/application.cpp:137` test3Dapp::init — 151-line function.
- **L05 low** `engine/application.cpp:147` application.cpp — commented-out code L147–L148: delete it (git remembers).
- **L04 low** `engine/application.cpp:155` application.cpp — 3 write(s) to std streams outside dump/print functions (L155, L163, L647): route errors through one logging function or return/throw them; library code should not decide where messages go.
- **L05 low** `engine/application.cpp:159` application.cpp — commented-out code L159–L160: delete it (git remembers).
- **L05 low** `engine/application.cpp:295` application.cpp — commented-out code L295–L296: delete it (git remembers).
- **L06 low** `engine/application.cpp:511` application.cpp — marker: TODO: here double instead of int
- **L06 low** `engine/application.cpp:652` application.cpp — marker: TODO: here end comment//*/
- **L05 low** `engine/application.cpp:667` application.cpp — commented-out code L667–L668: delete it (git remembers).
- **L05 low** `engine/application.cpp:716` application.cpp — commented-out code L716–L720: delete it (git remembers).
- **L06 low** `engine/application.cpp:721` application.cpp — marker: TODO: here end comment
- **L05 low** `engine/application.cpp:882` application.cpp — commented-out code L882–L883: delete it (git remembers).
- **L01 info** `engine/application.cpp:16` application.cpp — `using namespace std` at file scope in a source file (acceptable; keep it out of headers).

## Documentation (18)
- **D01 medium** `engine/application.h:29` Application — class Application has no Doxygen block: say what it models, its invariants, ownership and thread-safety.
- **D01 medium** `engine/application.h:32` Application — 9/12 public members undocumented: title (L32), initialized (L33), programID (L34), outerCam (L35), window (L36), ~Application (L42), init (L44), drawFunc (L45), control (L46).
- **D01 medium** `engine/application.h:70` test2Dapp — class test2Dapp has no Doxygen block: say what it models, its invariants, ownership and thread-safety.
- **D01 medium** `engine/application.h:73` test2Dapp — 25/25 public members undocumented: origin (L73), hyperbolicplane (L74), v6 (L75), v5 (L76), v7 (L77), testkreis (L78), v8 (L79), testkreis2 (L80), dickertest (L81), degline (L82), v1 (L83), v2 (L84) ….
- **D01 medium** `engine/application.h:134` test3Dapp — class test3Dapp has no Doxygen block: say what it models, its invariants, ownership and thread-safety.
- **D01 medium** `engine/application.h:137` test3Dapp — 17/28 public members undocumented: scene (L137), sphere (L139), cubeSimple (L140), cube (L141), cylinder (L142), vector (L143), orthotope (L144), plane (L145), lineSeg (L149), lineStrip (L150), pointCloud (L151), falcon (L152) ….
- **D01 medium** `engine/application.h:233` starSystemApp — class starSystemApp has no Doxygen block: say what it models, its invariants, ownership and thread-safety.
- **D01 medium** `engine/application.h:236` starSystemApp — 7/9 public members undocumented: tfMat (L236), perspective (L237), camera (L238), starSystem (L240), exemplar (L242), init (L248), drawFunc (L249).
- **D01 medium** `engine/application.h:301` Delaunay — class Delaunay has no Doxygen block: say what it models, its invariants, ownership and thread-safety.
- **D01 medium** `engine/application.h:303` Delaunay — 19/19 public members undocumented: testmat (L303), perspective (L304), camera (L305), test3D (L306), testlight (L307), gridVis (L308), scene3D (L309), testsphere (L310), triangulationSurf (L311), triangulationWire (L312), voronoiVertices (L313), dataStorage (L314) ….
- **D04 low** `engine/application.h:1` application.h — no `\file` block: without it Doxygen documents none of the file's free functions.
- **D05 low** `engine/application.h:38` Application — 4 doc comment(s) without \brief while AUTOBRIEF is off in the Doxyfile: they render with an empty summary line (Application, Application, Application, operator=).
- **D02 low** `engine/application.h:108` test2Dapp — 2 non-public member(s) undocumented.
- **D02 low** `engine/application.h:195` test3Dapp — 2 non-public member(s) undocumented.
- **D05 low** `engine/application.h:250` starSystemApp — 2 doc comment(s) without \brief while AUTOBRIEF is off in the Doxyfile: they render with an empty summary line (control, handle).
- **D02 low** `engine/application.h:254` starSystemApp — 2 non-public member(s) undocumented.
- **D02 low** `engine/application.h:329` Delaunay — 1 non-public member(s) undocumented.
- **D05 low** `engine/application.h:340` Delaunay — 3 doc comment(s) without \brief while AUTOBRIEF is off in the Doxyfile: they render with an empty summary line (Delaunay, morePoints, fewerPoints).

Next: `tu.py check` (compiler warnings), `tu.py tidy` (misc-const-correctness for locals, modernize-*), `doxy_check.py` (the real Doxygen warnings), `usages.py` before any signature change.
