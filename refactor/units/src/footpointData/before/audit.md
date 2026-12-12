# Audit: src/footpointData.h + src/footpointData.cpp

Score **41** (high 1 · medium 13 · low 10 · info 1) · classes: FootpointData · public API documented 0% (0/30) · tests: none

Project conventions: build `make` (+CUDA) · C++20 · docs `qt` · guards `ifndef` · null `mixed` · indent `mixed` · float alias `hcFloat` · errors `mixed (29 throw, 656 error returns)`

## Structure (12)
- **S01 medium** `src/footpointData.h:13` FootpointData — rule of five incomplete: user-defined copy_assign/copy_ctor; missing dtor/move_assign/move_ctor — the class owns no resource: remove or `= default` the user-provided ones so copy and move are generated (rule of zero).
- **S02 medium** `src/footpointData.h:36` FootpointData — constructor `FootpointData(const std::string &line)` is callable with one argument and not `explicit`: `FootpointData x = line;` compiles silently.
- **S03 medium** `src/footpointData.h:47` FootpointData — operator== is a non-const member: cannot compare const objects; with C++20 consider `bool operator==(const FootpointData&) const = default;` / `auto operator<=>(...) const = default;`.
- **S03 medium** `src/footpointData.h:49` FootpointData — operator> is a non-const member: cannot compare const objects; with C++20 consider `bool operator==(const FootpointData&) const = default;` / `auto operator<=>(...) const = default;`.
- **S03 medium** `src/footpointData.h:51` FootpointData — operator< is a non-const member: cannot compare const objects; with C++20 consider `bool operator==(const FootpointData&) const = default;` / `auto operator<=>(...) const = default;`.
- **S03 medium** `src/footpointData.h:53` FootpointData — operator>= is a non-const member: cannot compare const objects; with C++20 consider `bool operator==(const FootpointData&) const = default;` / `auto operator<=>(...) const = default;`.
- **S03 medium** `src/footpointData.h:55` FootpointData — operator<= is a non-const member: cannot compare const objects; with C++20 consider `bool operator==(const FootpointData&) const = default;` / `auto operator<=>(...) const = default;`.
- **S07 medium** `src/footpointData.h:57` FootpointData — two-phase initialisation (initNULL()): objects exist in a not-yet-initialised state and every path must remember to call clear(). Initialise in the constructor's initializer list / default member initializers, free in the destructor (RAII), and drop the public init/clear pair or make it private.
- **S09 low** `src/footpointData.h:17` FootpointData — 16 public data member(s) (solutionInfo, statsEUVcopy, statsFoot, statsOpen, statsClosed, statsRandMean …) next to 4 member functions that maintain them: invariants cannot hold. Make them private with accessors — or, if this is a plain value type, say so in the class doc and keep it a struct. *(verify)*
- **S08 low** `src/footpointData.h:23` FootpointData — 9 fundamental/pointer member(s) without default member initializer (mapNumTheta, mapNumPhi, mapMaxSinLat, latThresh, euvNumTheta, euvNumPhi, euvNumInvalidPixels, ratioRand …): `T x{};` / `T* p = nullptr;` makes every constructor safe by construction.
- **S04 low** `src/footpointData.h:43` FootpointData — copy constructor delegates to operator=: the assignment must then cope with an unconstructed object. Initialise members in the initializer list instead.
- **S03 low** `src/footpointData.h:47` FootpointData — 5 hand-written comparison operators: C++20 `operator<=>` (defaulted, or one three-way function) replaces them.

## Memory (1)
- **M02 medium** `src/footpointData.cpp:20` footpointData.cpp — 1 `new` and 0 `delete` expression(s) (L20): each is an ownership decision made by hand — std::vector / std::make_unique / std::array.

## Const-correctness (3)
- **C01 medium** `src/footpointData.h:47` FootpointData — 5 member function(s) look const-correct but are not declared const (verify each): operator== (L47, body reads only), operator> (L49, body reads only), operator< (L51, body reads only), operator>= (L53, body reads only), operator<= (L55, body reads only).
- **C02 low** `src/footpointData.h:38` FootpointData — 6 class-type parameter(s) passed by value (FootpointData(PFSSsolutionInfo info), FootpointData(ImageStatistics statsEUV), FootpointData(ImageStatistics statsFoot), FootpointData(ImageStatistics statsOpen), FootpointData(ImageStatistics statsClosed), FootpointData(ImageStatistics statsRandMean)): `const T&` unless the function stores/moves it (verify: enums are fine by value).
- **C05 low** `src/footpointData.h:61` FootpointData — 1 function(s) whose result is the point of calling them lack `[[nodiscard]]` (toString) — e.g. a dropped `bool` from an I/O function is a silent failure.

## Cleanup (5)
- **L04 low** `src/footpointData.cpp:32` footpointData.cpp — 2 write(s) to std streams outside dump/print functions (L32, L251): route errors through one logging function or return/throw them; library code should not decide where messages go.
- **L10 low** `src/footpointData.cpp:98` FootpointData::FootpointData — 16 parameters: group them in a struct (options object).
- **L08 low** `src/footpointData.h:8` footpointData.h — 1 typedef(s): `using X = ...;` (L8).
- **L10 low** `src/footpointData.h:38` FootpointData::FootpointData — 16 parameters: group them in a struct (options object).
- **L01 info** `src/footpointData.cpp:12` footpointData.cpp — `using namespace std` at file scope in a source file (acceptable; keep it out of headers).

## Documentation (3)
- **D04 medium** `src/footpointData.h:1` footpointData.h — no `\file` block although the header declares 1 free function(s) (clearDuplicateEntriesFromFootpointFile): without it Doxygen documents none of the file's free functions.
- **D01 medium** `src/footpointData.h:13` FootpointData — class FootpointData has no Doxygen block: say what it models, its invariants, ownership and thread-safety.
- **D01 medium** `src/footpointData.h:17` FootpointData — 30/30 public members undocumented: solutionInfo (L17), statsEUVcopy (L18), statsFoot (L19), statsOpen (L20), statsClosed (L21), statsRandMean (L22), mapNumTheta (L23), mapNumPhi (L24), mapMaxSinLat (L25), latThresh (L26), wavelength (L27), euvNumTheta (L28) ….

## Tests (1)
- **T01 high** `src/footpointData.h:1` FootpointData — no test file references FootpointData (project test framework: gtest; installed: gtest, gtest_main, boost).

Next: `tu.py check` (compiler warnings), `tu.py tidy` (misc-const-correctness for locals, modernize-*), `doxy_check.py` (the real Doxygen warnings), `usages.py` before any signature change.
