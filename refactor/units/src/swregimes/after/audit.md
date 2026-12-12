# Audit: src/swregimes.h + src/swregimes.cpp

Score **6** (high 0 · medium 1 · low 4 · info 1) · classes: SWstream, SWregime · public API documented 100% (15/15) · tests: tests/test_swregimes.cpp:8

Project conventions: build `make` (+CUDA) · C++20 · docs `qt` · guards `ifndef` · null `mixed` · indent `mixed` · float alias `hcFloat` · errors `mixed (29 throw, 659 error returns)`

## Structure (2)
- **S09 low** `src/swregimes.h:34` SWstream — 3 public data member(s) (start, end, spacecraft) next to 2 member functions that maintain them: invariants cannot hold. Make them private with accessors — or, if this is a plain value type, say so in the class doc and keep it a struct. *(verify)*
- **S09 low** `src/swregimes.h:76` SWregime — 3 public data member(s) (spacecraft, filename, streams) next to 3 member functions that maintain them: invariants cannot hold. Make them private with accessors — or, if this is a plain value type, say so in the class doc and keep it a struct. *(verify)*

## Const-correctness (2)
- **C01 medium** `src/swregimes.h:100` SWregime — 1 member function(s) look const-correct but are not declared const (verify each): getStreamAt (L100, body reads only).
- **C05 low** `src/swregimes.h:93` SWregime — 1 function(s) whose result is the point of calling them lack `[[nodiscard]]` (loadFile) — e.g. a dropped `bool` from an I/O function is a silent failure.

## Cleanup (2)
- **L09 low** `src/swregimes.cpp:35` SWstream::SWstream — 139-line function.
- **L01 info** `src/swregimes.cpp:11` swregimes.cpp — `using namespace std` at file scope in a source file (acceptable; keep it out of headers).

Next: `tu.py check` (compiler warnings), `tu.py tidy` (misc-const-correctness for locals, modernize-*), `doxy_check.py` (the real Doxygen warnings), `usages.py` before any signature change.
