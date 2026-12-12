# Audit: engine/applicationManager.h + engine/applicationManager.cpp

Score **3** (high 0 · medium 1 · low 1 · info 0) · classes: ApplicationManager, Entry · public API documented 100% (17/17) · tests: tests/test_applicationManager.cpp:7, tests/test_drawfunc.cpp:48

Project conventions: build `make` (+CUDA) · C++20 · docs `qt` · guards `ifndef` · null `nullptr` · indent `mixed` · float alias `hcFloat` · errors `mixed (31 throw, 726 error returns)`

## Const-correctness (1)
- **C01 medium** `engine/applicationManager.h:112` ApplicationManager — 1 member function(s) look const-correct but are not declared const (verify each): shownFlag (L112, body reads only).

## Documentation (1)
- **D05 low** `engine/applicationManager.h:29` ApplicationManager — identical brief on several members ('shownflag()s are held' ×4): say what each one does differently.

Next: `tu.py check` (compiler warnings), `tu.py tidy` (misc-const-correctness for locals, modernize-*), `doxy_check.py` (the real Doxygen warnings), `usages.py` before any signature change.
