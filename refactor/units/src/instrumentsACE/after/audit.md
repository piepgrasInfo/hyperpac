# Audit: src/instrumentsACE.h + src/instrumentsACE.cpp

Score **17** (high 0 · medium 1 · low 15 · info 1) · classes: ObsACE_SWEPAM_full, ObsACE_SWESWI, ObsACE_MAG_4min, InstACE_SWEPAM_full, InstACE_SWESWI, InstACE_MAG_4min, CoutFormat · public API documented 100% (58/58) · tests: tests/test_instrumentsACE.cpp:10

Project conventions: build `make` (+CUDA) · C++20 · docs `qt` · guards `ifndef` · null `mixed` · indent `mixed` · float alias `hcFloat` · errors `mixed (29 throw, 675 error returns)`

## Structure (3)
- **S01 low** `src/instrumentsACE.cpp:22` CoutFormat — rule of zero possible: no owning resources, yet dtor are user-defined — `= default` them or remove them (verify they do nothing beyond memberwise copy).
- **S09 low** `src/instrumentsACE.h:43` ObsACE_SWEPAM_full — 8 public data member(s) (speedProt, ACEepoch, ratioHE4toProt, velProton_GSM, velProton_GSE, velProton_RTN …) next to 5 member functions that maintain them: invariants cannot hold. Make them private with accessors — or, if this is a plain value type, say so in the class doc and keep it a struct. *(verify)*
- **S09 low** `src/instrumentsACE.h:92` ObsACE_SWESWI — 11 public data member(s) (speedProt, ACEepoch, ratioHE4toProt, velProton_GSM, velProton_GSE, velProton_RTN …) next to 6 member functions that maintain them: invariants cannot hold. Make them private with accessors — or, if this is a plain value type, say so in the class doc and keep it a struct. *(verify)*

## Memory (2)
- **M02 medium** `src/instrumentsACE.cpp:297` instrumentsACE.cpp — 3 `new` and 0 `delete` expression(s) (L297, L360, L445): each is an ownership decision made by hand — std::vector / std::make_unique / std::array.
- **M09 low** `src/instrumentsACE.cpp:158` instrumentsACE.cpp — 8 byte-reinterpreting cast(s) for binary I/O (L158, L180, L371, L372 … (+4)): static_assert(std::is_trivially_copyable_v<T>), document the on-disk format and endianness, and version it.

## Const-correctness (5)
- **C08 low** `src/instrumentsACE.cpp:24` CoutFormat — flags returns `const std::ios::fmtflags flags = cout.` by const value: blocks move-from and gains nothing.
- **C08 low** `src/instrumentsACE.cpp:25` CoutFormat — fill returns `const char fill = cout.` by const value: blocks move-from and gains nothing.
- **C05 low** `src/instrumentsACE.h:73` ObsACE_SWEPAM_full — 2 function(s) whose result is the point of calling them lack `[[nodiscard]]` (exportBinary, importBinary) — e.g. a dropped `bool` from an I/O function is a silent failure.
- **C05 low** `src/instrumentsACE.h:126` ObsACE_SWESWI — 2 function(s) whose result is the point of calling them lack `[[nodiscard]]` (exportBinary, importBinary) — e.g. a dropped `bool` from an I/O function is a silent failure.
- **C05 low** `src/instrumentsACE.h:169` ObsACE_MAG_4min — 2 function(s) whose result is the point of calling them lack `[[nodiscard]]` (exportBinary, importBinary) — e.g. a dropped `bool` from an I/O function is a silent failure.

## Cleanup (7)
- **L04 low** `src/instrumentsACE.cpp:24` instrumentsACE.cpp — 7 write(s) to std streams outside dump/print functions (L24, L25, L36, L37, L193, L197 … (+1)): route errors through one logging function or return/throw them; library code should not decide where messages go.
- **L06 low** `src/instrumentsACE.cpp:94` instrumentsACE.cpp — marker: TODO AC1 (deferred: velocity-at-1977.pdf): the velocity is turned before the date is set - at 1977's
- **L06 low** `src/instrumentsACE.cpp:114` instrumentsACE.cpp — marker: TODO AC4, deferred:
- **L06 low** `src/instrumentsACE.cpp:167` instrumentsACE.cpp — marker: TODO AC17 (deferred: epoch-and-cut-records.pdf): the own values are read unchecked
- **L06 low** `src/instrumentsACE.cpp:475` instrumentsACE.cpp — marker: TODO: the sample period: 0,
- **L06 low** `src/instrumentsACE.h:188` instrumentsACE.h — marker: TODO: the getters then take
- **L01 info** `src/instrumentsACE.cpp:13` instrumentsACE.cpp — `using namespace std` at file scope in a source file (acceptable; keep it out of headers).

Next: `tu.py check` (compiler warnings), `tu.py tidy` (misc-const-correctness for locals, modernize-*), `doxy_check.py` (the real Doxygen warnings), `usages.py` before any signature change.
