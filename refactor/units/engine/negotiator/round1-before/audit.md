# Audit: engine/negotiator.h + engine/negotiator.cpp

Score **22** (high 0 · medium 6 · low 10 · info 1) · classes: glsl_type_set · public API documented 0% (0/2) · tests: tests/support/globals.cpp:13

Project conventions: build `make` (+CUDA) · C++20 · docs `qt` · guards `ifndef` · null `NULL` · indent `mixed` · float alias `hcFloat` · errors `mixed (15 throw, 537 error returns)`

## Memory (6)
- **M03 medium** `engine/negotiator.cpp:180` negotiator.cpp — 11 call(s) to malloc (L180, L181, L206, L207 … (+7)): std::vector / std::make_unique.
- **M03 medium** `engine/negotiator.cpp:304` negotiator.cpp — 2 call(s) to strcat (L304, L305): std::string.
- **M03 medium** `engine/negotiator.cpp:308` negotiator.cpp — 7 call(s) to free (L308, L309, L310, L311 … (+3)): RAII owner instead.
- **M03 low** `engine/negotiator.cpp:112` negotiator.cpp — 1 call(s) to memset (L112): value-initialisation `T x{}` / std::fill.
- **M04 low** `engine/negotiator.cpp:116` negotiator.cpp — 1 use(s) of NULL: `nullptr` (L116).
- **M07 low** `engine/negotiator.cpp:302` negotiator.cpp — 1 fixed char buffer(s) (L302): std::string / std::array<char, N>.

## Cleanup (8)
- **L13 medium** `engine/negotiator.cpp:148` negotiator.cpp — exit() inside library code: return an error / throw so callers (and tests) can react (1, L148).
- **L03 low** `engine/negotiator.cpp:3` negotiator.cpp — 2 C / quoted standard header include(s) (L3, L5): `<cstdio>`, `<cmath>` … in angle brackets.
- **L04 low** `engine/negotiator.cpp:128` negotiator.cpp — 6 write(s) to std streams outside dump/print functions (L128, L130, L137, L146, L165, L428): route errors through one logging function or return/throw them; library code should not decide where messages go.
- **L05 low** `engine/negotiator.cpp:396` negotiator.cpp — commented-out code L396–L397: delete it (git remembers).
- **L08 low** `engine/negotiator.h:28` negotiator.h — 1 typedef(s): `using X = ...;` (L28).
- **L07 low** `engine/negotiator.h:63` negotiator.h — unscoped enum: enumerators leak into the enclosing scope and convert to int silently; `enum class`.
- **L07 low** `engine/negotiator.h:70` negotiator.h — unscoped enum: enumerators leak into the enclosing scope and convert to int silently; `enum class`.
- **L01 info** `engine/negotiator.cpp:10` negotiator.cpp — `using namespace std` at file scope in a source file (acceptable; keep it out of headers).

## Documentation (3)
- **D04 medium** `engine/negotiator.h:1` negotiator.h — no `\file` block although the header declares 21 free function(s) (checkOGLError, parkerBackmapping, printAllUniforms, changeEndian, getInt): without it Doxygen documents none of the file's free functions.
- **D01 medium** `engine/negotiator.h:7` glsl_type_set — class glsl_type_set has no Doxygen block: say what it models, its invariants, ownership and thread-safety.
- **D01 low** `engine/negotiator.h:8` glsl_type_set — 2/2 public members undocumented: type (L8), name (L9).

Next: `tu.py check` (compiler warnings), `tu.py tidy` (misc-const-correctness for locals, modernize-*), `doxy_check.py` (the real Doxygen warnings), `usages.py` before any signature change.
