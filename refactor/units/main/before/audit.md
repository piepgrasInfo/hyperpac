# Audit: main.cpp

Score **27** (high 2 · medium 5 · low 7 · info 1) · classes: UlyssesTrajEl · public API documented 0% (0/18) · tests: none

Project conventions: build `make` (+CUDA) · C++20 · docs `qt` · guards `ifndef` · null `nullptr` · indent `mixed` · float alias `hcFloat` · errors `mixed (30 throw, 723 error returns)`

## Structure (1)
- **S09 low** `main.cpp:390` UlyssesTrajEl — 17 public data member(s) (year, doy, month, day, ESP, SPE …) next to 1 member functions that maintain them: invariants cannot hold. Make them private with accessors — or, if this is a plain value type, say so in the class doc and keep it a struct. *(verify)*

## Memory (2)
- **M02 medium** `main.cpp:268` main.cpp — 5 `new` and 4 `delete` expression(s) (L268, L269, L270, L273, L276, L378 … (+3)): each is an ownership decision made by hand — std::vector / std::make_unique / std::array.
- **M05 low** `main.cpp:186` main.cpp — 1 C-style cast(s) (L186): static_cast / narrowing made visible; a cast in numeric code often hides a type choice. *(verify)*

## Const-correctness (1)
- **C01 medium** `main.cpp:407` UlyssesTrajEl — 1 member function(s) look const-correct but are not declared const (verify each): dump (L407, body reads only).

## Cleanup (8)
- **L13 high** `main.cpp:254` main.cpp — system(): shell injection surface and untestable; use the library API or std::filesystem (1, L254).
- **L13 medium** `main.cpp:180` main.cpp — exit() inside library code: return an error / throw so callers (and tests) can react (2, L180, L231).
- **L03 low** `main.cpp:2` main.cpp — 2 C / quoted standard header include(s) (L2, L3): `<cstdio>`, `<cmath>` … in angle brackets.
- **L04 low** `main.cpp:85` main.cpp — 20 write(s) to std streams outside dump/print functions (L85, L176, L179, L230, L251, L311 … (+14)): route errors through one logging function or return/throw them; library code should not decide where messages go.
- **L05 low** `main.cpp:541` main.cpp — commented-out code L541–L543: delete it (git remembers).
- **L05 low** `main.cpp:569` main.cpp — commented-out code L569–L570: delete it (git remembers).
- **L05 low** `main.cpp:572` main.cpp — commented-out code L572–L585: delete it (git remembers).
- **L01 info** `main.cpp:42` main.cpp — `using namespace std` at file scope in a source file (acceptable; keep it out of headers).

## Documentation (2)
- **D01 medium** `main.cpp:387` UlyssesTrajEl — class UlyssesTrajEl has no Doxygen block: say what it models, its invariants, ownership and thread-safety.
- **D01 medium** `main.cpp:390` UlyssesTrajEl — 18/18 public members undocumented: year (L390), doy (L391), month (L392), day (L393), ESP (L395), SPE (L396), SEP (L397), r (L399), hclat (L400), hcLong (L400), hgLat (L401), hgLong (L401) ….

## Tests (1)
- **T01 high** `main.cpp:1` UlyssesTrajEl — no test file references UlyssesTrajEl (project test framework: gtest; installed: gtest, gtest_main, boost).

Next: `tu.py check` (compiler warnings), `tu.py tidy` (misc-const-correctness for locals, modernize-*), `doxy_check.py` (the real Doxygen warnings), `usages.py` before any signature change.
