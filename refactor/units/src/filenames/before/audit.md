# Audit: src/filenames.h + src/filenames.cpp

Score **13** (high 1 · medium 2 · low 4 · info 1) · classes: none · public API documented 0% (0/0) · tests: none

Project conventions: build `make` (+CUDA) · C++20 · docs `qt` · guards `ifndef` · null `mixed` · indent `mixed` · float alias `hcFloat` · errors `mixed (27 throw, 663 error returns)`

## Cleanup (6)
- **L13 medium** `src/filenames.cpp:114` filenames.cpp — exit() inside library code: return an error / throw so callers (and tests) can react (2, L114, L163).
- **L03 low** `src/filenames.cpp:8` filenames.cpp — 1 C / quoted standard header include(s) (L8): `<cstdio>`, `<cmath>` … in angle brackets.
- **L04 low** `src/filenames.cpp:33` filenames.cpp — 12 write(s) to std streams outside dump/print functions (L33, L89, L112, L113, L242, L249 … (+6)): route errors through one logging function or return/throw them; library code should not decide where messages go.
- **L05 low** `src/filenames.cpp:143` filenames.cpp — commented-out code L143–L145: delete it (git remembers).
- **L06 low** `src/filenames.cpp:443` filenames.cpp — marker: TODO: this has to be done because only three digits are being stored in filename
- **L01 info** `src/filenames.cpp:13` filenames.cpp — `using namespace std` at file scope in a source file (acceptable; keep it out of headers).

## Documentation (1)
- **D04 medium** `src/filenames.h:1` filenames.h — no `\file` block although the header declares 40 free function(s) (setConfig, getFilename_crlist, getDir_EUVdata, getFilename_pfssSolutionInfo, getFilename_pfssSolutionConfig): without it Doxygen documents none of the file's free functions.

## Tests (1)
- **T01 high** `src/filenames.h:1` src/filenames.h — no test file references this file (project test framework: gtest; installed: gtest, gtest_main, boost).

Next: `tu.py check` (compiler warnings), `tu.py tidy` (misc-const-correctness for locals, modernize-*), `doxy_check.py` (the real Doxygen warnings), `usages.py` before any signature change.
