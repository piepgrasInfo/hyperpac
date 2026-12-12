# Audit: engine/hcImageFITS.h + engine/hcImageFITS.cpp

Score **5** (high 0 · medium 0 · low 5 · info 1) · classes: hcImageFITS, FileCloser · public API documented 100% (23/23) · tests: tests/test_hcImageFITS.cpp:15, tests/support/globals.cpp:19

Project conventions: build `make` (+CUDA) · C++20 · docs `qt` · guards `ifndef` · null `NULL` · indent `mixed` · float alias `hcFloat` · errors `mixed (22 throw, 595 error returns)`

## Structure (2)
- **S09 low** `engine/hcImageFITS.h:41` hcImageFITS — 1 public data member(s) (filename) next to 17 member functions that maintain them: invariants cannot hold. Make them private with accessors — or, if this is a plain value type, say so in the class doc and keep it a struct. *(verify)*
- **S10 low** `engine/hcImageFITS.h:203` hcImageFITS — mutable static data (mutexFits): global state that tests cannot isolate and that needs explicit init/clear calls. Prefer an instance passed in, a function-local static, or `static constexpr` for constants.

## Memory (1)
- **M08 low** `engine/hcImageFITS.h:198` FileCloser — 1 raw pointer parameter(s) in the public API (operator()(fitsfile *file)): document ownership and nullability, or use references / std::span / std::vector&.

## Const-correctness (1)
- **C05 low** `engine/hcImageFITS.h:89` hcImageFITS — 9 function(s) whose result is the point of calling them lack `[[nodiscard]]` (load, save, dumpAllKeys, readKeyString, readKeyFloat, writeKeyFloat, writeKeyString, writeKeyComment …) — e.g. a dropped `bool` from an I/O function is a silent failure.

## Cleanup (2)
- **L04 low** `engine/hcImageFITS.cpp:27` hcImageFITS.cpp — 1 write(s) to std streams outside dump/print functions (L27): route errors through one logging function or return/throw them; library code should not decide where messages go.
- **L01 info** `engine/hcImageFITS.cpp:17` hcImageFITS.cpp — `using namespace std` at file scope in a source file (acceptable; keep it out of headers).

Next: `tu.py check` (compiler warnings), `tu.py tidy` (misc-const-correctness for locals, modernize-*), `doxy_check.py` (the real Doxygen warnings), `usages.py` before any signature change.
