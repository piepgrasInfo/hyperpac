# Audit: engine/hcConstants.h + engine/hcConstants.cpp

Score **5** (high 0 · medium 1 · low 3 · info 0) · classes: none · public API documented 0% (0/0) · tests: tests/test_hcConstants.cpp:11, tests/test_hcTools.cpp:13

Project conventions: build `make` (+CUDA) · C++20 · docs `qt` · guards `ifndef` · null `NULL` · indent `mixed` · float alias `hcFloat` · errors `mixed (9 throw, 532 error returns)`

## Const-correctness (1)
- **C04 medium** `engine/hcConstants.h:7` hcConstants.h — `#define r_sol 6.955E8                    // `: an untyped macro — `inline constexpr <type> r_sol = 6.955E8                    // ;` (in a namespace, typed, scoped, debuggable).

## Documentation (1)
- **D04 low** `engine/hcConstants.h:1` hcConstants.h — no `\file` block: without it Doxygen documents none of the file's free functions.

## Tests (2)
- **T02 low** `tests/test_hcConstants.cpp:11` test_hcConstants.cpp — test file is not referenced by any build file: it cannot be run by `make test`/ctest.
- **T02 low** `tests/test_hcTools.cpp:13` test_hcTools.cpp — test file is not referenced by any build file: it cannot be run by `make test`/ctest.

Next: `tu.py check` (compiler warnings), `tu.py tidy` (misc-const-correctness for locals, modernize-*), `doxy_check.py` (the real Doxygen warnings), `usages.py` before any signature change.
