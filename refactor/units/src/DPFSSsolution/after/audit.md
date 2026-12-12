# Audit: src/DPFSSsolution.h + src/DPFSSsolution.cpp

Score **15** (high 1 · medium 2 · low 6 · info 1) · classes: DGrid, DPFSSsolution · public API documented 100% (29/29) · tests: tests/test_DPFSSsolution.cpp:11, tests/test_euv.cpp:200

Project conventions: build `make` (+CUDA) · C++20 · docs `qt` · guards `ifndef` · null `mixed` · indent `mixed` · float alias `hcFloat` · errors `mixed (30 throw, 694 error returns)`

## Structure (3)
- **S01 medium** `src/DPFSSsolution.h:125` DPFSSsolution — rule of five incomplete: user-defined dtor; missing move_assign/move_ctor (no move operations: every return/insert copies the owned buffers) — prefer the rule of zero (std::vector/unique_ptr members, then `= default` or nothing); otherwise declare all five.
- **S09 low** `src/DPFSSsolution.h:38` DGrid — 1 public data member(s) (solver) next to 5 member functions that maintain them: invariants cannot hold. Make them private with accessors — or, if this is a plain value type, say so in the class doc and keep it a struct. *(verify)*
- **S09 low** `src/DPFSSsolution.h:128` DPFSSsolution — 6 public data member(s) (sun, dGrid, dSurfaceShape, sunTexPtr, invMap, forwMap) next to 14 member functions that maintain them: invariants cannot hold. Make them private with accessors — or, if this is a plain value type, say so in the class doc and keep it a struct. *(verify)*

## Memory (2)
- **M01 high** `src/DPFSSsolution.h:130` DPFSSsolution — owning raw pointer member(s): dGrid (DGrid *), invMap (DMagMapping *), forwMap (DMagMapping *). Replace with std::vector / std::array / std::unique_ptr so copy, move and destruction are generated correctly.
- **M02 medium** `src/DPFSSsolution.cpp:159` DPFSSsolution.cpp — 5 `new` and 5 `delete` expression(s) (L159, L160, L161, L298, L319, L173 … (+4)): each is an ownership decision made by hand — std::vector / std::make_unique / std::array.

## Const-correctness (1)
- **C05 low** `src/DPFSSsolution.h:170` DPFSSsolution — 3 function(s) whose result is the point of calling them lack `[[nodiscard]]` (loadPhotBoundary, createInvMapping, createForwMapping) — e.g. a dropped `bool` from an I/O function is a silent failure.

## Cleanup (4)
- **L05 low** `src/DPFSSsolution.cpp:142` DPFSSsolution.cpp — commented-out code L142–L143: delete it (git remembers).
- **L04 low** `src/DPFSSsolution.cpp:330` DPFSSsolution.cpp — 3 write(s) to std streams outside dump/print functions (L330, L331, L332): route errors through one logging function or return/throw them; library code should not decide where messages go.
- **L05 low** `src/DPFSSsolution.cpp:366` DPFSSsolution.cpp — commented-out code L366–L367: delete it (git remembers).
- **L01 info** `src/DPFSSsolution.cpp:11` DPFSSsolution.cpp — `using namespace std` at file scope in a source file (acceptable; keep it out of headers).

Next: `tu.py check` (compiler warnings), `tu.py tidy` (misc-const-correctness for locals, modernize-*), `doxy_check.py` (the real Doxygen warnings), `usages.py` before any signature change.
