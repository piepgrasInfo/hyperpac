# Audit: main.cpp

Score **10** (high 1 · medium 0 · low 5 · info 1) · classes: UlyssesTrajEl · public API documented 100% (18/18) · tests: none

Project conventions: build `make` (+CUDA) · C++20 · docs `qt` · guards `ifndef` · null `nullptr` · indent `mixed` · float alias `hcFloat` · errors `mixed (30 throw, 725 error returns)`

## Structure (1)
- **S09 low** `main.cpp:59` UlyssesTrajEl — 17 public data member(s) (year, doy, month, day, ESP, SPE …) next to 1 member functions that maintain them: invariants cannot hold. Make them private with accessors — or, if this is a plain value type, say so in the class doc and keep it a struct. *(verify)*

## Cleanup (5)
- **L04 low** `main.cpp:84` main.cpp — 1 write(s) to std streams outside dump/print functions (L84): route errors through one logging function or return/throw them; library code should not decide where messages go.
- **L05 low** `main.cpp:241` main.cpp — commented-out code L241–L243: delete it (git remembers).
- **L05 low** `main.cpp:261` main.cpp — commented-out code L261–L262: delete it (git remembers).
- **L05 low** `main.cpp:264` main.cpp — commented-out code L264–L277: delete it (git remembers).
- **L01 info** `main.cpp:41` main.cpp — `using namespace std` at file scope in a source file (acceptable; keep it out of headers).

## Tests (1)
- **T01 high** `main.cpp:1` UlyssesTrajEl — no test file references UlyssesTrajEl (project test framework: gtest; installed: gtest, gtest_main, boost).

Next: `tu.py check` (compiler warnings), `tu.py tidy` (misc-const-correctness for locals, modernize-*), `doxy_check.py` (the real Doxygen warnings), `usages.py` before any signature change.
