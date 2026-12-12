# Audit: src/carRotInfo.h + src/carRotInfo.cpp

Score **80** (high 3 · medium 21 · low 23 · info 1) · classes: crInfo, crInfoList, crListElement · public API documented 46% (31/66) · tests: none

Project conventions: build `make` (+CUDA) · C++20 · docs `qt` · guards `ifndef` · null `mixed` · indent `mixed` · float alias `hcFloat` · errors `mixed (29 throw, 659 error returns)`

## Structure (24)
- **S01 medium** `src/carRotInfo.h:11` crInfo — rule of five incomplete: user-defined copy_assign/copy_ctor/dtor; missing move_assign/move_ctor — the class owns no resource: remove or `= default` the user-provided ones so copy and move are generated (rule of zero).
- **S02 medium** `src/carRotInfo.h:18` crInfo — constructor `crInfo(uint crNum = 0)` is callable with one argument and not `explicit`: `crInfo x = crNum;` compiles silently.
- **S03 medium** `src/carRotInfo.h:23` crInfo — operator== is a non-const member: cannot compare const objects; with C++20 consider `bool operator==(const crInfo&) const = default;` / `auto operator<=>(...) const = default;`.
- **S03 medium** `src/carRotInfo.h:24` crInfo — operator> is a non-const member: cannot compare const objects; with C++20 consider `bool operator==(const crInfo&) const = default;` / `auto operator<=>(...) const = default;`.
- **S03 medium** `src/carRotInfo.h:25` crInfo — operator< is a non-const member: cannot compare const objects; with C++20 consider `bool operator==(const crInfo&) const = default;` / `auto operator<=>(...) const = default;`.
- **S03 medium** `src/carRotInfo.h:26` crInfo — operator>= is a non-const member: cannot compare const objects; with C++20 consider `bool operator==(const crInfo&) const = default;` / `auto operator<=>(...) const = default;`.
- **S03 medium** `src/carRotInfo.h:27` crInfo — operator<= is a non-const member: cannot compare const objects; with C++20 consider `bool operator==(const crInfo&) const = default;` / `auto operator<=>(...) const = default;`.
- **S07 medium** `src/carRotInfo.h:32` crInfo — two-phase initialisation (initNULL(), clear(), init()): objects exist in a not-yet-initialised state and every path must remember to call clear(). Initialise in the constructor's initializer list / default member initializers, free in the destructor (RAII), and drop the public init/clear pair or make it private.
- **S01 medium** `src/carRotInfo.h:44` crInfoList — rule of five incomplete: user-defined copy_assign/copy_ctor/dtor; missing move_assign/move_ctor (no move operations: every return/insert copies the owned buffers) — prefer the rule of zero (std::vector/unique_ptr members, then `= default` or nothing); otherwise declare all five.
- **S07 medium** `src/carRotInfo.h:61` crInfoList — two-phase initialisation (clear(), initNULL(), init()): objects exist in a not-yet-initialised state and every path must remember to call clear(). Initialise in the constructor's initializer list / default member initializers, free in the destructor (RAII), and drop the public init/clear pair or make it private.
- **S01 medium** `src/carRotInfo.h:92` crListElement — rule of five incomplete: user-defined copy_assign/copy_ctor/dtor; missing move_assign/move_ctor (no move operations: every return/insert copies the owned buffers) — prefer the rule of zero (std::vector/unique_ptr members, then `= default` or nothing); otherwise declare all five.
- **S02 medium** `src/carRotInfo.h:114` crListElement — constructor `crListElement(int carRotNum=0)` is callable with one argument and not `explicit`: `crListElement x = carRotNum;` compiles silently.
- **S07 medium** `src/carRotInfo.h:120` crListElement — two-phase initialisation (clear(), initNULL(), init()): objects exist in a not-yet-initialised state and every path must remember to call clear(). Initialise in the constructor's initializer list / default member initializers, free in the destructor (RAII), and drop the public init/clear pair or make it private.
- **S08 low** `src/carRotInfo.h:14` crInfo — 1 fundamental/pointer member(s) without default member initializer (CRnum): `T x{};` / `T* p = nullptr;` makes every constructor safe by construction.
- **S09 low** `src/carRotInfo.h:14` crInfo — 3 public data member(s) (CRnum, timeStart, timeStop) next to 6 member functions that maintain them: invariants cannot hold. Make them private with accessors — or, if this is a plain value type, say so in the class doc and keep it a struct. *(verify)*
- **S04 low** `src/carRotInfo.h:19` crInfo — copy constructor delegates to operator=: the assignment must then cope with an unconstructed object. Initialise members in the initializer list instead.
- **S03 low** `src/carRotInfo.h:23` crInfo — 5 hand-written comparison operators: C++20 `operator<=>` (defaulted, or one three-way function) replaces them.
- **S10 low** `src/carRotInfo.h:46` crInfoList — mutable static data (numCRinList, listCRNum, listJulianDayNum, listJulianDayFrac, dateStart): global state that tests cannot isolate and that needs explicit init/clear calls. Prefer an instance passed in, a function-local static, or `static constexpr` for constants.
- **S08 low** `src/carRotInfo.h:51` crInfoList — 2 fundamental/pointer member(s) without default member initializer (first, last): `T x{};` / `T* p = nullptr;` makes every constructor safe by construction.
- **S09 low** `src/carRotInfo.h:51` crInfoList — 2 public data member(s) (first, last) next to 11 member functions that maintain them: invariants cannot hold. Make them private with accessors — or, if this is a plain value type, say so in the class doc and keep it a struct. *(verify)*
- **S04 low** `src/carRotInfo.h:59` crInfoList — copy assignment is hand-written over owning pointers: copy-and-swap (or value members) gives the strong exception guarantee for free.
- **S08 low** `src/carRotInfo.h:95` crListElement — 16 fundamental/pointer member(s) without default member initializer (prev, next, WSO_solution, KPVT_solution, MDI_solution, MDIDAILY_solution, GONG_solution, HMI_solution …): `T x{};` / `T* p = nullptr;` makes every constructor safe by construction.
- **S09 low** `src/carRotInfo.h:95` crListElement — 16 public data member(s) (prev, next, WSO_solution, KPVT_solution, MDI_solution, MDIDAILY_solution …) next to 6 member functions that maintain them: invariants cannot hold. Make them private with accessors — or, if this is a plain value type, say so in the class doc and keep it a struct. *(verify)*
- **S04 low** `src/carRotInfo.h:118` crListElement — copy assignment is hand-written over owning pointers: copy-and-swap (or value members) gives the strong exception guarantee for free.

## Memory (8)
- **M01 high** `src/carRotInfo.h:47` crInfoList — owning raw pointer member(s): listCRNum (int *), listJulianDayNum (long int *), listJulianDayFrac (double *), dateStart (hcDate *). Replace with std::vector / std::array / std::unique_ptr so copy, move and destruction are generated correctly.
- **M01 high** `src/carRotInfo.h:98` crListElement — owning raw pointer member(s): WSO_solution (int *), KPVT_solution (int *), MDI_solution (int *), MDIDAILY_solution (int *), GONG_solution (int *), HMI_solution (int *), OWN_solution (int *). Replace with std::vector / std::array / std::unique_ptr so copy, move and destruction are generated correctly.
- **M02 medium** `src/carRotInfo.cpp:221` carRotInfo.cpp — 6 `new` and 14 `delete` expression(s) (L221, L299, L300, L301, L302, L527 … (+14)): each is an ownership decision made by hand — std::vector / std::make_unique / std::array.
- **M04 low** `src/carRotInfo.cpp:17` carRotInfo.cpp — 26 use(s) of NULL: `nullptr` (L17, L18, L19, L20 … (+22)).
- **M09 low** `src/carRotInfo.cpp:120` carRotInfo.cpp — 2 byte-reinterpreting cast(s) for binary I/O (L120, L129): static_assert(std::is_trivially_copyable_v<T>), document the on-disk format and endianness, and version it.
- **M07 low** `src/carRotInfo.cpp:285` carRotInfo.cpp — 3 fixed char buffer(s) (L285, L288, L311): std::string / std::array<char, N>.
- **M03 low** `src/carRotInfo.cpp:320` carRotInfo.cpp — 2 call(s) to strncpy (L320, L324): std::string.
- **M08 low** `src/carRotInfo.h:124` crListElement — 1 raw pointer parameter(s) in the public API (addElementToArray(int **array)): document ownership and nullability, or use references / std::span / std::vector&.

## Const-correctness (7)
- **C01 medium** `src/carRotInfo.h:23` crInfo — 5 member function(s) look const-correct but are not declared const (verify each): operator== (L23, body reads only), operator> (L24, body reads only), operator< (L25, body reads only), operator>= (L26, body reads only), operator<= (L27, body reads only).
- **C01 medium** `src/carRotInfo.h:65` crInfoList — 1 member function(s) look const-correct but are not declared const (verify each): getcrListElement (L65, body reads only).
- **C01 medium** `src/carRotInfo.h:130` crListElement — 1 member function(s) look const-correct but are not declared const (verify each): dump (L130, body reads only).
- **C05 low** `src/carRotInfo.h:29` crInfo — 2 function(s) whose result is the point of calling them lack `[[nodiscard]]` (exportBinary, importBinary) — e.g. a dropped `bool` from an I/O function is a silent failure.
- **C05 low** `src/carRotInfo.h:68` crInfoList — 2 function(s) whose result is the point of calling them lack `[[nodiscard]]` (appendObservation, initStaticMembers) — e.g. a dropped `bool` from an I/O function is a silent failure.
- **C03 low** `src/carRotInfo.h:124` crListElement — 1 member function(s) use no instance state (addElementToArray (L124)): make them static or free functions (verify).
- **C05 low** `src/carRotInfo.h:127` crListElement — 1 function(s) whose result is the point of calling them lack `[[nodiscard]]` (appendObservatory) — e.g. a dropped `bool` from an I/O function is a silent failure.

## Cleanup (3)
- **L13 medium** `src/carRotInfo.cpp:155` carRotInfo.cpp — exit() inside library code: return an error / throw so callers (and tests) can react (4, L155, L169, L467, L481).
- **L04 low** `src/carRotInfo.cpp:154` carRotInfo.cpp — 11 write(s) to std streams outside dump/print functions (L154, L168, L279, L349, L374, L384 … (+5)): route errors through one logging function or return/throw them; library code should not decide where messages go.
- **L01 info** `src/carRotInfo.cpp:14` carRotInfo.cpp — `using namespace std` at file scope in a source file (acceptable; keep it out of headers).

## Documentation (5)
- **D01 medium** `src/carRotInfo.h:29` crInfo — 5/18 public members undocumented: exportBinary (L29), importBinary (L30), initNULL (L32), clear (L33), init (L34).
- **D01 medium** `src/carRotInfo.h:55` crInfoList — 10/22 public members undocumented: crInfoList (L55), crInfoList (L56), ~crInfoList (L57), operator= (L59), clear (L61), initNULL (L62), init (L63), appendObservation (L68), initStaticMembers (L71), clearStaticMembers (L72).
- **D01 medium** `src/carRotInfo.h:95` crListElement — 20/26 public members undocumented: prev (L95), next (L96), WSO_solution (L98), KPVT_solution (L99), MDI_solution (L100), MDIDAILY_solution (L101), GONG_solution (L102), HMI_solution (L103), OWN_solution (L104), numWSO (L106), numKPVT (L107), numMDI (L108) ….
- **D04 low** `src/carRotInfo.h:1` carRotInfo.h — no `\file` block: without it Doxygen documents none of the file's free functions.
- **D05 low** `src/carRotInfo.h:11` crInfo — identical brief on several members ('comparison operator' ×5): say what each one does differently.

## Tests (1)
- **T01 high** `src/carRotInfo.h:1` crInfo, crInfoList, crListElement — no test file references crInfo, crInfoList, crListElement (project test framework: gtest; installed: gtest, gtest_main, boost).

Next: `tu.py check` (compiler warnings), `tu.py tidy` (misc-const-correctness for locals, modernize-*), `doxy_check.py` (the real Doxygen warnings), `usages.py` before any signature change.
