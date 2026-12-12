# Audit: src/synPhotMagfield.h + src/synPhotMagfield.cpp

Score **7** (high 0 · medium 1 · low 5 · info 1) · classes: SynopticInfo, SynPhotMagfield · public API documented 100% (31/31) · tests: tests/test_DPFSSsolution.cpp:65, tests/test_XuBorovskyCompare.cpp:460, tests/test_euv.cpp:201, tests/test_filenames.cpp:30, tests/test_footpointData.cpp:26, tests/test_pfss.cpp:111, tests/test_pfssSolution.cpp:376, tests/test_pfssSolutionInfo.cpp:39, tests/test_synPhotMagfield.cpp:8

Project conventions: build `make` (+CUDA) · C++20 · docs `qt` · guards `ifndef` · null `nullptr` · indent `mixed` · float alias `hcFloat` · errors `mixed (30 throw, 707 error returns)`

## Structure (3)
- **S07 medium** `src/synPhotMagfield.h:69` SynopticInfo — two-phase initialisation (clear(), init()): objects exist in a not-yet-initialised state and every path must remember to call clear(). Initialise in the constructor's initializer list / default member initializers, free in the destructor (RAII), and drop the public init/clear pair or make it private.
- **S09 low** `src/synPhotMagfield.h:30` SynopticInfo — 4 public data member(s) (instrument, dailyID, sinLatFormat, maxSinLat) next to 5 member functions that maintain them: invariants cannot hold. Make them private with accessors — or, if this is a plain value type, say so in the class doc and keep it a struct. *(verify)*
- **S09 low** `src/synPhotMagfield.h:102` SynPhotMagfield — 1 public data member(s) (synInfo) next to 18 member functions that maintain them: invariants cannot hold. Make them private with accessors — or, if this is a plain value type, say so in the class doc and keep it a struct. *(verify)*

## Memory (1)
- **M09 low** `src/synPhotMagfield.cpp:52` synPhotMagfield.cpp — 11 byte-reinterpreting cast(s) for binary I/O (L52, L54, L55, L56 … (+7)): static_assert(std::is_trivially_copyable_v<T>), document the on-disk format and endianness, and version it.

## Const-correctness (2)
- **C05 low** `src/synPhotMagfield.h:61` SynopticInfo — 2 function(s) whose result is the point of calling them lack `[[nodiscard]]` (exportBinary, importBinary) — e.g. a dropped `bool` from an I/O function is a silent failure.
- **C05 low** `src/synPhotMagfield.h:113` SynPhotMagfield — 15 function(s) whose result is the point of calling them lack `[[nodiscard]]` (load, openKPVT, openWSO, openWSOconverted, openSOHOMDI, openSOHOMDI_DAILY, openNSOGONG, openSDOHMI …) — e.g. a dropped `bool` from an I/O function is a silent failure.

## Cleanup (1)
- **L01 info** `src/synPhotMagfield.cpp:18` synPhotMagfield.cpp — `using namespace std` at file scope in a source file (acceptable; keep it out of headers).

Next: `tu.py check` (compiler warnings), `tu.py tidy` (misc-const-correctness for locals, modernize-*), `doxy_check.py` (the real Doxygen warnings), `usages.py` before any signature change.
