# Audit: engine/hcSortedList.h

Score **45** (high 1 · medium 11 · low 18 · info 0) · classes: hcSortedList, hcSortedListStorage · public API documented 24% (6/25) · tests: tests/test_hcSortedList.cpp:15

Project conventions: build `make` (+CUDA) · C++20 · docs `qt` · guards `ifndef` · null `NULL` · indent `mixed` · float alias `hcFloat` · errors `mixed (13 throw, 537 error returns)`

## Structure (12)
- **S01 medium** `engine/hcSortedList.h:23` hcSortedList — rule of five incomplete: user-defined copy_assign/copy_ctor/dtor; missing move_assign/move_ctor (no move operations: every return/insert copies the owned buffers) — prefer the rule of zero (std::vector/unique_ptr members, then `= default` or nothing); otherwise declare all five.
- **S02 medium** `engine/hcSortedList.h:31` hcSortedList — constructor `hcSortedList(uint numMaxSlots = 128)` is callable with one argument and not `explicit`: `hcSortedList x = numMaxSlots;` compiles silently.
- **S04 medium** `engine/hcSortedList.h:35` hcSortedList — copy assignment frees/allocates owned members without a self-assignment guard and without copy-and-swap (verify)
- **S07 medium** `engine/hcSortedList.h:39` hcSortedList — two-phase initialisation (clear(), initNULL(), init()): objects exist in a not-yet-initialised state and every path must remember to call clear(). Initialise in the constructor's initializer list / default member initializers, free in the destructor (RAII), and drop the public init/clear pair or make it private.
- **S01 medium** `engine/hcSortedList.h:318` hcSortedListStorage — rule of five incomplete: user-defined copy_assign/copy_ctor/dtor; missing move_assign/move_ctor — the class owns no resource: remove or `= default` the user-provided ones so copy and move are generated (rule of zero).
- **S02 medium** `engine/hcSortedList.h:322` hcSortedListStorage — constructor `hcSortedListStorage(uint numMaxSlots = 128)` is callable with one argument and not `explicit`: `hcSortedListStorage x = numMaxSlots;` compiles silently.
- **S08 low** `engine/hcSortedList.h:27` hcSortedList — 3 fundamental/pointer member(s) without default member initializer (numElements, numMaxSlots, elements): `T x{};` / `T* p = nullptr;` makes every constructor safe by construction.
- **S09 low** `engine/hcSortedList.h:27` hcSortedList — 3 public data member(s) (numElements, numMaxSlots, elements) next to 10 member functions that maintain them: invariants cannot hold. Make them private with accessors — or, if this is a plain value type, say so in the class doc and keep it a struct. *(verify)*
- **S04 low** `engine/hcSortedList.h:32` hcSortedList — copy constructor delegates to operator=: the assignment must then cope with an unconstructed object. Initialise members in the initializer list instead.
- **S04 low** `engine/hcSortedList.h:35` hcSortedList — copy assignment is hand-written over owning pointers: copy-and-swap (or value members) gives the strong exception guarantee for free.
- **S04 low** `engine/hcSortedList.h:323` hcSortedListStorage — copy constructor delegates to operator=: the assignment must then cope with an unconstructed object. Initialise members in the initializer list instead.
- **S06 low** `engine/hcSortedList.h:328` hcSortedListStorage — 1 virtual function(s) in a derived class without `override` (removeElement): verify which ones override a base member and mark them.

## Memory (3)
- **M01 high** `engine/hcSortedList.h:29` hcSortedList — owning raw pointer member(s): elements (T **). Replace with std::vector / std::array / std::unique_ptr so copy, move and destruction are generated correctly.
- **M02 medium** `engine/hcSortedList.h:117` hcSortedList.h — 5 `new` and 4 `delete` expression(s) (L117, L146, L167, L239, L360, L128 … (+3)): each is an ownership decision made by hand — std::vector / std::make_unique / std::array.
- **M04 low** `engine/hcSortedList.h:124` hcSortedList.h — 7 use(s) of NULL: `nullptr` (L124, L139, L149, L170 … (+3)).

## Const-correctness (2)
- **C05 low** `engine/hcSortedList.h:45` hcSortedList — 2 function(s) whose result is the point of calling them lack `[[nodiscard]]` (hasElement, sort) — e.g. a dropped `bool` from an I/O function is a silent failure.
- **C05 low** `engine/hcSortedList.h:329` hcSortedListStorage — 1 function(s) whose result is the point of calling them lack `[[nodiscard]]` (extractElement) — e.g. a dropped `bool` from an I/O function is a silent failure.

## Cleanup (8)
- **L13 medium** `engine/hcSortedList.h:116` hcSortedList.h — exit() inside library code: return an error / throw so callers (and tests) can react (1, L116).
- **L02 low** `engine/hcSortedList.h:1` hcSortedList.h — include guard `SORTEDLIST_H` does not contain the file name `hcSortedList`: collisions are silent.
- **L03 low** `engine/hcSortedList.h:4` hcSortedList.h — 2 C / quoted standard header include(s) (L4, L5): `<cstdio>`, `<cmath>` … in angle brackets.
- **L08 low** `engine/hcSortedList.h:9` hcSortedList.h — 1 typedef(s): `using X = ...;` (L9).
- **L06 low** `engine/hcSortedList.h:113` hcSortedList.h — marker: TODO: This is a really ugly hack! Get some better ideas you dumbass!!
- **L04 low** `engine/hcSortedList.h:114` hcSortedList.h — 4 write(s) to std streams outside dump/print functions (L114, L159, L160, L161): route errors through one logging function or return/throw them; library code should not decide where messages go.
- **L06 low** `engine/hcSortedList.h:158` hcSortedList.h — marker: TODO
- **L05 low** `engine/hcSortedList.h:373` hcSortedList.h — commented-out code L373–L375: delete it (git remembers).

## Documentation (5)
- **D01 medium** `engine/hcSortedList.h:23` hcSortedList — class hcSortedList has no Doxygen block: say what it models, its invariants, ownership and thread-safety.
- **D01 medium** `engine/hcSortedList.h:27` hcSortedList — 17/19 public members undocumented: numElements (L27), numMaxSlots (L28), elements (L29), hcSortedList (L31), hcSortedList (L32), ~hcSortedList (L33), operator= (L35), operator= (L36), operator[] (L37), clear (L39), initNULL (L40), init (L41) ….
- **D01 medium** `engine/hcSortedList.h:318` hcSortedListStorage — class hcSortedListStorage has no Doxygen block: say what it models, its invariants, ownership and thread-safety.
- **D04 low** `engine/hcSortedList.h:1` hcSortedList.h — no `\file` block: without it Doxygen documents none of the file's free functions.
- **D01 low** `engine/hcSortedList.h:324` hcSortedListStorage — 2/6 public members undocumented: ~hcSortedListStorage (L324), operator= (L326).

Next: `tu.py check` (compiler warnings), `tu.py tidy` (misc-const-correctness for locals, modernize-*), `doxy_check.py` (the real Doxygen warnings), `usages.py` before any signature change.
