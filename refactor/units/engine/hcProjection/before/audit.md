# Audit: engine/hcProjection.h + engine/hcProjection.cpp

Score **75** (high 1 · medium 21 · low 28 · info 0) · classes: hcProjection, hcProjectionStereo, hcOrthographicProjection3D, hcPerspectiveProjection3D, hcPerspectiveProjection4D · public API documented 30% (18/60) · tests: none

Project conventions: build `make` (+CUDA) · C++20 · docs `qt` · guards `ifndef` · null `NULL` · indent `mixed` · float alias `hcFloat` · errors `mixed (22 throw, 595 error returns)`

## Structure (21)
- **S01 medium** `engine/hcProjection.h:19` hcProjection — rule of five incomplete: user-defined copy_assign/copy_ctor/dtor; missing move_assign/move_ctor — the class owns no resource: remove or `= default` the user-provided ones so copy and move are generated (rule of zero).
- **S01 medium** `engine/hcProjection.h:77` hcProjectionStereo — rule of five incomplete: user-defined copy_assign/copy_ctor/dtor; missing move_assign/move_ctor — the class owns no resource: remove or `= default` the user-provided ones so copy and move are generated (rule of zero).
- **S07 medium** `engine/hcProjection.h:93` hcProjectionStereo — two-phase initialisation (init()): objects exist in a not-yet-initialised state and every path must remember to call clear(). Initialise in the constructor's initializer list / default member initializers, free in the destructor (RAII), and drop the public init/clear pair or make it private.
- **S01 medium** `engine/hcProjection.h:107` hcOrthographicProjection3D — rule of five incomplete: user-defined copy_assign/copy_ctor/dtor; missing move_assign/move_ctor — the class owns no resource: remove or `= default` the user-provided ones so copy and move are generated (rule of zero).
- **S01 medium** `engine/hcProjection.h:136` hcPerspectiveProjection3D — rule of five incomplete: user-defined copy_assign/copy_ctor/dtor; missing move_assign/move_ctor — the class owns no resource: remove or `= default` the user-provided ones so copy and move are generated (rule of zero).
- **S01 medium** `engine/hcProjection.h:167` hcPerspectiveProjection4D — rule of five incomplete: user-defined copy_assign/copy_ctor/dtor; missing move_assign/move_ctor — the class owns no resource: remove or `= default` the user-provided ones so copy and move are generated (rule of zero).
- **S09 low** `engine/hcProjection.h:23` hcProjection — 1 public data member(s) (planes) next to 1 member functions that maintain them: invariants cannot hold. Make them private with accessors — or, if this is a plain value type, say so in the class doc and keep it a struct. *(verify)*
- **S05 low** `engine/hcProjection.h:27` hcProjection — 3 class(es) derive from hcProjection but nothing is virtual: fine for value-type inheritance as long as nothing is deleted through a base pointer — say so in the class doc, or make the destructor protected. *(verify)*
- **S01 low** `engine/hcProjection.h:27` hcProjection — empty user-provided destructor: it suppresses implicit move operations — `= default` or remove it.
- **S09 low** `engine/hcProjection.h:80` hcProjectionStereo — 3 public data member(s) (tangentPoint, sphereCenter, sphereRadius) next to 2 member functions that maintain them: invariants cannot hold. Make them private with accessors — or, if this is a plain value type, say so in the class doc and keep it a struct. *(verify)*
- **S08 low** `engine/hcProjection.h:82` hcProjectionStereo — 1 fundamental/pointer member(s) without default member initializer (sphereRadius): `T x{};` / `T* p = nullptr;` makes every constructor safe by construction.
- **S01 low** `engine/hcProjection.h:89` hcProjectionStereo — empty user-provided destructor: it suppresses implicit move operations — `= default` or remove it.
- **S08 low** `engine/hcProjection.h:110` hcOrthographicProjection3D — 6 fundamental/pointer member(s) without default member initializer (left, right, bottom, top, near, far): `T x{};` / `T* p = nullptr;` makes every constructor safe by construction.
- **S09 low** `engine/hcProjection.h:110` hcOrthographicProjection3D — 6 public data member(s) (left, right, bottom, top, near, far) next to 1 member functions that maintain them: invariants cannot hold. Make them private with accessors — or, if this is a plain value type, say so in the class doc and keep it a struct. *(verify)*
- **S01 low** `engine/hcProjection.h:118` hcOrthographicProjection3D — empty user-provided destructor: it suppresses implicit move operations — `= default` or remove it.
- **S08 low** `engine/hcProjection.h:139` hcPerspectiveProjection3D — 7 fundamental/pointer member(s) without default member initializer (near, far, left, right, top, bottom, fov): `T x{};` / `T* p = nullptr;` makes every constructor safe by construction.
- **S09 low** `engine/hcProjection.h:139` hcPerspectiveProjection3D — 7 public data member(s) (near, far, left, right, top, bottom …) next to 3 member functions that maintain them: invariants cannot hold. Make them private with accessors — or, if this is a plain value type, say so in the class doc and keep it a struct. *(verify)*
- **S01 low** `engine/hcProjection.h:147` hcPerspectiveProjection3D — empty user-provided destructor: it suppresses implicit move operations — `= default` or remove it.
- **S08 low** `engine/hcProjection.h:170` hcPerspectiveProjection4D — 9 fundamental/pointer member(s) without default member initializer (near, far, left, right, top, bottom, ana, kata …): `T x{};` / `T* p = nullptr;` makes every constructor safe by construction.
- **S09 low** `engine/hcProjection.h:170` hcPerspectiveProjection4D — 9 public data member(s) (near, far, left, right, top, bottom …) next to 3 member functions that maintain them: invariants cannot hold. Make them private with accessors — or, if this is a plain value type, say so in the class doc and keep it a struct. *(verify)*
- **S01 low** `engine/hcProjection.h:179` hcPerspectiveProjection4D — empty user-provided destructor: it suppresses implicit move operations — `= default` or remove it.

## Memory (1)
- **M05 medium** `engine/hcProjection.cpp:266` hcProjection.cpp — 4 C-style cast(s) (L266, L267, L388, L389): static_cast / narrowing made visible; a cast in numeric code often hides a type choice. *(verify)*

## Const-correctness (3)
- **C01 medium** `engine/hcProjection.h:94` hcProjectionStereo — 1 member function(s) look const-correct but are not declared const (verify each): project (L94, body reads only).
- **C01 medium** `engine/hcProjection.h:154` hcPerspectiveProjection3D — 1 member function(s) look const-correct but are not declared const (verify each): dump (L154, body reads only).
- **C01 medium** `engine/hcProjection.h:186` hcPerspectiveProjection4D — 1 member function(s) look const-correct but are not declared const (verify each): dump (L186, body reads only).

## Cleanup (13)
- **L13 medium** `engine/hcProjection.cpp:192` hcProjection.cpp — exit() inside library code: return an error / throw so callers (and tests) can react (1, L192).
- **L03 low** `engine/hcProjection.cpp:2` hcProjection.cpp — 2 C / quoted standard header include(s) (L2, L5): `<cstdio>`, `<cmath>` … in angle brackets.
- **L04 low** `engine/hcProjection.cpp:38` hcProjection.cpp — 4 write(s) to std streams outside dump/print functions (L38, L191, L265, L387): route errors through one logging function or return/throw them; library code should not decide where messages go.
- **L05 low** `engine/hcProjection.cpp:93` hcProjection.cpp — commented-out code L93–L94: delete it (git remembers).
- **L05 low** `engine/hcProjection.cpp:102` hcProjection.cpp — commented-out code L102–L103: delete it (git remembers).
- **L10 low** `engine/hcProjection.cpp:195` hcOrthographicProjection3D::hcOrthographicProjection3D — 6 parameters: group them in a struct (options object).
- **L10 low** `engine/hcProjection.cpp:282` hcPerspectiveProjection3D::hcPerspectiveProjection3D — 6 parameters: group them in a struct (options object).
- **L06 low** `engine/hcProjection.cpp:401` hcProjection.cpp — marker: TODO: really like this?
- **L10 low** `engine/hcProjection.cpp:406` hcPerspectiveProjection4D::hcPerspectiveProjection4D — 9 parameters: group them in a struct (options object).
- **L02 low** `engine/hcProjection.h:1` hcProjection.h — include guard `PROJECTIONS_H` does not contain the file name `hcProjection`: collisions are silent.
- **L10 low** `engine/hcProjection.h:114` hcOrthographicProjection3D::hcOrthographicProjection3D — 6 parameters: group them in a struct (options object).
- **L10 low** `engine/hcProjection.h:143` hcPerspectiveProjection3D::hcPerspectiveProjection3D — 6 parameters: group them in a struct (options object).
- **L10 low** `engine/hcProjection.h:174` hcPerspectiveProjection4D::hcPerspectiveProjection4D — 9 parameters: group them in a struct (options object).

## Documentation (11)
- **D04 medium** `engine/hcProjection.h:1` hcProjection.h — no `\file` block although the header declares 1 free function(s) (stereoProj): without it Doxygen documents none of the file's free functions.
- **D01 medium** `engine/hcProjection.h:19` hcProjection — class hcProjection has no Doxygen block: say what it models, its invariants, ownership and thread-safety.
- **D01 medium** `engine/hcProjection.h:77` hcProjectionStereo — class hcProjectionStereo has no Doxygen block: say what it models, its invariants, ownership and thread-safety.
- **D01 medium** `engine/hcProjection.h:80` hcProjectionStereo — 5/10 public members undocumented: tangentPoint (L80), sphereCenter (L81), sphereRadius (L82), init (L93), project (L94).
- **D01 medium** `engine/hcProjection.h:107` hcOrthographicProjection3D — class hcOrthographicProjection3D has no Doxygen block: say what it models, its invariants, ownership and thread-safety.
- **D01 medium** `engine/hcProjection.h:110` hcOrthographicProjection3D — 9/12 public members undocumented: left (L110), right (L110), bottom (L110), top (L110), near (L110), far (L110), hcOrthographicProjection3D (L114), operator= (L120), update (L122).
- **D01 medium** `engine/hcProjection.h:136` hcPerspectiveProjection3D — class hcPerspectiveProjection3D has no Doxygen block: say what it models, its invariants, ownership and thread-safety.
- **D01 medium** `engine/hcProjection.h:139` hcPerspectiveProjection3D — 12/15 public members undocumented: near (L139), far (L139), left (L139), right (L139), top (L139), bottom (L139), fov (L139), hcPerspectiveProjection3D (L143), operator= (L149), update (L151), changeFOV (L152), dump (L154).
- **D01 medium** `engine/hcProjection.h:167` hcPerspectiveProjection4D — class hcPerspectiveProjection4D has no Doxygen block: say what it models, its invariants, ownership and thread-safety.
- **D01 medium** `engine/hcProjection.h:170` hcPerspectiveProjection4D — 14/17 public members undocumented: near (L170), far (L170), left (L170), right (L170), top (L170), bottom (L170), ana (L170), kata (L170), fov (L170), hcPerspectiveProjection4D (L174), operator= (L181), update (L183) ….
- **D01 low** `engine/hcProjection.h:23` hcProjection — 2/6 public members undocumented: planes (L23), dump (L31).

## Tests (1)
- **T01 high** `engine/hcProjection.h:1` hcProjection, hcProjectionStereo, hcOrthographicProjection3D, hcPerspectiveProjection3D, hcPerspectiveProjection4D — no test file references hcProjection, hcProjectionStereo, hcOrthographicProjection3D, hcPerspectiveProjection3D, hcPerspectiveProjection4D (project test framework: gtest; installed: gtest, gtest_main, boost).

Next: `tu.py check` (compiler warnings), `tu.py tidy` (misc-const-correctness for locals, modernize-*), `doxy_check.py` (the real Doxygen warnings), `usages.py` before any signature change.
