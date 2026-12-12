# Audit: src/magline.h + src/magline.cpp

Score **13** (high 0 · medium 1 · low 11 · info 1) · classes: Magline · public API documented 100% (24/24) · tests: tests/test_delaunayTriangulationSpherical.cpp:466, tests/test_delaunayTriangulationUtils.cpp:240, tests/test_instrument.cpp:12, tests/test_magline.cpp:7, tests/support/globals.cpp:22

Project conventions: build `make` (+CUDA) · C++20 · docs `qt` · guards `ifndef` · null `nullptr` · indent `mixed` · float alias `hcFloat` · errors `mixed (30 throw, 706 error returns)`

## Structure (4)
- **S07 medium** `src/magline.h:81` Magline — two-phase initialisation (init(), clear()): objects exist in a not-yet-initialised state and every path must remember to call clear(). Initialise in the constructor's initializer list / default member initializers, free in the destructor (RAII), and drop the public init/clear pair or make it private.
- **S10 low** `src/magline.h:42` Magline — mutable static data (colorInvalid, colorClosed, colorPositive, colorNegative): global state that tests cannot isolate and that needs explicit init/clear calls. Prefer an instance passed in, a function-local static, or `static constexpr` for constants.
- **S09 low** `src/magline.h:47` Magline — 6 public data member(s) (numSamples, magdata, posdata, closed, valid, polarity) next to 12 member functions that maintain them: invariants cannot hold. Make them private with accessors — or, if this is a plain value type, say so in the class doc and keep it a struct. *(verify)*
- **S05 low** `src/magline.h:67` Magline — virtual destructor but no other virtual member and nothing derives from Magline in the project: the class is not polymorphic; drop `virtual` (keeps the type trivially destructible-friendly) or document the intended inheritance. *(verify)*

## Memory (2)
- **M09 low** `src/magline.cpp:728` magline.cpp — 14 byte-reinterpreting cast(s) for binary I/O (L728, L729, L730, L731 … (+10)): static_assert(std::is_trivially_copyable_v<T>), document the on-disk format and endianness, and version it.
- **M08 low** `src/magline.h:112` Magline — 2 raw pointer parameter(s) in the public API (getAllValuesAtHeight(Vec3D *posData), getAllValuesAtHeight(Vec3D *magData)): document ownership and nullability, or use references / std::span / std::vector&.

## Const-correctness (1)
- **C05 low** `src/magline.h:103` Magline — 4 function(s) whose result is the point of calling them lack `[[nodiscard]]` (getValuesAtHeight, getAllValuesAtHeight, exportBinary, importBinary) — e.g. a dropped `bool` from an I/O function is a silent failure.

## Cleanup (6)
- **L05 low** `src/magline.cpp:109` magline.cpp — commented-out code L109–L110: delete it (git remembers).
- **L05 low** `src/magline.cpp:112` magline.cpp — commented-out code L112–L113: delete it (git remembers).
- **L09 low** `src/magline.cpp:542` Magline::createMaglineThroughPos — 132-line function.
- **L04 low** `src/magline.cpp:590` magline.cpp — 3 write(s) to std streams outside dump/print functions (L590, L598, L608): route errors through one logging function or return/throw them; library code should not decide where messages go.
- **L05 low** `src/magline.cpp:803` magline.cpp — commented-out code L803–L804: delete it (git remembers).
- **L01 info** `src/magline.cpp:16` magline.cpp — `using namespace std` at file scope in a source file (acceptable; keep it out of headers).

Next: `tu.py check` (compiler warnings), `tu.py tidy` (misc-const-correctness for locals, modernize-*), `doxy_check.py` (the real Doxygen warnings), `usages.py` before any signature change.
