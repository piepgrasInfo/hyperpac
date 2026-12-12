# Audit: engine/hcDObject4D.h + engine/hcDObject4D.cpp

Score **15** (high 1 · medium 3 · low 4 · info 0) · classes: hcDObject4D · public API documented 28% (2/7) · tests: none

Project conventions: build `make` (+CUDA) · C++20 · docs `qt` · guards `ifndef` · null `mixed` · indent `mixed` · float alias `hcFloat` · errors `mixed (27 throw, 615 error returns)`

## Structure (4)
- **S01 medium** `engine/hcDObject4D.h:9` hcDObject4D — rule of five incomplete: user-defined copy_assign/copy_ctor/dtor; missing move_assign/move_ctor — the class owns no resource: remove or `= default` the user-provided ones so copy and move are generated (rule of zero).
- **S07 medium** `engine/hcDObject4D.h:18` hcDObject4D — two-phase initialisation (init(), init()): objects exist in a not-yet-initialised state and every path must remember to call clear(). Initialise in the constructor's initializer list / default member initializers, free in the destructor (RAII), and drop the public init/clear pair or make it private.
- **S01 low** `engine/hcDObject4D.h:14` hcDObject4D — empty user-provided destructor: it suppresses implicit move operations — `= default` or remove it.
- **S06 low** `engine/hcDObject4D.h:21` hcDObject4D — 1 virtual function(s) in a derived class without `override` (dump): verify which ones override a base member and mark them.

## Cleanup (1)
- **L03 low** `engine/hcDObject4D.cpp:2` hcDObject4D.cpp — 1 C / quoted standard header include(s) (L2): `<cstdio>`, `<cmath>` … in angle brackets.

## Documentation (2)
- **D01 medium** `engine/hcDObject4D.h:14` hcDObject4D — 5/7 public members undocumented: ~hcDObject4D (L14), operator= (L16), init (L18), init (L19), dump (L21).
- **D04 low** `engine/hcDObject4D.h:1` hcDObject4D.h — no `\file` block: without it Doxygen documents none of the file's free functions.

## Tests (1)
- **T01 high** `engine/hcDObject4D.h:1` hcDObject4D — no test file references hcDObject4D (project test framework: gtest; installed: gtest, gtest_main, boost).

Next: `tu.py check` (compiler warnings), `tu.py tidy` (misc-const-correctness for locals, modernize-*), `doxy_check.py` (the real Doxygen warnings), `usages.py` before any signature change.
