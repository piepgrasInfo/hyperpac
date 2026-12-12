# Audit: engine/hcTools.h + engine/hcTools.cpp

Score **7** (high 0 · medium 1 · low 5 · info 1) · classes: percentileDataStruct, splitDuration · public API documented 100% (32/32) · tests: tests/test_hcTools.cpp:16

Project conventions: build `make` (+CUDA) · C++20 · docs `qt` · guards `ifndef` · null `NULL` · indent `mixed` · float alias `hcFloat` · errors `mixed (11 throw, 539 error returns)`

## Memory (2)
- **M05 low** `engine/hcTools.cpp:347` hcTools.cpp — 2 C-style cast(s) (L347, L408): static_cast / narrowing made visible; a cast in numeric code often hides a type choice. *(verify)*
- **M08 low** `engine/hcTools.h:112` percentileDataStruct — 1 raw pointer parameter(s) in the public API (fromSortedSamples(const hcFloat *sorted)): document ownership and nullability, or use references / std::span / std::vector&.

## Const-correctness (1)
- **C04 medium** `engine/hcTools.h:21` hcTools.h — `#define VERBOSITY_LEVEL 0`: an untyped macro — `inline constexpr <type> VERBOSITY_LEVEL = 0;` (in a namespace, typed, scoped, debuggable).

## Cleanup (4)
- **L10 low** `engine/hcTools.cpp:74` percentileDataStruct::percentileDataStruct — 19 parameters: group them in a struct (options object).
- **L04 low** `engine/hcTools.cpp:146` hcTools.cpp — 3 write(s) to std streams outside dump/print functions (L146, L395, L401): route errors through one logging function or return/throw them; library code should not decide where messages go.
- **L10 low** `engine/hcTools.h:101` percentileDataStruct::percentileDataStruct — 19 parameters: group them in a struct (options object).
- **L01 info** `engine/hcTools.cpp:19` hcTools.cpp — `using namespace std` at file scope in a source file (acceptable; keep it out of headers).

Next: `tu.py check` (compiler warnings), `tu.py tidy` (misc-const-correctness for locals, modernize-*), `doxy_check.py` (the real Doxygen warnings), `usages.py` before any signature change.
