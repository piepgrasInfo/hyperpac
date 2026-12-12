# Audit: engine/hcTools.h + engine/hcTools.cpp

Score **33** (high 0 · medium 9 · low 15 · info 1) · classes: percentileDataStruct · public API documented 0% (0/26) · tests: tests/test_hcTools.cpp:14

Project conventions: build `make` (+CUDA) · C++20 · docs `qt` · guards `ifndef` · null `NULL` · indent `mixed` · float alias `hcFloat` · errors `mixed (10 throw, 540 error returns)`

## Structure (2)
- **S01 medium** `engine/hcTools.h:43` percentileDataStruct — rule of five incomplete: user-defined copy_assign; missing copy_ctor/dtor/move_assign/move_ctor — the class owns no resource: remove or `= default` the user-provided ones so copy and move are generated (rule of zero).
- **S08 low** `engine/hcTools.h:45` percentileDataStruct — 19 fundamental/pointer member(s) without default member initializer (perc00, perc01, perc02, perc05, perc10, perc20, perc25, perc30 …): `T x{};` / `T* p = nullptr;` makes every constructor safe by construction.

## Memory (5)
- **M03 medium** `engine/hcTools.cpp:115` hcTools.cpp — 2 call(s) to sprintf (L115, L119): std::format / std::ostringstream / snprintf.
- **M02 medium** `engine/hcTools.cpp:246` hcTools.cpp — 2 `new` and 0 `delete` expression(s) (L246, L306): each is an ownership decision made by hand — std::vector / std::make_unique / std::array.
- **M04 low** `engine/hcTools.cpp:75` hcTools.cpp — 2 use(s) of NULL: `nullptr` (L75, L88).
- **M07 low** `engine/hcTools.cpp:107` hcTools.cpp — 3 fixed char buffer(s) (L107, L108, L206): std::string / std::array<char, N>.
- **M05 low** `engine/hcTools.cpp:367` hcTools.cpp — 2 C-style cast(s) (L367, L462): static_cast / narrowing made visible; a cast in numeric code often hides a type choice. *(verify)*

## Const-correctness (4)
- **C04 medium** `engine/hcTools.h:13` hcTools.h — `#define num_eps 1E-7`: an untyped macro — `inline constexpr <type> num_eps = 1E-7;` (in a namespace, typed, scoped, debuggable).
- **C04 medium** `engine/hcTools.h:17` hcTools.h — `#define VERBOSITY_LEVEL 0`: an untyped macro — `inline constexpr <type> VERBOSITY_LEVEL = 0;` (in a namespace, typed, scoped, debuggable).
- **C01 medium** `engine/hcTools.h:146` percentileDataStruct — 1 member function(s) look const-correct but are not declared const (verify each): dump (L146, body reads only).
- **C05 low** `engine/hcTools.h:133` percentileDataStruct — 1 function(s) whose result is the point of calling them lack `[[nodiscard]]` (toString) — e.g. a dropped `bool` from an I/O function is a silent failure.

## Cleanup (11)
- **L03 low** `engine/hcTools.cpp:4` hcTools.cpp — 1 C / quoted standard header include(s) (L4): `<cstdio>`, `<cmath>` … in angle brackets.
- **L06 low** `engine/hcTools.cpp:42` hcTools.cpp — marker: TODO should be cerr
- **L04 low** `engine/hcTools.cpp:54` hcTools.cpp — 15 write(s) to std streams outside dump/print functions (L54, L168, L198, L236, L242, L296 … (+9)): route errors through one logging function or return/throw them; library code should not decide where messages go.
- **L08 low** `engine/hcTools.h:34` hcTools.h — 1 typedef(s): `using X = ...;` (L34).
- **L10 low** `engine/hcTools.h:50` percentileDataStruct::percentileDataStruct — 19 parameters: group them in a struct (options object).
- **L06 low** `engine/hcTools.h:87` hcTools.h — marker: TODO: does this even make sense?
- **L06 low** `engine/hcTools.h:110` hcTools.h — marker: TODO: does this even make sense?
- **L04 low** `engine/hcTools.h:148` hcTools.h — 1 write(s) to std streams outside dump/print functions (L148): route errors through one logging function or return/throw them; library code should not decide where messages go.
- **L06 low** `engine/hcTools.h:166` hcTools.h — marker: TODO: retval?															*/
- **L06 low** `engine/hcTools.h:169` hcTools.h — marker: TODO: param string																	*/
- **L01 info** `engine/hcTools.cpp:11` hcTools.cpp — `using namespace std` at file scope in a source file (acceptable; keep it out of headers).

## Documentation (3)
- **D04 medium** `engine/hcTools.h:1` hcTools.h — no `\file` block although the header declares 24 free function(s) (genStreamMessage, toStr, char2RGBA8, printHexCodedInt, RGBA82char): without it Doxygen documents none of the file's free functions.
- **D01 medium** `engine/hcTools.h:43` percentileDataStruct — class percentileDataStruct has no Doxygen block: say what it models, its invariants, ownership and thread-safety.
- **D01 medium** `engine/hcTools.h:45` percentileDataStruct — 26/26 public members undocumented: perc00 (L45), perc01 (L45), perc02 (L45), perc05 (L45), perc10 (L45), perc20 (L46), perc25 (L46), perc30 (L46), perc40 (L46), perc50 (L46), perc60 (L47), perc70 (L47) ….

Next: `tu.py check` (compiler warnings), `tu.py tidy` (misc-const-correctness for locals, modernize-*), `doxy_check.py` (the real Doxygen warnings), `usages.py` before any signature change.
