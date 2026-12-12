# Audit: src/swregimes.h + src/swregimes.cpp

Score **51** (high 1 · medium 16 · low 14 · info 1) · classes: SWstream, SWregime · public API documented 13% (3/22) · tests: none

Project conventions: build `make` (+CUDA) · C++20 · docs `qt` · guards `ifndef` · null `mixed` · indent `mixed` · float alias `hcFloat` · errors `mixed (29 throw, 657 error returns)`

## Structure (15)
- **S01 medium** `src/swregimes.h:12` SWstream — rule of five incomplete: user-defined copy_assign/copy_ctor; missing dtor/move_assign/move_ctor — the class owns no resource: remove or `= default` the user-provided ones so copy and move are generated (rule of zero).
- **S02 medium** `src/swregimes.h:19` SWstream — constructor `SWstream(std::string line="")` is callable with one argument and not `explicit`: `SWstream x = line;` compiles silently.
- **S03 medium** `src/swregimes.h:23` SWstream — operator== is a non-const member: cannot compare const objects; with C++20 consider `bool operator==(const SWstream&) const = default;` / `auto operator<=>(...) const = default;`.
- **S03 medium** `src/swregimes.h:24` SWstream — operator> is a non-const member: cannot compare const objects; with C++20 consider `bool operator==(const SWstream&) const = default;` / `auto operator<=>(...) const = default;`.
- **S03 medium** `src/swregimes.h:25` SWstream — operator>= is a non-const member: cannot compare const objects; with C++20 consider `bool operator==(const SWstream&) const = default;` / `auto operator<=>(...) const = default;`.
- **S03 medium** `src/swregimes.h:26` SWstream — operator< is a non-const member: cannot compare const objects; with C++20 consider `bool operator==(const SWstream&) const = default;` / `auto operator<=>(...) const = default;`.
- **S03 medium** `src/swregimes.h:27` SWstream — operator<= is a non-const member: cannot compare const objects; with C++20 consider `bool operator==(const SWstream&) const = default;` / `auto operator<=>(...) const = default;`.
- **S01 medium** `src/swregimes.h:33` SWregime — rule of five incomplete: user-defined copy_assign/copy_ctor/dtor; missing move_assign/move_ctor — the class owns no resource: remove or `= default` the user-provided ones so copy and move are generated (rule of zero).
- **S02 medium** `src/swregimes.h:40` SWregime — constructor `SWregime(std::string filename="", spacecraftID=SC_NONE)` is callable with one argument and not `explicit`: `SWregime x = filename;` compiles silently.
- **S09 low** `src/swregimes.h:15` SWstream — 3 public data member(s) (start, end, spacecraft) next to 1 member functions that maintain them: invariants cannot hold. Make them private with accessors — or, if this is a plain value type, say so in the class doc and keep it a struct. *(verify)*
- **S04 low** `src/swregimes.h:20` SWstream — copy constructor delegates to operator=: the assignment must then cope with an unconstructed object. Initialise members in the initializer list instead.
- **S03 low** `src/swregimes.h:23` SWstream — 5 hand-written comparison operators: C++20 `operator<=>` (defaulted, or one three-way function) replaces them.
- **S09 low** `src/swregimes.h:36` SWregime — 3 public data member(s) (spacecraft, filename, streams) next to 3 member functions that maintain them: invariants cannot hold. Make them private with accessors — or, if this is a plain value type, say so in the class doc and keep it a struct. *(verify)*
- **S04 low** `src/swregimes.h:41` SWregime — copy constructor delegates to operator=: the assignment must then cope with an unconstructed object. Initialise members in the initializer list instead.
- **S01 low** `src/swregimes.h:42` SWregime — empty user-provided destructor: it suppresses implicit move operations — `= default` or remove it.

## Memory (2)
- **M02 medium** `src/swregimes.cpp:270` swregimes.cpp — 1 `new` and 1 `delete` expression(s) (L270, L274): each is an ownership decision made by hand — std::vector / std::make_unique / std::array.
- **M04 low** `src/swregimes.cpp:284` swregimes.cpp — 2 use(s) of NULL: `nullptr` (L284, L317).

## Const-correctness (5)
- **C01 medium** `src/swregimes.h:23` SWstream — 5 member function(s) look const-correct but are not declared const (verify each): operator== (L23, body reads only), operator> (L24, body reads only), operator>= (L25, body reads only), operator< (L26, body reads only), operator<= (L27, body reads only).
- **C01 medium** `src/swregimes.h:48` SWregime — 2 member function(s) look const-correct but are not declared const (verify each): getStreamAt (L48, body reads only), dump (L50, body reads only).
- **C02 low** `src/swregimes.h:19` SWstream — 1 class-type parameter(s) passed by value (SWstream(std::string line)): `const T&` unless the function stores/moves it (verify: enums are fine by value).
- **C02 low** `src/swregimes.h:40` SWregime — 2 class-type parameter(s) passed by value (SWregime(std::string filename), loadFile(std::string filename)): `const T&` unless the function stores/moves it (verify: enums are fine by value).
- **C05 low** `src/swregimes.h:46` SWregime — 1 function(s) whose result is the point of calling them lack `[[nodiscard]]` (loadFile) — e.g. a dropped `bool` from an I/O function is a silent failure.

## Cleanup (4)
- **L09 low** `src/swregimes.cpp:21` SWstream::SWstream — 143-line function.
- **L04 low** `src/swregimes.cpp:25` swregimes.cpp — 11 write(s) to std streams outside dump/print functions (L25, L65, L77, L115, L133, L145 … (+5)): route errors through one logging function or return/throw them; library code should not decide where messages go.
- **L05 low** `src/swregimes.cpp:39` swregimes.cpp — commented-out code L39–L40: delete it (git remembers).
- **L01 info** `src/swregimes.cpp:9` swregimes.cpp — `using namespace std` at file scope in a source file (acceptable; keep it out of headers).

## Documentation (5)
- **D01 medium** `src/swregimes.h:12` SWstream — class SWstream has no Doxygen block: say what it models, its invariants, ownership and thread-safety.
- **D01 medium** `src/swregimes.h:19` SWstream — 9/12 public members undocumented: SWstream (L19), SWstream (L20), operator= (L22), operator== (L23), operator> (L24), operator>= (L25), operator< (L26), operator<= (L27), dump (L29).
- **D01 medium** `src/swregimes.h:33` SWregime — class SWregime has no Doxygen block: say what it models, its invariants, ownership and thread-safety.
- **D01 medium** `src/swregimes.h:36` SWregime — 10/10 public members undocumented: spacecraft (L36), filename (L37), streams (L38), SWregime (L40), SWregime (L41), ~SWregime (L42), operator= (L44), loadFile (L46), getStreamAt (L48), dump (L50).
- **D04 low** `src/swregimes.h:1` swregimes.h — no `\file` block: without it Doxygen documents none of the file's free functions.

## Tests (1)
- **T01 high** `src/swregimes.h:1` SWstream, SWregime — no test file references SWstream, SWregime (project test framework: gtest; installed: gtest, gtest_main, boost).

Next: `tu.py check` (compiler warnings), `tu.py tidy` (misc-const-correctness for locals, modernize-*), `doxy_check.py` (the real Doxygen warnings), `usages.py` before any signature change.
