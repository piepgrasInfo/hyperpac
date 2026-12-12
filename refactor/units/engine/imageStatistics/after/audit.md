# Audit: engine/imageStatistics.h + engine/imageStatistics.cpp

Score **1** (high 0 · medium 0 · low 1 · info 1) · classes: ImageStatistics · public API documented 100% (9/9) · tests: tests/test_hcImageFITS.cpp:517, tests/test_imageStatistics.cpp:10

Project conventions: build `make` (+CUDA) · C++20 · docs `qt` · guards `ifndef` · null `mixed` · indent `mixed` · float alias `hcFloat` · errors `mixed (27 throw, 663 error returns)`

## Structure (1)
- **S09 low** `engine/imageStatistics.h:28` ImageStatistics — 4 public data member(s) (numPixels, perc, mean, stddev) next to 2 member functions that maintain them: invariants cannot hold. Make them private with accessors — or, if this is a plain value type, say so in the class doc and keep it a struct. *(verify)*

## Cleanup (1)
- **L01 info** `engine/imageStatistics.cpp:7` imageStatistics.cpp — `using namespace std` at file scope in a source file (acceptable; keep it out of headers).

Next: `tu.py check` (compiler warnings), `tu.py tidy` (misc-const-correctness for locals, modernize-*), `doxy_check.py` (the real Doxygen warnings), `usages.py` before any signature change.
