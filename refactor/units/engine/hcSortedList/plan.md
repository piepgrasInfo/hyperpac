# Refactoring plan: engine/hcSortedList

Files: `engine/hcSortedList.h` (header-only, 418 lines). Classes: `hcSortedList<T>`, `hcSortedListStorage<T>`.
Snapshot `before` taken 2026-09-24 @ 6c01918.

| | before |
| --- | ---: |
| audit score (high / medium / low) | 55 (3 / 11 / 18) |
| public members documented | 6 / 25 |
| compiler warnings in the target files | 2 (`-Wshadow`, `:62`, `:144`) |
| clang-tidy diagnostics | 25 (`cppcoreguidelines-owning-memory` ×6, magic numbers ×4, narrowing ×4, special-member ×2, explicit ×2, `google-build-using-namespace`, …) |
| doxygen warnings | 28 (undocumented 20, incomplete 8) |
| tests referencing the unit | none |

Call sites (`usages.py`): `hcSortedList` 8 files, `hcSortedListStorage` 17 files (75 lines). Instantiations: `hcSortedListStorage<hcItem>` (31 lines), `<hcCraftingRecipe>` (17), `<hcItemType>` (11), `<hcTool>` (6) — all in the item/crafting code of the "Physics / Rig" module; `hcSortedListStorage<XuBorovskySample>` (3, `src/XuBorovskyCompare`); `hcSortedList<hcDate>` (3), `hcSortedList<hcItem>` (4).

## What this container is

An array of `T*` kept in ascending order by the element's own `<=`, `>=`, `>` (`:219–225`, `:288`): binary search for the insertion point, then a **fresh array is allocated and every pointer copied on every insert** (`:240–248`), removal shifts left (`:268–271`), `sort()` is a bubble sort (`:279–299`) for elements whose key changed. `hcSortedListStorage<T>` owns the elements (deletes on remove, deep-copies on assignment `:361`). Users take elements by index (`operator[]`) and read `numElements` directly. The standard equivalent is `std::vector<T*>` (or `std::vector<std::unique_ptr<T>>`) with `std::upper_bound` + `insert`, and `std::sort` for `sort()`; `std::multiset<T*, Less>` would also fit but loses index access, which the callers use.

## Findings that decide the plan

- [x] **L01 high** `:8` — confirmed: `using namespace std;` in a header, included by 17 files.
- [x] **M01 high** `:30` — confirmed: `T **elements` owned by hand; five `new[]`, four `delete[]`.
- [x] **L13 medium** `:117` — confirmed: `operator[]` out of range → `printf`, `exit(1)`, then unreachable `new T()` "memory leak" hack (`:114–119`, the author's own comment). `std::out_of_range`, as `hcSet::operator[]` already does.
- [x] **S01 medium** `:24`, `:319`; **S02** `:32`, `:323`; **S07** `:40–42` — confirmed (same shape as `hcSet`).
- [x] **S04 medium** `:36` — confirmed for the second assignment `operator=(const hcSortedListStorage<T>&)` (`:97–106`, no self-assignment guard); the first has one (`:84`).
- [x] **Bug (heuristics missed): copying an `hcSortedList` yields an empty list.** `operator=` (`:82–93`) calls `init(other.numMaxSlots)`, which sets `numElements = 0` (`:153`), and then loops `for (i < numElements)` (`:90`) — zero iterations, `numElements` never set. The copy constructor delegates to it (`:72`). Same in `:97–106`. `hcSortedListStorage::operator=` sets `numElements` first (`:358`) and is correct — so the bug only bites `hcSortedList<hcDate>` / `hcSortedList<hcItem>` copies (8 files; whether any copies happen is what the characterization test settles).
- [x] **Bug: removing an element that is not in an `hcSortedListStorage` drops the last element.** `:367–392`: when no match is found (`retval == -1`) the code still executes `elements[numElements-1] = NULL; --numElements;` (`:388–389`) outside the `if (retval > -1)` guard that `extractElement` (`:406–413`) and the base class (`:266–273`) have. One element silently lost per failed removal.
- [x] **Quadratic insert** (`:240–248`): a full array allocation and copy per insert — `insertElement` in a loop is O(n²) allocations. Not wrong, just what a reviewer sees first.
- [x] **Binary search corner cases** (`:212–238`): `h = numElements - 1` underflows for an empty list (guarded by `:218`), `m == h-1 || m == h` branches; only a test against `std::multiset` will say whether duplicates and boundary inserts land where they should.
- [x] **Mixed comparison requirements**: `T` must provide `<=`, `>=`, `>` (`:219`, `:221`, `:288`); the standard idiom needs only `<`.
- [x] **M02**, **D01** (both classes without a class doc), **T01**, `<stdio.h>`/`<stdlib.h>` (L03), duplicated `uint` typedef (`:10`) — confirmed.
- [x] `removeElement` in the base finds the *last* matching pointer (`:262–264` does not break) — with pointer identity there is at most one, harmless.

## What a portfolio reviewer would notice first

- `exit(1)` inside `operator[]` with a comment insulting the author.
- `using namespace std` in a header.
- A copy constructor that produces an empty list; a remove that can delete the wrong element.
- A new array per insert, and a bubble sort.

## Plan

Option A (recommended): **keep the two class names and the operations, reimplement over `std::vector`.** `hcSortedList<T>` = `std::vector<T*>` + `std::upper_bound` with `std::less<T>` applied through the pointers; `hcSortedListStorage<T>` = `std::vector<std::unique_ptr<T>>` with the same names. Option B: fix the two bugs and the `exit` in place and keep the hand-written arrays — not recommended; the rewrite is shorter than the fix.

| # | Findings | Change | Behaviour | API / call sites | Pass |
| --- | --- | --- | --- | --- | --- |
| 1 | T01 | characterization tests for `hcSortedList<int>` and `hcSortedListStorage<Key>` (a struct with only `operator<`… today it needs `<=`/`>=`/`>` too — the test documents that): sortedness after 1000 random inserts compared with `std::multiset`; duplicates; remove first/middle/last; remove a non-member (**fails today on the Storage variant, `:388`**); copy equals original (**fails today, `:90`**); `operator[]` out of range | — | — | tests |
| 2 | S07 S01 S02 M01 M02 | `hcSortedList<T>`: `std::vector<T*> items_;` rule of zero, `explicit` constructor with a `reserve`, `insertElement` = `upper_bound` + `insert` (O(log n) search, O(n) move, no allocation per call), `removeElement` = find + erase, `sort()` = `std::stable_sort` | preserved for correct programs; the two bugs are fixed (copy is a copy; removing a non-member is a no-op) | `numElements`/`numMaxSlots`/`elements` were public — external reads of `numElements` (grep: item/crafting code) become `size()`; keep a `numElements()` accessor if the churn is large | A/B |
| 3 | M01 S04 | `hcSortedListStorage<T>`: `std::vector<std::unique_ptr<T>>`, deep copy via copy-and-swap (the one hand-written copy that is justified), `extractElement` returns ownership | preserved | same names | A/B |
| 4 | L13 | `operator[]` out of range → `throw std::out_of_range` (with `at()` semantics); no `exit`, no leak | changed: exit(1) → exception | none | D |
| 5 | (comparisons) | require only `operator<` on `T` (`std::less`); `T`s that only had `<=`/`>=` gain `<` — check `hcItem`, `hcCraftingRecipe`, `hcItemType`, `hcTool`, `XuBorovskySample`, `hcDate` | preserved | up to 6 element types touched (one operator each) | A |
| 6 | C01 C05 | `findElement`, `hasElement`, `operator[]` const-correct (const and non-const overloads); `[[nodiscard]]` on `insertElement`'s index | preserved | none | C |
| 7 | L01 L03 L08 | remove `using namespace std`, `<cstdio>`… gone, shared `uint` typedef | — | 17 includers must qualify `std::` names they got for free — compile tells | D |
| 8 | D01 | class docs (ordering key, ownership, stability of indices: **none** after insert — say so), every member | — | — | E |
| 9 | F | `static_assert`s (nothrow move, not convertible from `uint`), sanitizer run of the whole test | — | — | F |

## Test strategy

Isolated, fast, deterministic: `int` and a two-field key struct; a seeded `std::mt19937` for the random insert/remove sequence compared element-by-element with `std::multiset`. The ownership variant runs under ASan/LSan with `std::string` elements. The two bug tests are written first against today's code and stay as failing `TODO_TEST`s with the finding id until item 2/3 makes them pass — the report then shows them flipping.

## Behaviour changes proposed

- `exit(1)` → `std::out_of_range` (item 4).
- Copy of `hcSortedList` becomes a real copy; removal of a non-member becomes a no-op (bug fixes — flagged as such in the report and commit).

## Deferred, with reason

- Whether the item/crafting code (`hcItem`, `hcCraftingRecipe`, `hcTool`, `hcItemType` — a game-inventory subsystem inside a solar-physics engine, 65 of the 75 `hcSortedListStorage` lines) belongs in the published repository at all: a project question, asked in the handoff. If it goes, this container's remaining users are `XuBorovskyCompare` and the `hcDate` lists.
- Replacing the wrapper by `std::vector` at the call sites.

## Questions for the user

1. Same error-strategy question as `hcSet` (exceptions vs `bool`).
2. Does the item/crafting subsystem stay in the repository? (Decides how much of this container's user base survives.)
3. Keep the names `hcSortedList`/`hcSortedListStorage`?

## Risks

- Item 5 changes the comparison requirement on six element types; a type with a subtly inconsistent `<=` vs `<` today would change its order — the multiset comparison test catches it per type if one test per instantiation is added.
- Removing `using namespace std` from a header that 17 files include will surface unqualified `string`/`cout` uses in those files; each is a one-word fix but they are in other units (allowed: a signature-level consequence, not a drive-by).

## Size estimate

**M** — half a day including the tests. Touches `hcSet` (shared decisions), the element types (`<`), and the item/crafting code (public-member reads).
