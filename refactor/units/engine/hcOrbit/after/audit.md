# Audit: engine/hcOrbit.h + engine/hcOrbit.cpp

Score **4** (high 0 · medium 0 · low 4 · info 0) · classes: hcOrbit, hcObliquity · public API documented 100% (31/31) · tests: tests/test_hcOrbit.cpp:13

Project conventions: build `make` (+CUDA) · C++20 · docs `qt` · guards `ifndef` · null `mixed` · indent `mixed` · float alias `hcFloat` · errors `mixed (24 throw, 639 error returns)`

## Structure (2)
- **S09 low** `engine/hcOrbit.h:38` hcOrbit — 13 public data member(s) (epoch, sma0, ecc0, inc0, mlong0, w0 …) next to 7 member functions that maintain them: invariants cannot hold. Make them private with accessors — or, if this is a plain value type, say so in the class doc and keep it a struct. *(verify)*
- **S09 low** `engine/hcOrbit.h:134` hcObliquity — 5 public data member(s) (angle, rasc, decl, phi0, rotperiod) next to 4 member functions that maintain them: invariants cannot hold. Make them private with accessors — or, if this is a plain value type, say so in the class doc and keep it a struct. *(verify)*

## Cleanup (2)
- **L10 low** `engine/hcOrbit.cpp:40` hcOrbit::hcOrbit — 13 parameters: group them in a struct (options object).
- **L10 low** `engine/hcOrbit.h:71` hcOrbit::hcOrbit — 13 parameters: group them in a struct (options object).

Next: `tu.py check` (compiler warnings), `tu.py tidy` (misc-const-correctness for locals, modernize-*), `doxy_check.py` (the real Doxygen warnings), `usages.py` before any signature change.
