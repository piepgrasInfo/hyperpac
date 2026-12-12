# Audit: engine/textureContainer.h + engine/textureContainer.cpp

Score **64** (high 1 · medium 16 · low 27 · info 0) · classes: hcTextureStruct, TextureContainer · public API documented 52% (25/48) · tests: tests/support/globals.cpp:17

Project conventions: build `make` (+CUDA) · C++20 · docs `qt` · guards `ifndef` · null `mixed` · indent `mixed` · float alias `hcFloat` · errors `mixed (23 throw, 596 error returns)`

## Structure (9)
- **S01 medium** `engine/textureContainer.h:18` hcTextureStruct — rule of five incomplete: user-defined copy_assign/copy_ctor/dtor; missing move_assign/move_ctor (no move operations: every return/insert copies the owned buffers) — prefer the rule of zero (std::vector/unique_ptr members, then `= default` or nothing); otherwise declare all five.
- **S07 medium** `engine/textureContainer.h:40` hcTextureStruct — two-phase initialisation (clear(), initNULL(), init()): objects exist in a not-yet-initialised state and every path must remember to call clear(). Initialise in the constructor's initializer list / default member initializers, free in the destructor (RAII), and drop the public init/clear pair or make it private.
- **S01 medium** `engine/textureContainer.h:160` TextureContainer — rule of five incomplete: user-defined copy_assign/copy_ctor/dtor; missing move_assign/move_ctor — the class owns no resource: remove or `= default` the user-provided ones so copy and move are generated (rule of zero).
- **S02 medium** `engine/textureContainer.h:163` TextureContainer — constructor `TextureContainer(uint num=8)` is callable with one argument and not `explicit`: `TextureContainer x = num;` compiles silently.
- **S07 medium** `engine/textureContainer.h:169` TextureContainer — two-phase initialisation (clear(), initNULL(), init(), clear()): objects exist in a not-yet-initialised state and every path must remember to call clear(). Initialise in the constructor's initializer list / default member initializers, free in the destructor (RAII), and drop the public init/clear pair or make it private.
- **S08 low** `engine/textureContainer.h:21` hcTextureStruct — 9 fundamental/pointer member(s) without default member initializer (glID, dimension, width, height, depth, numTexels, mipmap, scienceData …): `T x{};` / `T* p = nullptr;` makes every constructor safe by construction.
- **S09 low** `engine/textureContainer.h:21` hcTextureStruct — 9 public data member(s) (glID, dimension, width, height, depth, numTexels …) next to 14 member functions that maintain them: invariants cannot hold. Make them private with accessors — or, if this is a plain value type, say so in the class doc and keep it a struct. *(verify)*
- **S04 low** `engine/textureContainer.h:35` hcTextureStruct — copy constructor delegates to operator=: the assignment must then cope with an unconstructed object. Initialise members in the initializer list instead.
- **S04 low** `engine/textureContainer.h:38` hcTextureStruct — copy assignment is hand-written over owning pointers: copy-and-swap (or value members) gives the strong exception guarantee for free.

## Memory (7)
- **M01 high** `engine/textureContainer.h:32` hcTextureStruct — owning raw pointer member(s): texture_data (uint *). Replace with std::vector / std::array / std::unique_ptr so copy, move and destruction are generated correctly.
- **M02 medium** `engine/textureContainer.cpp:23` textureContainer.cpp — 10 `new` and 1 `delete` expression(s) (L23, L139, L317, L545, L559, L566 … (+5)): each is an ownership decision made by hand — std::vector / std::make_unique / std::array.
- **M05 medium** `engine/textureContainer.cpp:25` textureContainer.cpp — 5 C-style cast(s) (L25, L362, L418, L423 … (+1)): static_cast / narrowing made visible; a cast in numeric code often hides a type choice. *(verify)*
- **M03 medium** `engine/textureContainer.cpp:191` textureContainer.cpp — 1 call(s) to free (L191): RAII owner instead.
- **M02 medium** `engine/textureContainer.h:104` textureContainer.h — 1 `new` and 1 `delete` expression(s) (L104, L147): each is an ownership decision made by hand — std::vector / std::make_unique / std::array.
- **M04 low** `engine/textureContainer.cpp:108` textureContainer.cpp — 3 use(s) of NULL: `nullptr` (L108, L307, L369).
- **M05 low** `engine/textureContainer.h:143` textureContainer.h — 1 C-style cast(s) (L143): static_cast / narrowing made visible; a cast in numeric code often hides a type choice. *(verify)*

## Const-correctness (3)
- **C01 medium** `engine/textureContainer.h:66` hcTextureStruct — 2 member function(s) look const-correct but are not declared const (verify each): sphericalPadding (L66, body reads only), pushToGPU (L72, body reads only).
- **C01 medium** `engine/textureContainer.h:170` TextureContainer — 1 member function(s) look const-correct but are not declared const (verify each): initNULL (L170, body reads only).
- **C05 low** `engine/textureContainer.h:42` hcTextureStruct — 7 function(s) whose result is the point of calling them lack `[[nodiscard]]` (init, transformGreyscale2color, sphericalPadding, sphericalPadding, setAlpha, pushToGPU, rmFromGPU) — e.g. a dropped `bool` from an I/O function is a silent failure.

## Cleanup (20)
- **L13 medium** `engine/textureContainer.cpp:551` textureContainer.cpp — exit() inside library code: return an error / throw so callers (and tests) can react (1, L551).
- **L03 low** `engine/textureContainer.cpp:7` textureContainer.cpp — 2 C / quoted standard header include(s) (L7, L8): `<cstdio>`, `<cmath>` … in angle brackets.
- **L04 low** `engine/textureContainer.cpp:15` textureContainer.cpp — 20 write(s) to std streams outside dump/print functions (L15, L123, L157, L187, L213, L222 … (+14)): route errors through one logging function or return/throw them; library code should not decide where messages go.
- **L10 low** `engine/textureContainer.cpp:114` hcTextureStruct::init — 6 parameters: group them in a struct (options object).
- **L11 low** `engine/textureContainer.cpp:114` hcTextureStruct::init — 2 bool parameters (mipmap, scienceData): call sites read `f(true, false)`; an enum class per flag.
- **L11 low** `engine/textureContainer.cpp:153` hcTextureStruct::load — 3 bool parameters (FITSfile, convertFITS, mipmap): call sites read `f(true, false)`; an enum class per flag.
- **L05 low** `engine/textureContainer.cpp:244` textureContainer.cpp — commented-out code L244–L245: delete it (git remembers).
- **L05 low** `engine/textureContainer.cpp:268` textureContainer.cpp — commented-out code L268–L269: delete it (git remembers).
- **L05 low** `engine/textureContainer.cpp:295` textureContainer.cpp — commented-out code L295–L297: delete it (git remembers).
- **L05 low** `engine/textureContainer.cpp:325` textureContainer.cpp — commented-out code L325–L327: delete it (git remembers).
- **L05 low** `engine/textureContainer.cpp:341` textureContainer.cpp — commented-out code L341–L342: delete it (git remembers).
- **L06 low** `engine/textureContainer.cpp:387` textureContainer.cpp — marker: TODO everything above 2 makes this texture opaque
- **L06 low** `engine/textureContainer.cpp:391` textureContainer.cpp — marker: TODO: make textureStruct inherit from hcImageRGBA
- **L06 low** `engine/textureContainer.cpp:430` textureContainer.cpp — marker: TODO: this is trilinear - implement other options
- **L05 low** `engine/textureContainer.cpp:600` textureContainer.cpp — commented-out code L600–L602: delete it (git remembers).
- **L10 low** `engine/textureContainer.h:42` hcTextureStruct::init — 6 parameters: group them in a struct (options object).
- **L11 low** `engine/textureContainer.h:42` hcTextureStruct::init — 2 bool parameters (mipmap, scienceData).
- **L11 low** `engine/textureContainer.h:44` hcTextureStruct::load — 3 bool parameters (FITSfile, convertFITS, mipmap).
- **L04 low** `engine/textureContainer.h:88` textureContainer.h — 2 write(s) to std streams outside dump/print functions (L88, L152): route errors through one logging function or return/throw them; library code should not decide where messages go.
- **L05 low** `engine/textureContainer.h:95` textureContainer.h — commented-out code L95–L96: delete it (git remembers).

## Documentation (5)
- **D04 medium** `engine/textureContainer.h:1` textureContainer.h — no `\file` block although the header declares 1 free function(s) (getTextureFromGPU): without it Doxygen documents none of the file's free functions.
- **D01 medium** `engine/textureContainer.h:36` hcTextureStruct — 6/27 public members undocumented: ~hcTextureStruct (L36), operator= (L38), clear (L40), initNULL (L41), init (L42), initTexture2D (L50).
- **D01 medium** `engine/textureContainer.h:160` TextureContainer — class TextureContainer has no Doxygen block: say what it models, its invariants, ownership and thread-safety.
- **D01 medium** `engine/textureContainer.h:163` TextureContainer — 17/21 public members undocumented: TextureContainer (L163), TextureContainer (L164), ~TextureContainer (L165), operator= (L167), clear (L169), initNULL (L170), init (L171), clear (L172), initArrays (L173), freeArrays (L174), addMonoTexture (L179), rmTexture (L191) ….
- **D05 low** `engine/textureContainer.h:63` hcTextureStruct — 2 doc comment(s) without \brief while AUTOBRIEF is off in the Doxyfile: they render with an empty summary line (sphericalPadding, sphericalPadding).

Next: `tu.py check` (compiler warnings), `tu.py tidy` (misc-const-correctness for locals, modernize-*), `doxy_check.py` (the real Doxygen warnings), `usages.py` before any signature change.
