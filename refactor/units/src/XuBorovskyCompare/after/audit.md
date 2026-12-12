# Audit: src/XuBorovskyCompare.h + src/XuBorovskyCompare.cpp

Score **37** (high 1 · medium 3 · low 26 · info 1) · classes: MagfieldInsituCompareSample, XuBorovskySample, MagfieldInsituCompare, XuBorovskyCompare, CrossValidation · public API documented 100% (83/83) · tests: tests/test_XuBorovskyCompare.cpp:11

Project conventions: build `make` (+CUDA) · C++20 · docs `qt` · guards `ifndef` · null `mixed` · indent `mixed` · float alias `hcFloat` · errors `mixed (29 throw, 674 error returns)`

## Structure (8)
- **S01 medium** `src/XuBorovskyCompare.h:127` MagfieldInsituCompare — rule of five incomplete: user-defined copy_assign/copy_ctor; missing dtor/move_assign/move_ctor (no move operations: every return/insert copies the owned buffers) — prefer the rule of zero (std::vector/unique_ptr members, then `= default` or nothing); otherwise declare all five.
- **S01 medium** `src/XuBorovskyCompare.h:212` XuBorovskyCompare — rule of five incomplete: user-defined copy_assign/copy_ctor; missing dtor/move_assign/move_ctor — the class owns no resource: remove or `= default` the user-provided ones so copy and move are generated (rule of zero).
- **S09 low** `src/XuBorovskyCompare.h:43` MagfieldInsituCompareSample — 3 public data member(s) (magFoot, magInsitu, speed) next to 3 member functions that maintain them: invariants cannot hold. Make them private with accessors — or, if this is a plain value type, say so in the class doc and keep it a struct. *(verify)*
- **S09 low** `src/XuBorovskyCompare.h:90` XuBorovskySample — 3 public data member(s) (density, temperature, CRnum) next to 2 member functions that maintain them: invariants cannot hold. Make them private with accessors — or, if this is a plain value type, say so in the class doc and keep it a struct. *(verify)*
- **S09 low** `src/XuBorovskyCompare.h:130` MagfieldInsituCompare — 19 public data member(s) (instMag, instSpeed, samplePeriod, method, ellipticity, sourceSurfaceRadius …) next to 4 member functions that maintain them: invariants cannot hold. Make them private with accessors — or, if this is a plain value type, say so in the class doc and keep it a struct. *(verify)*
- **S04 low** `src/XuBorovskyCompare.h:182` MagfieldInsituCompare — copy assignment is hand-written over owning pointers: copy-and-swap (or value members) gives the strong exception guarantee for free.
- **S09 low** `src/XuBorovskyCompare.h:215` XuBorovskyCompare — 30 public data member(s) (valid, instMag, instXB, samplePeriod, method, ellipticity …) next to 5 member functions that maintain them: invariants cannot hold. Make them private with accessors — or, if this is a plain value type, say so in the class doc and keep it a struct. *(verify)*
- **S04 low** `src/XuBorovskyCompare.h:266` XuBorovskyCompare — copy constructor delegates to operator=: the assignment must then cope with an unconstructed object. Initialise members in the initializer list instead.

## Memory (2)
- **M01 high** `src/XuBorovskyCompare.h:148` MagfieldInsituCompare — owning raw pointer member(s): binUpperBounds (hcFloat *), numAvailableSamples (uint *), numCorrPolarity (uint *), numFalsePolarity (uint *), bins (hcSortedListStorage<MagfieldInsituCompareSample> *). Replace with std::vector / std::array / std::unique_ptr so copy, move and destruction are generated correctly.
- **M02 medium** `src/XuBorovskyCompare.cpp:214` XuBorovskyCompare.cpp — 6 `new` and 5 `delete` expression(s) (L214, L215, L216, L217, L218, L1112 … (+5)): each is an ownership decision made by hand — std::vector / std::make_unique / std::array.

## Cleanup (18)
- **L10 low** `src/XuBorovskyCompare.cpp:94` XuBorovskySample::XuBorovskySample — 7 parameters: group them in a struct (options object).
- **L10 low** `src/XuBorovskyCompare.cpp:151` MagfieldInsituCompare::MagfieldInsituCompare — 14 parameters: group them in a struct (options object).
- **L10 low** `src/XuBorovskyCompare.cpp:373` XuBorovskyCompare::XuBorovskyCompare — 14 parameters: group them in a struct (options object).
- **L09 low** `src/XuBorovskyCompare.cpp:518` XuBorovskyCompare::dump — 159-line function.
- **L04 low** `src/XuBorovskyCompare.cpp:707` XuBorovskyCompare.cpp — 38 write(s) to std streams outside dump/print functions (L707, L752, L806, L858, L887, L946 … (+32)): route errors through one logging function or return/throw them; library code should not decide where messages go.
- **L06 low** `src/XuBorovskyCompare.cpp:883` XuBorovskyCompare.cpp — marker: TODO: Threaded: optimize here, loading the same rotation for different threads is expensive)
- **L05 low** `src/XuBorovskyCompare.cpp:896` XuBorovskyCompare.cpp — commented-out code L896–L902: delete it (git remembers).
- **L05 low** `src/XuBorovskyCompare.cpp:952` XuBorovskyCompare.cpp — commented-out code L952–L953: delete it (git remembers).
- **L06 low** `src/XuBorovskyCompare.cpp:1103` XuBorovskyCompare.cpp — marker: TODO: creating moving average...\n";
- **L06 low** `src/XuBorovskyCompare.cpp:1154` XuBorovskyCompare.cpp — marker: TODO function parameter
- **L10 low** `src/XuBorovskyCompare.h:42` MagfieldInsituCompareSample::hcDate — 6 parameters: group them in a struct (options object).
- **L10 low** `src/XuBorovskyCompare.h:103` XuBorovskySample::XuBorovskySample — 7 parameters: group them in a struct (options object).
- **L10 low** `src/XuBorovskyCompare.h:132` MagfieldInsituCompare::hcDate — 6 parameters: group them in a struct (options object).
- **L10 low** `src/XuBorovskyCompare.h:133` MagfieldInsituCompare::hcDate — 6 parameters: group them in a struct (options object).
- **L10 low** `src/XuBorovskyCompare.h:171` MagfieldInsituCompare::MagfieldInsituCompare — 14 parameters: group them in a struct (options object).
- **L10 low** `src/XuBorovskyCompare.h:218` XuBorovskyCompare::hcDate — 6 parameters: group them in a struct (options object).
- **L10 low** `src/XuBorovskyCompare.h:219` XuBorovskyCompare::hcDate — 6 parameters: group them in a struct (options object).
- **L01 info** `src/XuBorovskyCompare.cpp:26` XuBorovskyCompare.cpp — `using namespace std` at file scope in a source file (acceptable; keep it out of headers).

## Documentation (3)
- **D03 low** `src/XuBorovskyCompare.h:59` MagfieldInsituCompareSample — ~MagfieldInsituCompareSample: \param names ['other'] vs signature [].
- **D05 low** `src/XuBorovskyCompare.h:212` XuBorovskyCompare — identical brief on several members ('a compare of a period's rotations' ×10): say what each one does differently.
- **D03 low** `src/XuBorovskyCompare.h:260` XuBorovskyCompare — XuBorovskyCompare: \param names ['ell', 'excluded', 'latitudes', 'longitudes', 'magnetometer', 'model', 'order', 'periodEnd', 'periodStart', 'plasma', 'rotations', 'shells', 'ssRadius', 'streamList'] vs signature ['excluded', 'magnetometer', 'periodEnd', 'periodStart', 'plasma'].

Next: `tu.py check` (compiler warnings), `tu.py tidy` (misc-const-correctness for locals, modernize-*), `doxy_check.py` (the real Doxygen warnings), `usages.py` before any signature change.
