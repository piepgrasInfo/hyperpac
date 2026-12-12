# Audit: engine/fonthandler.h + engine/fonthandler.cpp

Score **11** (high 0 · medium 1 · low 9 · info 1) · classes: Fonthandler, LibraryDeleter, FaceDeleter · public API documented 100% (13/13) · tests: tests/test_fonthandler.cpp:12, tests/test_hcMenu.cpp:83, tests/support/globals.cpp:15

Project conventions: build `make` (+CUDA) · C++20 · docs `qt` · guards `ifndef` · null `mixed` · indent `mixed` · float alias `hcFloat` · errors `mixed (23 throw, 596 error returns)`

## Structure (2)
- **S07 medium** `engine/fonthandler.h:79` Fonthandler — two-phase initialisation (init(), clear()): objects exist in a not-yet-initialised state and every path must remember to call clear(). Initialise in the constructor's initializer list / default member initializers, free in the destructor (RAII), and drop the public init/clear pair or make it private.
- **S09 low** `engine/fonthandler.h:30` Fonthandler — 2 public data member(s) (size, filename) next to 6 member functions that maintain them: invariants cannot hold. Make them private with accessors — or, if this is a plain value type, say so in the class doc and keep it a struct. *(verify)*

## Const-correctness (3)
- **C02 low** `engine/fonthandler.h:57` Fonthandler — 5 class-type parameter(s) passed by value (operator=(Fonthandler other), drawBitmap(FT_Int xStart), drawBitmap(FT_Int yStart), drawBitmap(FT_Int imgWidth), drawBitmap(FT_Int imgHeight)): `const T&` unless the function stores/moves it (verify: enums are fine by value).
- **C02 low** `engine/fonthandler.h:119` LibraryDeleter — 1 class-type parameter(s) passed by value (operator()(FT_Library library)): `const T&` unless the function stores/moves it (verify: enums are fine by value).
- **C02 low** `engine/fonthandler.h:125` FaceDeleter — 1 class-type parameter(s) passed by value (operator()(FT_Face face)): `const T&` unless the function stores/moves it (verify: enums are fine by value).

## Cleanup (6)
- **L10 low** `engine/fonthandler.cpp:72` Fonthandler::drawBitmap — 7 parameters: group them in a struct (options object).
- **L06 low** `engine/fonthandler.cpp:141` fonthandler.cpp — marker: TODO: +1 might be wrong, but printing an f would otherwise throw an error
- **L10 low** `engine/fonthandler.cpp:146` Fonthandler::printTextToImage — 7 parameters: group them in a struct (options object).
- **L10 low** `engine/fonthandler.h:111` Fonthandler::printTextToImage — 7 parameters: group them in a struct (options object).
- **L10 low** `engine/fonthandler.h:140` Fonthandler::drawBitmap — 7 parameters: group them in a struct (options object).
- **L01 info** `engine/fonthandler.cpp:6` fonthandler.cpp — `using namespace std` at file scope in a source file (acceptable; keep it out of headers).

Next: `tu.py check` (compiler warnings), `tu.py tidy` (misc-const-correctness for locals, modernize-*), `doxy_check.py` (the real Doxygen warnings), `usages.py` before any signature change.
