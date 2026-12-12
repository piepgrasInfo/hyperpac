# Audit: src/magMapping.h + src/magMapping.cpp

Score **29** (high 0 · medium 1 · low 27 · info 1) · classes: MagMapping, ProjectedCanvas · public API documented 100% (48/48) · tests: tests/test_magMapping.cpp:8, tests/test_pfssSolution.cpp:208

Project conventions: build `make` (+CUDA) · C++20 · docs `qt` · guards `ifndef` · null `nullptr` · indent `mixed` · float alias `hcFloat` · errors `mixed (30 throw, 717 error returns)`

## Structure (2)
- **S07 medium** `src/magMapping.h:149` MagMapping — two-phase initialisation (init()): objects exist in a not-yet-initialised state and every path must remember to call clear(). Initialise in the constructor's initializer list / default member initializers, free in the destructor (RAII), and drop the public init/clear pair or make it private.
- **S09 low** `src/magMapping.h:74` MagMapping — 7 public data member(s) (info, sinLatFormat, maxSinLat, compCoords, numTheta, numPhi …) next to 23 member functions that maintain them: invariants cannot hold. Make them private with accessors — or, if this is a plain value type, say so in the class doc and keep it a struct. *(verify)*

## Memory (3)
- **M09 low** `src/magMapping.cpp:280` magMapping.cpp — 17 byte-reinterpreting cast(s) for binary I/O (L280, L282, L283, L284 … (+13)): static_assert(std::is_trivially_copyable_v<T>), document the on-disk format and endianness, and version it.
- **M05 low** `src/magMapping.cpp:565` magMapping.cpp — 1 C-style cast(s) (L565): static_cast / narrowing made visible; a cast in numeric code often hides a type choice. *(verify)*
- **M08 low** `src/magMapping.h:260` MagMapping — 2 raw pointer parameter(s) in the public API (createMappingHeader(const hcFloat *otherHeights), exportASCII(const hcFloat *heights)): document ownership and nullability, or use references / std::span / std::vector&.

## Const-correctness (1)
- **C05 low** `src/magMapping.h:175` MagMapping — 12 function(s) whose result is the point of calling them lack `[[nodiscard]]` (setCoords, exportBinary, importBinary, createAtHeight, createAtHeight_SP, createAtHeight_MP, exportImagePolarity, exportImageFootpoint …) — e.g. a dropped `bool` from an I/O function is a silent failure.

## Cleanup (23)
- **L10 low** `src/magMapping.cpp:135` MagMapping::MagMapping — 7 parameters: group them in a struct (options object).
- **L11 low** `src/magMapping.cpp:135` MagMapping::MagMapping — 2 bool parameters (sinLatFormatIn, compCoordsIn): call sites read `f(true, false)`; an enum class per flag.
- **L10 low** `src/magMapping.cpp:172` MagMapping::init — 7 parameters: group them in a struct (options object).
- **L11 low** `src/magMapping.cpp:172` MagMapping::init — 2 bool parameters (sinLatFormatIn, compCoordsIn): call sites read `f(true, false)`; an enum class per flag.
- **L10 low** `src/magMapping.cpp:470` MagMapping::createAtHeight — 8 parameters: group them in a struct (options object).
- **L11 low** `src/magMapping.cpp:470` MagMapping::createAtHeight — 2 bool parameters (sinLatFormatIn, compCoordsIn): call sites read `f(true, false)`; an enum class per flag.
- **L10 low** `src/magMapping.cpp:508` MagMapping::createAtHeight_SP — 8 parameters: group them in a struct (options object).
- **L11 low** `src/magMapping.cpp:508` MagMapping::createAtHeight_SP — 2 bool parameters (sinLatFormatIn, compCoordsIn): call sites read `f(true, false)`; an enum class per flag.
- **L10 low** `src/magMapping.cpp:535` MagMapping::createAtHeight_MP — 8 parameters: group them in a struct (options object).
- **L11 low** `src/magMapping.cpp:535` MagMapping::createAtHeight_MP — 2 bool parameters (sinLatFormatIn, compCoordsIn): call sites read `f(true, false)`; an enum class per flag.
- **L05 low** `src/magMapping.cpp:623` magMapping.cpp — commented-out code L623–L624: delete it (git remembers).
- **L05 low** `src/magMapping.cpp:917` magMapping.cpp — commented-out code L917–L928: delete it (git remembers).
- **L10 low** `src/magMapping.h:103` MagMapping::MagMapping — 7 parameters: group them in a struct (options object).
- **L11 low** `src/magMapping.h:103` MagMapping::MagMapping — 2 bool parameters (sinLatFormatIn, compCoordsIn).
- **L10 low** `src/magMapping.h:149` MagMapping::init — 7 parameters: group them in a struct (options object).
- **L11 low** `src/magMapping.h:149` MagMapping::init — 2 bool parameters (sinLatFormatIn, compCoordsIn).
- **L10 low** `src/magMapping.h:219` MagMapping::createAtHeight — 8 parameters: group them in a struct (options object).
- **L11 low** `src/magMapping.h:219` MagMapping::createAtHeight — 2 bool parameters (sinLatFormatIn, compCoordsIn).
- **L10 low** `src/magMapping.h:234` MagMapping::createAtHeight_SP — 8 parameters: group them in a struct (options object).
- **L11 low** `src/magMapping.h:234` MagMapping::createAtHeight_SP — 2 bool parameters (sinLatFormatIn, compCoordsIn).
- **L10 low** `src/magMapping.h:249` MagMapping::createAtHeight_MP — 8 parameters: group them in a struct (options object).
- **L11 low** `src/magMapping.h:249` MagMapping::createAtHeight_MP — 2 bool parameters (sinLatFormatIn, compCoordsIn).
- **L01 info** `src/magMapping.cpp:28` magMapping.cpp — `using namespace std` at file scope in a source file (acceptable; keep it out of headers).

Next: `tu.py check` (compiler warnings), `tu.py tidy` (misc-const-correctness for locals, modernize-*), `doxy_check.py` (the real Doxygen warnings), `usages.py` before any signature change.
