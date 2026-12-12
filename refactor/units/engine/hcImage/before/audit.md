# Audit: engine/hcImage.h + engine/hcImage.cpp

Score **138** (high 1 · medium 43 · low 47 · info 1) · classes: hcImage, hcImageRGBA, hcImageFloat, hcImageVec3D, hcImageInt, hcImageBool, hcScribble, hcScribbleVertLine, hcScribbleDot · public API documented 51% (63/123) · tests: tests/support/globals.cpp:18

Project conventions: build `make` (+CUDA) · C++20 · docs `qt` · guards `ifndef` · null `NULL` · indent `mixed` · float alias `hcFloat` · errors `mixed (18 throw, 564 error returns)`

## Structure (37)
- **S01 medium** `engine/hcImage.h:30` hcImage — rule of five incomplete: user-defined copy_assign/copy_ctor/dtor; missing move_assign/move_ctor (no move operations: every return/insert copies the owned buffers) — prefer the rule of zero (std::vector/unique_ptr members, then `= default` or nothing); otherwise declare all five.
- **S07 medium** `engine/hcImage.h:51` hcImage — two-phase initialisation (initNULL(), clear(), init()): objects exist in a not-yet-initialised state and every path must remember to call clear(). Initialise in the constructor's initializer list / default member initializers, free in the destructor (RAII), and drop the public init/clear pair or make it private.
- **S01 medium** `engine/hcImage.h:90` hcImageRGBA — rule of five incomplete: user-defined copy_assign/copy_ctor/dtor; missing move_assign/move_ctor — the class owns no resource: remove or `= default` the user-provided ones so copy and move are generated (rule of zero).
- **S07 medium** `engine/hcImage.h:101` hcImageRGBA — two-phase initialisation (init(), init()): objects exist in a not-yet-initialised state and every path must remember to call clear(). Initialise in the constructor's initializer list / default member initializers, free in the destructor (RAII), and drop the public init/clear pair or make it private.
- **S01 medium** `engine/hcImage.h:143` hcImageFloat — rule of five incomplete: user-defined copy_assign/copy_ctor/dtor; missing move_assign/move_ctor — the class owns no resource: remove or `= default` the user-provided ones so copy and move are generated (rule of zero).
- **S07 medium** `engine/hcImage.h:154` hcImageFloat — two-phase initialisation (init(), init()): objects exist in a not-yet-initialised state and every path must remember to call clear(). Initialise in the constructor's initializer list / default member initializers, free in the destructor (RAII), and drop the public init/clear pair or make it private.
- **S01 medium** `engine/hcImage.h:217` hcImageVec3D — rule of five incomplete: user-defined copy_assign/copy_ctor/dtor; missing move_assign/move_ctor — the class owns no resource: remove or `= default` the user-provided ones so copy and move are generated (rule of zero).
- **S07 medium** `engine/hcImage.h:227` hcImageVec3D — two-phase initialisation (init()): objects exist in a not-yet-initialised state and every path must remember to call clear(). Initialise in the constructor's initializer list / default member initializers, free in the destructor (RAII), and drop the public init/clear pair or make it private.
- **S01 medium** `engine/hcImage.h:242` hcImageInt — rule of five incomplete: user-defined copy_assign/copy_ctor/dtor; missing move_assign/move_ctor — the class owns no resource: remove or `= default` the user-provided ones so copy and move are generated (rule of zero).
- **S07 medium** `engine/hcImage.h:252` hcImageInt — two-phase initialisation (init()): objects exist in a not-yet-initialised state and every path must remember to call clear(). Initialise in the constructor's initializer list / default member initializers, free in the destructor (RAII), and drop the public init/clear pair or make it private.
- **S01 medium** `engine/hcImage.h:267` hcImageBool — rule of five incomplete: user-defined copy_assign/copy_ctor/dtor; missing move_assign/move_ctor — the class owns no resource: remove or `= default` the user-provided ones so copy and move are generated (rule of zero).
- **S07 medium** `engine/hcImage.h:277` hcImageBool — two-phase initialisation (init()): objects exist in a not-yet-initialised state and every path must remember to call clear(). Initialise in the constructor's initializer list / default member initializers, free in the destructor (RAII), and drop the public init/clear pair or make it private.
- **S01 medium** `engine/hcImage.h:466` hcScribble — rule of five incomplete: user-defined copy_assign/copy_ctor/dtor; missing move_assign/move_ctor — the class owns no resource: remove or `= default` the user-provided ones so copy and move are generated (rule of zero).
- **S07 medium** `engine/hcImage.h:490` hcScribble — two-phase initialisation (initNULL(), clear(), init()): objects exist in a not-yet-initialised state and every path must remember to call clear(). Initialise in the constructor's initializer list / default member initializers, free in the destructor (RAII), and drop the public init/clear pair or make it private.
- **S01 medium** `engine/hcImage.h:526` hcScribbleVertLine — rule of five incomplete: user-defined copy_assign/copy_ctor/dtor; missing move_assign/move_ctor — the class owns no resource: remove or `= default` the user-provided ones so copy and move are generated (rule of zero).
- **S07 medium** `engine/hcImage.h:536` hcScribbleVertLine — two-phase initialisation (initNULL(), clear(), init()): objects exist in a not-yet-initialised state and every path must remember to call clear(). Initialise in the constructor's initializer list / default member initializers, free in the destructor (RAII), and drop the public init/clear pair or make it private.
- **S01 medium** `engine/hcImage.h:554` hcScribbleDot — rule of five incomplete: user-defined copy_assign/copy_ctor/dtor; missing move_assign/move_ctor — the class owns no resource: remove or `= default` the user-provided ones so copy and move are generated (rule of zero).
- **S07 medium** `engine/hcImage.h:564` hcScribbleDot — two-phase initialisation (initNULL(), clear(), init()): objects exist in a not-yet-initialised state and every path must remember to call clear(). Initialise in the constructor's initializer list / default member initializers, free in the destructor (RAII), and drop the public init/clear pair or make it private.
- **S08 low** `engine/hcImage.h:33` hcImage — 3 fundamental/pointer member(s) without default member initializer (data, width, height): `T x{};` / `T* p = nullptr;` makes every constructor safe by construction.
- **S09 low** `engine/hcImage.h:37` hcImage — 2 public data member(s) (width, height) next to 12 member functions that maintain them: invariants cannot hold. Make them private with accessors — or, if this is a plain value type, say so in the class doc and keep it a struct. *(verify)*
- **S04 low** `engine/hcImage.h:41` hcImage — copy constructor delegates to operator=: the assignment must then cope with an unconstructed object. Initialise members in the initializer list instead.
- **S04 low** `engine/hcImage.h:45` hcImage — copy assignment is hand-written over owning pointers: copy-and-swap (or value members) gives the strong exception guarantee for free.
- **S04 low** `engine/hcImage.h:94` hcImageRGBA — copy constructor delegates to operator=: the assignment must then cope with an unconstructed object. Initialise members in the initializer list instead.
- **S06 low** `engine/hcImage.h:106` hcImageRGBA — 2 virtual function(s) in a derived class without `override` (save, load): verify which ones override a base member and mark them.
- **S04 low** `engine/hcImage.h:147` hcImageFloat — copy constructor delegates to operator=: the assignment must then cope with an unconstructed object. Initialise members in the initializer list instead.
- **S06 low** `engine/hcImage.h:159` hcImageFloat — 5 virtual function(s) in a derived class without `override` (load, save, addHomWhiteNoise, addPixelNoise, addSignedFractionNoise): verify which ones override a base member and mark them.
- **S04 low** `engine/hcImage.h:221` hcImageVec3D — copy constructor delegates to operator=: the assignment must then cope with an unconstructed object. Initialise members in the initializer list instead.
- **S04 low** `engine/hcImage.h:246` hcImageInt — copy constructor delegates to operator=: the assignment must then cope with an unconstructed object. Initialise members in the initializer list instead.
- **S04 low** `engine/hcImage.h:271` hcImageBool — copy constructor delegates to operator=: the assignment must then cope with an unconstructed object. Initialise members in the initializer list instead.
- **S08 low** `engine/hcImage.h:469` hcScribble — 8 fundamental/pointer member(s) without default member initializer (canvas, insertPosX, insertPosY, relPosX, relPosY, newRelPosX, newRelPosY, relWidth): `T x{};` / `T* p = nullptr;` makes every constructor safe by construction.
- **S09 low** `engine/hcImage.h:469` hcScribble — 10 public data member(s) (canvas, canvasOrig, original, insertPosX, insertPosY, relPosX …) next to 10 member functions that maintain them: invariants cannot hold. Make them private with accessors — or, if this is a plain value type, say so in the class doc and keep it a struct. *(verify)*
- **S04 low** `engine/hcImage.h:485` hcScribble — copy constructor delegates to operator=: the assignment must then cope with an unconstructed object. Initialise members in the initializer list instead.
- **S06 low** `engine/hcImage.h:491` hcScribble — 1 virtual function(s) in a derived class without `override` (clear): verify which ones override a base member and mark them.
- **S04 low** `engine/hcImage.h:530` hcScribbleVertLine — copy constructor delegates to operator=: the assignment must then cope with an unconstructed object. Initialise members in the initializer list instead.
- **S06 low** `engine/hcImage.h:537` hcScribbleVertLine — 1 virtual function(s) in a derived class without `override` (clear): verify which ones override a base member and mark them.
- **S04 low** `engine/hcImage.h:558` hcScribbleDot — copy constructor delegates to operator=: the assignment must then cope with an unconstructed object. Initialise members in the initializer list instead.
- **S06 low** `engine/hcImage.h:565` hcScribbleDot — 1 virtual function(s) in a derived class without `override` (clear): verify which ones override a base member and mark them.

## Memory (15)
- **M01 high** `engine/hcImage.h:33` hcImage — owning raw pointer member(s): data (T *). Replace with std::vector / std::array / std::unique_ptr so copy, move and destruction are generated correctly.
- **M05 medium** `engine/hcImage.cpp:188` hcImage.cpp — 14 C-style cast(s) (L188, L189, L203, L204 … (+10)): static_cast / narrowing made visible; a cast in numeric code often hides a type choice. *(verify)*
- **M02 medium** `engine/hcImage.cpp:199` hcImage.cpp — 5 `new` and 5 `delete` expression(s) (L199, L206, L615, L622, L623, L351 … (+4)): each is an ownership decision made by hand — std::vector / std::make_unique / std::array.
- **M03 medium** `engine/hcImage.cpp:840` hcImage.cpp — 2 call(s) to free (L840, L862): RAII owner instead.
- **M02 medium** `engine/hcImage.h:380` hcImage.h — 3 `new` and 2 `delete` expression(s) (L380, L418, L439, L368, L430): each is an ownership decision made by hand — std::vector / std::make_unique / std::array.
- **M04 low** `engine/hcImage.cpp:185` hcImage.cpp — 10 use(s) of NULL: `nullptr` (L185, L186, L349, L608 … (+6)).
- **M08 low** `engine/hcImage.h:72` hcImage — 1 raw pointer parameter(s) in the public API (pushToArray(T **array)): document ownership and nullability, or use references / std::span / std::vector&.
- **M08 low** `engine/hcImage.h:124` hcImageRGBA — 1 raw pointer parameter(s) in the public API (loadFromArray(uint *array)): document ownership and nullability, or use references / std::span / std::vector&.
- **M08 low** `engine/hcImage.h:180` hcImageFloat — 1 raw pointer parameter(s) in the public API (loadFromArray(float *array)): document ownership and nullability, or use references / std::span / std::vector&.
- **M03 low** `engine/hcImage.h:326` hcImage.h — 1 call(s) to memcpy (L326): std::copy / assignment (memcpy on non-trivial types is UB).
- **M04 low** `engine/hcImage.h:360` hcImage.h — 1 use(s) of NULL: `nullptr` (L360).
- **M05 low** `engine/hcImage.h:423` hcImage.h — 2 C-style cast(s) (L423, L425): static_cast / narrowing made visible; a cast in numeric code often hides a type choice. *(verify)*
- **M08 low** `engine/hcImage.h:492` hcScribble — 2 raw pointer parameter(s) in the public API (init(hcImageRGBA *canvas), setCanvas(hcImageRGBA *canvas)): document ownership and nullability, or use references / std::span / std::vector&.
- **M08 low** `engine/hcImage.h:538` hcScribbleVertLine — 1 raw pointer parameter(s) in the public API (init(hcImageRGBA *canvas)): document ownership and nullability, or use references / std::span / std::vector&.
- **M08 low** `engine/hcImage.h:566` hcScribbleDot — 1 raw pointer parameter(s) in the public API (init(hcImageRGBA *canvas)): document ownership and nullability, or use references / std::span / std::vector&.

## Const-correctness (8)
- **C01 medium** `engine/hcImage.h:75` hcImage — 1 member function(s) look const-correct but are not declared const (verify each): getData (L75, body reads only).
- **C01 medium** `engine/hcImage.h:171` hcImageFloat — 3 member function(s) look const-correct but are not declared const (verify each): absMean (L171, body reads only), meanFilter (L194, body reads only), medianFilter (L197, body reads only).
- **C05 low** `engine/hcImage.h:49` hcImage — 4 function(s) whose result is the point of calling them lack `[[nodiscard]]` (content, extractSubimage, load, save) — e.g. a dropped `bool` from an I/O function is a silent failure.
- **C05 low** `engine/hcImage.h:106` hcImageRGBA — 6 function(s) whose result is the point of calling them lack `[[nodiscard]]` (save, load, numNotBlackPixels, insertSubimage, loadFromArray, interpolateRectangularImage) — e.g. a dropped `bool` from an I/O function is a silent failure.
- **C05 low** `engine/hcImage.h:159` hcImageFloat — 4 function(s) whose result is the point of calling them lack `[[nodiscard]]` (load, save, insertSubimage, loadFromArray) — e.g. a dropped `bool` from an I/O function is a silent failure.
- **C05 low** `engine/hcImage.h:500` hcScribble — 4 function(s) whose result is the point of calling them lack `[[nodiscard]]` (updateScaledScribble, updatePosition, draw, redrawOrig) — e.g. a dropped `bool` from an I/O function is a silent failure.
- **C03 low** `engine/hcImage.h:536` hcScribbleVertLine — 1 member function(s) use no instance state (initNULL (L536)): make them static or free functions (verify).
- **C03 low** `engine/hcImage.h:564` hcScribbleDot — 1 member function(s) use no instance state (initNULL (L564)): make them static or free functions (verify).

## Cleanup (12)
- **L04 low** `engine/hcImage.cpp:55` hcImage.cpp — 29 write(s) to std streams outside dump/print functions (L55, L56, L57, L59, L60, L68 … (+23)): route errors through one logging function or return/throw them; library code should not decide where messages go.
- **L06 low** `engine/hcImage.cpp:603` hcImage.cpp — marker: TODO: redo this function!
- **L09 low** `engine/hcImage.cpp:606` hcImageRGBA::interpolateRectangularImage — 191-line function.
- **L06 low** `engine/hcImage.cpp:824` hcImage.cpp — marker: TODO get rid of SOIL and use FreeImage
- **L05 low** `engine/hcImage.cpp:1530` hcImage.cpp — commented-out code L1530–L1533: delete it (git remembers).
- **L03 low** `engine/hcImage.h:12` hcImage.h — 1 C / quoted standard header include(s) (L12): `<cstdio>`, `<cmath>` … in angle brackets.
- **L08 low** `engine/hcImage.h:16` hcImage.h — 1 typedef(s): `using X = ...;` (L16).
- **L06 low** `engine/hcImage.h:56` hcImage.h — marker: TODO: following not working? return value that will be destroyed at end of function?
- **L06 low** `engine/hcImage.h:75` hcImage.h — marker: TODO get rid of this
- **L04 low** `engine/hcImage.h:336` hcImage.h — 4 write(s) to std streams outside dump/print functions (L336, L337, L349, L350): route errors through one logging function or return/throw them; library code should not decide where messages go.
- **L06 low** `engine/hcImage.h:470` hcImage.h — marker: TODO: this allows scribbles to think other scribbles are the original image) */
- **L01 info** `engine/hcImage.cpp:9` hcImage.cpp — `using namespace std` at file scope in a source file (acceptable; keep it out of headers).

## Documentation (20)
- **D04 medium** `engine/hcImage.h:1` hcImage.h — no `\file` block although the header declares 7 free function(s) (getMaxSinLat, bordertest, setBackgroundColor, insertSubimage, interpolateRectangularImage_orig): without it Doxygen documents none of the file's free functions.
- **D01 medium** `engine/hcImage.h:30` hcImage — class hcImage has no Doxygen block: say what it models, its invariants, ownership and thread-safety.
- **D01 medium** `engine/hcImage.h:37` hcImage — 8/20 public members undocumented: width (L37), height (L38), hcImage (L42), ~hcImage (L43), initNULL (L51), clear (L52), getData (L75), dump (L77).
- **D01 medium** `engine/hcImage.h:90` hcImageRGBA — class hcImageRGBA has no Doxygen block: say what it models, its invariants, ownership and thread-safety.
- **D01 medium** `engine/hcImage.h:95` hcImageRGBA — 8/17 public members undocumented: hcImageRGBA (L95), hcImageRGBA (L96), ~hcImageRGBA (L97), operator= (L99), init (L101), numNotBlackPixels (L114), magDiff (L116), dump (L130).
- **D01 medium** `engine/hcImage.h:143` hcImageFloat — class hcImageFloat has no Doxygen block: say what it models, its invariants, ownership and thread-safety.
- **D01 medium** `engine/hcImage.h:148` hcImageFloat — 7/23 public members undocumented: hcImageFloat (L148), hcImageFloat (L149), ~hcImageFloat (L150), operator= (L152), init (L154), meanSquaredDiff (L192), dump (L203).
- **D01 medium** `engine/hcImage.h:217` hcImageVec3D — class hcImageVec3D has no Doxygen block: say what it models, its invariants, ownership and thread-safety.
- **D01 medium** `engine/hcImage.h:222` hcImageVec3D — 5/7 public members undocumented: hcImageVec3D (L222), ~hcImageVec3D (L223), operator= (L225), init (L227), dump (L229).
- **D01 medium** `engine/hcImage.h:242` hcImageInt — class hcImageInt has no Doxygen block: say what it models, its invariants, ownership and thread-safety.
- **D01 medium** `engine/hcImage.h:247` hcImageInt — 5/7 public members undocumented: hcImageInt (L247), ~hcImageInt (L248), operator= (L250), init (L252), dump (L254).
- **D01 medium** `engine/hcImage.h:267` hcImageBool — class hcImageBool has no Doxygen block: say what it models, its invariants, ownership and thread-safety.
- **D01 medium** `engine/hcImage.h:272` hcImageBool — 5/7 public members undocumented: hcImageBool (L272), ~hcImageBool (L273), operator= (L275), init (L277), dump (L279).
- **D01 medium** `engine/hcImage.h:466` hcScribble — class hcScribble has no Doxygen block: say what it models, its invariants, ownership and thread-safety.
- **D01 medium** `engine/hcImage.h:484` hcScribble — 8/24 public members undocumented: hcScribble (L484), hcScribble (L485), ~hcScribble (L486), operator= (L488), initNULL (L490), clear (L491), init (L492), dump (L512).
- **D01 medium** `engine/hcImage.h:526` hcScribbleVertLine — class hcScribbleVertLine has no Doxygen block: say what it models, its invariants, ownership and thread-safety.
- **D01 medium** `engine/hcImage.h:531` hcScribbleVertLine — 7/9 public members undocumented: hcScribbleVertLine (L531), ~hcScribbleVertLine (L532), operator= (L534), initNULL (L536), clear (L537), init (L538), dump (L540).
- **D01 medium** `engine/hcImage.h:554` hcScribbleDot — class hcScribbleDot has no Doxygen block: say what it models, its invariants, ownership and thread-safety.
- **D01 medium** `engine/hcImage.h:559` hcScribbleDot — 7/9 public members undocumented: hcScribbleDot (L559), ~hcScribbleDot (L560), operator= (L562), initNULL (L564), clear (L565), init (L566), dump (L568).
- **D02 low** `engine/hcImage.h:33` hcImage — 1 non-public member(s) undocumented.

Next: `tu.py check` (compiler warnings), `tu.py tidy` (misc-const-correctness for locals, modernize-*), `doxy_check.py` (the real Doxygen warnings), `usages.py` before any signature change.
