# Audit: src/DMagMapping.h + src/DMagMapping.cpp

Score **16** (high 0 · medium 1 · low 14 · info 0) · classes: DMagMapping · public API documented 100% (6/6) · tests: tests/test_DMagMapping.cpp:9

Project conventions: build `make` (+CUDA) · C++20 · docs `qt` · guards `ifndef` · null `nullptr` · indent `mixed` · float alias `hcFloat` · errors `mixed (30 throw, 717 error returns)`

## Structure (1)
- **S07 medium** `src/DMagMapping.h:62` DMagMapping — two-phase initialisation (init()): objects exist in a not-yet-initialised state and every path must remember to call clear(). Initialise in the constructor's initializer list / default member initializers, free in the destructor (RAII), and drop the public init/clear pair or make it private.

## Const-correctness (1)
- **C05 low** `src/DMagMapping.h:81` DMagMapping — 1 function(s) whose result is the point of calling them lack `[[nodiscard]]` (createAtHeight) — e.g. a dropped `bool` from an I/O function is a silent failure.

## Cleanup (13)
- **L10 low** `src/DMagMapping.cpp:11` DMagMapping::DMagMapping — 7 parameters: group them in a struct (options object).
- **L11 low** `src/DMagMapping.cpp:11` DMagMapping::DMagMapping — 2 bool parameters (sinLatFormatIn, compCoordsIn): call sites read `f(true, false)`; an enum class per flag.
- **L10 low** `src/DMagMapping.cpp:17` DMagMapping::init — 7 parameters: group them in a struct (options object).
- **L11 low** `src/DMagMapping.cpp:17` DMagMapping::init — 2 bool parameters (sinLatFormatIn, compCoordsIn): call sites read `f(true, false)`; an enum class per flag.
- **L10 low** `src/DMagMapping.cpp:24` DMagMapping::createAtHeight — 8 parameters: group them in a struct (options object).
- **L11 low** `src/DMagMapping.cpp:24` DMagMapping::createAtHeight — 2 bool parameters (sinLatGridIn, compCoordsIn): call sites read `f(true, false)`; an enum class per flag.
- **L05 low** `src/DMagMapping.cpp:32` DMagMapping.cpp — commented-out code L32–L33: delete it (git remembers).
- **L10 low** `src/DMagMapping.h:45` DMagMapping::DMagMapping — 7 parameters: group them in a struct (options object).
- **L11 low** `src/DMagMapping.h:45` DMagMapping::DMagMapping — 2 bool parameters (sinLatFormatIn, compCoordsIn).
- **L10 low** `src/DMagMapping.h:62` DMagMapping::init — 7 parameters: group them in a struct (options object).
- **L11 low** `src/DMagMapping.h:62` DMagMapping::init — 2 bool parameters (sinLatFormatIn, compCoordsIn).
- **L10 low** `src/DMagMapping.h:81` DMagMapping::createAtHeight — 8 parameters: group them in a struct (options object).
- **L11 low** `src/DMagMapping.h:81` DMagMapping::createAtHeight — 2 bool parameters (sinLatGridIn, compCoordsIn).

Next: `tu.py check` (compiler warnings), `tu.py tidy` (misc-const-correctness for locals, modernize-*), `doxy_check.py` (the real Doxygen warnings), `usages.py` before any signature change.
