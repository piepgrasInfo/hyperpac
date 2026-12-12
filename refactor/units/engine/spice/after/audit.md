# Audit: engine/spice.h + engine/spice.cpp

Score **4** (high 0 · medium 0 · low 4 · info 1) · classes: Spicer · public API documented 100% (11/11) · tests: tests/test_hcCoordTransform.cpp:22, tests/test_hcOrbit.cpp:15, tests/test_hcStarSystem.cpp:15, tests/test_hcTrajectory.cpp:19, tests/test_spice.cpp:10, tests/support/globals.cpp:23

Project conventions: build `make` (+CUDA) · C++20 · docs `qt` · guards `ifndef` · null `mixed` · indent `mixed` · float alias `hcFloat` · errors `mixed (27 throw, 663 error returns)`

## Memory (1)
- **M05 low** `engine/spice.cpp:287` spice.cpp — 1 C-style cast(s) (L287): static_cast / narrowing made visible; a cast in numeric code often hides a type choice. *(verify)*

## Const-correctness (1)
- **C05 low** `engine/spice.h:97` Spicer — 2 function(s) whose result is the point of calling them lack `[[nodiscard]]` (testfunc, loadKernel) — e.g. a dropped `bool` from an I/O function is a silent failure.

## Cleanup (3)
- **L09 low** `engine/spice.cpp:223` Spicer::testfunc — 143-line function.
- **L04 low** `engine/spice.cpp:295` spice.cpp — 14 write(s) to std streams outside dump/print functions (L295, L328, L329, L331, L333, L334 … (+8)): route errors through one logging function or return/throw them; library code should not decide where messages go.
- **L01 info** `engine/spice.cpp:10` spice.cpp — `using namespace std` at file scope in a source file (acceptable; keep it out of headers).

Next: `tu.py check` (compiler warnings), `tu.py tidy` (misc-const-correctness for locals, modernize-*), `doxy_check.py` (the real Doxygen warnings), `usages.py` before any signature change.
