# Audit: src/carRotInfo.h + src/carRotInfo.cpp

Score **24** (high 0 · medium 6 · low 12 · info 1) · classes: crInfo, crInfoList, crListElement · public API documented 100% (57/57) · tests: tests/test_carRotInfo.cpp:11

Project conventions: build `make` (+CUDA) · C++20 · docs `qt` · guards `ifndef` · null `mixed` · indent `mixed` · float alias `hcFloat` · errors `mixed (29 throw, 662 error returns)`

## Structure (8)
- **S07 medium** `src/carRotInfo.h:72` crInfo — two-phase initialisation (initNULL(), clear(), init()): objects exist in a not-yet-initialised state and every path must remember to call clear(). Initialise in the constructor's initializer list / default member initializers, free in the destructor (RAII), and drop the public init/clear pair or make it private.
- **S07 medium** `src/carRotInfo.h:118` crInfoList — two-phase initialisation (clear(), initNULL(), init()): objects exist in a not-yet-initialised state and every path must remember to call clear(). Initialise in the constructor's initializer list / default member initializers, free in the destructor (RAII), and drop the public init/clear pair or make it private.
- **S07 medium** `src/carRotInfo.h:227` crListElement — two-phase initialisation (clear(), initNULL(), init()): objects exist in a not-yet-initialised state and every path must remember to call clear(). Initialise in the constructor's initializer list / default member initializers, free in the destructor (RAII), and drop the public init/clear pair or make it private.
- **S09 low** `src/carRotInfo.h:34` crInfo — 3 public data member(s) (CRnum, timeStart, timeStop) next to 6 member functions that maintain them: invariants cannot hold. Make them private with accessors — or, if this is a plain value type, say so in the class doc and keep it a struct. *(verify)*
- **S03 low** `src/carRotInfo.h:50` crInfo — 5 hand-written comparison operators: C++20 `operator<=>` (defaulted, or one three-way function) replaces them.
- **S10 low** `src/carRotInfo.h:101` crInfoList — mutable static data (numCRinList, listCRNum, listJulianDayNum, listJulianDayFrac, dateStart, crNumbers): global state that tests cannot isolate and that needs explicit init/clear calls. Prefer an instance passed in, a function-local static, or `static constexpr` for constants.
- **S09 low** `src/carRotInfo.h:106` crInfoList — 2 public data member(s) (first, last) next to 11 member functions that maintain them: invariants cannot hold. Make them private with accessors — or, if this is a plain value type, say so in the class doc and keep it a struct. *(verify)*
- **S09 low** `src/carRotInfo.h:197` crListElement — 16 public data member(s) (prev, next, WSO_solution, KPVT_solution, MDI_solution, MDIDAILY_solution …) next to 5 member functions that maintain them: invariants cannot hold. Make them private with accessors — or, if this is a plain value type, say so in the class doc and keep it a struct. *(verify)*

## Memory (2)
- **M02 medium** `src/carRotInfo.cpp:151` carRotInfo.cpp — 0 `new` and 1 `delete` expression(s) (L151): each is an ownership decision made by hand — std::vector / std::make_unique / std::array.
- **M09 low** `src/carRotInfo.cpp:111` carRotInfo.cpp — 2 byte-reinterpreting cast(s) for binary I/O (L111, L120): static_assert(std::is_trivially_copyable_v<T>), document the on-disk format and endianness, and version it.

## Const-correctness (5)
- **C01 medium** `src/carRotInfo.h:126` crInfoList — 1 member function(s) look const-correct but are not declared const (verify each): getcrListElement (L126, body reads only).
- **C01 medium** `src/carRotInfo.h:240` crListElement — 1 member function(s) look const-correct but are not declared const (verify each): appendObservatory (L240, body reads only).
- **C05 low** `src/carRotInfo.h:64` crInfo — 2 function(s) whose result is the point of calling them lack `[[nodiscard]]` (exportBinary, importBinary) — e.g. a dropped `bool` from an I/O function is a silent failure.
- **C05 low** `src/carRotInfo.h:134` crInfoList — 2 function(s) whose result is the point of calling them lack `[[nodiscard]]` (appendObservation, initStaticMembers) — e.g. a dropped `bool` from an I/O function is a silent failure.
- **C05 low** `src/carRotInfo.h:240` crListElement — 1 function(s) whose result is the point of calling them lack `[[nodiscard]]` (appendObservatory) — e.g. a dropped `bool` from an I/O function is a silent failure.

## Cleanup (1)
- **L01 info** `src/carRotInfo.cpp:17` carRotInfo.cpp — `using namespace std` at file scope in a source file (acceptable; keep it out of headers).

## Documentation (3)
- **D03 low** `src/carRotInfo.h:42` crInfo — crInfo: \param names ['crNum'] vs signature ['other'].
- **D05 low** `src/carRotInfo.h:194` crListElement — identical brief on several members ('the solutions the pointers view' ×7): say what each one does differently.
- **D03 low** `src/carRotInfo.h:220` crListElement — crListElement: \param names ['carRotNum'] vs signature ['other'].

Next: `tu.py check` (compiler warnings), `tu.py tidy` (misc-const-correctness for locals, modernize-*), `doxy_check.py` (the real Doxygen warnings), `usages.py` before any signature change.
