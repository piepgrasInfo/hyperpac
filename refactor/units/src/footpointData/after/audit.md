# Audit: src/footpointData.h + src/footpointData.cpp

Score **17** (high 0 · medium 6 · low 5 · info 1) · classes: FootpointData, RecordFile · public API documented 100% (28/28) · tests: tests/test_footpointData.cpp:8

Project conventions: build `make` (+CUDA) · C++20 · docs `qt` · guards `ifndef` · null `mixed` · indent `mixed` · float alias `hcFloat` · errors `mixed (29 throw, 657 error returns)`

## Structure (7)
- **S03 medium** `src/footpointData.h:107` FootpointData — operator== is a non-const member: cannot compare const objects; with C++20 consider `bool operator==(const FootpointData&) const = default;` / `auto operator<=>(...) const = default;`.
- **S03 medium** `src/footpointData.h:114` FootpointData — operator> is a non-const member: cannot compare const objects; with C++20 consider `bool operator==(const FootpointData&) const = default;` / `auto operator<=>(...) const = default;`.
- **S03 medium** `src/footpointData.h:120` FootpointData — operator< is a non-const member: cannot compare const objects; with C++20 consider `bool operator==(const FootpointData&) const = default;` / `auto operator<=>(...) const = default;`.
- **S03 medium** `src/footpointData.h:126` FootpointData — operator>= is a non-const member: cannot compare const objects; with C++20 consider `bool operator==(const FootpointData&) const = default;` / `auto operator<=>(...) const = default;`.
- **S03 medium** `src/footpointData.h:132` FootpointData — operator<= is a non-const member: cannot compare const objects; with C++20 consider `bool operator==(const FootpointData&) const = default;` / `auto operator<=>(...) const = default;`.
- **S09 low** `src/footpointData.h:54` FootpointData — 15 public data member(s) (solutionInfo, statsEUVcopy, statsFoot, statsOpen, statsClosed, statsRandMean …) next to 4 member functions that maintain them: invariants cannot hold. Make them private with accessors — or, if this is a plain value type, say so in the class doc and keep it a struct. *(verify)*
- **S03 low** `src/footpointData.h:107` FootpointData — 5 hand-written comparison operators: C++20 `operator<=>` (defaulted, or one three-way function) replaces them.

## Const-correctness (1)
- **C01 medium** `src/footpointData.h:107` FootpointData — 5 member function(s) look const-correct but are not declared const (verify each): operator== (L107, body reads only), operator> (L114, body reads only), operator< (L120, body reads only), operator>= (L126, body reads only), operator<= (L132, body reads only).

## Cleanup (4)
- **L04 low** `src/footpointData.cpp:107` footpointData.cpp — 1 write(s) to std streams outside dump/print functions (L107): route errors through one logging function or return/throw them; library code should not decide where messages go.
- **L10 low** `src/footpointData.cpp:142` FootpointData::FootpointData — 16 parameters: group them in a struct (options object).
- **L10 low** `src/footpointData.h:97` FootpointData::FootpointData — 16 parameters: group them in a struct (options object).
- **L01 info** `src/footpointData.cpp:18` footpointData.cpp — `using namespace std` at file scope in a source file (acceptable; keep it out of headers).

Next: `tu.py check` (compiler warnings), `tu.py tidy` (misc-const-correctness for locals, modernize-*), `doxy_check.py` (the real Doxygen warnings), `usages.py` before any signature change.
