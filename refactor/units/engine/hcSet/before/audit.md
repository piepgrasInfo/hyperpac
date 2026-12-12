# Audit: engine/hcSet.h

Score **61** (high 3 · medium 13 · low 20 · info 0) · classes: hcSet, hcSetStorage, hcDualSet · public API documented 23% (9/39) · tests: tests/test_hcSet.cpp:13

Project conventions: build `make` (+CUDA) · C++20 · docs `qt` · guards `ifndef` · null `NULL` · indent `mixed` · float alias `hcFloat` · errors `mixed (11 throw, 539 error returns)`

## Structure (16)
- **S01 high** `engine/hcSet.h:495` hcDualSet — rule of five incomplete: user-defined dtor; missing copy_assign/copy_ctor/move_assign/move_ctor (no move operations: every return/insert copies the owned buffers) — prefer the rule of zero (std::vector/unique_ptr members, then `= default` or nothing); otherwise declare all five.
- **S01 medium** `engine/hcSet.h:22` hcSet — rule of five incomplete: user-defined copy_assign/copy_ctor/dtor; missing move_assign/move_ctor (no move operations: every return/insert copies the owned buffers) — prefer the rule of zero (std::vector/unique_ptr members, then `= default` or nothing); otherwise declare all five.
- **S02 medium** `engine/hcSet.h:34` hcSet — constructor `hcSet(uint numMaxSlots = 4)` is callable with one argument and not `explicit`: `hcSet x = numMaxSlots;` compiles silently.
- **S07 medium** `engine/hcSet.h:41` hcSet — two-phase initialisation (clear(), initNULL(), init()): objects exist in a not-yet-initialised state and every path must remember to call clear(). Initialise in the constructor's initializer list / default member initializers, free in the destructor (RAII), and drop the public init/clear pair or make it private.
- **S01 medium** `engine/hcSet.h:377` hcSetStorage — rule of five incomplete: user-defined copy_assign/copy_ctor/dtor; missing move_assign/move_ctor — the class owns no resource: remove or `= default` the user-provided ones so copy and move are generated (rule of zero).
- **S02 medium** `engine/hcSet.h:381` hcSetStorage — constructor `hcSetStorage(uint numMaxSlots = 1)` is callable with one argument and not `explicit`: `hcSetStorage x = numMaxSlots;` compiles silently.
- **S02 medium** `engine/hcSet.h:501` hcDualSet — constructor `hcDualSet(uint numMaxSlots = 1)` is callable with one argument and not `explicit`: `hcDualSet x = numMaxSlots;` compiles silently.
- **S07 medium** `engine/hcSet.h:504` hcDualSet — two-phase initialisation (clear(), initNULL(), init()): objects exist in a not-yet-initialised state and every path must remember to call clear(). Initialise in the constructor's initializer list / default member initializers, free in the destructor (RAII), and drop the public init/clear pair or make it private.
- **S08 low** `engine/hcSet.h:26` hcSet — 7 fundamental/pointer member(s) without default member initializer (numMaxSlots, numOccupiedSlots, numFreeSlots, firstFreeSlot, lastOccSlot, elements, occupied): `T x{};` / `T* p = nullptr;` makes every constructor safe by construction.
- **S09 low** `engine/hcSet.h:26` hcSet — 7 public data member(s) (numMaxSlots, numOccupiedSlots, numFreeSlots, firstFreeSlot, lastOccSlot, elements …) next to 12 member functions that maintain them: invariants cannot hold. Make them private with accessors — or, if this is a plain value type, say so in the class doc and keep it a struct. *(verify)*
- **S04 low** `engine/hcSet.h:35` hcSet — copy constructor delegates to operator=: the assignment must then cope with an unconstructed object. Initialise members in the initializer list instead.
- **S04 low** `engine/hcSet.h:38` hcSet — copy assignment is hand-written over owning pointers: copy-and-swap (or value members) gives the strong exception guarantee for free.
- **S04 low** `engine/hcSet.h:382` hcSetStorage — copy constructor delegates to operator=: the assignment must then cope with an unconstructed object. Initialise members in the initializer list instead.
- **S06 low** `engine/hcSet.h:387` hcSetStorage — 1 virtual function(s) in a derived class without `override` (removeElement): verify which ones override a base member and mark them.
- **S08 low** `engine/hcSet.h:499` hcDualSet — 1 fundamental/pointer member(s) without default member initializer (otherElements): `T x{};` / `T* p = nullptr;` makes every constructor safe by construction.
- **S09 low** `engine/hcSet.h:499` hcDualSet — 1 public data member(s) (otherElements) next to 6 member functions that maintain them: invariants cannot hold. Make them private with accessors — or, if this is a plain value type, say so in the class doc and keep it a struct. *(verify)*

## Memory (4)
- **M01 high** `engine/hcSet.h:31` hcSet — owning raw pointer member(s): elements (T **), occupied (bool *). Replace with std::vector / std::array / std::unique_ptr so copy, move and destruction are generated correctly.
- **M01 high** `engine/hcSet.h:499` hcDualSet — owning raw pointer member(s): otherElements (T2 **). Replace with std::vector / std::array / std::unique_ptr so copy, move and destruction are generated correctly.
- **M02 medium** `engine/hcSet.h:157` hcSet.h — 6 `new` and 6 `delete` expression(s) (L157, L158, L182, L183, L421, L546 … (+6)): each is an ownership decision made by hand — std::vector / std::make_unique / std::array.
- **M04 low** `engine/hcSet.h:128` hcSet.h — 14 use(s) of NULL: `nullptr` (L128, L149, L150, L162 … (+10)).

## Const-correctness (2)
- **C05 low** `engine/hcSet.h:47` hcSet — 3 function(s) whose result is the point of calling them lack `[[nodiscard]]` (hasElement, isSlotOccupied, appendElementAtPos) — e.g. a dropped `bool` from an I/O function is a silent failure.
- **C05 low** `engine/hcSet.h:388` hcSetStorage — 1 function(s) whose result is the point of calling them lack `[[nodiscard]]` (extractElement) — e.g. a dropped `bool` from an I/O function is a silent failure.

## Cleanup (7)
- **L02 low** `engine/hcSet.h:1` hcSet.h — include guard `CONTAINER_H` does not contain the file name `hcSet`: collisions are silent.
- **L03 low** `engine/hcSet.h:6` hcSet.h — 2 C / quoted standard header include(s) (L6, L7): `<cstdio>`, `<cmath>` … in angle brackets.
- **L08 low** `engine/hcSet.h:10` hcSet.h — 1 typedef(s): `using X = ...;` (L10).
- **L06 low** `engine/hcSet.h:176` hcSet.h — marker: TODO
- **L04 low** `engine/hcSet.h:177` hcSet.h — 8 write(s) to std streams outside dump/print functions (L177, L178, L179, L243, L283, L289 … (+2)): route errors through one logging function or return/throw them; library code should not decide where messages go.
- **L06 low** `engine/hcSet.h:263` hcSet.h — marker: TODO: catch memory errors
- **L05 low** `engine/hcSet.h:331` hcSet.h — commented-out code L331–L333: delete it (git remembers).

## Documentation (7)
- **D01 medium** `engine/hcSet.h:22` hcSet — class hcSet has no Doxygen block: say what it models, its invariants, ownership and thread-safety.
- **D01 medium** `engine/hcSet.h:26` hcSet — 19/24 public members undocumented: numMaxSlots (L26), numOccupiedSlots (L27), numFreeSlots (L28), firstFreeSlot (L29), lastOccSlot (L30), elements (L31), occupied (L32), hcSet (L34), hcSet (L35), ~hcSet (L36), operator= (L38), operator[] (L39) ….
- **D01 medium** `engine/hcSet.h:377` hcSetStorage — class hcSetStorage has no Doxygen block: say what it models, its invariants, ownership and thread-safety.
- **D01 medium** `engine/hcSet.h:495` hcDualSet — class hcDualSet has no Doxygen block: say what it models, its invariants, ownership and thread-safety.
- **D01 medium** `engine/hcSet.h:499` hcDualSet — 9/9 public members undocumented: otherElements (L499), hcDualSet (L501), ~hcDualSet (L502), clear (L504), initNULL (L505), init (L506), getOtherObject (L508), appendElement (L509), removeElement (L510).
- **D04 low** `engine/hcSet.h:1` hcSet.h — no `\file` block: without it Doxygen documents none of the file's free functions.
- **D01 low** `engine/hcSet.h:383` hcSetStorage — 2/6 public members undocumented: ~hcSetStorage (L383), operator= (L385).

Next: `tu.py check` (compiler warnings), `tu.py tidy` (misc-const-correctness for locals, modernize-*), `doxy_check.py` (the real Doxygen warnings), `usages.py` before any signature change.
