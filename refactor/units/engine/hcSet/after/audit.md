# Audit: engine/hcSet.h

Score **16** (high 0 · medium 3 · low 10 · info 0) · classes: hcSet, hcSetStorage, hcDualSet · public API documented 100% (36/36) · tests: tests/test_hcSet.cpp:18

Project conventions: build `make` (+CUDA) · C++20 · docs `qt` · guards `ifndef` · null `NULL` · indent `mixed` · float alias `hcFloat` · errors `mixed (13 throw, 537 error returns)`

## Structure (9)
- **S07 medium** `engine/hcSet.h:105` hcSet — two-phase initialisation (clear(), initNULL(), init()): objects exist in a not-yet-initialised state and every path must remember to call clear(). Initialise in the constructor's initializer list / default member initializers, free in the destructor (RAII), and drop the public init/clear pair or make it private.
- **S07 medium** `engine/hcSet.h:545` hcDualSet — two-phase initialisation (clear(), initNULL(), init()): objects exist in a not-yet-initialised state and every path must remember to call clear(). Initialise in the constructor's initializer list / default member initializers, free in the destructor (RAII), and drop the public init/clear pair or make it private.
- **S09 low** `engine/hcSet.h:60` hcSet — 7 public data member(s) (numMaxSlots, numOccupiedSlots, numFreeSlots, firstFreeSlot, lastOccSlot, elements …) next to 12 member functions that maintain them: invariants cannot hold. Make them private with accessors — or, if this is a plain value type, say so in the class doc and keep it a struct. *(verify)*
- **S08 low** `engine/hcSet.h:65` hcSet — 1 fundamental/pointer member(s) without default member initializer (elements): `T x{};` / `T* p = nullptr;` makes every constructor safe by construction.
- **S01 low** `engine/hcSet.h:397` hcSetStorage — rule of zero possible: no owning resources, yet copy_assign/copy_ctor/dtor are user-defined — `= default` them or remove them (verify they do nothing beyond memberwise copy).
- **S04 low** `engine/hcSet.h:409` hcSetStorage — copy constructor delegates to operator=: the assignment must then cope with an unconstructed object. Initialise members in the initializer list instead.
- **S05 low** `engine/hcSet.h:416` hcSetStorage — 6 class(es) derive from hcSetStorage but nothing is virtual: fine for value-type inheritance as long as nothing is deleted through a base pointer — say so in the class doc, or make the destructor protected. *(verify)*
- **S08 low** `engine/hcSet.h:513` hcDualSet — 1 fundamental/pointer member(s) without default member initializer (otherElements): `T x{};` / `T* p = nullptr;` makes every constructor safe by construction.
- **S09 low** `engine/hcSet.h:513` hcDualSet — 1 public data member(s) (otherElements) next to 7 member functions that maintain them: invariants cannot hold. Make them private with accessors — or, if this is a plain value type, say so in the class doc and keep it a struct. *(verify)*

## Memory (1)
- **M02 medium** `engine/hcSet.h:470` hcSet.h — 1 `new` and 1 `delete` expression(s) (L470, L487): each is an ownership decision made by hand — std::vector / std::make_unique / std::array.

## Const-correctness (3)
- **C05 low** `engine/hcSet.h:150` hcSet — 1 function(s) whose result is the point of calling them lack `[[nodiscard]]` (appendElementAtPos) — e.g. a dropped `bool` from an I/O function is a silent failure.
- **C03 low** `engine/hcSet.h:435` hcSetStorage — 1 member function(s) use no instance state (removeElement (L435)): make them static or free functions (verify).
- **C05 low** `engine/hcSet.h:441` hcSetStorage — 1 function(s) whose result is the point of calling them lack `[[nodiscard]]` (extractElement) — e.g. a dropped `bool` from an I/O function is a silent failure.

Next: `tu.py check` (compiler warnings), `tu.py tidy` (misc-const-correctness for locals, modernize-*), `doxy_check.py` (the real Doxygen warnings), `usages.py` before any signature change.
