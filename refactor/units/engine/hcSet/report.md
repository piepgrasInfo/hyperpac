# Refactored: engine/hcSet

## engine/hcSet — before → after

| | before | after |
| --- | ---: | ---: |
| audit score | 61 | 16 |
| high / medium / low | 3 / 13 / 20 | 0 / 3 / 10 |
| public members documented | 9 / 39 | 36 / 36 |
| compiler warnings (target files) | 2 | 0 |
| compiler warnings (other headers) | 17 | 17 |
| clang-tidy diagnostics | 33 | 3 |
| doxygen warnings | 69 | 2 |
| tests referencing the unit | 1 | 1 |

before: 2026-09-25T14:09:34 @ 484ad59 · pre-refactor @484ad59
after: 2026-09-25T14:57:51 @ a4714dd (dirty tree: 9 files) · after hcSet rewrite

### Audit findings by id

| id | before | after |
| --- | ---: | ---: |
| C03 | 0 | 1 |
| C05 | 2 | 2 |
| D01 | 6 | 0 |
| D04 | 1 | 0 |
| L02 | 1 | 0 |
| L03 | 1 | 0 |
| L04 | 1 | 0 |
| L05 | 1 | 0 |
| L06 | 2 | 0 |
| L08 | 1 | 0 |
| M01 | 2 | 0 |
| M02 | 1 | 1 |
| M04 | 1 | 0 |
| S01 | 3 | 1 |
| S02 | 3 | 0 |
| S04 | 3 | 1 |
| S05 | 0 | 1 |
| S06 | 1 | 0 |
| S07 | 2 | 2 |
| S08 | 2 | 2 |
| S09 | 2 | 2 |

### Compiler warnings in the target files: 1 fixed, 0 new, 0 unchanged

**fixed**
- `engine/hcSet.h:154` declaration of ‘numMaxSlots’ shadows a member of ‘hcSet<T>’ [-Wshadow]

### clang-tidy by check

| check | before | after |
| --- | ---: | ---: |
| bugprone-inc-dec-in-conditions | 9 | 0 |
| cppcoreguidelines-owning-memory | 7 | 1 |
| cppcoreguidelines-narrowing-conversions | 4 | 0 |
| google-explicit-constructor | 3 | 0 |
| cppcoreguidelines-special-member-functions | 3 | 0 |
| cppcoreguidelines-pro-type-member-init | 2 | 0 |
| misc-const-correctness | 0 | 2 |
| modernize-use-nodiscard | 1 | 0 |
| modernize-use-using | 1 | 0 |
| readability-simplify-boolean-expr | 1 | 0 |
| modernize-use-nullptr | 1 | 0 |
| readability-inconsistent-declaration-parameter-name | 1 | 0 |

### doxygen by category

| category | before | after |
| --- | ---: | ---: |
| config | 2 | 2 |
| incomplete | 20 | 0 |
| undocumented | 47 | 0 |

## What changed

Four commits. For a header-only template the passes are not separable — the storage, the memory
handling, the constness and the error channel are one edit — so the rewrite is one commit and the
documentation, contract and follow-ups are the others.

| commit | what |
| --- | --- |
| `c9b1181` | the rewrite over `std::vector`, four bugs fixed, interface unchanged |
| `6e1817d` | documentation and the contract as `static_assert`s |
| `a4714dd` | the capacity parameters stop shadowing the members |
| `71d3d68` | **a regression I introduced and the build caught** — see below |

The container is a *slot array*: `appendElement` returns an index, that index keeps referring to
the same object until it is removed, and removing leaves a hole the next append fills. Eighteen
files depend on that, and the scene graph, the graph code and the Delaunay triangulation hold the
indices. The storage was two hand-managed raw arrays with six `new[]`/`delete[]` pairs, an
`initNULL`/`init`/`clear` triad, and a copy constructor that delegated to `operator=` on an
unconstructed object. It is now `std::vector<T*>` and `std::vector<bool>`, **both still public**, so
`set.elements[i]` and `set.occupied[i]` compile unchanged across the project and hcSet needs no
special members of its own beyond a virtual destructor.

### Four bugs fixed

| where | what | test |
| --- | --- | --- |
| `hcSet.h:207`, `:261`, `:299` | `while(occupied[++firstFreeSlot] && firstFreeSlot < numMaxSlots);` reads the slot *before* comparing the index with the bound, so a full set read one past the array | `FullSetIsNeverLeftWithoutAFreeSlot` |
| `hcSet.h:257` + `:298` | `appendElement` wrote `elements[firstFreeSlot]` before checking capacity, and `appendElementAtPos` left `firstFreeSlot` on an occupied slot after taking the last free one — together they silently overwrote an element | `AppendAfterFillingTheLastSlotByPosition` |
| `hcSet.h:582` | `hcDualSet::removeElement` called **itself** instead of `hcSet<T1>::removeElement`. `hcSet::clear()` reaches it through the virtual call for every occupied slot, so clearing or destroying a non-empty one overflowed the stack — and `engine/skeleton.cpp:29` does exactly that on a set filled at `:373`. **A live crash in the animation path**, not a latent one. | `ClearOfANonEmptySetIsSilent`, `RemoveElement` |
| `hcSet.h:546` | `hcDualSet` never overrode `expand()`, so once the base grew, `appendElement` wrote `otherElements` past the end of its parallel array | `GrowsBothSidesTogether` |

### And one bug I introduced

Making `findElement` and `hasElement` `const` broke `hcAstarNodeSet` (`engine/hcNode.h:84`): it
declares both non-const, so they stopped *overriding* the base virtuals and started *hiding* them.
A call through an `hcSet<hcAstarNode>&` would have run the base's address comparison instead of
`hcAstarNodeSet::sameAs()`'s value comparison.

The full clean build is what caught it — **921 warnings became 995**, all 74 of them
`-Woverloaded-virtual` on `hcSet.h`, one per instantiation. Nothing else would have: the tests all
passed, because no test goes through a base reference. Both overrides are `const` and marked
`override` now, which turns this class of mistake into a compile error, and the build is back to
921. This is the argument for taking a whole-build warning baseline per unit rather than only the
target file's.

## API changes and the call sites updated

| change | call sites | done |
| --- | --- | --- |
| `T **elements` → `std::vector<T*>` | `set.elements[i]` unchanged everywhere; 5 sites aliased the raw array | `src/delaunayTriangulationSpherical.cpp`: `DelVert **elements = vertices.elements;` → `auto &elements = …` |
| `bool *occupied` → `std::vector<bool>` | `set.occupied[i]` unchanged; 4 alias sites, 1 pass-through | the Delaunay aliases as above; `engine/hcScene3D.cpp:69` passes `&occupied`, and `PhysicalWorld`'s parameter and member become `const std::vector<bool>*` — `std::vector<bool>` has no contiguous bool storage to point at. That call sits behind `physicsEnabled = false`, set two lines above it. |
| capacity constructors `explicit` | 0 — nothing wrote `hcSet<T> s = 4;` | — |
| `findElement`, `hasElement` `const` | 1 derived class | `hcAstarNodeSet`, above |
| capacity parameter renamed `numMaxSlots` → `numSlots` | 0 — a parameter name | clears the last 2 strict warnings |
| `printf` → `PRINTERR` | 0 | — |

## Behaviour changes (each one deliberate)

- The three bugs above stop happening: no out-of-bounds read, no lost element, no stack overflow,
  no write past the parallel array.
- **Error strategy**, as decided: `std::out_of_range` for a bad index, which `operator[]` already
  threw; `PRINTERR` and a `bool`/`-1` for the failures a caller is meant to handle. The `printf`
  and `cerr` calls are gone, so those messages move channel.
- `clear()` leaves capacity 0 as before, but `elements` is an empty vector rather than a null
  pointer — the one test that checked `s.elements == nullptr` now checks `.empty()`.

## Deliberately left, with reason

| left | reason |
| --- | --- |
| the `occupied` array (`\todo` in the header) | It is redundant: a slot is occupied exactly when `elements[i]` is not nullptr, and every write to one is paired with the other. Removing it touches the **53 places** that read `set.occupied[i]` directly — its own change. |
| `init`/`clear` as public API (`S07` ×2, the 2 remaining mediums) | Called from outside: `engine/hcCSP.cpp:330,617,618`, `engine/hcMenu.cpp:902`, `engine/skeleton.cpp:47`. Making them private is a separate call-site change. |
| `new T(...)` / `delete` in `hcSetStorage` (`M02`) | The owning variant shares the base's `std::vector<T*>`, so ownership is manual by construction. Giving it `std::vector<std::unique_ptr<T>>` means it no longer shares the base's storage — a design change, not a cleanup. |
| the slicing hazard | Assigning an `hcSetStorage` through an `hcSet<T>&` copies the pointers and then two owners free them. A non-virtual base assignment cannot prevent it; documented as a `\warning`. |
| `operator[] const` returning a mutable `T&` (`C01`) | Deliberate and now documented: for a container of non-owning pointers, a const set means the *set* cannot change, not that the pointees are const. |
| the name `hcSet` | It is not a set — pointer identity, stable slots, duplicates allowed — but renaming it touches 18 files for no behavioural gain. |

## Verification

| check | result |
| --- | --- |
| `make clean && make -j16` | exit 0, **921 warnings, 0 errors, 102 s** — the same as before this unit, after the override regression was fixed |
| `make check` | **21 hcSet tests, all passing**, where there were 18 with 3 skipped |
| `make check SANITIZE=1` | green, no sanitizer report — this is where the hcDualSet stack overflow used to appear |
| `tu.py check` on the header | 2 → **0** strict warnings |
| `tu.py tidy` | 33 → **3** |
| `doxy_check.py` | 69 → **0** attributable to the header |
| `genmakedeps.py --check` | clean |

Project audit score **5884 → 5838**; documented members 1631 → 1658.

## Next candidates

**`engine/hcSortedList`** is the natural next unit: the same shape as this one, the same decisions
already taken (vector-backed storage, `std::out_of_range` for a bad index, `PRINTERR` otherwise),
and it holds the last two skipped tests in the project — an empty copy and a dropped element — plus
an `exit(1)` in `operator[]` that this unit's error strategy removes.

Then `engine/negotiator` and `engine/hcTimetable`, and the two project-wide steps queued in
`NOTES.md`: the standard-header include pass and the `hcTools` split.
