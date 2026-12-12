# Audit: engine/hcTime.h + engine/hcTime.cpp

Score **56** (high 1 · medium 9 · low 33 · info 4) · classes: hcDate · public API documented 66% (45/68) · tests: tests/test_hcTime.cpp:19

Project conventions: build `make` (+CUDA) · C++20 · docs `qt` · guards `ifndef` · null `NULL` · indent `mixed` · float alias `hcFloat` · errors `mixed (9 throw, 532 error returns)`

## Structure (8)
- **S01 medium** `engine/hcTime.h:28` hcDate — rule of five incomplete: user-defined copy_assign/copy_ctor; missing dtor/move_assign/move_ctor — the class owns no resource: remove or `= default` the user-provided ones so copy and move are generated (rule of zero).
- **S02 medium** `engine/hcTime.h:70` hcDate — constructor `hcDate(double year, hcTimeStandard timeID = HC_TT, hcCalendarID calendarID = HC_GREGORIAN)` is callable with one argument and not `explicit`: `hcDate x = year;` compiles silently.
- **S02 medium** `engine/hcTime.h:72` hcDate — constructor `hcDate(string timestamp)` is callable with one argument and not `explicit`: `hcDate x = timestamp;` compiles silently.
- **S07 medium** `engine/hcTime.h:74` hcDate — two-phase initialisation (initNULL()): objects exist in a not-yet-initialised state and every path must remember to call clear(). Initialise in the constructor's initializer list / default member initializers, free in the destructor (RAII), and drop the public init/clear pair or make it private.
- **S09 low** `engine/hcTime.h:45` hcDate — 15 public data member(s) (calendarID, timeStandard, absoluteTime, equTTtime, timeSinceJ2000, year …) next to 37 member functions that maintain them: invariants cannot hold. Make them private with accessors — or, if this is a plain value type, say so in the class doc and keep it a struct. *(verify)*
- **S08 low** `engine/hcTime.h:52` hcDate — 10 fundamental/pointer member(s) without default member initializer (year, doy, month, dom, hour, minute, second, millisec …): `T x{};` / `T* p = nullptr;` makes every constructor safe by construction.
- **S04 low** `engine/hcTime.h:65` hcDate — copy constructor delegates to operator=: the assignment must then cope with an unconstructed object. Initialise members in the initializer list instead.
- **S03 low** `engine/hcTime.h:84` hcDate — 5 hand-written comparison operators: C++20 `operator<=>` (defaulted, or one three-way function) replaces them.

## Memory (3)
- **M05 medium** `engine/hcTime.cpp:115` hcTime.cpp — 8 C-style cast(s) (L115, L141, L217, L734 … (+4)): static_cast / narrowing made visible; a cast in numeric code often hides a type choice. *(verify)*
- **M07 low** `engine/hcTime.cpp:38` hcTime.cpp — 2 fixed char buffer(s) (L38, L39): std::string / std::array<char, N>.
- **M09 low** `engine/hcTime.cpp:972` hcTime.cpp — 6 byte-reinterpreting cast(s) for binary I/O (L972, L973, L974, L981 … (+2)): static_assert(std::is_trivially_copyable_v<T>), document the on-disk format and endianness, and version it.

## Const-correctness (3)
- **C01 medium** `engine/hcTime.h:125` hcDate — 5 member function(s) look const-correct but are not declared const (verify each): financeGetDayCountSince (L125, body reads only), getCarringtonRotStartDate (L149, body reads only), getCarringtonRotEndDate (L152, body reads only), exportBinary (L175, body reads only), str (L179, by name; no body found).
- **C05 low** `engine/hcTime.h:42` hcDate — 15 function(s) whose result is the point of calling them lack `[[nodiscard]]` (isLeapYear, setFromTimeStamp, set, getUnixTime, getCarringtonLongitude, getCarringtonTime, getTOD, getCarringtonRotationNum …) — e.g. a dropped `bool` from an I/O function is a silent failure.
- **C02 low** `engine/hcTime.h:72` hcDate — 1 class-type parameter(s) passed by value (hcDate(string timestamp)): `const T&` unless the function stores/moves it (verify: enums are fine by value).

## Cleanup (29)
- **L01 high** `engine/hcTime.h:7` hcTime.h — `using namespace std` in a header leaks into every includer.
- **L03 low** `engine/hcTime.cpp:5` hcTime.cpp — 2 C / quoted standard header include(s) (L5, L6): `<cstdio>`, `<cmath>` … in angle brackets.
- **L04 low** `engine/hcTime.cpp:34` hcTime.cpp — 14 write(s) to std streams outside dump/print functions (L34, L67, L342, L349, L382, L389 … (+8)): route errors through one logging function or return/throw them; library code should not decide where messages go.
- **L05 low** `engine/hcTime.cpp:180` hcTime.cpp — commented-out code L180–L181: delete it (git remembers).
- **L10 low** `engine/hcTime.cpp:197` hcDate::hcDate — 8 parameters: group them in a struct (options object).
- **L10 low** `engine/hcTime.cpp:204` hcDate::hcDate — 7 parameters: group them in a struct (options object).
- **L10 low** `engine/hcTime.cpp:337` hcDate::set — 7 parameters: group them in a struct (options object).
- **L10 low** `engine/hcTime.cpp:398` hcDate::set — 8 parameters: group them in a struct (options object).
- **L06 low** `engine/hcTime.cpp:730` hcTime.cpp — marker: TODO: is this the starting point or 1854-01-01 ?
- **L05 low** `engine/hcTime.cpp:956` hcTime.cpp — commented-out code L956–L957: delete it (git remembers).
- **L05 low** `engine/hcTime.cpp:1044` hcTime.cpp — commented-out code L1044–L1045: delete it (git remembers).
- **L06 low** `engine/hcTime.h:10` hcTime.h — marker: TODO THIS BREAKS THE ENTIRE TIME MODULE
- **L08 low** `engine/hcTime.h:11` hcTime.h — 3 typedef(s): `using X = ...;` (L11, L13, L15).
- **L07 low** `engine/hcTime.h:17` hcTime.h — unscoped enum: enumerators leak into the enclosing scope and convert to int silently; `enum class`.
- **L07 low** `engine/hcTime.h:18` hcTime.h — unscoped enum: enumerators leak into the enclosing scope and convert to int silently; `enum class`.
- **L07 low** `engine/hcTime.h:20` hcTime.h — unscoped enum: enumerators leak into the enclosing scope and convert to int silently; `enum class`.
- **L07 low** `engine/hcTime.h:21` hcTime.h — unscoped enum: enumerators leak into the enclosing scope and convert to int silently; `enum class`.
- **L07 low** `engine/hcTime.h:23` hcTime.h — unscoped enum: enumerators leak into the enclosing scope and convert to int silently; `enum class`.
- **L07 low** `engine/hcTime.h:24` hcTime.h — unscoped enum: enumerators leak into the enclosing scope and convert to int silently; `enum class`.
- **L10 low** `engine/hcTime.h:66` hcDate::hcDate — 8 parameters: group them in a struct (options object).
- **L10 low** `engine/hcTime.h:68` hcDate::hcDate — 7 parameters: group them in a struct (options object).
- **L10 low** `engine/hcTime.h:105` hcDate::set — 7 parameters: group them in a struct (options object).
- **L10 low** `engine/hcTime.h:109` hcDate::set — 8 parameters: group them in a struct (options object).
- **L06 low** `engine/hcTime.h:138` hcTime.h — marker: TODO ???)					*/
- **L06 low** `engine/hcTime.h:141` hcTime.h — marker: TODO ???)					*/
- **L01 info** `engine/hcTime.cpp:13` hcTime.cpp — `using namespace boost` at file scope in a source file (acceptable; keep it out of headers).
- **L01 info** `engine/hcTime.cpp:14` hcTime.cpp — `using namespace boost::gregorian` at file scope in a source file (acceptable; keep it out of headers).
- **L01 info** `engine/hcTime.cpp:15` hcTime.cpp — `using namespace boost::posix_time` at file scope in a source file (acceptable; keep it out of headers).
- **L01 info** `engine/hcTime.cpp:16` hcTime.cpp — `using namespace std` at file scope in a source file (acceptable; keep it out of headers).

## Documentation (4)
- **D04 medium** `engine/hcTime.h:1` hcTime.h — no `\file` block although the header declares 7 free function(s) (printInt128, getTTfromJD, getJDfromTT, getJDfromDate, getDateFromCarringtonTime): without it Doxygen documents none of the file's free functions.
- **D01 medium** `engine/hcTime.h:28` hcDate — class hcDate has no Doxygen block: say what it models, its invariants, ownership and thread-safety.
- **D01 medium** `engine/hcTime.h:66` hcDate — 23/68 public members undocumented: hcDate (L66), hcDate (L68), hcDate (L70), hcDate (L72), initNULL (L74), operator= (L76), operator+= (L78), operator-= (L80), operator- (L82), computeInternalTT (L128), getJulianDate (L130), getModifiedJulianDate (L132) ….
- **D05 low** `engine/hcTime.h:146` hcDate — 1 doc comment(s) without \brief while AUTOBRIEF is off in the Doxyfile: they render with an empty summary line (getCarringtonRotationNum).

Next: `tu.py check` (compiler warnings), `tu.py tidy` (misc-const-correctness for locals, modernize-*), `doxy_check.py` (the real Doxygen warnings), `usages.py` before any signature change.
