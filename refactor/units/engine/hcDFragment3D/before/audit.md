# Audit: engine/hcDFragment3D.h + engine/hcDFragment3D.cpp

Score **160** (high 0 · medium 57 · low 46 · info 1) · classes: hcDFragment3D, hcDCubeSimple3D, hcDSphere3D, hcDCube3D, hcDCylinder3D, hcDVector3D, hcDLineSeg3D, hcDLineStrip3D, hcDPointCloud3D, hcDOrthotope3D, hcDPlane3D, hcDProjected4DObject · public API documented 29% (28/96) · tests: tests/test_hcDFragment5D.cpp:13

Project conventions: build `make` (+CUDA) · C++20 · docs `qt` · guards `ifndef` · null `mixed` · indent `mixed` · float alias `hcFloat` · errors `mixed (27 throw, 609 error returns)`

## Structure (60)
- **S01 medium** `engine/hcDFragment3D.h:16` hcDFragment3D — rule of five incomplete: user-defined copy_assign/copy_ctor/dtor; missing move_assign/move_ctor — the class owns no resource: remove or `= default` the user-provided ones so copy and move are generated (rule of zero).
- **S02 medium** `engine/hcDFragment3D.h:20` hcDFragment3D — constructor `hcDFragment3D(uint numVertices = 1, uint numIndices = 1)` is callable with one argument and not `explicit`: `hcDFragment3D x = numVertices;` compiles silently.
- **S01 medium** `engine/hcDFragment3D.h:35` hcDCubeSimple3D — rule of five incomplete: user-defined copy_assign/copy_ctor/dtor; missing move_assign/move_ctor — the class owns no resource: remove or `= default` the user-provided ones so copy and move are generated (rule of zero).
- **S02 medium** `engine/hcDFragment3D.h:40` hcDCubeSimple3D — constructor `hcDCubeSimple3D(const Vec3D &pos = Vec3D(0.0, 0.0, 0.0), float sideLength = 1.0)` is callable with one argument and not `explicit`: `hcDCubeSimple3D x = pos;` compiles silently.
- **S07 medium** `engine/hcDFragment3D.h:47` hcDCubeSimple3D — two-phase initialisation (init()): objects exist in a not-yet-initialised state and every path must remember to call clear(). Initialise in the constructor's initializer list / default member initializers, free in the destructor (RAII), and drop the public init/clear pair or make it private.
- **S01 medium** `engine/hcDFragment3D.h:55` hcDSphere3D — rule of five incomplete: user-defined copy_assign/copy_ctor/dtor; missing move_assign/move_ctor — the class owns no resource: remove or `= default` the user-provided ones so copy and move are generated (rule of zero).
- **S02 medium** `engine/hcDFragment3D.h:60` hcDSphere3D — constructor `hcDSphere3D(const Vec3D &pos=origin3D, float radius=1.0)` is callable with one argument and not `explicit`: `hcDSphere3D x = pos;` compiles silently.
- **S07 medium** `engine/hcDFragment3D.h:67` hcDSphere3D — two-phase initialisation (init()): objects exist in a not-yet-initialised state and every path must remember to call clear(). Initialise in the constructor's initializer list / default member initializers, free in the destructor (RAII), and drop the public init/clear pair or make it private.
- **S01 medium** `engine/hcDFragment3D.h:76` hcDCube3D — rule of five incomplete: user-defined copy_assign/copy_ctor/dtor; missing move_assign/move_ctor — the class owns no resource: remove or `= default` the user-provided ones so copy and move are generated (rule of zero).
- **S02 medium** `engine/hcDFragment3D.h:81` hcDCube3D — constructor `hcDCube3D(float sideLength = 1.0)` is callable with one argument and not `explicit`: `hcDCube3D x = sideLength;` compiles silently.
- **S07 medium** `engine/hcDFragment3D.h:88` hcDCube3D — two-phase initialisation (init()): objects exist in a not-yet-initialised state and every path must remember to call clear(). Initialise in the constructor's initializer list / default member initializers, free in the destructor (RAII), and drop the public init/clear pair or make it private.
- **S01 medium** `engine/hcDFragment3D.h:97` hcDCylinder3D — rule of five incomplete: user-defined copy_assign/copy_ctor/dtor; missing move_assign/move_ctor — the class owns no resource: remove or `= default` the user-provided ones so copy and move are generated (rule of zero).
- **S02 medium** `engine/hcDFragment3D.h:102` hcDCylinder3D — constructor `hcDCylinder3D(float radius = 1.0, float height = 1.0, uint los = 10, uint color = char2RGBA8(200, 200, 200, 255))` is callable with one argument and not `explicit`: `hcDCylinder3D x = radius;` compiles silently.
- **S07 medium** `engine/hcDFragment3D.h:112` hcDCylinder3D — two-phase initialisation (init()): objects exist in a not-yet-initialised state and every path must remember to call clear(). Initialise in the constructor's initializer list / default member initializers, free in the destructor (RAII), and drop the public init/clear pair or make it private.
- **S01 medium** `engine/hcDFragment3D.h:123` hcDVector3D — rule of five incomplete: user-defined copy_assign/copy_ctor/dtor; missing move_assign/move_ctor — the class owns no resource: remove or `= default` the user-provided ones so copy and move are generated (rule of zero).
- **S02 medium** `engine/hcDFragment3D.h:126` hcDVector3D — constructor `hcDVector3D(const Vec3D &vec = minusZdir, uint color = char2RGBA8(200, 200, 200, 255))` is callable with one argument and not `explicit`: `hcDVector3D x = vec;` compiles silently.
- **S07 medium** `engine/hcDFragment3D.h:133` hcDVector3D — two-phase initialisation (init()): objects exist in a not-yet-initialised state and every path must remember to call clear(). Initialise in the constructor's initializer list / default member initializers, free in the destructor (RAII), and drop the public init/clear pair or make it private.
- **S01 medium** `engine/hcDFragment3D.h:143` hcDLineSeg3D — rule of five incomplete: user-defined copy_assign/copy_ctor/dtor; missing move_assign/move_ctor — the class owns no resource: remove or `= default` the user-provided ones so copy and move are generated (rule of zero).
- **S02 medium** `engine/hcDFragment3D.h:149` hcDLineSeg3D — constructor `hcDLineSeg3D(const hcLine<3> &line = hcLine<3>())` is callable with one argument and not `explicit`: `hcDLineSeg3D x = line;` compiles silently.
- **S07 medium** `engine/hcDFragment3D.h:159` hcDLineSeg3D — two-phase initialisation (init()): objects exist in a not-yet-initialised state and every path must remember to call clear(). Initialise in the constructor's initializer list / default member initializers, free in the destructor (RAII), and drop the public init/clear pair or make it private.
- **S01 medium** `engine/hcDFragment3D.h:167` hcDLineStrip3D — rule of five incomplete: user-defined copy_assign/copy_ctor/dtor; missing move_assign/move_ctor — the class owns no resource: remove or `= default` the user-provided ones so copy and move are generated (rule of zero).
- **S07 medium** `engine/hcDFragment3D.h:178` hcDLineStrip3D — two-phase initialisation (init()): objects exist in a not-yet-initialised state and every path must remember to call clear(). Initialise in the constructor's initializer list / default member initializers, free in the destructor (RAII), and drop the public init/clear pair or make it private.
- **S01 medium** `engine/hcDFragment3D.h:187` hcDPointCloud3D — rule of five incomplete: user-defined copy_assign/copy_ctor/dtor; missing move_assign/move_ctor — the class owns no resource: remove or `= default` the user-provided ones so copy and move are generated (rule of zero).
- **S07 medium** `engine/hcDFragment3D.h:198` hcDPointCloud3D — two-phase initialisation (init()): objects exist in a not-yet-initialised state and every path must remember to call clear(). Initialise in the constructor's initializer list / default member initializers, free in the destructor (RAII), and drop the public init/clear pair or make it private.
- **S01 medium** `engine/hcDFragment3D.h:205` hcDOrthotope3D — rule of five incomplete: user-defined copy_assign/copy_ctor/dtor; missing move_assign/move_ctor — the class owns no resource: remove or `= default` the user-provided ones so copy and move are generated (rule of zero).
- **S02 medium** `engine/hcDFragment3D.h:212` hcDOrthotope3D — constructor `hcDOrthotope3D(float width = 1.0, float height = 1.0, float depth = 1.0)` is callable with one argument and not `explicit`: `hcDOrthotope3D x = width;` compiles silently.
- **S07 medium** `engine/hcDFragment3D.h:220` hcDOrthotope3D — two-phase initialisation (init()): objects exist in a not-yet-initialised state and every path must remember to call clear(). Initialise in the constructor's initializer list / default member initializers, free in the destructor (RAII), and drop the public init/clear pair or make it private.
- **S01 medium** `engine/hcDFragment3D.h:228` hcDPlane3D — rule of five incomplete: user-defined copy_assign/copy_ctor/dtor; missing move_assign/move_ctor — the class owns no resource: remove or `= default` the user-provided ones so copy and move are generated (rule of zero).
- **S02 medium** `engine/hcDFragment3D.h:231` hcDPlane3D — constructor `hcDPlane3D(const Vec3D &normal = Vec3D(0.0, 0.0, 1.0), float visSize = 2.0)` is callable with one argument and not `explicit`: `hcDPlane3D x = normal;` compiles silently.
- **S01 medium** `engine/hcDFragment3D.h:247` hcDProjected4DObject — rule of five incomplete: user-defined copy_assign/copy_ctor/dtor; missing move_assign/move_ctor — the class owns no resource: remove or `= default` the user-provided ones so copy and move are generated (rule of zero).
- **S02 medium** `engine/hcDFragment3D.h:254` hcDProjected4DObject — constructor `hcDProjected4DObject(const hcDFragment4D &frag, const hcCamera4D &cam=identityCamera4D)` is callable with one argument and not `explicit`: `hcDProjected4DObject x = frag;` compiles silently.
- **S07 medium** `engine/hcDFragment3D.h:262` hcDProjected4DObject — two-phase initialisation (init()): objects exist in a not-yet-initialised state and every path must remember to call clear(). Initialise in the constructor's initializer list / default member initializers, free in the destructor (RAII), and drop the public init/clear pair or make it private.
- **S01 low** `engine/hcDFragment3D.h:23` hcDFragment3D — empty user-provided destructor: it suppresses implicit move operations — `= default` or remove it.
- **S08 low** `engine/hcDFragment3D.h:38` hcDCubeSimple3D — 1 fundamental/pointer member(s) without default member initializer (sideLength): `T x{};` / `T* p = nullptr;` makes every constructor safe by construction.
- **S09 low** `engine/hcDFragment3D.h:38` hcDCubeSimple3D — 1 public data member(s) (sideLength) next to 3 member functions that maintain them: invariants cannot hold. Make them private with accessors — or, if this is a plain value type, say so in the class doc and keep it a struct. *(verify)*
- **S01 low** `engine/hcDFragment3D.h:43` hcDCubeSimple3D — empty user-provided destructor: it suppresses implicit move operations — `= default` or remove it.
- **S08 low** `engine/hcDFragment3D.h:58` hcDSphere3D — 1 fundamental/pointer member(s) without default member initializer (los): `T x{};` / `T* p = nullptr;` makes every constructor safe by construction.
- **S09 low** `engine/hcDFragment3D.h:58` hcDSphere3D — 1 public data member(s) (los) next to 2 member functions that maintain them: invariants cannot hold. Make them private with accessors — or, if this is a plain value type, say so in the class doc and keep it a struct. *(verify)*
- **S01 low** `engine/hcDFragment3D.h:63` hcDSphere3D — empty user-provided destructor: it suppresses implicit move operations — `= default` or remove it.
- **S08 low** `engine/hcDFragment3D.h:79` hcDCube3D — 1 fundamental/pointer member(s) without default member initializer (sideLength): `T x{};` / `T* p = nullptr;` makes every constructor safe by construction.
- **S09 low** `engine/hcDFragment3D.h:79` hcDCube3D — 1 public data member(s) (sideLength) next to 2 member functions that maintain them: invariants cannot hold. Make them private with accessors — or, if this is a plain value type, say so in the class doc and keep it a struct. *(verify)*
- **S01 low** `engine/hcDFragment3D.h:84` hcDCube3D — empty user-provided destructor: it suppresses implicit move operations — `= default` or remove it.
- **S08 low** `engine/hcDFragment3D.h:100` hcDCylinder3D — 1 fundamental/pointer member(s) without default member initializer (los): `T x{};` / `T* p = nullptr;` makes every constructor safe by construction.
- **S09 low** `engine/hcDFragment3D.h:100` hcDCylinder3D — 1 public data member(s) (los) next to 3 member functions that maintain them: invariants cannot hold. Make them private with accessors — or, if this is a plain value type, say so in the class doc and keep it a struct. *(verify)*
- **S01 low** `engine/hcDFragment3D.h:108` hcDCylinder3D — empty user-provided destructor: it suppresses implicit move operations — `= default` or remove it.
- **S01 low** `engine/hcDFragment3D.h:129` hcDVector3D — empty user-provided destructor: it suppresses implicit move operations — `= default` or remove it.
- **S08 low** `engine/hcDFragment3D.h:146` hcDLineSeg3D — 2 fundamental/pointer member(s) without default member initializer (lambda_i, lambda_f): `T x{};` / `T* p = nullptr;` makes every constructor safe by construction.
- **S09 low** `engine/hcDFragment3D.h:146` hcDLineSeg3D — 2 public data member(s) (lambda_i, lambda_f) next to 2 member functions that maintain them: invariants cannot hold. Make them private with accessors — or, if this is a plain value type, say so in the class doc and keep it a struct. *(verify)*
- **S01 low** `engine/hcDFragment3D.h:155` hcDLineSeg3D — empty user-provided destructor: it suppresses implicit move operations — `= default` or remove it.
- **S01 low** `engine/hcDFragment3D.h:176` hcDLineStrip3D — empty user-provided destructor: it suppresses implicit move operations — `= default` or remove it.
- **S01 low** `engine/hcDFragment3D.h:194` hcDPointCloud3D — empty user-provided destructor: it suppresses implicit move operations — `= default` or remove it.
- **S08 low** `engine/hcDFragment3D.h:208` hcDOrthotope3D — 3 fundamental/pointer member(s) without default member initializer (width, height, depth): `T x{};` / `T* p = nullptr;` makes every constructor safe by construction.
- **S09 low** `engine/hcDFragment3D.h:208` hcDOrthotope3D — 3 public data member(s) (width, height, depth) next to 3 member functions that maintain them: invariants cannot hold. Make them private with accessors — or, if this is a plain value type, say so in the class doc and keep it a struct. *(verify)*
- **S01 low** `engine/hcDFragment3D.h:216` hcDOrthotope3D — empty user-provided destructor: it suppresses implicit move operations — `= default` or remove it.
- **S06 low** `engine/hcDFragment3D.h:223` hcDOrthotope3D — 1 virtual function(s) in a derived class without `override` (dump): verify which ones override a base member and mark them.
- **S01 low** `engine/hcDFragment3D.h:236` hcDPlane3D — empty user-provided destructor: it suppresses implicit move operations — `= default` or remove it.
- **S06 low** `engine/hcDFragment3D.h:242` hcDPlane3D — 1 virtual function(s) in a derived class without `override` (dump): verify which ones override a base member and mark them.
- **S09 low** `engine/hcDFragment3D.h:250` hcDProjected4DObject — 2 public data member(s) (original, camera) next to 5 member functions that maintain them: invariants cannot hold. Make them private with accessors — or, if this is a plain value type, say so in the class doc and keep it a struct. *(verify)*
- **S01 low** `engine/hcDFragment3D.h:258` hcDProjected4DObject — empty user-provided destructor: it suppresses implicit move operations — `= default` or remove it.
- **S06 low** `engine/hcDFragment3D.h:263` hcDProjected4DObject — 2 virtual function(s) in a derived class without `override` (update, dump): verify which ones override a base member and mark them.

## Memory (4)
- **M02 medium** `engine/hcDFragment3D.cpp:96` hcDFragment3D.cpp — 19 `new` and 1 `delete` expression(s) (L96, L97, L99, L210, L211, L449 … (+14)): each is an ownership decision made by hand — std::vector / std::make_unique / std::array.
- **M08 low** `engine/hcDFragment3D.h:178` hcDLineStrip3D — 1 raw pointer parameter(s) in the public API (init(const Vec3D *posData)): document ownership and nullability, or use references / std::span / std::vector&.
- **M08 low** `engine/hcDFragment3D.h:198` hcDPointCloud3D — 1 raw pointer parameter(s) in the public API (init(const Vec3D *posData)): document ownership and nullability, or use references / std::span / std::vector&.
- **M08 low** `engine/hcDFragment3D.h:267` hcDProjected4DObject — 2 raw pointer parameter(s) in the public API (get3DprojArraysFrom4DFrag(VecVertexData3D **vbo_temp_data), get3DprojArraysFrom4DFrag(uint **ibo_temp_data)): document ownership and nullability, or use references / std::span / std::vector&.

## Const-correctness (9)
- **C01 medium** `engine/hcDFragment3D.h:50` hcDCubeSimple3D — 1 member function(s) look const-correct but are not declared const (verify each): dump (L50, body reads only).
- **C01 medium** `engine/hcDFragment3D.h:69` hcDSphere3D — 1 member function(s) look const-correct but are not declared const (verify each): dump (L69, body reads only).
- **C01 medium** `engine/hcDFragment3D.h:90` hcDCube3D — 1 member function(s) look const-correct but are not declared const (verify each): dump (L90, body reads only).
- **C01 medium** `engine/hcDFragment3D.h:116` hcDCylinder3D — 1 member function(s) look const-correct but are not declared const (verify each): dump (L116, body reads only).
- **C01 medium** `engine/hcDFragment3D.h:137` hcDVector3D — 1 member function(s) look const-correct but are not declared const (verify each): dump (L137, body reads only).
- **C01 medium** `engine/hcDFragment3D.h:161` hcDLineSeg3D — 1 member function(s) look const-correct but are not declared const (verify each): dump (L161, body reads only).
- **C01 medium** `engine/hcDFragment3D.h:180` hcDLineStrip3D — 2 member function(s) look const-correct but are not declared const (verify each): setColor (L180, body reads only), dump (L182, body reads only).
- **C01 medium** `engine/hcDFragment3D.h:222` hcDOrthotope3D — 1 member function(s) look const-correct but are not declared const (verify each): setTextureScale (L222, body reads only).
- **C02 low** `engine/hcDFragment3D.h:47` hcDCubeSimple3D — 1 class-type parameter(s) passed by value (init(Vec3D pos)): `const T&` unless the function stores/moves it (verify: enums are fine by value).

## Cleanup (16)
- **L13 medium** `engine/hcDFragment3D.cpp:152` hcDFragment3D.cpp — exit() inside library code: return an error / throw so callers (and tests) can react (10, L152, L224, L464, L729 … (+6)).
- **L05 low** `engine/hcDFragment3D.cpp:101` hcDFragment3D.cpp — commented-out code L101–L102: delete it (git remembers).
- **L05 low** `engine/hcDFragment3D.cpp:127` hcDFragment3D.cpp — commented-out code L127–L128: delete it (git remembers).
- **L04 low** `engine/hcDFragment3D.cpp:151` hcDFragment3D.cpp — 17 write(s) to std streams outside dump/print functions (L151, L223, L463, L728, L904, L918 … (+11)): route errors through one logging function or return/throw them; library code should not decide where messages go.
- **L06 low** `engine/hcDFragment3D.cpp:402` hcDFragment3D.cpp — marker: TODO!\n");
- **L05 low** `engine/hcDFragment3D.cpp:470` hcDFragment3D.cpp — commented-out code L470–L471: delete it (git remembers).
- **L06 low** `engine/hcDFragment3D.cpp:738` hcDFragment3D.cpp — marker: TODO!//*/
- **L05 low** `engine/hcDFragment3D.cpp:912` hcDFragment3D.cpp — commented-out code L912–L914: delete it (git remembers).
- **L06 low** `engine/hcDFragment3D.cpp:962` hcDFragment3D.cpp — marker: TODO!
- **L05 low** `engine/hcDFragment3D.cpp:1049` hcDFragment3D.cpp — commented-out code L1049–L1050: delete it (git remembers).
- **L06 low** `engine/hcDFragment3D.cpp:1442` hcDFragment3D.cpp — marker: TODO//*/
- **L05 low** `engine/hcDFragment3D.cpp:1513` hcDFragment3D.cpp — commented-out code L1513–L1514: delete it (git remembers).
- **L06 low** `engine/hcDFragment3D.cpp:1518` hcDFragment3D.cpp — marker: TODO
- **L06 low** `engine/hcDFragment3D.cpp:1523` hcDFragment3D.cpp — marker: TODO!\n");
- **L06 low** `engine/hcDFragment3D.h:203` hcDFragment3D.h — marker: TODO: initial rotation to normal vector missing
- **L01 info** `engine/hcDFragment3D.cpp:14` hcDFragment3D.cpp — `using namespace std` at file scope in a source file (acceptable; keep it out of headers).

## Documentation (15)
- **D04 medium** `engine/hcDFragment3D.h:1` hcDFragment3D.h — no `\file` block although the header declares 4 free function(s) (getSphere3DArrays, getCube3Darrays, getCylinder3DArrays, getOrthotope3DArrays): without it Doxygen documents none of the file's free functions.
- **D01 medium** `engine/hcDFragment3D.h:16` hcDFragment3D — class hcDFragment3D has no Doxygen block: say what it models, its invariants, ownership and thread-safety.
- **D01 medium** `engine/hcDFragment3D.h:23` hcDFragment3D — 4/6 public members undocumented: ~hcDFragment3D (L23), operator= (L25), init (L27), dump (L29).
- **D01 medium** `engine/hcDFragment3D.h:38` hcDCubeSimple3D — 8/8 public members undocumented: sideLength (L38), hcDCubeSimple3D (L40), hcDCubeSimple3D (L41), ~hcDCubeSimple3D (L43), operator= (L45), init (L47), set (L48), dump (L50).
- **D01 medium** `engine/hcDFragment3D.h:58` hcDSphere3D — 5/7 public members undocumented: los (L58), ~hcDSphere3D (L63), operator= (L65), init (L67), dump (L69).
- **D01 medium** `engine/hcDFragment3D.h:79` hcDCube3D — 5/7 public members undocumented: sideLength (L79), ~hcDCube3D (L84), operator= (L86), init (L88), dump (L90).
- **D01 medium** `engine/hcDFragment3D.h:100` hcDCylinder3D — 3/8 public members undocumented: los (L100), init (L112), dump (L116).
- **D01 medium** `engine/hcDFragment3D.h:133` hcDVector3D — 3/7 public members undocumented: init (L133), scale (L135), dump (L137).
- **D01 medium** `engine/hcDFragment3D.h:146` hcDLineSeg3D — 7/9 public members undocumented: lambda_i (L146), lambda_f (L147), hcDLineSeg3D (L151), ~hcDLineSeg3D (L155), operator= (L157), init (L159), dump (L161).
- **D01 medium** `engine/hcDFragment3D.h:172` hcDLineStrip3D — 6/8 public members undocumented: hcDLineStrip3D (L172), operator= (L174), ~hcDLineStrip3D (L176), init (L178), setColor (L180), dump (L182).
- **D01 medium** `engine/hcDFragment3D.h:192` hcDPointCloud3D — 5/7 public members undocumented: hcDPointCloud3D (L192), ~hcDPointCloud3D (L194), operator= (L196), init (L198), dump (L200).
- **D01 medium** `engine/hcDFragment3D.h:208` hcDOrthotope3D — 8/10 public members undocumented: width (L208), height (L209), depth (L210), ~hcDOrthotope3D (L216), operator= (L218), init (L220), setTextureScale (L222), dump (L223).
- **D01 medium** `engine/hcDFragment3D.h:228` hcDPlane3D — class hcDPlane3D has no Doxygen block: say what it models, its invariants, ownership and thread-safety.
- **D01 medium** `engine/hcDFragment3D.h:236` hcDPlane3D — 5/7 public members undocumented: ~hcDPlane3D (L236), operator= (L238), init (L240), set (L241), dump (L242).
- **D01 medium** `engine/hcDFragment3D.h:250` hcDProjected4DObject — 9/12 public members undocumented: original (L250), camera (L251), ~hcDProjected4DObject (L258), operator= (L260), init (L262), update (L263), get3DprojArraysFrom4DFrag (L265), get3DprojArraysFrom4DFrag (L267), dump (L269).

Next: `tu.py check` (compiler warnings), `tu.py tidy` (misc-const-correctness for locals, modernize-*), `doxy_check.py` (the real Doxygen warnings), `usages.py` before any signature change.
