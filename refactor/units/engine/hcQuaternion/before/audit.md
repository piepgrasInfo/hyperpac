# Audit: engine/hcQuaternion.h + engine/hcQuaternion.cpp

Score **12** (high 0 · medium 4 · low 4 · info 0) · classes: hcQuaternion · public API documented 53% (7/13) · tests: tests/test_hcMatrix.cpp:21

Project conventions: build `make` (+CUDA) · C++20 · docs `qt` · guards `ifndef` · null `NULL` · indent `mixed` · float alias `hcFloat` · errors `mixed (18 throw, 558 error returns)`

## Structure (4)
- **S01 medium** `engine/hcQuaternion.h:16` hcQuaternion — rule of five incomplete: user-defined copy_assign/copy_ctor/dtor; missing move_assign/move_ctor — the class owns no resource: remove or `= default` the user-provided ones so copy and move are generated (rule of zero).
- **S02 medium** `engine/hcQuaternion.h:29` hcQuaternion — constructor `hcQuaternion(const btQuaternion &other)` is callable with one argument and not `explicit`: `hcQuaternion x = other;` compiles silently.
- **S09 low** `engine/hcQuaternion.h:19` hcQuaternion — 4 public data member(s) (x, y, z, w) next to 3 member functions that maintain them: invariants cannot hold. Make them private with accessors — or, if this is a plain value type, say so in the class doc and keep it a struct. *(verify)*
- **S01 low** `engine/hcQuaternion.h:34` hcQuaternion — empty user-provided destructor: it suppresses implicit move operations — `= default` or remove it.

## Const-correctness (1)
- **C01 medium** `engine/hcQuaternion.h:38` hcQuaternion — 1 member function(s) look const-correct but are not declared const (verify each): set (L38, body reads only).

## Cleanup (1)
- **L06 low** `engine/hcQuaternion.cpp:113` hcQuaternion.cpp — marker: TODO: change var names etc.

## Documentation (2)
- **D01 medium** `engine/hcQuaternion.h:19` hcQuaternion — 6/13 public members undocumented: x (L19), y (L20), z (L21), w (L22), set (L38), interpolate (L40).
- **D04 low** `engine/hcQuaternion.h:1` hcQuaternion.h — no `\file` block: without it Doxygen documents none of the file's free functions.

Next: `tu.py check` (compiler warnings), `tu.py tidy` (misc-const-correctness for locals, modernize-*), `doxy_check.py` (the real Doxygen warnings), `usages.py` before any signature change.
