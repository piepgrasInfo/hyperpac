# Audit: src/solarRotation.h + src/solarRotation.cpp

Score **1** (high 0 · medium 0 · low 1 · info 1) · classes: none · public API documented 0% (0/0) · tests: tests/test_negotiator.cpp:17, tests/test_solarRotation.cpp:13

Project conventions: build `make` (+CUDA) · C++20 · docs `qt` · guards `ifndef` · null `NULL` · indent `mixed` · float alias `hcFloat` · errors `mixed (18 throw, 564 error returns)`

## Memory (1)
- **M05 low** `src/solarRotation.cpp:61` solarRotation.cpp — 1 C-style cast(s) (L61): static_cast / narrowing made visible; a cast in numeric code often hides a type choice. *(verify)*

## Cleanup (1)
- **L01 info** `src/solarRotation.cpp:14` solarRotation.cpp — `using namespace std` at file scope in a source file (acceptable; keep it out of headers).

Next: `tu.py check` (compiler warnings), `tu.py tidy` (misc-const-correctness for locals, modernize-*), `doxy_check.py` (the real Doxygen warnings), `usages.py` before any signature change.
