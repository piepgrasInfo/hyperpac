# Audit: src/filenames.h + src/filenames.cpp

Score **0** (high 0 · medium 0 · low 0 · info 1) · classes: none · public API documented 0% (0/0) · tests: tests/test_filenames.cpp:10

Project conventions: build `make` (+CUDA) · C++20 · docs `qt` · guards `ifndef` · null `mixed` · indent `mixed` · float alias `hcFloat` · errors `mixed (29 throw, 656 error returns)`

## Cleanup (1)
- **L01 info** `src/filenames.cpp:18` filenames.cpp — `using namespace std` at file scope in a source file (acceptable; keep it out of headers).

Next: `tu.py check` (compiler warnings), `tu.py tidy` (misc-const-correctness for locals, modernize-*), `doxy_check.py` (the real Doxygen warnings), `usages.py` before any signature change.
