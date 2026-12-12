# Audit: src/cuda_interface.h + src/cuda_interface.cu

Score **0** (high 0 · medium 0 · low 0 · info 1) · classes: none · public API documented 0% (0/0) · tests: tests/test_cuda_interface.cpp:12

Project conventions: build `make` (+CUDA) · C++20 · docs `qt` · guards `ifndef` · null `mixed` · indent `mixed` · float alias `hcFloat` · errors `mixed (27 throw, 648 error returns)`

## Cleanup (1)
- **L01 info** `src/cuda_interface.cu:9` cuda_interface.cu — `using namespace std` at file scope in a source file (acceptable; keep it out of headers).

Next: `tu.py check` (compiler warnings), `tu.py tidy` (misc-const-correctness for locals, modernize-*), `doxy_check.py` (the real Doxygen warnings), `usages.py` before any signature change.
