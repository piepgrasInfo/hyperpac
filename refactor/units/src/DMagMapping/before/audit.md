# Audit: src/DMagMapping.h + src/DMagMapping.cpp

Score **31** (high 1 · medium 5 · low 16 · info 0) · classes: DMagMapping · public API documented 9% (1/11) · tests: none

Project conventions: build `make` (+CUDA) · C++20 · docs `qt` · guards `ifndef` · null `nullptr` · indent `mixed` · float alias `hcFloat` · errors `mixed (30 throw, 717 error returns)`

## Structure (4)
- **S01 medium** `src/DMagMapping.h:9` DMagMapping — rule of five incomplete: user-defined copy_assign/copy_ctor/dtor; missing move_assign/move_ctor — the class owns no resource: remove or `= default` the user-provided ones so copy and move are generated (rule of zero).
- **S07 medium** `src/DMagMapping.h:19` DMagMapping — two-phase initialisation (init(), initNULL(), clear()): objects exist in a not-yet-initialised state and every path must remember to call clear(). Initialise in the constructor's initializer list / default member initializers, free in the destructor (RAII), and drop the public init/clear pair or make it private.
- **S04 low** `src/DMagMapping.h:13` DMagMapping — copy constructor delegates to operator=: the assignment must then cope with an unconstructed object. Initialise members in the initializer list instead.
- **S06 low** `src/DMagMapping.h:27` DMagMapping — 1 virtual function(s) in a derived class without `override` (createAtHeight): verify which ones override a base member and mark them.

## Memory (1)
- **M02 medium** `src/DMagMapping.cpp:94` DMagMapping.cpp — 1 `new` and 0 `delete` expression(s) (L94): each is an ownership decision made by hand — std::vector / std::make_unique / std::array.

## Const-correctness (1)
- **C05 low** `src/DMagMapping.h:27` DMagMapping — 1 function(s) whose result is the point of calling them lack `[[nodiscard]]` (createAtHeight) — e.g. a dropped `bool` from an I/O function is a silent failure.

## Cleanup (12)
- **L10 low** `src/DMagMapping.cpp:15` DMagMapping::DMagMapping — 7 parameters: group them in a struct (options object).
- **L11 low** `src/DMagMapping.cpp:15` DMagMapping::DMagMapping — 2 bool parameters (sinLatFormat, compCoords): call sites read `f(true, false)`; an enum class per flag.
- **L10 low** `src/DMagMapping.cpp:50` DMagMapping::init — 7 parameters: group them in a struct (options object).
- **L11 low** `src/DMagMapping.cpp:50` DMagMapping::init — 2 bool parameters (sinLatFormat, compCoords): call sites read `f(true, false)`; an enum class per flag.
- **L10 low** `src/DMagMapping.cpp:67` DMagMapping::createAtHeight — 8 parameters: group them in a struct (options object).
- **L11 low** `src/DMagMapping.cpp:67` DMagMapping::createAtHeight — 2 bool parameters (sinLatGridIn, compCoords): call sites read `f(true, false)`; an enum class per flag.
- **L10 low** `src/DMagMapping.h:14` DMagMapping::DMagMapping — 7 parameters: group them in a struct (options object).
- **L11 low** `src/DMagMapping.h:14` DMagMapping::DMagMapping — 2 bool parameters (sinLatFormat, compCoords).
- **L10 low** `src/DMagMapping.h:19` DMagMapping::init — 7 parameters: group them in a struct (options object).
- **L11 low** `src/DMagMapping.h:19` DMagMapping::init — 2 bool parameters (sinLatFormat, compCoords).
- **L10 low** `src/DMagMapping.h:27` DMagMapping::createAtHeight — 8 parameters: group them in a struct (options object).
- **L11 low** `src/DMagMapping.h:27` DMagMapping::createAtHeight — 2 bool parameters (sinLatGridIn, compCoords).

## Documentation (3)
- **D01 medium** `src/DMagMapping.h:9` DMagMapping — class DMagMapping has no Doxygen block: say what it models, its invariants, ownership and thread-safety.
- **D01 medium** `src/DMagMapping.h:12` DMagMapping — 10/11 public members undocumented: DMagMapping (L12), DMagMapping (L13), DMagMapping (L14), ~DMagMapping (L15), operator= (L17), init (L19), create3Dobject (L21), initNULL (L23), clear (L25), createAtHeight (L27).
- **D04 low** `src/DMagMapping.h:1` DMagMapping.h — no `\file` block: without it Doxygen documents none of the file's free functions.

## Tests (1)
- **T01 high** `src/DMagMapping.h:1` DMagMapping — no test file references DMagMapping (project test framework: gtest; installed: gtest, gtest_main, boost).

Next: `tu.py check` (compiler warnings), `tu.py tidy` (misc-const-correctness for locals, modernize-*), `doxy_check.py` (the real Doxygen warnings), `usages.py` before any signature change.
