# Refactored: engine/hcSortedList

## engine/hcSortedList — before → after

| | before | after |
| --- | ---: | ---: |
| audit score | 45 | 14 |
| high / medium / low | 1 / 11 / 18 | 0 / 3 / 8 |
| public members documented | 6 / 25 | 22 / 22 |
| compiler warnings (target files) | 2 | 0 |
| compiler warnings (other headers) | 0 | 0 |
| clang-tidy diagnostics | 24 | 6 |
| doxygen warnings | 30 | 2 |
| tests referencing the unit | 1 | 1 |

before: 2026-09-25T15:10:46 @ 02d927e · pre-refactor @02d927e
after: 2026-09-25T15:20:39 @ ef268df (dirty tree: 15 files) · after hcSortedList rewrite

### Audit findings by id

| id | before | after |
| --- | ---: | ---: |
| C01 | 0 | 1 |
| C03 | 0 | 1 |
| C05 | 2 | 2 |
| D01 | 4 | 0 |
| D04 | 1 | 0 |
| L02 | 1 | 0 |
| L03 | 1 | 0 |
| L04 | 1 | 0 |
| L05 | 1 | 0 |
| L06 | 2 | 0 |
| L08 | 1 | 0 |
| L13 | 1 | 0 |
| M01 | 1 | 0 |
| M02 | 1 | 1 |
| M04 | 1 | 0 |
| S01 | 2 | 1 |
| S02 | 2 | 0 |
| S04 | 4 | 1 |
| S05 | 0 | 1 |
| S06 | 1 | 0 |
| S07 | 1 | 1 |
| S08 | 1 | 1 |
| S09 | 1 | 1 |

### Compiler warnings in the target files: 1 fixed, 0 new, 0 unchanged

**fixed**
- `engine/hcSortedList.h:143` declaration of ‘numMaxSlots’ shadows a member of ‘hcSortedList<T>’ [-Wshadow]

### clang-tidy by check

| check | before | after |
| --- | ---: | ---: |
| cppcoreguidelines-owning-memory | 6 | 2 |
| cppcoreguidelines-avoid-magic-numbers | 4 | 4 |
| cppcoreguidelines-narrowing-conversions | 4 | 0 |
| google-explicit-constructor | 2 | 0 |
| cppcoreguidelines-pro-type-member-init | 2 | 0 |
| cppcoreguidelines-special-member-functions | 2 | 0 |
| readability-simplify-boolean-expr | 1 | 0 |
| modernize-use-using | 1 | 0 |
| readability-inconsistent-declaration-parameter-name | 1 | 0 |
| cert-err33-c | 1 | 0 |

### doxygen by category

| category | before | after |
| --- | ---: | ---: |
| config | 2 | 2 |
| incomplete | 8 | 0 |
| undocumented | 20 | 0 |

## What changed

The same treatment as `hcSet`, and for the same reason one commit: in a header-only template the
storage, the memory handling, the constness and the error channel are a single edit.

`T **elements` and six hand-written `new[]`/`delete[]` pairs become a `std::vector<T*>` that stays a
**public member**, so the nineteen files using this list compile unchanged.

### Three bugs fixed

| where | what | test |
| --- | --- | --- |
| `hcSortedList.h:89`, `:101` | **a copy came out empty.** Both assignment operators called `init()`, which zeroes `numElements`, then looped `for(i=0; i<numElements; ++i)` — zero iterations — and never took `numElements` from the source. The copy constructor went through the same path. | `CopyPreservesTheElements` |
| `hcSortedList.h:387-388` | **removing a non-member dropped the last element.** The `elements[numElements-1] = NULL; --numElements;` pair sat *outside* the `if(found)` block, so a miss shrank the list. On an empty list it wrote to `elements[0xFFFFFFFF]` and left `numElements` at `0xFFFFFFFF`. | `RemovingANonMemberLeavesTheListAlone`, `RemovingFromAnEmptyListIsSafe` |
| `hcSortedList.h:116` | **`operator[]` called `exit(1)`** — a container ending the process on a bad index, under a comment calling it "a really ugly hack", with unreachable `new T()` after it. | `IndexPastTheEndThrows` |

### Two things that were not bugs but were costing

- `insertElement` allocated a whole new array on **every insert** and copied the list into it. The
  shift is in place now. The binary search that decides the position is kept **verbatim**, because
  the order it produces for equal values is what the callers' data already depends on — the test
  comparing 300 random inserts against `std::multiset` still passes.
- `sort()` was a bubble sort. It is `std::is_sorted` followed by `std::stable_sort`, which keeps both
  the O(n log n) result and the `bool` contract — *did anything have to move* — that
  `engine/hcCraftingRecipe.cpp` and the tests read. `stable_sort` because the bubble sort only
  swapped on a strict greater-than, so equal elements kept their order; there is a test for that.

### The lesson from hcSet, applied

Before making `findElement` and `hasElement` const I checked for derived classes overriding them —
the exact mistake I made in `hcSet`, where the const change turned two overrides into hidden
functions and only the whole-build warning count noticed. `src/euv.h`'s `EITcontainer` derives from
`hcSortedListStorage` but overrides only `clear()` and `initNULL()`, so nothing hides. The full clean
build was checked afterwards as well: 921 warnings, unchanged.

`sort()`'s comparator takes `T*` rather than `const T*` because several element types declare
`operator<` **non-const**. That is a finding for those units, noted
in the code.

## API changes and the call sites updated

| change | call sites | done |
| --- | --- | --- |
| `T **elements` → `std::vector<T*>` | `list.elements[i]` unchanged everywhere | none needed |
| capacity constructors `explicit` | 0 — nothing wrote `hcSortedList<T> l = 4;` | — |
| `findElement`, `hasElement` const and `[[nodiscard]]` | 0 derived overriders (checked) | — |
| `operator[]` throws instead of `exit(1)` | 0 — no caller tested for the old behaviour | the test that pinned the exit now expects the throw |
| capacity parameter renamed to `numSlots` | 0 — a parameter name | clears the 2 strict warnings |

## Behaviour changes (each one deliberate)

- The three bugs stop happening: copies carry their elements, a failed removal changes nothing, and
  a bad index throws rather than ending the process.
- `removeElement` returns the **first** match rather than the last. Only observable if the same
  address was inserted twice; `findElement` always returned the first, so the two now agree.
- `clear()` leaves `elements` an empty vector rather than a null pointer.

## Deliberately left, with reason

| left | reason |
| --- | --- |
| `init`/`clear` public (`S07` ×2, 2 of the 3 remaining mediums) | `src/euv.h`'s `EITcontainer` and others call them. Making them private is a separate call-site change. |
| `new T(...)` / `delete` in `hcSortedListStorage` (`M02`) | The owning variant shares the base's `std::vector<T*>`, so ownership is manual by construction. Changing that means it no longer shares the base's storage — a design change. |
| the slicing hazard | Assigning an `hcSortedListStorage` through an `hcSortedList<T>&` copies the pointers and then two owners free them. Documented as a `\warning`; a non-virtual base assignment cannot prevent it. |
| the name | It is a sorted *list* of pointers, which is accurate; no rename needed. |

## Verification

| check | result |
| --- | --- |
| `make clean && make -j16` | exit 0, **921 warnings, 0 errors, 102 s** — unchanged from before this unit |
| `make check` | **13 hcSortedList tests, all passing**, where there were 12 with 2 skipped |
| `make check SANITIZE=1` | green, no sanitizer report |
| `tu.py check` on the header | 2 → **0** strict warnings |
| `tu.py tidy` | 24 → **6** |
| `doxy_check.py` | 30 → **0** attributable to the header |
| `genmakedeps.py --check` | clean |

Project audit score **5838 → 5807**; documented members 1658 → 1674.

### The safety net is now clean

With this unit the whole suite has **no skipped test and no sanitizer suppression left**: 103 tests
across five suites, all passing, plain and under `SANITIZE=1`. Every bug the characterization tests
were written to pin — fourteen of them across five units — is fixed.

## Next candidates

**`engine/negotiator`** (M, audit 32) and **`engine/hcTimetable`** (XL, audit 175, kept by decision)
are the two level01 units left.

Two project-wide steps are queued in `NOTES.md`: the **standard-header include pass** (73 files reach
`<sstream>`/`<iomanip>`/`<filesystem>` through `hcTools.h`) and the **`hcTools` split by theme** with
the solar physics moving out of the engine.

`track.py rank` top of the project, all outside level01: `src/instrument` 232, `engine/hcMenu` 228,
`engine/hcItem` ~230, `engine/hcDFragment3D` 169, `engine/hcCSP` 155.
