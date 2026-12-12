# Audit: src/instrument.h + src/instrument.cpp

Score **47** (high 0 · medium 2 · low 43 · info 1) · classes: Observation, ObservationMagnetometer, ObservationSpeed, ObservationXuBorovsky, ObservationVelocity, ObservationImage, Instrument, InstrumentMagnetometer, InstrumentSpeed, InstrumentVelocity, InstrumentXuBorovsky, Imager, Download, CoutFormat, LOSview · public API documented 100% (117/117) · tests: tests/test_hcSpacecraft.cpp:13, tests/test_instrument.cpp:9

Project conventions: build `make` (+CUDA) · C++20 · docs `qt` · guards `ifndef` · null `mixed` · indent `mixed` · float alias `hcFloat` · errors `mixed (29 throw, 672 error returns)`

## Structure (18)
- **S01 medium** `src/instrument.h:337` Instrument — rule of five incomplete: user-defined copy_assign/copy_ctor; missing move_assign/move_ctor — the class owns no resource: remove or `= default` the user-provided ones so copy and move are generated (rule of zero).
- **S01 low** `src/instrument.cpp:60` CoutFormat — rule of zero possible: no owning resources, yet dtor are user-defined — `= default` them or remove them (verify they do nothing beyond memberwise copy).
- **S09 low** `src/instrument.h:54` Observation — 2 public data member(s) (date, instrument) next to 5 member functions that maintain them: invariants cannot hold. Make them private with accessors — or, if this is a plain value type, say so in the class doc and keep it a struct. *(verify)*
- **S09 low** `src/instrument.h:114` ObservationMagnetometer — 1 public data member(s) (B) next to 5 member functions that maintain them: invariants cannot hold. Make them private with accessors — or, if this is a plain value type, say so in the class doc and keep it a struct. *(verify)*
- **S06 low** `src/instrument.h:134` ObservationMagnetometer — 1 virtual function(s) in a derived class without `override` (getB): verify which ones override a base member and mark them.
- **S09 low** `src/instrument.h:158` ObservationSpeed — 1 public data member(s) (speed) next to 5 member functions that maintain them: invariants cannot hold. Make them private with accessors — or, if this is a plain value type, say so in the class doc and keep it a struct. *(verify)*
- **S06 low** `src/instrument.h:182` ObservationSpeed — 1 virtual function(s) in a derived class without `override` (getSpeed): verify which ones override a base member and mark them.
- **S09 low** `src/instrument.h:202` ObservationXuBorovsky — 2 public data member(s) (densProton, tempProton) next to 6 member functions that maintain them: invariants cannot hold. Make them private with accessors — or, if this is a plain value type, say so in the class doc and keep it a struct. *(verify)*
- **S06 low** `src/instrument.h:223` ObservationXuBorovsky — 2 virtual function(s) in a derived class without `override` (getDensity, getTemperature): verify which ones override a base member and mark them.
- **S09 low** `src/instrument.h:246` ObservationVelocity — 1 public data member(s) (velocity) next to 6 member functions that maintain them: invariants cannot hold. Make them private with accessors — or, if this is a plain value type, say so in the class doc and keep it a struct. *(verify)*
- **S06 low** `src/instrument.h:267` ObservationVelocity — 1 virtual function(s) in a derived class without `override` (getVelocity): verify which ones override a base member and mark them.
- **S09 low** `src/instrument.h:291` ObservationImage — 1 public data member(s) (filename) next to 3 member functions that maintain them: invariants cannot hold. Make them private with accessors — or, if this is a plain value type, say so in the class doc and keep it a struct. *(verify)*
- **S09 low** `src/instrument.h:340` Instrument — 6 public data member(s) (id, samplePeriod, observationFiles, directory, observations, spacecraft) next to 10 member functions that maintain them: invariants cannot hold. Make them private with accessors — or, if this is a plain value type, say so in the class doc and keep it a struct. *(verify)*
- **S06 low** `src/instrument.h:449` InstrumentMagnetometer — 1 virtual function(s) in a derived class without `override` (getB): verify which ones override a base member and mark them.
- **S06 low** `src/instrument.h:475` InstrumentSpeed — 1 virtual function(s) in a derived class without `override` (getSpeed): verify which ones override a base member and mark them.
- **S06 low** `src/instrument.h:500` InstrumentVelocity — 1 virtual function(s) in a derived class without `override` (getVelocity): verify which ones override a base member and mark them.
- **S06 low** `src/instrument.h:519` InstrumentXuBorovsky — 2 virtual function(s) in a derived class without `override` (getDensity, getTemperature): verify which ones override a base member and mark them.
- **S09 low** `src/instrument.h:552` Imager — 1 public data member(s) (fov) next to 10 member functions that maintain them: invariants cannot hold. Make them private with accessors — or, if this is a plain value type, say so in the class doc and keep it a struct. *(verify)*

## Memory (4)
- **M02 medium** `src/instrument.cpp:134` instrument.cpp — 6 `new` and 0 `delete` expression(s) (L134, L201, L265, L340, L422, L502): each is an ownership decision made by hand — std::vector / std::make_unique / std::array.
- **M09 low** `src/instrument.cpp:149` instrument.cpp — 18 byte-reinterpreting cast(s) for binary I/O (L149, L157, L277, L291 … (+14)): static_assert(std::is_trivially_copyable_v<T>), document the on-disk format and endianness, and version it.
- **M08 low** `src/instrument.h:367` Instrument — 2 raw pointer parameter(s) in the public API (init(hcSpacecraft *mount), importBinary(hcSpacecraft *mount)): document ownership and nullability, or use references / std::span / std::vector&.
- **M08 low** `src/instrument.h:568` Imager — 1 raw pointer parameter(s) in the public API (init(hcSpacecraft *mount)): document ownership and nullability, or use references / std::span / std::vector&.

## Const-correctness (10)
- **C08 low** `src/instrument.cpp:62` CoutFormat — flags returns `const std::ios::fmtflags flags = cout.` by const value: blocks move-from and gains nothing.
- **C08 low** `src/instrument.cpp:63` CoutFormat — fill returns `const char fill = cout.` by const value: blocks move-from and gains nothing.
- **C05 low** `src/instrument.h:93` Observation — 2 function(s) whose result is the point of calling them lack `[[nodiscard]]` (exportBinary, importBinary) — e.g. a dropped `bool` from an I/O function is a silent failure.
- **C05 low** `src/instrument.h:137` ObservationMagnetometer — 2 function(s) whose result is the point of calling them lack `[[nodiscard]]` (exportBinary, importBinary) — e.g. a dropped `bool` from an I/O function is a silent failure.
- **C05 low** `src/instrument.h:185` ObservationSpeed — 2 function(s) whose result is the point of calling them lack `[[nodiscard]]` (exportBinary, importBinary) — e.g. a dropped `bool` from an I/O function is a silent failure.
- **C05 low** `src/instrument.h:229` ObservationXuBorovsky — 2 function(s) whose result is the point of calling them lack `[[nodiscard]]` (exportBinary, importBinary) — e.g. a dropped `bool` from an I/O function is a silent failure.
- **C05 low** `src/instrument.h:273` ObservationVelocity — 2 function(s) whose result is the point of calling them lack `[[nodiscard]]` (exportBinary, importBinary) — e.g. a dropped `bool` from an I/O function is a silent failure.
- **C02 low** `src/instrument.h:298` ObservationImage — 1 class-type parameter(s) passed by value (ObservationImage(std::string file)): `const T&` unless the function stores/moves it (verify: enums are fine by value).
- **C05 low** `src/instrument.h:396` Instrument — 4 function(s) whose result is the point of calling them lack `[[nodiscard]]` (loadObservations, exportBinary, importBinary, resample) — e.g. a dropped `bool` from an I/O function is a silent failure.
- **C05 low** `src/instrument.h:581` Imager — 5 function(s) whose result is the point of calling them lack `[[nodiscard]]` (renameObservations, createConfigFile, drawImage, drawMagneticLOS, drawMagneticLOS_MP) — e.g. a dropped `bool` from an I/O function is a silent failure.

## Cleanup (13)
- **L04 low** `src/instrument.cpp:62` instrument.cpp — 7 write(s) to std streams outside dump/print functions (L62, L63, L74, L75, L1513, L1530 … (+1)): route errors through one logging function or return/throw them; library code should not decide where messages go.
- **L06 low** `src/instrument.cpp:1020` instrument.cpp — marker: TODO") (IN9)
- **L06 low** `src/instrument.cpp:1154` instrument.cpp — marker: TODO: let the user decide, how far off the image is allowed to be
- **L05 low** `src/instrument.cpp:1195` instrument.cpp — commented-out code L1195–L1197: delete it (git remembers).
- **L10 low** `src/instrument.cpp:1199` Imager::drawMagneticLOS — 7 parameters: group them in a struct (options object).
- **L06 low** `src/instrument.cpp:1253` instrument.cpp — marker: TODO: elliptical grids, as magneticLOSpixel
- **L10 low** `src/instrument.cpp:1268` Imager::drawMagneticLOS_MP — 7 parameters: group them in a struct (options object).
- **L05 low** `src/instrument.cpp:1385` instrument.cpp — commented-out code L1385–L1388: delete it (git remembers).
- **L10 low** `src/instrument.h:630` Imager::drawImage — 7 parameters: group them in a struct (options object).
- **L10 low** `src/instrument.h:646` Imager::drawMagneticLOS — 7 parameters: group them in a struct (options object).
- **L10 low** `src/instrument.h:663` Imager::drawMagneticLOS_MP — 7 parameters: group them in a struct (options object).
- **L10 low** `src/instrument.h:669` Imager::drawImage — 7 parameters: group them in a struct (options object).
- **L01 info** `src/instrument.cpp:21` instrument.cpp — `using namespace std` at file scope in a source file (acceptable; keep it out of headers).

## Documentation (1)
- **D03 low** `src/instrument.h:62` Observation — Observation: \param names ['when', 'which'] vs signature ['other'].

Next: `tu.py check` (compiler warnings), `tu.py tidy` (misc-const-correctness for locals, modernize-*), `doxy_check.py` (the real Doxygen warnings), `usages.py` before any signature change.
