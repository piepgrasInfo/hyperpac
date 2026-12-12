# Audit: src/instrumentsSTEREO.h + src/instrumentsSTEREO.cpp

Score **19** (high 0 · medium 1 · low 17 · info 1) · classes: ObsSTEREO_PLASTIC_1min, ObsSTEREO_MAG_1min, InstSTEREO_PLASTIC_1min, InstSTEREO_MAG_1min, CoutFormat · public API documented 100% (27/27) · tests: tests/test_instrumentsSTEREO.cpp:10

Project conventions: build `make` (+CUDA) · C++20 · docs `qt` · guards `ifndef` · null `mixed` · indent `mixed` · float alias `hcFloat` · errors `mixed (29 throw, 676 error returns)`

## Structure (3)
- **S01 low** `src/instrumentsSTEREO.cpp:22` CoutFormat — rule of zero possible: no owning resources, yet dtor are user-defined — `= default` them or remove them (verify they do nothing beyond memberwise copy).
- **S09 low** `src/instrumentsSTEREO.h:34` ObsSTEREO_PLASTIC_1min — 1 public data member(s) (pos_HAE) next to 5 member functions that maintain them: invariants cannot hold. Make them private with accessors — or, if this is a plain value type, say so in the class doc and keep it a struct. *(verify)*
- **S09 low** `src/instrumentsSTEREO.h:110` ObsSTEREO_MAG_1min — 2 public data member(s) (b_abs, pos_HAE) next to 4 member functions that maintain them: invariants cannot hold. Make them private with accessors — or, if this is a plain value type, say so in the class doc and keep it a struct. *(verify)*

## Memory (2)
- **M02 medium** `src/instrumentsSTEREO.cpp:153` instrumentsSTEREO.cpp — 2 `new` and 0 `delete` expression(s) (L153, L428): each is an ownership decision made by hand — std::vector / std::make_unique / std::array.
- **M09 low** `src/instrumentsSTEREO.cpp:435` instrumentsSTEREO.cpp — 2 byte-reinterpreting cast(s) for binary I/O (L435, L452): static_assert(std::is_trivially_copyable_v<T>), document the on-disk format and endianness, and version it.

## Const-correctness (4)
- **C08 low** `src/instrumentsSTEREO.cpp:24` CoutFormat — flags returns `const std::ios::fmtflags flags = cout.` by const value: blocks move-from and gains nothing.
- **C08 low** `src/instrumentsSTEREO.cpp:25` CoutFormat — fill returns `const char fill = cout.` by const value: blocks move-from and gains nothing.
- **C05 low** `src/instrumentsSTEREO.h:56` ObsSTEREO_PLASTIC_1min — 2 function(s) whose result is the point of calling them lack `[[nodiscard]]` (exportBinary, importBinary) — e.g. a dropped `bool` from an I/O function is a silent failure.
- **C05 low** `src/instrumentsSTEREO.h:130` ObsSTEREO_MAG_1min — 2 function(s) whose result is the point of calling them lack `[[nodiscard]]` (exportBinary, importBinary) — e.g. a dropped `bool` from an I/O function is a silent failure.

## Cleanup (10)
- **L04 low** `src/instrumentsSTEREO.cpp:24` instrumentsSTEREO.cpp — 4 write(s) to std streams outside dump/print functions (L24, L25, L36, L37): route errors through one logging function or return/throw them; library code should not decide where messages go.
- **L06 low** `src/instrumentsSTEREO.cpp:94` instrumentsSTEREO.cpp — marker: TODO ST11 (deferred: short-lines-and-bad-times.pdf): the check cannot fail - strParser gives "\n" pa
- **L06 low** `src/instrumentsSTEREO.cpp:129` instrumentsSTEREO.cpp — marker: TODO ST2 (deferred: averages-with-gaps.pdf): plain sums - a missing value counts as 0
- **L06 low** `src/instrumentsSTEREO.cpp:179` instrumentsSTEREO.cpp — marker: TODO ST13 (deferred: cut-records.pdf): the own values are read unchecked
- **L05 low** `src/instrumentsSTEREO.cpp:246` instrumentsSTEREO.cpp — commented-out code L246–L247: delete it (git remembers).
- **L06 low** `src/instrumentsSTEREO.cpp:373` instrumentsSTEREO.cpp — marker: TODO ST11 (deferred: short-lines-and-bad-times.pdf): the check cannot fail, and it asks for field 14
- **L06 low** `src/instrumentsSTEREO.cpp:408` instrumentsSTEREO.cpp — marker: TODO ST5 (deferred: averages-with-gaps.pdf): plain sums - a missing value counts as 0
- **L06 low** `src/instrumentsSTEREO.cpp:449` instrumentsSTEREO.cpp — marker: TODO ST13 (deferred: cut-records.pdf): the own values are read unchecked
- **L06 low** `src/instrumentsSTEREO.cpp:790` instrumentsSTEREO.cpp — marker: TODO ST6 (deferred: short-lines-and-bad-times.pdf): one bad time ends the whole load
- **L01 info** `src/instrumentsSTEREO.cpp:13` instrumentsSTEREO.cpp — `using namespace std` at file scope in a source file (acceptable; keep it out of headers).

Next: `tu.py check` (compiler warnings), `tu.py tidy` (misc-const-correctness for locals, modernize-*), `doxy_check.py` (the real Doxygen warnings), `usages.py` before any signature change.
