# Refactoring plan: engine/hcSet

Files: `engine/hcSet.h` (header-only, 595 lines). Classes: `hcSet<T>`, `hcSetStorage<T>`, `hcDualSet<T1,T2>`.
Snapshot `before` taken 2026-09-24 @ 6c01918.

| | before |
| --- | ---: |
| audit score (high / medium / low) | 66 (4 / 13 / 20) |
| public members documented | 9 / 39 |
| compiler warnings in the target files | 2 (`-Wshadow`, constructor parameters named like members, `:71`, `:154`) |
| clang-tidy diagnostics | 33 (`bugprone-inc-dec-in-conditions` ×9, `cppcoreguidelines-owning-memory` ×7, narrowing ×4, special-member ×3, explicit ×3, …) |
| doxygen warnings | 67 (undocumented 47, incomplete 20) |
| tests referencing the unit | none |

Call sites (`usages.py hcSet`): 18 files outside the unit use it (35 name it, including 24 that only include the header). Instantiations: `hcSet<hcGraphNode_NdirNweight>` (13 lines), `hcSet<DelPoint>` (11), `hcSet<hcDObjectND<…>>` (8, the scene graph: `hcSceneND.h` iterates it 10×), `hcSet<hcCSP_variableNode>`, `hcSet<hcAstarNode>`, `hcSet<Application>`, `hcSet<Magline3D>`. `hcDualSet`: **one user, `engine/skeleton.h`** (bone/transform pairing) — which can never have called `removeElement` (see the recursion below).

## What this container is

A slot array of *non-owning* `T*` (`elements`) with a parallel `bool occupied[]` and three cursors (`firstFreeSlot`, `lastOccSlot`, `numFreeSlots`). Appending returns a slot index, removing leaves a hole, indices are stable — users iterate `for (i = 0; i <= lastOccSlot; ++i) if (isSlotOccupied(i))` (`engine/hcSceneND.h`) and keep the returned index. `hcSetStorage<T>` is the *owning* variant: `removeElement` deletes, assignment deep-copies with `new T(*other.elements[i])` (`:421`), `extractElement` hands ownership back. `hcDualSet` pairs each `T1*` with a `T2*` in a parallel array. There is no standard container with stable integer slots and reuse of the lowest free one; the closest is `std::vector<T*>` with `nullptr` as "free" — which is also exactly what `occupied[]` duplicates: every write to `occupied[i]` is paired with `elements[i] = &object` or `= NULL` (`:257–258`, `:293–294`, `:334–335`), so the flag array is redundant.

## Findings that decide the plan

- [x] **M01 high** `:31–32` — confirmed: `T **elements`, `bool *occupied` owned raw arrays, six `new[]`/`delete[]` pairs by hand.
- [x] **S01 high** `:495` hcDualSet — confirmed and worse: no copy constructor or assignment, so a copy shares `otherElements` and the base copy shares `elements`; the destructor then deletes `otherElements` twice. Unused anyway (see below).
- [x] **S01 medium** `:22` hcSet, `:377` hcSetStorage — confirmed: copy/assign/dtor by hand, no moves; the copy constructor delegates to `operator=` on an unconstructed object (`:81`, `:398`, S04).
- [x] **S02 medium** `:34`, `:381`, `:501` — confirmed: `hcSet<T> s = 4;` compiles.
- [x] **S07 medium** `:41–43`, `:504–506` — confirmed: `initNULL/init/clear` triads; `hcDualSet`'s constructor runs `hcSet::init` twice (`:514` via the base, `:517` via its own `init`), the first allocation is freed by the `clear()` inside the second `init` — correct by accident.
- [x] **M02 medium**, **D01** (three classes without a class doc, 47 undocumented members), **T01** — confirmed.
- [x] **Bug (heuristics missed; tidy `bugprone-inc-dec-in-conditions` ×9): out-of-bounds read in the free-slot scan.** `:207`, `:261`, `:299`: `while (occupied[++firstFreeSlot] && firstFreeSlot < numMaxSlots);` reads `occupied[firstFreeSlot]` *before* comparing the index with the bound, so when every slot up to the end is occupied the scan reads one past the array. Undefined behaviour that AddressSanitizer will show in the first characterization test that fills a set.
- [x] **Bug: `hcDualSet::removeElement` calls itself** (`:582` — `removeElement(object)` resolves to the overload being defined, not `hcSet<T1>::removeElement`): unconditional infinite recursion. Never triggered, so `skeleton.h` does not remove from it — verify which members it uses (`usages.py hcDualSet`, then the member names in `skeleton.h`).
- [x] **Bug (edge case, verify with a test): silent overwrite after `appendElementAtPos` fills the last slot.** `appendElement` writes to `elements[firstFreeSlot]` (`:257`) before it checks capacity (`:260`); `appendElementAtPos` on the last free slot (`:298`) decrements `numFreeSlots` to 0 without moving `firstFreeSlot` off a slot that may now be occupied, so the next `appendElement` overwrites that slot and only then expands.
- [x] **Slicing hazard**: `hcSetStorage` assigned through an `hcSet<T>&` uses `hcSet::operator=` (`:91`, non-virtual) — a shallow copy of owned pointers, then two destructors delete them.
- [x] **C01**: `operator[](uint) const` returns a non-const `T&` (`:114`) — const-correctness inverted; `findElement/hasElement` should be const.
- [x] **L04**: errors go to `printf`/`cerr` (`:243`, `:283`, `:289`, `:570`, `:586`); `operator[]` throws `std::out_of_range` (`:118`) — two error strategies in one class.
- [x] **L03/L08**: `<stdio.h>`, `<stdlib.h>`; `typedef unsigned int uint` (`:10`) repeated in `hcSortedList.h:10`, `hcTools.h:34`, `hcVec.h`.
- [x] **Duplication**: `removeElement`'s bookkeeping is copied four times (`:323`, `:435`, `:464`, `:580`); the "recompute `lastOccSlot`" loop appears five times.

## What a portfolio reviewer would notice first

- A hand-written container in 2026: raw `T**`, `NULL`, `printf` error messages, `initNULL()`.
- The `++index` inside the `while` condition, read before the bounds check.
- Three classes, none with a sentence saying what they are for or who owns the elements.
- `hcDualSet` — a `removeElement` that calls itself, and a copy that double-frees.

## Plan

Option A (recommended): **replace the implementation, keep the interface.** A single `hcSlotSet<T>` (or keep the name `hcSet`) over `std::vector<T*>` where `nullptr` means free, with the same operations and the same slot semantics, so the 18 call-site files compile unchanged; `hcSetStorage<T>` becomes `std::vector<std::unique_ptr<T>>` with the same names. Option B (in place) keeps `occupied[]` and fixes each bug individually — more code, same risk, no gain.

| # | Findings | Change | Behaviour | API / call sites | Pass |
| --- | --- | --- | --- | --- | --- |
| 1 | T01 | characterization tests for `hcSet<int>` and `hcSetStorage<std::string>`: append returns 0,1,2; remove middle keeps other indices; append after remove reuses the lowest free slot; fill to capacity and beyond (expand keeps contents — **runs the `:207` scan under ASan**); `appendElementAtPos` then `appendElement` (documents the overwrite); deep copy of `hcSetStorage`; `operator[]` on a free slot throws | — | — | tests |
| 2 | S01 | `hcDualSet`: fix the recursion (`hcSet<T1>::removeElement`), make it non-copyable (`= delete`) or give it the same vector-based members as item 3; or replace it in `skeleton.h` by two parallel `hcSet`s / a `std::vector<std::pair<T1*, T2*>>` and delete the class | preserved for `skeleton.h` | 1 file (`engine/skeleton.h`) | A |
| 3 | S07 S01 S02 M01 M02 | `hcSet<T>`: members `std::vector<T*> slots_; uint numOccupied_ = 0; uint firstFree_ = 0; uint lastOccupied_ = 0;` — no `occupied[]`, rule of zero, `explicit hcSet(uint capacity = 4)`, no `init/initNULL/clear` (`clear()` kept as "remove all", one line) | preserved: same indices for the same sequence of calls (pinned by item 1); the OOB read and the overwrite go away | `numMaxSlots`, `occupied`, `elements` were public: grep shows no external write; reads of `numMaxSlots`/`lastOccSlot` (scene graph loops) become `capacity()`/`lastOccupiedSlot()` — ~6 files | A/B |
| 4 | S01 M01 | `hcSetStorage<T>` over `std::vector<std::unique_ptr<T>>`; `removeElement` erases, `extractElement` returns `std::unique_ptr<T>` (or releases into the caller's pointer as today), copy = deep copy via `= default`-able members? no: `unique_ptr` is not copyable → keep a hand-written copy (rule of five, copy-and-swap) — the one place that earns it | preserved | `extractElement` signature: keep `bool extractElement(T&)` for the callers, add the `unique_ptr` form | A/B |
| 5 | C01 | `operator[]` const/non-const overloads; `findElement`, `hasElement`, `isSlotOccupied` const; `[[nodiscard]]` on `appendElement`'s index | preserved | none | C |
| 6 | L04 | one error strategy: out-of-range → `std::out_of_range` everywhere (already thrown by `operator[]`); the `printf` branches in `appendElementAtPos` return `false` silently or throw — decide (question) | changed for two error paths (a message no longer printed) | none | D |
| 7 | L03 L08 | `<cstdio>` gone (no printf left), `uint` from one shared typedef (cross-unit: `hcTypes.h`, question) | — | — | D |
| 8 | D01 | class docs: slot semantics, non-owning vs owning, stable indices, iteration idiom, thread-safety (none); every member | — | — | E |
| 9 | F | `static_assert(std::is_nothrow_move_constructible_v<hcSet<int>>)`, `!std::is_convertible_v<uint, hcSet<int>>`; sanitizer run | — | — | F |

## Test strategy

Fully testable in isolation (a template over `int`): the battery from `test_scaffold.py` plus the slot-semantics cases in item 1, each written against the *current* implementation first. Two of them will fail today (the ASan read at capacity, the overwrite edge case): keep them as `TODO_TEST` with the finding id until item 3, then turn them green. `hcSetStorage<std::string>` under ASan/LSan proves the ownership rewrite. Iteration-order tests use the scene graph's idiom so that the idiom keeps working.

## Behaviour changes proposed

- Item 6: two `printf` error messages become exceptions or silent `false` returns.
- The `:207`/`:261`/`:299` out-of-bounds reads disappear (UB → defined behaviour); no caller can have relied on them.

## Deferred, with reason

- Replacing `hcSet` at its call sites with standard containers directly (the scene graph and the Delaunay code lean on stable indices): a larger design change per user; the wrapper keeps that option open.
- The shared `uint` typedef (`hcTypes.h`): touches five headers, decide once for the project.

## Questions for the user

1. Keep the name `hcSet` (it is not a set — pointer identity, stable slots, duplicates allowed) or rename to `hcSlotSet` while the implementation changes anyway? 18 files either way.
2. Error strategy for containers: exceptions (as `operator[]` already does) or `bool` returns? This decision also covers `hcSortedList`.
3. `hcDualSet`: keep and fix for `skeleton.h`, or replace its one use and delete the class (recommended if `skeleton.h` uses only append/lookup)?

## Risks

- The scene graph (`hcSceneND.h`, `hcDObjectND.h`) reaches into `numMaxSlots`/`lastOccSlot` directly; those become accessors — every renderer object recompiles (they include `negotiator.h` anyway).
- `hcSet<Application>`/`hcSet<Magline3D>` store objects owned elsewhere: the non-owning contract has to be written down, otherwise the `unique_ptr` variant gets used by mistake.

## Size estimate

**M** — half a day: the rewrite is ~200 lines, the tests ~150. Touches `engine/hcSortedList.h` only through the shared `uint`/error-strategy decisions; the scene graph and Delaunay units recompile and re-run their (future) tests.
