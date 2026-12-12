# Audit: engine/hcTrajectory.h + engine/hcTrajectory.cpp

Score **5** (high 0 · medium 0 · low 5 · info 1) · classes: hcTrajectory, DataPoint, hcDTrajectory · public API documented 100% (34/34) · tests: tests/test_hcTrajectory.cpp:16

Project conventions: build `make` (+CUDA) · C++20 · docs `qt` · guards `ifndef` · null `mixed` · indent `mixed` · float alias `hcFloat` · errors `mixed (24 throw, 639 error returns)`

## Const-correctness (2)
- **C05 low** `engine/hcTrajectory.h:167` hcTrajectory — 2 function(s) whose result is the point of calling them lack `[[nodiscard]]` (save, changeCadance) — e.g. a dropped `bool` from an I/O function is a silent failure.
- **C05 low** `engine/hcTrajectory.h:311` hcDTrajectory — 2 function(s) whose result is the point of calling them lack `[[nodiscard]]` (save, changeCadance) — e.g. a dropped `bool` from an I/O function is a silent failure.

## Cleanup (4)
- **L10 low** `engine/hcTrajectory.cpp:504` hcTrajectory::createFromSpice — 6 parameters: group them in a struct (options object).
- **L07 low** `engine/hcTrajectory.h:25` hcTrajectory.h — unscoped enum: enumerators leak into the enclosing scope and convert to int silently; `enum class`.
- **L10 low** `engine/hcTrajectory.h:153` hcTrajectory::createFromSpice — 6 parameters: group them in a struct (options object).
- **L01 info** `engine/hcTrajectory.cpp:21` hcTrajectory.cpp — `using namespace std` at file scope in a source file (acceptable; keep it out of headers).

Next: `tu.py check` (compiler warnings), `tu.py tidy` (misc-const-correctness for locals, modernize-*), `doxy_check.py` (the real Doxygen warnings), `usages.py` before any signature change.
