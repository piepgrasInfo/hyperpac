# Audit: engine/textureContainer.h + engine/textureContainer.cpp

Score **19** (high 0 · medium 4 · low 11 · info 0) · classes: hcTextureStruct, TextureContainer, SoilImageDeleter · public API documented 97% (38/39) · tests: tests/test_textureContainer.cpp:15, tests/support/globals.cpp:17

Project conventions: build `make` (+CUDA) · C++20 · docs `qt` · guards `ifndef` · null `mixed` · indent `mixed` · float alias `hcFloat` · errors `mixed (24 throw, 602 error returns)`

## Structure (3)
- **S07 medium** `engine/textureContainer.h:101` hcTextureStruct — two-phase initialisation (clear(), init()): objects exist in a not-yet-initialised state and every path must remember to call clear(). Initialise in the constructor's initializer list / default member initializers, free in the destructor (RAII), and drop the public init/clear pair or make it private.
- **S01 low** `engine/textureContainer.h:47` hcTextureStruct — rule of zero possible: no owning resources, yet copy_assign/copy_ctor/dtor are user-defined — `= default` them or remove them (verify they do nothing beyond memberwise copy).
- **S09 low** `engine/textureContainer.h:50` hcTextureStruct — 9 public data member(s) (glID, dimension, width, height, depth, numTexels …) next to 14 member functions that maintain them: invariants cannot hold. Make them private with accessors — or, if this is a plain value type, say so in the class doc and keep it a struct. *(verify)*

## Memory (2)
- **M02 medium** `engine/textureContainer.cpp:266` textureContainer.cpp — 1 `new` and 0 `delete` expression(s) (L266): each is an ownership decision made by hand — std::vector / std::make_unique / std::array.
- **M03 low** `engine/textureContainer.h:223` textureContainer.h — 1 call(s) to memcpy (L223): std::copy / assignment (memcpy on non-trivial types is UB).

## Const-correctness (2)
- **C01 medium** `engine/textureContainer.h:182` hcTextureStruct — 2 member function(s) look const-correct but are not declared const (verify each): sphericalPadding (L182, body reads only), pushToGPU (L196, body reads only).
- **C05 low** `engine/textureContainer.h:112` hcTextureStruct — 7 function(s) whose result is the point of calling them lack `[[nodiscard]]` (init, transformGreyscale2color, sphericalPadding, sphericalPadding, setAlpha, pushToGPU, rmFromGPU) — e.g. a dropped `bool` from an I/O function is a silent failure.

## Cleanup (6)
- **L10 low** `engine/textureContainer.cpp:95` hcTextureStruct::init — 6 parameters: group them in a struct (options object).
- **L11 low** `engine/textureContainer.cpp:95` hcTextureStruct::init — 2 bool parameters (mipmapped, science): call sites read `f(true, false)`; an enum class per flag.
- **L11 low** `engine/textureContainer.cpp:125` hcTextureStruct::load — 3 bool parameters (isFITS, convertFITS, mipmapped): call sites read `f(true, false)`; an enum class per flag.
- **L10 low** `engine/textureContainer.h:112` hcTextureStruct::init — 6 parameters: group them in a struct (options object).
- **L11 low** `engine/textureContainer.h:112` hcTextureStruct::init — 2 bool parameters (mipmapped, science).
- **L11 low** `engine/textureContainer.h:123` hcTextureStruct::load — 3 bool parameters (isFITS, convertFITS, mipmapped).

## Documentation (2)
- **D01 medium** `engine/textureContainer.cpp:15` SoilImageDeleter — class SoilImageDeleter has no Doxygen block: say what it models, its invariants, ownership and thread-safety.
- **D01 low** `engine/textureContainer.cpp:17` SoilImageDeleter — 1/1 public members undocumented: operator() (L17).

Next: `tu.py check` (compiler warnings), `tu.py tidy` (misc-const-correctness for locals, modernize-*), `doxy_check.py` (the real Doxygen warnings), `usages.py` before any signature change.
