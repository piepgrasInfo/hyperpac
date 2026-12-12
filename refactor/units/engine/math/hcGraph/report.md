# Refactored: engine/math/hcGraph

## engine/math/hcGraph — before → after

| | before | after |
| --- | ---: | ---: |
| audit score | 79 | 4 |
| high / medium / low | 2 / 24 / 21 | 0 / 0 / 4 |
| public members documented | 7 / 40 | 24 / 24 |
| compiler warnings (target files) | 3 | 0 |
| compiler warnings (other headers) | 0 | 0 |
| clang-tidy diagnostics | 55 | 4 |
| doxygen warnings | 34 | 2 |
| tests referencing the unit | 0 | 1 |

before: 2026-09-27T02:52:40 @ a93135d
after: 2026-09-27T11:15:39 @ 334f59e (dirty tree: 4 files)

### Audit findings by id

| id | before | after |
| --- | ---: | ---: |
| C01 | 3 | 0 |
| D01 | 9 | 0 |
| D04 | 1 | 0 |
| L02 | 1 | 0 |
| L04 | 1 | 0 |
| L05 | 1 | 0 |
| M02 | 1 | 0 |
| M03 | 1 | 0 |
| M06 | 4 | 0 |
| M07 | 1 | 0 |
| M08 | 1 | 1 |
| S01 | 4 | 1 |
| S02 | 2 | 0 |
| S05 | 3 | 0 |
| S06 | 1 | 0 |
| S07 | 4 | 0 |
| S08 | 4 | 0 |
| S09 | 4 | 2 |
| T01 | 1 | 0 |

### Compiler warnings in the target files: 3 fixed, 0 new, 0 unchanged

**fixed**
- `engine/math/hcGraph.cpp:47` declaration of ‘name’ shadows a member of ‘hcGraphNode_YdirYweight’ [-Wshadow]
- `engine/math/hcGraph.cpp:190` declaration of ‘name’ shadows a member of ‘hcGraphNode_NdirNweight’ [-Wshadow]
- `engine/math/hcGraph.cpp:166` ‘ - copy’ directive writing 7 bytes into a region of size between 1 and 100 [-Wformat-overflow=]

### clang-tidy by check

| check | before | after |
| --- | ---: | ---: |
| cppcoreguidelines-pro-bounds-array-to-pointer-decay | 11 | 0 |
| bugprone-derived-method-shadowing-base-method | 9 | 1 |
| cppcoreguidelines-avoid-magic-numbers | 6 | 2 |
| cert-err33-c | 6 | 1 |
| cppcoreguidelines-pro-type-member-init | 5 | 0 |
| modernize-avoid-c-arrays | 4 | 0 |
| cppcoreguidelines-explicit-virtual-functions,modernize-use-override | 4 | 0 |
| cppcoreguidelines-special-member-functions | 4 | 0 |
| google-explicit-constructor | 2 | 0 |
| cppcoreguidelines-owning-memory | 1 | 0 |
| modernize-use-auto | 1 | 0 |
| misc-const-correctness | 1 | 0 |
| modernize-use-using | 1 | 0 |

### doxygen by category

| category | before | after |
| --- | ---: | ---: |
| config | 2 | 2 |
| incomplete | 2 | 0 |
| undocumented | 30 | 0 |

## What changed, by pass

- **Tests first** (`a467e51`) — 12 characterization tests; Y1 and Y3 pinned as they were.
- **Y2** (`8f4c4bc`) — the node names are `std::string`, as decided; hcCSP's writes and prints follow.
- **A** (`d164757`) — `numNeighbors()` instead of the reference members (Y1, decided; hcCSP.cpp:335, 337); the
  `initNULL`/`init`/`clear` triads and clearing destructors gone (the plain node's hiding `clear()` is Y3,
  decided); constructors that construct; the edge struct initialised and declared as a struct; rule of zero
  for the weighted node and both graphs, defaulted moves and assignment beside the plain node's renaming copy
  constructor; `explicit`.
- **C + D** (`fc7ad55`) — const counts and `dump()`; `setNeighbor()` hands its `make_unique`d edge to the owning
  set, its unreachable failure branches gone; commented-out `printf`s; `setName()`'s parameter no longer
  shadows; guard.
- **E** (`d52b79d`) — `\file`, both flavours, ownership (the graphs own their nodes: heap only), edge
  directions and what each count includes, `forwardCost` as the A* heuristic, copies and assignment.
- **F** (`334f59e`) — `static_assert`s; duplicates; const counts; assignment's naming. 16 tests.

## API changes and the call sites updated

- `numNeighbors` member → `numNeighbors()`: `engine/hcCSP.cpp:335, 337`.
- `name` `char[100]` → `std::string`, `setName(const std::string &)`: `engine/hcCSP.cpp` — six `sprintf(name, …)`
  became assignments (25, 41, 105, 295, 319, 608) and eight `printf("%s", …name)` take `.c_str()` (470, 508,
  563, 654, 729, 879, 881). `engine/testEnv.cpp` passes literals and compiles unchanged.
- `initNULL()`/`init()`/`clear()` removed from all four classes (nothing outside called them); `explicit` on
  the count constructors; the edge struct's `_struct` tag gone (unused).

## Behaviour changes (each one deliberate)

- **Y1** — a copied weighted node counts its own neighbours; both nodes can be assigned.
- **Y2** — names of any length (was a buffer overflow at 100, or 93 for a copy).
- **Y3** — the plain node's `clear()` is hcSet's: it empties the neighbours (it reset only the name).

## Deliberately left, with reason

- **S09** public `name`, `forwardCost`: labels and a heuristic the A* code sets and reads directly.
- **S01 (low)** the plain node's copy constructor is not memberwise on purpose: a copy is renamed.
- **M08** `setNeighbor(hcGraphNode_YdirYweight *)`: the pointer is stored as the edge's neighbour; documented
  as not owned. `hcNode` holds and passes the same pointers.
- tidy's 4: the slot counts 10 and 16, `dump()` hiding `hcSet::dump()` with the same signature (documented),
  `fflush`'s ignored result.
- `engine/testEnv.cpp:168-194` puts stack nodes into an owning graph — recorded in BUGS.md for that unit.

## Verification

- full build `make -k -j16 all`: 0 errors; hcCSP, hcNode and testEnv compile.
- tests: 23 suites green, plain and under ASan/UBSan; `test_hcGraph` 16.
- `tu.py check --werror` 0; `doxy_check.py` 0 besides the Doxyfile's 2 config notices.
- The skill's reader did not count `override` as virtual (S05 here); fixed (skills repo `50d5655`), snapshot
  retaken: 5 → 4.

## Commits

`a467e51` tests · `6e38828` plan · `8f4c4bc` Y2 · `d164757` A (Y1, Y3) · `fc7ad55` C + D · `d52b79d` E ·
`334f59e` F
