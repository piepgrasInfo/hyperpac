# Audit: engine/hcDFragment2D.h + engine/hcDFragment2D.cpp

Score **95** (high 1 · medium 32 · low 26 · info 0) · classes: hcDFragment2D, hcDPoint2D, hcDLineSeg2D, hcDCircle2D, hcDRectangle2D, hcDFrame2D, hcDHypLineSeg2D · public API documented 27% (14/51) · tests: none

Project conventions: build `make` (+CUDA) · C++20 · docs `qt` · guards `ifndef` · null `mixed` · indent `mixed` · float alias `hcFloat` · errors `mixed (25 throw, 607 error returns)`

## Structure (40)
- **S01 medium** `engine/hcDFragment2D.h:12` hcDFragment2D — rule of five incomplete: user-defined copy_assign/copy_ctor/dtor; missing move_assign/move_ctor — the class owns no resource: remove or `= default` the user-provided ones so copy and move are generated (rule of zero).
- **S02 medium** `engine/hcDFragment2D.h:16` hcDFragment2D — constructor `hcDFragment2D(uint numVertices = 1, uint numIndices = 1)` is callable with one argument and not `explicit`: `hcDFragment2D x = numVertices;` compiles silently.
- **S01 medium** `engine/hcDFragment2D.h:29` hcDPoint2D — rule of five incomplete: user-defined copy_assign/copy_ctor/dtor; missing move_assign/move_ctor — the class owns no resource: remove or `= default` the user-provided ones so copy and move are generated (rule of zero).
- **S02 medium** `engine/hcDFragment2D.h:34` hcDPoint2D — constructor `hcDPoint2D(const Vec2D& vec)` is callable with one argument and not `explicit`: `hcDPoint2D x = vec;` compiles silently.
- **S07 medium** `engine/hcDFragment2D.h:40` hcDPoint2D — two-phase initialisation (init()): objects exist in a not-yet-initialised state and every path must remember to call clear(). Initialise in the constructor's initializer list / default member initializers, free in the destructor (RAII), and drop the public init/clear pair or make it private.
- **S01 medium** `engine/hcDFragment2D.h:49` hcDLineSeg2D — rule of five incomplete: user-defined copy_assign/copy_ctor/dtor; missing move_assign/move_ctor — the class owns no resource: remove or `= default` the user-provided ones so copy and move are generated (rule of zero).
- **S02 medium** `engine/hcDFragment2D.h:55` hcDLineSeg2D — constructor `hcDLineSeg2D(const hcLine<2>& line = hcLine(), float lambda_i = 0.0, float lambda_f = 1.0)` is callable with one argument and not `explicit`: `hcDLineSeg2D x = line;` compiles silently.
- **S07 medium** `engine/hcDFragment2D.h:64` hcDLineSeg2D — two-phase initialisation (init()): objects exist in a not-yet-initialised state and every path must remember to call clear(). Initialise in the constructor's initializer list / default member initializers, free in the destructor (RAII), and drop the public init/clear pair or make it private.
- **S01 medium** `engine/hcDFragment2D.h:71` hcDCircle2D — rule of five incomplete: user-defined copy_assign/copy_ctor/dtor; missing move_assign/move_ctor — the class owns no resource: remove or `= default` the user-provided ones so copy and move are generated (rule of zero).
- **S02 medium** `engine/hcDFragment2D.h:74` hcDCircle2D — constructor `hcDCircle2D(const Vec2D& pos = Vec2D(0.0, 0.0), float radius = 1.0)` is callable with one argument and not `explicit`: `hcDCircle2D x = pos;` compiles silently.
- **S07 medium** `engine/hcDFragment2D.h:82` hcDCircle2D — two-phase initialisation (init()): objects exist in a not-yet-initialised state and every path must remember to call clear(). Initialise in the constructor's initializer list / default member initializers, free in the destructor (RAII), and drop the public init/clear pair or make it private.
- **S01 medium** `engine/hcDFragment2D.h:89` hcDRectangle2D — rule of five incomplete: user-defined copy_assign/copy_ctor/dtor; missing move_assign/move_ctor — the class owns no resource: remove or `= default` the user-provided ones so copy and move are generated (rule of zero).
- **S02 medium** `engine/hcDFragment2D.h:92` hcDRectangle2D — constructor `hcDRectangle2D(float width = 1.0, float height = 1.0)` is callable with one argument and not `explicit`: `hcDRectangle2D x = width;` compiles silently.
- **S07 medium** `engine/hcDFragment2D.h:100` hcDRectangle2D — two-phase initialisation (init()): objects exist in a not-yet-initialised state and every path must remember to call clear(). Initialise in the constructor's initializer list / default member initializers, free in the destructor (RAII), and drop the public init/clear pair or make it private.
- **S01 medium** `engine/hcDFragment2D.h:107` hcDFrame2D — rule of five incomplete: user-defined copy_assign/copy_ctor/dtor; missing move_assign/move_ctor — the class owns no resource: remove or `= default` the user-provided ones so copy and move are generated (rule of zero).
- **S02 medium** `engine/hcDFragment2D.h:112` hcDFrame2D — constructor `hcDFrame2D(float width = 1.0, float height = 1.0, float borderWidth = 0.01)` is callable with one argument and not `explicit`: `hcDFrame2D x = width;` compiles silently.
- **S07 medium** `engine/hcDFragment2D.h:121` hcDFrame2D — two-phase initialisation (init()): objects exist in a not-yet-initialised state and every path must remember to call clear(). Initialise in the constructor's initializer list / default member initializers, free in the destructor (RAII), and drop the public init/clear pair or make it private.
- **S01 medium** `engine/hcDFragment2D.h:134` hcDHypLineSeg2D — rule of five incomplete: user-defined copy_assign/copy_ctor/dtor; missing move_assign/move_ctor — the class owns no resource: remove or `= default` the user-provided ones so copy and move are generated (rule of zero).
- **S02 medium** `engine/hcDFragment2D.h:140` hcDHypLineSeg2D — constructor `hcDHypLineSeg2D(const Vec2D &a = Vec2D(0.5, 0.0), const Vec2D &b = Vec2D(0.0, 0.5))` is callable with one argument and not `explicit`: `hcDHypLineSeg2D x = a;` compiles silently.
- **S07 medium** `engine/hcDFragment2D.h:149` hcDHypLineSeg2D — two-phase initialisation (init()): objects exist in a not-yet-initialised state and every path must remember to call clear(). Initialise in the constructor's initializer list / default member initializers, free in the destructor (RAII), and drop the public init/clear pair or make it private.
- **S01 low** `engine/hcDFragment2D.h:19` hcDFragment2D — empty user-provided destructor: it suppresses implicit move operations — `= default` or remove it.
- **S06 low** `engine/hcDFragment2D.h:25` hcDFragment2D — 1 virtual function(s) in a derived class without `override` (dump): verify which ones override a base member and mark them.
- **S01 low** `engine/hcDFragment2D.h:36` hcDPoint2D — empty user-provided destructor: it suppresses implicit move operations — `= default` or remove it.
- **S06 low** `engine/hcDFragment2D.h:42` hcDPoint2D — 1 virtual function(s) in a derived class without `override` (dump): verify which ones override a base member and mark them.
- **S08 low** `engine/hcDFragment2D.h:52` hcDLineSeg2D — 2 fundamental/pointer member(s) without default member initializer (lambda_i, lambda_f): `T x{};` / `T* p = nullptr;` makes every constructor safe by construction.
- **S09 low** `engine/hcDFragment2D.h:52` hcDLineSeg2D — 2 public data member(s) (lambda_i, lambda_f) next to 2 member functions that maintain them: invariants cannot hold. Make them private with accessors — or, if this is a plain value type, say so in the class doc and keep it a struct. *(verify)*
- **S01 low** `engine/hcDFragment2D.h:60` hcDLineSeg2D — empty user-provided destructor: it suppresses implicit move operations — `= default` or remove it.
- **S06 low** `engine/hcDFragment2D.h:66` hcDLineSeg2D — 1 virtual function(s) in a derived class without `override` (dump): verify which ones override a base member and mark them.
- **S01 low** `engine/hcDFragment2D.h:78` hcDCircle2D — empty user-provided destructor: it suppresses implicit move operations — `= default` or remove it.
- **S06 low** `engine/hcDFragment2D.h:84` hcDCircle2D — 1 virtual function(s) in a derived class without `override` (dump): verify which ones override a base member and mark them.
- **S01 low** `engine/hcDFragment2D.h:96` hcDRectangle2D — empty user-provided destructor: it suppresses implicit move operations — `= default` or remove it.
- **S06 low** `engine/hcDFragment2D.h:102` hcDRectangle2D — 1 virtual function(s) in a derived class without `override` (dump): verify which ones override a base member and mark them.
- **S08 low** `engine/hcDFragment2D.h:110` hcDFrame2D — 1 fundamental/pointer member(s) without default member initializer (borderWidth): `T x{};` / `T* p = nullptr;` makes every constructor safe by construction.
- **S09 low** `engine/hcDFragment2D.h:110` hcDFrame2D — 1 public data member(s) (borderWidth) next to 2 member functions that maintain them: invariants cannot hold. Make them private with accessors — or, if this is a plain value type, say so in the class doc and keep it a struct. *(verify)*
- **S01 low** `engine/hcDFragment2D.h:117` hcDFrame2D — empty user-provided destructor: it suppresses implicit move operations — `= default` or remove it.
- **S06 low** `engine/hcDFragment2D.h:123` hcDFrame2D — 1 virtual function(s) in a derived class without `override` (dump): verify which ones override a base member and mark them.
- **S08 low** `engine/hcDFragment2D.h:137` hcDHypLineSeg2D — 2 fundamental/pointer member(s) without default member initializer (lambda_i, lambda_f): `T x{};` / `T* p = nullptr;` makes every constructor safe by construction.
- **S09 low** `engine/hcDFragment2D.h:137` hcDHypLineSeg2D — 2 public data member(s) (lambda_i, lambda_f) next to 5 member functions that maintain them: invariants cannot hold. Make them private with accessors — or, if this is a plain value type, say so in the class doc and keep it a struct. *(verify)*
- **S01 low** `engine/hcDFragment2D.h:144` hcDHypLineSeg2D — empty user-provided destructor: it suppresses implicit move operations — `= default` or remove it.
- **S06 low** `engine/hcDFragment2D.h:157` hcDHypLineSeg2D — 1 virtual function(s) in a derived class without `override` (dump): verify which ones override a base member and mark them.

## Memory (3)
- **M02 medium** `engine/hcDFragment2D.cpp:82` hcDFragment2D.cpp — 14 `new` and 0 `delete` expression(s) (L82, L83, L188, L189, L268, L269 … (+8)): each is an ownership decision made by hand — std::vector / std::make_unique / std::array.
- **M05 low** `engine/hcDFragment2D.cpp:89` hcDFragment2D.cpp — 2 C-style cast(s) (L89, L280): static_cast / narrowing made visible; a cast in numeric code often hides a type choice. *(verify)*
- **M08 low** `engine/hcDFragment2D.h:151` hcDHypLineSeg2D — 2 raw pointer parameter(s) in the public API (getHypLine2DArrays(VecVertexData2D **vboArrayIn), getHypLine2DArrays(uint **iboArrayIn)): document ownership and nullability, or use references / std::span / std::vector&.

## Const-correctness (1)
- **C01 medium** `engine/hcDFragment2D.h:155` hcDHypLineSeg2D — 1 member function(s) look const-correct but are not declared const (verify each): detNumberOfSegments (L155, body reads only).

## Cleanup (4)
- **L13 medium** `engine/hcDFragment2D.cpp:131` hcDFragment2D.cpp — exit() inside library code: return an error / throw so callers (and tests) can react (6, L131, L217, L308, L394 … (+2)).
- **L04 low** `engine/hcDFragment2D.cpp:130` hcDFragment2D.cpp — 6 write(s) to std streams outside dump/print functions (L130, L216, L307, L393, L559, L660): route errors through one logging function or return/throw them; library code should not decide where messages go.
- **L09 low** `engine/hcDFragment2D.cpp:440` hcDFrame2D::init — 126-line function.
- **L06 low** `engine/hcDFragment2D.h:47` hcDFragment2D.h — marker: TODO: create LineSeg2D in order to stay consistent with other MyObject2D

## Documentation (10)
- **D01 medium** `engine/hcDFragment2D.h:12` hcDFragment2D — class hcDFragment2D has no Doxygen block: say what it models, its invariants, ownership and thread-safety.
- **D01 medium** `engine/hcDFragment2D.h:19` hcDFragment2D — 4/6 public members undocumented: ~hcDFragment2D (L19), operator= (L21), init (L23), dump (L25).
- **D01 medium** `engine/hcDFragment2D.h:29` hcDPoint2D — class hcDPoint2D has no Doxygen block: say what it models, its invariants, ownership and thread-safety.
- **D01 medium** `engine/hcDFragment2D.h:34` hcDPoint2D — 5/7 public members undocumented: hcDPoint2D (L34), ~hcDPoint2D (L36), operator= (L38), init (L40), dump (L42).
- **D01 medium** `engine/hcDFragment2D.h:52` hcDLineSeg2D — 6/8 public members undocumented: lambda_i (L52), lambda_f (L53), ~hcDLineSeg2D (L60), operator= (L62), init (L64), dump (L66).
- **D01 medium** `engine/hcDFragment2D.h:78` hcDCircle2D — 4/6 public members undocumented: ~hcDCircle2D (L78), operator= (L80), init (L82), dump (L84).
- **D01 medium** `engine/hcDFragment2D.h:96` hcDRectangle2D — 4/6 public members undocumented: ~hcDRectangle2D (L96), operator= (L98), init (L100), dump (L102).
- **D01 medium** `engine/hcDFragment2D.h:110` hcDFrame2D — 5/7 public members undocumented: borderWidth (L110), ~hcDFrame2D (L117), operator= (L119), init (L121), dump (L123).
- **D01 medium** `engine/hcDFragment2D.h:137` hcDHypLineSeg2D — 9/11 public members undocumented: lambda_i (L137), lambda_f (L138), ~hcDHypLineSeg2D (L144), operator= (L146), init (L149), getHypLine2DArrays (L151), orderLambda (L154), detNumberOfSegments (L155), dump (L157).
- **D04 low** `engine/hcDFragment2D.h:1` hcDFragment2D.h — no `\file` block: without it Doxygen documents none of the file's free functions.

## Tests (1)
- **T01 high** `engine/hcDFragment2D.h:1` hcDFragment2D, hcDPoint2D, hcDLineSeg2D, hcDCircle2D, hcDRectangle2D, hcDFrame2D, hcDHypLineSeg2D — no test file references hcDFragment2D, hcDPoint2D, hcDLineSeg2D, hcDCircle2D, hcDRectangle2D, hcDFrame2D, hcDHypLineSeg2D (project test framework: gtest; installed: gtest, gtest_main, boost).

Next: `tu.py check` (compiler warnings), `tu.py tidy` (misc-const-correctness for locals, modernize-*), `doxy_check.py` (the real Doxygen warnings), `usages.py` before any signature change.
