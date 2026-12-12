# Audit: src/flares.h + src/flares.cpp

Score **5** (high 0 · medium 0 · low 5 · info 0) · classes: Flare, FlareScribble, FlareContainer, Entry · public API documented 100% (26/26) · tests: tests/test_flares.cpp:16

Project conventions: build `make` (+CUDA) · C++20 · docs `qt` · guards `ifndef` · null `mixed` · indent `mixed` · float alias `hcFloat` · errors `mixed (27 throw, 663 error returns)`

## Structure (1)
- **S09 low** `src/flares.h:42` Flare — 6 public data member(s) (timeStart, timeStop, timeMax, pos, type, mag) next to 3 member functions that maintain them: invariants cannot hold. Make them private with accessors — or, if this is a plain value type, say so in the class doc and keep it a struct. *(verify)*

## Cleanup (4)
- **L10 low** `src/flares.cpp:123` Flare::Flare — 6 parameters: group them in a struct (options object).
- **L10 low** `src/flares.cpp:251` FlareContainer::addFlare — 6 parameters: group them in a struct (options object).
- **L10 low** `src/flares.h:58` Flare::Flare — 6 parameters: group them in a struct (options object).
- **L10 low** `src/flares.h:163` FlareContainer::addFlare — 6 parameters: group them in a struct (options object).

Next: `tu.py check` (compiler warnings), `tu.py tidy` (misc-const-correctness for locals, modernize-*), `doxy_check.py` (the real Doxygen warnings), `usages.py` before any signature change.
