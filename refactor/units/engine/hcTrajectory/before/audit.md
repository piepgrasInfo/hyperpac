# Audit: engine/hcTrajectory.h + engine/hcTrajectory.cpp

Score **76** (high 3 · medium 13 · low 35 · info 1) · classes: hcTrajectory, hcDTrajectory · public API documented 55% (19/34) · tests: none

Project conventions: build `make` (+CUDA) · C++20 · docs `qt` · guards `ifndef` · null `mixed` · indent `mixed` · float alias `hcFloat` · errors `mixed (24 throw, 628 error returns)`

## Structure (14)
- **S05 high** `engine/hcTrajectory.h:102` hcDTrajectory — public non-virtual destructor in a class with virtual functions: deleting through a base pointer is undefined behaviour.
- **S01 medium** `engine/hcTrajectory.h:16` hcTrajectory — rule of five incomplete: user-defined copy_assign/copy_ctor/dtor; missing move_assign/move_ctor (no move operations: every return/insert copies the owned buffers) — prefer the rule of zero (std::vector/unique_ptr members, then `= default` or nothing); otherwise declare all five.
- **S07 medium** `engine/hcTrajectory.h:26` hcTrajectory — two-phase initialisation (initNULL(), init(), clear()): objects exist in a not-yet-initialised state and every path must remember to call clear(). Initialise in the constructor's initializer list / default member initializers, free in the destructor (RAII), and drop the public init/clear pair or make it private.
- **S02 medium** `engine/hcTrajectory.h:37` hcTrajectory — constructor `hcTrajectory(const std::string &filename="", trajectoryFileID=TRAJ_UK)` is callable with one argument and not `explicit`: `hcTrajectory x = filename;` compiles silently.
- **S01 medium** `engine/hcTrajectory.h:90` hcDTrajectory — rule of five incomplete: user-defined copy_assign/copy_ctor/dtor; missing move_assign/move_ctor — the class owns no resource: remove or `= default` the user-provided ones so copy and move are generated (rule of zero).
- **S02 medium** `engine/hcTrajectory.h:99` hcDTrajectory — constructor `hcDTrajectory(std::string filename="", trajectoryFileID fileID=TRAJ_UK)` is callable with one argument and not `explicit`: `hcDTrajectory x = filename;` compiles silently.
- **S02 medium** `engine/hcTrajectory.h:101` hcDTrajectory — constructor `hcDTrajectory(hcTrajectory &other)` is callable with one argument and not `explicit`: `hcDTrajectory x = other;` compiles silently.
- **S07 medium** `engine/hcTrajectory.h:106` hcDTrajectory — two-phase initialisation (clear(), init()): objects exist in a not-yet-initialised state and every path must remember to call clear(). Initialise in the constructor's initializer list / default member initializers, free in the destructor (RAII), and drop the public init/clear pair or make it private.
- **S08 low** `engine/hcTrajectory.h:20` hcTrajectory — 5 fundamental/pointer member(s) without default member initializer (numDataPoints, date, hrange, heclat, heclon): `T x{};` / `T* p = nullptr;` makes every constructor safe by construction.
- **S04 low** `engine/hcTrajectory.h:38` hcTrajectory — copy constructor delegates to operator=: the assignment must then cope with an unconstructed object. Initialise members in the initializer list instead.
- **S04 low** `engine/hcTrajectory.h:41` hcTrajectory — copy assignment is hand-written over owning pointers: copy-and-swap (or value members) gives the strong exception guarantee for free.
- **S08 low** `engine/hcTrajectory.h:93` hcDTrajectory — 4 fundamental/pointer member(s) without default member initializer (wrapped, ownsData, posFirst, posLast): `T x{};` / `T* p = nullptr;` makes every constructor safe by construction.
- **S09 low** `engine/hcTrajectory.h:93` hcDTrajectory — 4 public data member(s) (wrapped, ownsData, posFirst, posLast) next to 10 member functions that maintain them: invariants cannot hold. Make them private with accessors — or, if this is a plain value type, say so in the class doc and keep it a struct. *(verify)*
- **S01 low** `engine/hcTrajectory.h:102` hcDTrajectory — empty user-provided destructor: it suppresses implicit move operations — `= default` or remove it.

## Memory (6)
- **M01 high** `engine/hcTrajectory.h:21` hcTrajectory — owning raw pointer member(s): date (hcDate *), hrange (hcFloat *), heclat (hcFloat *), heclon (hcFloat *). Replace with std::vector / std::array / std::unique_ptr so copy, move and destruction are generated correctly.
- **M05 medium** `engine/hcTrajectory.cpp:97` hcTrajectory.cpp — 15 C-style cast(s) (L97, L98, L99, L100 … (+11)): static_cast / narrowing made visible; a cast in numeric code often hides a type choice. *(verify)*
- **M02 medium** `engine/hcTrajectory.cpp:151` hcTrajectory.cpp — 19 `new` and 18 `delete` expression(s) (L151, L280, L281, L282, L283, L353 … (+31)): each is an ownership decision made by hand — std::vector / std::make_unique / std::array.
- **M04 low** `engine/hcTrajectory.cpp:269` hcTrajectory.cpp — 12 use(s) of NULL: `nullptr` (L269, L270, L271, L272 … (+8)).
- **M07 low** `engine/hcTrajectory.cpp:653` hcTrajectory.cpp — 2 fixed char buffer(s) (L653, L1290): std::string / std::array<char, N>.
- **M08 low** `engine/hcTrajectory.h:61` hcTrajectory — 1 raw pointer parameter(s) in the public API (createFromSpice(std::string *kernelFN)): document ownership and nullability, or use references / std::span / std::vector&.

## Const-correctness (4)
- **C05 low** `engine/hcTrajectory.h:46` hcTrajectory — 8 function(s) whose result is the point of calling them lack `[[nodiscard]]` (convertACE, convertSOHO, convertUlysses, convertStereo, createFromSpice, save, changeCadance, getNumDataPoints) — e.g. a dropped `bool` from an I/O function is a silent failure.
- **C02 low** `engine/hcTrajectory.h:61` hcTrajectory — 2 class-type parameter(s) passed by value (createFromSpice(std::string target), createFromSpice(std::string filename)): `const T&` unless the function stores/moves it (verify: enums are fine by value).
- **C02 low** `engine/hcTrajectory.h:99` hcDTrajectory — 1 class-type parameter(s) passed by value (hcDTrajectory(std::string filename)): `const T&` unless the function stores/moves it (verify: enums are fine by value).
- **C05 low** `engine/hcTrajectory.h:108` hcDTrajectory — 4 function(s) whose result is the point of calling them lack `[[nodiscard]]` (update, save, changeCadance, getNumDataPoints) — e.g. a dropped `bool` from an I/O function is a silent failure.

## Cleanup (23)
- **L13 medium** `engine/hcTrajectory.cpp:141` hcTrajectory.cpp — exit() inside library code: return an error / throw so callers (and tests) can react (2, L141, L147).
- **L05 low** `engine/hcTrajectory.cpp:305` hcTrajectory.cpp — commented-out code L305–L307: delete it (git remembers).
- **L09 low** `engine/hcTrajectory.cpp:334` hcTrajectory::convertSOHO — 134-line function.
- **L09 low** `engine/hcTrajectory.cpp:469` hcTrajectory::convertUlysses — 102-line function.
- **L04 low** `engine/hcTrajectory.cpp:498` hcTrajectory.cpp — 6 write(s) to std streams outside dump/print functions (L498, L601, L997, L1011, L1017, L1163): route errors through one logging function or return/throw them; library code should not decide where messages go.
- **L05 low** `engine/hcTrajectory.cpp:522` hcTrajectory.cpp — commented-out code L522–L524: delete it (git remembers).
- **L05 low** `engine/hcTrajectory.cpp:527` hcTrajectory.cpp — commented-out code L527–L531: delete it (git remembers).
- **L06 low** `engine/hcTrajectory.cpp:572` hcTrajectory.cpp — marker: TODO inclomplete yet
- **L09 low** `engine/hcTrajectory.cpp:573` hcTrajectory::convertStereo — 108-line function.
- **L05 low** `engine/hcTrajectory.cpp:576` hcTrajectory.cpp — commented-out code L576–L577: delete it (git remembers).
- **L05 low** `engine/hcTrajectory.cpp:613` hcTrajectory.cpp — commented-out code L613–L615: delete it (git remembers).
- **L05 low** `engine/hcTrajectory.cpp:618` hcTrajectory.cpp — commented-out code L618–L622: delete it (git remembers).
- **L06 low** `engine/hcTrajectory.cpp:687` hcTrajectory.cpp — marker: TODO change cadance
- **L10 low** `engine/hcTrajectory.cpp:985` hcTrajectory::createFromSpice — 7 parameters: group them in a struct (options object).
- **L06 low** `engine/hcTrajectory.cpp:1001` hcTrajectory.cpp — marker: TODO make this safe
- **L05 low** `engine/hcTrajectory.cpp:1102` hcTrajectory.cpp — commented-out code L1102–L1103: delete it (git remembers).
- **L05 low** `engine/hcTrajectory.cpp:1136` hcTrajectory.cpp — commented-out code L1136–L1137: delete it (git remembers).
- **L05 low** `engine/hcTrajectory.cpp:1309` hcTrajectory.cpp — commented-out code L1309–L1310: delete it (git remembers).
- **L02 low** `engine/hcTrajectory.h:1` hcTrajectory.h — include guard `TRAJECTORY_H` does not contain the file name `hcTrajectory`: collisions are silent.
- **L07 low** `engine/hcTrajectory.h:9` hcTrajectory.h — unscoped enum: enumerators leak into the enclosing scope and convert to int silently; `enum class`.
- **L07 low** `engine/hcTrajectory.h:10` hcTrajectory.h — unscoped enum: enumerators leak into the enclosing scope and convert to int silently; `enum class`.
- **L10 low** `engine/hcTrajectory.h:61` hcTrajectory::createFromSpice — 7 parameters: group them in a struct (options object).
- **L01 info** `engine/hcTrajectory.cpp:16` hcTrajectory.cpp — `using namespace std` at file scope in a source file (acceptable; keep it out of headers).

## Documentation (4)
- **D04 medium** `engine/hcTrajectory.h:1` hcTrajectory.h — no `\file` block although the header declares 2 free function(s) (createSTEREOtrajectoryFromHEEQ, reduceTrajectory): without it Doxygen documents none of the file's free functions.
- **D01 medium** `engine/hcTrajectory.h:90` hcDTrajectory — class hcDTrajectory has no Doxygen block: say what it models, its invariants, ownership and thread-safety.
- **D01 medium** `engine/hcTrajectory.h:99` hcDTrajectory — 15/19 public members undocumented: hcDTrajectory (L99), hcDTrajectory (L100), hcDTrajectory (L101), ~hcDTrajectory (L102), operator= (L104), clear (L106), init (L107), update (L108), initDrawables (L109), save (L114), changeCadance (L116), evaluateAtIndex (L118) ….
- **D02 low** `engine/hcTrajectory.h:26` hcTrajectory — 2 non-public member(s) undocumented.

## Tests (1)
- **T01 high** `engine/hcTrajectory.h:1` hcTrajectory, hcDTrajectory — no test file references hcTrajectory, hcDTrajectory (project test framework: gtest; installed: gtest, gtest_main, boost).

Next: `tu.py check` (compiler warnings), `tu.py tidy` (misc-const-correctness for locals, modernize-*), `doxy_check.py` (the real Doxygen warnings), `usages.py` before any signature change.
