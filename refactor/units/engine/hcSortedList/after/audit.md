# Audit: engine/hcSortedList.h

Score **14** (high 0 · medium 3 · low 8 · info 0) · classes: hcSortedList, hcSortedListStorage · public API documented 100% (22/22) · tests: tests/test_hcSortedList.cpp:19

Project conventions: build `make` (+CUDA) · C++20 · docs `qt` · guards `ifndef` · null `NULL` · indent `mixed` · float alias `hcFloat` · errors `mixed (15 throw, 537 error returns)`

## Structure (6)
- **S07 medium** `engine/hcSortedList.h:101` hcSortedList — two-phase initialisation (clear(), initNULL(), init()): objects exist in a not-yet-initialised state and every path must remember to call clear(). Initialise in the constructor's initializer list / default member initializers, free in the destructor (RAII), and drop the public init/clear pair or make it private.
- **S09 low** `engine/hcSortedList.h:53` hcSortedList — 3 public data member(s) (numElements, numMaxSlots, elements) next to 10 member functions that maintain them: invariants cannot hold. Make them private with accessors — or, if this is a plain value type, say so in the class doc and keep it a struct. *(verify)*
- **S08 low** `engine/hcSortedList.h:55` hcSortedList — 1 fundamental/pointer member(s) without default member initializer (elements): `T x{};` / `T* p = nullptr;` makes every constructor safe by construction.
- **S01 low** `engine/hcSortedList.h:337` hcSortedListStorage — rule of zero possible: no owning resources, yet copy_assign/copy_ctor/dtor are user-defined — `= default` them or remove them (verify they do nothing beyond memberwise copy).
- **S04 low** `engine/hcSortedList.h:349` hcSortedListStorage — copy constructor delegates to operator=: the assignment must then cope with an unconstructed object. Initialise members in the initializer list instead.
- **S05 low** `engine/hcSortedList.h:356` hcSortedListStorage — 1 class(es) derive from hcSortedListStorage but nothing is virtual: fine for value-type inheritance as long as nothing is deleted through a base pointer — say so in the class doc, or make the destructor protected. *(verify)*

## Memory (1)
- **M02 medium** `engine/hcSortedList.h:410` hcSortedList.h — 1 `new` and 1 `delete` expression(s) (L410, L423): each is an ownership decision made by hand — std::vector / std::make_unique / std::array.

## Const-correctness (4)
- **C01 medium** `engine/hcSortedList.h:144` hcSortedList — 1 member function(s) look const-correct but are not declared const (verify each): sort (L144, body reads only).
- **C05 low** `engine/hcSortedList.h:144` hcSortedList — 1 function(s) whose result is the point of calling them lack `[[nodiscard]]` (sort) — e.g. a dropped `bool` from an I/O function is a silent failure.
- **C03 low** `engine/hcSortedList.h:375` hcSortedListStorage — 1 member function(s) use no instance state (removeElement (L375)): make them static or free functions (verify).
- **C05 low** `engine/hcSortedList.h:381` hcSortedListStorage — 1 function(s) whose result is the point of calling them lack `[[nodiscard]]` (extractElement) — e.g. a dropped `bool` from an I/O function is a silent failure.

Next: `tu.py check` (compiler warnings), `tu.py tidy` (misc-const-correctness for locals, modernize-*), `doxy_check.py` (the real Doxygen warnings), `usages.py` before any signature change.
