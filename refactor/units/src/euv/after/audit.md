# Audit: src/euv.h + src/euv.cpp

Score **34** (high 0 · medium 7 · low 20 · info 1) · classes: EUVdata, EUVmapSolution, DEUVdata, EITobservation, EITcontainer · public API documented 100% (58/58) · tests: tests/test_euv.cpp:10

Project conventions: build `make` (+CUDA) · C++20 · docs `qt` · guards `ifndef` · null `mixed` · indent `mixed` · float alias `hcFloat` · errors `mixed (29 throw, 666 error returns)`

## Structure (12)
- **S07 medium** `src/euv.h:53` EUVdata — two-phase initialisation (initNULL(), clear(), init()): objects exist in a not-yet-initialised state and every path must remember to call clear(). Initialise in the constructor's initializer list / default member initializers, free in the destructor (RAII), and drop the public init/clear pair or make it private.
- **S07 medium** `src/euv.h:94` EUVmapSolution — two-phase initialisation (initNULL(), clear(), init()): objects exist in a not-yet-initialised state and every path must remember to call clear(). Initialise in the constructor's initializer list / default member initializers, free in the destructor (RAII), and drop the public init/clear pair or make it private.
- **S07 medium** `src/euv.h:129` DEUVdata — two-phase initialisation (initNULL(), clear(), init()): objects exist in a not-yet-initialised state and every path must remember to call clear(). Initialise in the constructor's initializer list / default member initializers, free in the destructor (RAII), and drop the public init/clear pair or make it private.
- **S07 medium** `src/euv.h:205` EITobservation — two-phase initialisation (initNULL(), clear(), init()): objects exist in a not-yet-initialised state and every path must remember to call clear(). Initialise in the constructor's initializer list / default member initializers, free in the destructor (RAII), and drop the public init/clear pair or make it private.
- **S07 medium** `src/euv.h:258` EITcontainer — two-phase initialisation (initNULL(), clear(), init()): objects exist in a not-yet-initialised state and every path must remember to call clear(). Initialise in the constructor's initializer list / default member initializers, free in the destructor (RAII), and drop the public init/clear pair or make it private.
- **S09 low** `src/euv.h:40` EUVdata — 4 public data member(s) (crNum, data, wavelength, height) next to 4 member functions that maintain them: invariants cannot hold. Make them private with accessors — or, if this is a plain value type, say so in the class doc and keep it a struct. *(verify)*
- **S09 low** `src/euv.h:74` EUVmapSolution — 3 public data member(s) (magmap, solution, euv) next to 3 member functions that maintain them: invariants cannot hold. Make them private with accessors — or, if this is a plain value type, say so in the class doc and keep it a struct. *(verify)*
- **S01 low** `src/euv.h:109` DEUVdata — rule of zero possible: no owning resources, yet dtor are user-defined — `= default` them or remove them (verify they do nothing beyond memberwise copy).
- **S09 low** `src/euv.h:112` DEUVdata — 2 public data member(s) (euv, solutions) next to 7 member functions that maintain them: invariants cannot hold. Make them private with accessors — or, if this is a plain value type, say so in the class doc and keep it a struct. *(verify)*
- **S09 low** `src/euv.h:169` EITobservation — 6 public data member(s) (rotInfo, starSystem, w171, w195, w284, w304) next to 6 member functions that maintain them: invariants cannot hold. Make them private with accessors — or, if this is a plain value type, say so in the class doc and keep it a struct. *(verify)*
- **S03 low** `src/euv.h:195` EITobservation — 5 hand-written comparison operators: C++20 `operator<=>` (defaulted, or one three-way function) replaces them.
- **S09 low** `src/euv.h:242` EITcontainer — 1 public data member(s) (starSystem) next to 8 member functions that maintain them: invariants cannot hold. Make them private with accessors — or, if this is a plain value type, say so in the class doc and keep it a struct. *(verify)*

## Memory (3)
- **M08 low** `src/euv.h:155` DEUVdata — 1 raw pointer parameter(s) in the public API (update(hcCamera3D *cam=nullptr)): document ownership and nullability, or use references / std::span / std::vector&.
- **M08 low** `src/euv.h:213` EITobservation — 1 raw pointer parameter(s) in the public API (init(hcStarSystem *system)): document ownership and nullability, or use references / std::span / std::vector&.
- **M08 low** `src/euv.h:264` EITcontainer — 2 raw pointer parameter(s) in the public API (init(hcStarSystem *system), appendObservedRotations(HelioMagfield *magfield)): document ownership and nullability, or use references / std::span / std::vector&.

## Const-correctness (7)
- **C01 medium** `src/euv.h:129` DEUVdata — 1 member function(s) look const-correct but are not declared const (verify each): initNULL (L129, body reads only).
- **C01 medium** `src/euv.h:258` EITcontainer — 3 member function(s) look const-correct but are not declared const (verify each): initNULL (L258, body reads only), clear (L259, body reads only), setVisibility (L283, body reads only).
- **C05 low** `src/euv.h:60` EUVdata — 1 function(s) whose result is the point of calling them lack `[[nodiscard]]` (init) — e.g. a dropped `bool` from an I/O function is a silent failure.
- **C05 low** `src/euv.h:136` DEUVdata — 2 function(s) whose result is the point of calling them lack `[[nodiscard]]` (init, loadEUV) — e.g. a dropped `bool` from an I/O function is a silent failure.
- **C03 low** `src/euv.h:229` EITobservation — 1 member function(s) use no instance state (footpointAnalysis (L229)): make them static or free functions (verify).
- **C05 low** `src/euv.h:229` EITobservation — 1 function(s) whose result is the point of calling them lack `[[nodiscard]]` (footpointAnalysis) — e.g. a dropped `bool` from an I/O function is a silent failure.
- **C05 low** `src/euv.h:275` EITcontainer — 3 function(s) whose result is the point of calling them lack `[[nodiscard]]` (appendObservation, setVisibility, footpointAnalysis) — e.g. a dropped `bool` from an I/O function is a silent failure.

## Cleanup (6)
- **L06 low** `src/euv.cpp:63` euv.cpp — marker: TODO adjust for different wavelengths
- **L06 low** `src/euv.cpp:116` euv.cpp — marker: TODO: the solution's grid's
- **L06 low** `src/euv.cpp:184` euv.cpp — marker: TODO: the mapping is to be added to the EUV sphere
- **L06 low** `src/euv.cpp:191` euv.cpp — marker: TODO: only the first solution's field lines turn with the sphere
- **L06 low** `src/euv.h:44` euv.h — marker: TODO: each its own)									*/
- **L01 info** `src/euv.cpp:8` euv.cpp — `using namespace std` at file scope in a source file (acceptable; keep it out of headers).

Next: `tu.py check` (compiler warnings), `tu.py tidy` (misc-const-correctness for locals, modernize-*), `doxy_check.py` (the real Doxygen warnings), `usages.py` before any signature change.
