# Audit: engine/hcTime.h + engine/hcTime.cpp

Score **23** (high 1 · medium 0 · low 18 · info 4) · classes: hcJulianDate, hcDate · public API documented 100% (60/60) · tests: tests/test_hcTime.cpp:28

Project conventions: build `make` (+CUDA) · C++20 · docs `qt` · guards `ifndef` · null `NULL` · indent `mixed` · float alias `hcFloat` · errors `mixed (10 throw, 540 error returns)`

## Structure (1)
- **S09 low** `engine/hcTime.h:139` hcDate — 15 public data member(s) (calendarID, timeStandard, absoluteTime, equTTtime, timeSinceJ2000, year …) next to 33 member functions that maintain them: invariants cannot hold. Make them private with accessors — or, if this is a plain value type, say so in the class doc and keep it a struct. *(verify)*

## Memory (3)
- **M07 low** `engine/hcTime.cpp:119` hcTime.cpp — 2 fixed char buffer(s) (L119, L120): std::string / std::array<char, N>.
- **M09 low** `engine/hcTime.cpp:919` hcTime.cpp — 6 byte-reinterpreting cast(s) for binary I/O (L919, L920, L921, L929 … (+2)): static_assert(std::is_trivially_copyable_v<T>), document the on-disk format and endianness, and version it.
- **M05 low** `engine/hcTime.cpp:1053` hcTime.cpp — 2 C-style cast(s) (L1053, L1058): static_cast / narrowing made visible; a cast in numeric code often hides a type choice. *(verify)*

## Const-correctness (1)
- **C05 low** `engine/hcTime.h:242` hcDate — 4 function(s) whose result is the point of calling them lack `[[nodiscard]]` (setFromTimeStamp, set, set, setSubSecond) — e.g. a dropped `bool` from an I/O function is a silent failure.

## Cleanup (18)
- **L01 high** `engine/hcTime.h:8` hcTime.h — `using namespace std` in a header leaks into every includer.
- **L04 low** `engine/hcTime.cpp:115` hcTime.cpp — 2 write(s) to std streams outside dump/print functions (L115, L148): route errors through one logging function or return/throw them; library code should not decide where messages go.
- **L10 low** `engine/hcTime.cpp:250` hcDate::hcDate — 8 parameters: group them in a struct (options object).
- **L10 low** `engine/hcTime.cpp:256` hcDate::hcDate — 7 parameters: group them in a struct (options object).
- **L10 low** `engine/hcTime.cpp:345` hcDate::set — 7 parameters: group them in a struct (options object).
- **L10 low** `engine/hcTime.cpp:408` hcDate::set — 8 parameters: group them in a struct (options object).
- **L06 low** `engine/hcTime.cpp:706` hcTime.cpp — marker: TODO: is this the starting point or 1854-01-01 ?
- **L05 low** `engine/hcTime.cpp:894` hcTime.cpp — commented-out code L894–L895: delete it (git remembers).
- **L07 low** `engine/hcTime.h:31` hcTime.h — unscoped enum: enumerators leak into the enclosing scope and convert to int silently; `enum class`.
- **L07 low** `engine/hcTime.h:44` hcTime.h — unscoped enum: enumerators leak into the enclosing scope and convert to int silently; `enum class`.
- **L10 low** `engine/hcTime.h:174` hcDate::hcDate — 8 parameters: group them in a struct (options object).
- **L10 low** `engine/hcTime.h:186` hcDate::hcDate — 7 parameters: group them in a struct (options object).
- **L10 low** `engine/hcTime.h:254` hcDate::set — 7 parameters: group them in a struct (options object).
- **L10 low** `engine/hcTime.h:268` hcDate::set — 8 parameters: group them in a struct (options object).
- **L01 info** `engine/hcTime.cpp:16` hcTime.cpp — `using namespace boost` at file scope in a source file (acceptable; keep it out of headers).
- **L01 info** `engine/hcTime.cpp:17` hcTime.cpp — `using namespace boost::gregorian` at file scope in a source file (acceptable; keep it out of headers).
- **L01 info** `engine/hcTime.cpp:18` hcTime.cpp — `using namespace boost::posix_time` at file scope in a source file (acceptable; keep it out of headers).
- **L01 info** `engine/hcTime.cpp:19` hcTime.cpp — `using namespace std` at file scope in a source file (acceptable; keep it out of headers).

Next: `tu.py check` (compiler warnings), `tu.py tidy` (misc-const-correctness for locals, modernize-*), `doxy_check.py` (the real Doxygen warnings), `usages.py` before any signature change.
