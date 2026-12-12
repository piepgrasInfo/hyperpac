# Audit: src/instrumentsUlysses.h + src/instrumentsUlysses.cpp

Score **14** (high 0 · medium 1 · low 12 · info 1) · classes: ObsULYSSES_SWICS, ObsULYSSES_SWOOPS, ObsULYSSES_VHMFGM, InstULYSSES_SWICS, InstULYSSES_SWOOPS, InstULYSSES_VHMFGM · public API documented 100% (70/70) · tests: tests/test_instrument.cpp:10, tests/test_instrumentsUlysses.cpp:9

Project conventions: build `make` (+CUDA) · C++20 · docs `qt` · guards `ifndef` · null `mixed` · indent `mixed` · float alias `hcFloat` · errors `mixed (29 throw, 673 error returns)`

## Structure (3)
- **S09 low** `src/instrumentsUlysses.h:41` ObsULYSSES_SWICS — 24 public data member(s) (densAlpha, densC6, densO6, densNE8, densMG10, densSI9 …) next to 5 member functions that maintain them: invariants cannot hold. Make them private with accessors — or, if this is a plain value type, say so in the class doc and keep it a struct. *(verify)*
- **S09 low** `src/instrumentsUlysses.h:112` ObsULYSSES_SWOOPS — 8 public data member(s) (pos_HAE, posHG, velRTN, densProt, densAlpha, tempLarge …) next to 6 member functions that maintain them: invariants cannot hold. Make them private with accessors — or, if this is a plain value type, say so in the class doc and keep it a struct. *(verify)*
- **S09 low** `src/instrumentsUlysses.h:166` ObsULYSSES_VHMFGM — 2 public data member(s) (mag, num) next to 4 member functions that maintain them: invariants cannot hold. Make them private with accessors — or, if this is a plain value type, say so in the class doc and keep it a struct. *(verify)*

## Memory (2)
- **M02 medium** `src/instrumentsUlysses.cpp:231` instrumentsUlysses.cpp — 3 `new` and 0 `delete` expression(s) (L231, L359, L492): each is an ownership decision made by hand — std::vector / std::make_unique / std::array.
- **M09 low** `src/instrumentsUlysses.cpp:148` instrumentsUlysses.cpp — 2 byte-reinterpreting cast(s) for binary I/O (L148, L154): static_assert(std::is_trivially_copyable_v<T>), document the on-disk format and endianness, and version it.

## Const-correctness (3)
- **C05 low** `src/instrumentsUlysses.h:86` ObsULYSSES_SWICS — 2 function(s) whose result is the point of calling them lack `[[nodiscard]]` (exportBinary, importBinary) — e.g. a dropped `bool` from an I/O function is a silent failure.
- **C05 low** `src/instrumentsUlysses.h:140` ObsULYSSES_SWOOPS — 2 function(s) whose result is the point of calling them lack `[[nodiscard]]` (exportBinary, importBinary) — e.g. a dropped `bool` from an I/O function is a silent failure.
- **C05 low** `src/instrumentsUlysses.h:190` ObsULYSSES_VHMFGM — 2 function(s) whose result is the point of calling them lack `[[nodiscard]]` (exportBinary, importBinary) — e.g. a dropped `bool` from an I/O function is a silent failure.

## Cleanup (6)
- **L06 low** `src/instrumentsUlysses.cpp:206` instrumentsUlysses.cpp — marker: TODO: the alpha particles' speed stands for the wind's (deferred: the plan)
- **L06 low** `src/instrumentsUlysses.cpp:532` instrumentsUlysses.cpp — marker: TODO: the sample period: 0, the getters
- **L06 low** `src/instrumentsUlysses.cpp:567` instrumentsUlysses.cpp — marker: TODO: the sample period, as SWICS
- **L06 low** `src/instrumentsUlysses.h:35` instrumentsUlysses.h — marker: TODO: it stands for the wind's). Averaging sums every value.
- **L06 low** `src/instrumentsUlysses.h:212` instrumentsUlysses.h — marker: TODO, the plan). Its speed is the
- **L01 info** `src/instrumentsUlysses.cpp:21` instrumentsUlysses.cpp — `using namespace std` at file scope in a source file (acceptable; keep it out of headers).

Next: `tu.py check` (compiler warnings), `tu.py tidy` (misc-const-correctness for locals, modernize-*), `doxy_check.py` (the real Doxygen warnings), `usages.py` before any signature change.
