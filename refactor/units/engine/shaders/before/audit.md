# Audit: engine/shaders.h + engine/shaders.cpp

Score **10** (high 1 · medium 1 · low 3 · info 1) · classes: none · public API documented 0% (0/0) · tests: none

Project conventions: build `make` (+CUDA) · C++20 · docs `qt` · guards `ifndef` · null `NULL` · indent `mixed` · float alias `hcFloat` · errors `mixed (22 throw, 595 error returns)`

## Memory (1)
- **M04 low** `engine/shaders.cpp:51` shaders.cpp — 5 use(s) of NULL: `nullptr` (L51, L60, L67, L76 … (+1)).

## Cleanup (3)
- **L03 low** `engine/shaders.cpp:1` shaders.cpp — 2 C / quoted standard header include(s) (L1, L9): `<cstdio>`, `<cmath>` … in angle brackets.
- **L04 low** `engine/shaders.cpp:31` shaders.cpp — 8 write(s) to std streams outside dump/print functions (L31, L49, L61, L65, L77, L81 … (+2)): route errors through one logging function or return/throw them; library code should not decide where messages go.
- **L01 info** `engine/shaders.cpp:7` shaders.cpp — `using namespace std` at file scope in a source file (acceptable; keep it out of headers).

## Documentation (1)
- **D04 medium** `engine/shaders.h:1` shaders.h — no `\file` block although the header declares 1 free function(s) (LoadShaders): without it Doxygen documents none of the file's free functions.

## Tests (1)
- **T01 high** `engine/shaders.h:1` engine/shaders.h — no test file references this file (project test framework: gtest; installed: gtest, gtest_main, boost).

Next: `tu.py check` (compiler warnings), `tu.py tidy` (misc-const-correctness for locals, modernize-*), `doxy_check.py` (the real Doxygen warnings), `usages.py` before any signature change.
