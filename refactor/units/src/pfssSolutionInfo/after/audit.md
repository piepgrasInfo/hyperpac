# Audit: src/pfssSolutionInfo.h + src/pfssSolutionInfo.cpp

Score **15** (high 0 · medium 0 · low 15 · info 1) · classes: PFSSsolutionInfo, CoutFormat · public API documented 100% (22/22) · tests: tests/test_XuBorovskyCompare.cpp:16, tests/test_euv.cpp:203, tests/test_filenames.cpp:11, tests/test_footpointData.cpp:9, tests/test_pfssSolutionInfo.cpp:10

Project conventions: build `make` (+CUDA) · C++20 · docs `qt` · guards `ifndef` · null `mixed` · indent `mixed` · float alias `hcFloat` · errors `mixed (29 throw, 664 error returns)`

## Structure (2)
- **S01 low** `src/pfssSolutionInfo.cpp:18` CoutFormat — rule of zero possible: no owning resources, yet dtor are user-defined — `= default` them or remove them (verify they do nothing beyond memberwise copy).
- **S09 low** `src/pfssSolutionInfo.h:37` PFSSsolutionInfo — 12 public data member(s) (sizeofFloat, model, method, group, rss, ell …) next to 6 member functions that maintain them: invariants cannot hold. Make them private with accessors — or, if this is a plain value type, say so in the class doc and keep it a struct. *(verify)*

## Memory (2)
- **M09 low** `src/pfssSolutionInfo.cpp:102` pfssSolutionInfo.cpp — 22 byte-reinterpreting cast(s) for binary I/O (L102, L104, L105, L106 … (+18)): static_assert(std::is_trivially_copyable_v<T>), document the on-disk format and endianness, and version it.
- **M03 low** `src/pfssSolutionInfo.cpp:137` pfssSolutionInfo.cpp — 2 call(s) to memcpy (L137, L141): std::copy / assignment (memcpy on non-trivial types is UB).

## Const-correctness (3)
- **C08 low** `src/pfssSolutionInfo.cpp:20` CoutFormat — flags returns `const std::ios::fmtflags flags = cout.` by const value: blocks move-from and gains nothing.
- **C08 low** `src/pfssSolutionInfo.cpp:21` CoutFormat — fill returns `const char fill = cout.` by const value: blocks move-from and gains nothing.
- **C05 low** `src/pfssSolutionInfo.h:104` PFSSsolutionInfo — 2 function(s) whose result is the point of calling them lack `[[nodiscard]]` (exportBinary, importBinary) — e.g. a dropped `bool` from an I/O function is a silent failure.

## Cleanup (9)
- **L04 low** `src/pfssSolutionInfo.cpp:20` pfssSolutionInfo.cpp — 4 write(s) to std streams outside dump/print functions (L20, L21, L32, L33): route errors through one logging function or return/throw them; library code should not decide where messages go.
- **L10 low** `src/pfssSolutionInfo.cpp:50` PFSSsolutionInfo::PFSSsolutionInfo — 11 parameters: group them in a struct (options object).
- **L10 low** `src/pfssSolutionInfo.cpp:80` PFSSsolutionInfo::init — 11 parameters: group them in a struct (options object).
- **L06 low** `src/pfssSolutionInfo.cpp:97` pfssSolutionInfo.cpp — marker: TODO (PI4, deferred, refactor/units/src/pfssSolutionInfo/binary-record.pdf): rss and ell are written
- **L06 low** `src/pfssSolutionInfo.cpp:119` pfssSolutionInfo.cpp — marker: TODO (PI3, PI5, deferred, binary-record.pdf): the record's float size is not kept in sizeofFloat; Sy
- **L10 low** `src/pfssSolutionInfo.h:47` PFSSsolutionInfo::hcDate — 6 parameters: group them in a struct (options object).
- **L10 low** `src/pfssSolutionInfo.h:66` PFSSsolutionInfo::PFSSsolutionInfo — 11 parameters: group them in a struct (options object).
- **L10 low** `src/pfssSolutionInfo.h:96` PFSSsolutionInfo::init — 11 parameters: group them in a struct (options object).
- **L01 info** `src/pfssSolutionInfo.cpp:13` pfssSolutionInfo.cpp — `using namespace std` at file scope in a source file (acceptable; keep it out of headers).

Next: `tu.py check` (compiler warnings), `tu.py tidy` (misc-const-correctness for locals, modernize-*), `doxy_check.py` (the real Doxygen warnings), `usages.py` before any signature change.
