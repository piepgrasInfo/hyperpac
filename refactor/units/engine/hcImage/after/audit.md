# Audit: engine/hcImage.h + engine/hcImage.cpp

Score **27** (high 0 · medium 7 · low 13 · info 1) · classes: hcImage, hcImageRGBA, hcImageFloat, hcImageVec3D, hcImageInt, hcImageBool, hcScribble, hcScribbleVertLine, hcScribbleDot · public API documented 100% (78/78) · tests: tests/test_hcImage.cpp:13, tests/support/globals.cpp:18

Project conventions: build `make` (+CUDA) · C++20 · docs `qt` · guards `ifndef` · null `NULL` · indent `mixed` · float alias `hcFloat` · errors `mixed (21 throw, 582 error returns)`

## Structure (8)
- **S07 medium** `engine/hcImage.h:121` hcImage — two-phase initialisation (clear(), init()): objects exist in a not-yet-initialised state and every path must remember to call clear(). Initialise in the constructor's initializer list / default member initializers, free in the destructor (RAII), and drop the public init/clear pair or make it private.
- **S07 medium** `engine/hcImage.h:219` hcImageRGBA — two-phase initialisation (init()): objects exist in a not-yet-initialised state and every path must remember to call clear(). Initialise in the constructor's initializer list / default member initializers, free in the destructor (RAII), and drop the public init/clear pair or make it private.
- **S07 medium** `engine/hcImage.h:324` hcImageFloat — two-phase initialisation (init()): objects exist in a not-yet-initialised state and every path must remember to call clear(). Initialise in the constructor's initializer list / default member initializers, free in the destructor (RAII), and drop the public init/clear pair or make it private.
- **S07 medium** `engine/hcImage.h:743` hcScribbleVertLine — two-phase initialisation (init()): objects exist in a not-yet-initialised state and every path must remember to call clear(). Initialise in the constructor's initializer list / default member initializers, free in the destructor (RAII), and drop the public init/clear pair or make it private.
- **S07 medium** `engine/hcImage.h:781` hcScribbleDot — two-phase initialisation (init()): objects exist in a not-yet-initialised state and every path must remember to call clear(). Initialise in the constructor's initializer list / default member initializers, free in the destructor (RAII), and drop the public init/clear pair or make it private.
- **S09 low** `engine/hcImage.h:64` hcImage — 2 public data member(s) (width, height) next to 13 member functions that maintain them: invariants cannot hold. Make them private with accessors — or, if this is a plain value type, say so in the class doc and keep it a struct. *(verify)*
- **S06 low** `engine/hcImage.h:384` hcImageFloat — 3 virtual function(s) in a derived class without `override` (addHomWhiteNoise, addPixelNoise, addSignedFractionNoise): verify which ones override a base member and mark them.
- **S09 low** `engine/hcImage.h:640` hcScribble — 10 public data member(s) (canvas, canvasOrig, original, insertPosX, insertPosY, relPosX …) next to 8 member functions that maintain them: invariants cannot hold. Make them private with accessors — or, if this is a plain value type, say so in the class doc and keep it a struct. *(verify)*

## Memory (5)
- **M08 low** `engine/hcImage.h:276` hcImageRGBA — 1 raw pointer parameter(s) in the public API (loadFromArray(const uint *array)): document ownership and nullability, or use references / std::span / std::vector&.
- **M08 low** `engine/hcImage.h:378` hcImageFloat — 1 raw pointer parameter(s) in the public API (loadFromArray(const float *array)): document ownership and nullability, or use references / std::span / std::vector&.
- **M08 low** `engine/hcImage.h:671` hcScribble — 2 raw pointer parameter(s) in the public API (init(hcImageRGBA *target), setCanvas(hcImageRGBA *target)): document ownership and nullability, or use references / std::span / std::vector&.
- **M08 low** `engine/hcImage.h:743` hcScribbleVertLine — 1 raw pointer parameter(s) in the public API (init(hcImageRGBA *target)): document ownership and nullability, or use references / std::span / std::vector&.
- **M08 low** `engine/hcImage.h:781` hcScribbleDot — 1 raw pointer parameter(s) in the public API (init(hcImageRGBA *target)): document ownership and nullability, or use references / std::span / std::vector&.

## Const-correctness (6)
- **C01 medium** `engine/hcImage.h:170` hcImage — 1 member function(s) look const-correct but are not declared const (verify each): getData (L170, body reads only).
- **C01 medium** `engine/hcImage.h:268` hcImageRGBA — 1 member function(s) look const-correct but are not declared const (verify each): insertSubimage (L268, body reads only).
- **C05 low** `engine/hcImage.h:144` hcImage — 3 function(s) whose result is the point of calling them lack `[[nodiscard]]` (extractSubimage, load, save) — e.g. a dropped `bool` from an I/O function is a silent failure.
- **C05 low** `engine/hcImage.h:225` hcImageRGBA — 5 function(s) whose result is the point of calling them lack `[[nodiscard]]` (save, load, insertSubimage, loadFromArray, interpolateRectangularImage) — e.g. a dropped `bool` from an I/O function is a silent failure.
- **C05 low** `engine/hcImage.h:330` hcImageFloat — 4 function(s) whose result is the point of calling them lack `[[nodiscard]]` (load, save, insertSubimage, loadFromArray) — e.g. a dropped `bool` from an I/O function is a silent failure.
- **C05 low** `engine/hcImage.h:683` hcScribble — 4 function(s) whose result is the point of calling them lack `[[nodiscard]]` (updateScaledScribble, updatePosition, draw, redrawOrig) — e.g. a dropped `bool` from an I/O function is a silent failure.

## Cleanup (2)
- **L04 low** `engine/hcImage.cpp:124` hcImage.cpp — 17 write(s) to std streams outside dump/print functions (L124, L125, L126, L128, L129, L134 … (+11)): route errors through one logging function or return/throw them; library code should not decide where messages go.
- **L01 info** `engine/hcImage.cpp:18` hcImage.cpp — `using namespace std` at file scope in a source file (acceptable; keep it out of headers).

Next: `tu.py check` (compiler warnings), `tu.py tidy` (misc-const-correctness for locals, modernize-*), `doxy_check.py` (the real Doxygen warnings), `usages.py` before any signature change.
