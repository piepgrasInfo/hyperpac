# Audit: src/imageStatistics.h + src/imageStatistics.cpp

Score **14** (high 0 · medium 4 · low 6 · info 1) · classes: ImageStatistics · public API documented 53% (7/13) · tests: tests/test_hcImageFITS.cpp:517

Project conventions: build `make` (+CUDA) · C++20 · docs `qt` · guards `ifndef` · null `mixed` · indent `mixed` · float alias `hcFloat` · errors `mixed (27 throw, 663 error returns)`

## Structure (5)
- **S01 medium** `src/imageStatistics.h:9` ImageStatistics — rule of five incomplete: user-defined copy_assign/copy_ctor; missing dtor/move_assign/move_ctor — the class owns no resource: remove or `= default` the user-provided ones so copy and move are generated (rule of zero).
- **S07 medium** `src/imageStatistics.h:30` ImageStatistics — two-phase initialisation (initNULL()): objects exist in a not-yet-initialised state and every path must remember to call clear(). Initialise in the constructor's initializer list / default member initializers, free in the destructor (RAII), and drop the public init/clear pair or make it private.
- **S08 low** `src/imageStatistics.h:12` ImageStatistics — 3 fundamental/pointer member(s) without default member initializer (numPixels, mean, stddev): `T x{};` / `T* p = nullptr;` makes every constructor safe by construction.
- **S09 low** `src/imageStatistics.h:12` ImageStatistics — 4 public data member(s) (numPixels, perc, mean, stddev) next to 3 member functions that maintain them: invariants cannot hold. Make them private with accessors — or, if this is a plain value type, say so in the class doc and keep it a struct. *(verify)*
- **S04 low** `src/imageStatistics.h:18` ImageStatistics — copy constructor delegates to operator=: the assignment must then cope with an unconstructed object. Initialise members in the initializer list instead.

## Const-correctness (1)
- **C05 low** `src/imageStatistics.h:32` ImageStatistics — 1 function(s) whose result is the point of calling them lack `[[nodiscard]]` (toString) — e.g. a dropped `bool` from an I/O function is a silent failure.

## Cleanup (2)
- **L08 low** `src/imageStatistics.h:7` imageStatistics.h — 1 typedef(s): `using X = ...;` (L7).
- **L01 info** `src/imageStatistics.cpp:7` imageStatistics.cpp — `using namespace std` at file scope in a source file (acceptable; keep it out of headers).

## Documentation (3)
- **D01 medium** `src/imageStatistics.h:9` ImageStatistics — class ImageStatistics has no Doxygen block: say what it models, its invariants, ownership and thread-safety.
- **D01 medium** `src/imageStatistics.h:17` ImageStatistics — 6/13 public members undocumented: ImageStatistics (L17), ImageStatistics (L18), ImageStatistics (L19), initNULL (L30), toString (L32), dump (L34).
- **D04 low** `src/imageStatistics.h:1` imageStatistics.h — no `\file` block: without it Doxygen documents none of the file's free functions.

Next: `tu.py check` (compiler warnings), `tu.py tidy` (misc-const-correctness for locals, modernize-*), `doxy_check.py` (the real Doxygen warnings), `usages.py` before any signature change.
