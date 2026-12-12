# Audit: engine/drawfunc.h + engine/drawfunc.cpp

Score **16** (high 1 · medium 2 · low 7 · info 0) · classes: none · public API documented 0% (0/0) · tests: none

Project conventions: build `make` (+CUDA) · C++20 · docs `qt` · guards `ifndef` · null `NULL` · indent `mixed` · float alias `hcFloat` · errors `mixed (18 throw, 559 error returns)`

## Memory (3)
- **M02 medium** `engine/drawfunc.cpp:88` drawfunc.cpp — 1 `new` and 0 `delete` expression(s) (L88): each is an ownership decision made by hand — std::vector / std::make_unique / std::array.
- **M07 low** `engine/drawfunc.cpp:35` drawfunc.cpp — 1 fixed char buffer(s) (L35): std::string / std::array<char, N>.
- **M04 low** `engine/drawfunc.cpp:249` drawfunc.cpp — 1 use(s) of NULL: `nullptr` (L249).

## Cleanup (5)
- **L03 low** `engine/drawfunc.cpp:8` drawfunc.cpp — 1 C / quoted standard header include(s) (L8): `<cstdio>`, `<cmath>` … in angle brackets.
- **L04 low** `engine/drawfunc.cpp:31` drawfunc.cpp — 7 write(s) to std streams outside dump/print functions (L31, L86, L90, L108, L129, L218 … (+1)): route errors through one logging function or return/throw them; library code should not decide where messages go.
- **L06 low** `engine/drawfunc.cpp:81` drawfunc.cpp — marker: TODO this defines which application to draw
- **L06 low** `engine/drawfunc.cpp:219` drawfunc.cpp — marker: TODO somehow this exits the program, but the documentation states that it definitely needs to be cal
- **L06 low** `engine/drawfunc.cpp:297` drawfunc.cpp — marker: TODO: might be necessary to push down to else if

## Documentation (1)
- **D04 medium** `engine/drawfunc.h:1` drawfunc.h — no `\file` block although the header declares 3 free function(s) (doFunnyStuffWithScene, menuControl, drawFunc): without it Doxygen documents none of the file's free functions.

## Tests (1)
- **T01 high** `engine/drawfunc.h:1` engine/drawfunc.h — no test file references this file (project test framework: gtest; installed: gtest, gtest_main, boost).

Next: `tu.py check` (compiler warnings), `tu.py tidy` (misc-const-correctness for locals, modernize-*), `doxy_check.py` (the real Doxygen warnings), `usages.py` before any signature change.
