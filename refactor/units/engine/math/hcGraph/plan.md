# Refactoring plan: engine/math/hcGraph

Files: `engine/math/hcGraph.h`, `engine/math/hcGraph.cpp`. Classes: hcGraphNodeStruct_YdirYweight_struct, hcGraphNode_YdirYweight, hcGraph_YdirYweight, hcGraphNode_NdirNweight, hcGraph_NdirNweight.
Snapshot `before` taken 2026-09-27T02:52:40 @ a93135d.

| | before |
| --- | ---: |
| audit score (high / medium / low) | 79 (2 / 24 / 21) |
| public members documented | 7 / 40 |
| compiler warnings in the target files | 3 |
| clang-tidy diagnostics | 55 |
| doxygen warnings | 34 |
| tests referencing the unit | none |

Call sites: `engine/hcCSP.{h,cpp}` — the constraint solver's nodes and graph derive from the plain node and
graph; they `sprintf` into `name` (cpp:25, 41, 105, 295, 319, 608), print it with `%s` (8 lines) and read
`numNeighbors` (cpp:335, 337). `engine/hcNode.cpp:242-287` — the A* node holds a weighted node and walks its
slots (`numMaxSlots`, `occupied`, `elements[i]->edgeDir/neighbor/edgeWeight`). `engine/testEnv.cpp:168-196` —
an A* demo, unreachable (see below).

## What this unit is

Two graph flavours on the slot containers of `engine/hcSet`: a node is the set of its edges. The **weighted,
directed** node (`_YdirYweight`) owns one small struct per edge (weight, direction -1/0/1, neighbour); the
**plain** node (`_NdirNweight`) is a non-owning set of its neighbours. Each has an owning graph — an
`hcSetStorage` of nodes with a name and nothing else. Edges are set from both ends by default.

## Defects

| id | where | what |
| --- | --- | --- |
| **Y1** | `h:23` | the weighted node's `uint &numNeighbors` is a reference member bound to the base's counter; the implicit copy constructor **copies the reference**, so a copy reports the original's count (`ACopiedWeightedNodeCountsTheOriginalsNeighbours`). Its assignment is implicitly deleted. The plain node has the same member and a copy constructor written to rebind it. Latent: nothing copies a weighted node. |
| **Y2** | `cpp:50`, `:166`, `:193` | `name` is `char[100]`, written with unbounded `sprintf`: `setName()` of 100 characters or more, or copying a plain node whose name has 93 or more (`"%s - copy"`), **overflows the buffer**. hcCSP does the same (`hcCSP.cpp:25, 295`). |
| **Y3** | `cpp:174-177` | the plain node's `clear()` hides `hcSet::clear()` and resets only the name; the neighbours stay (`APlainNodesClearResetsOnlyTheName`). Nothing outside calls it — hcCSP's classes define their own. |

Found for another unit: `engine/testEnv.cpp:168-194` appends five **stack** nodes to an owning
`hcGraph_YdirYweight`, which deletes them when it goes out of scope. Unreachable (testEnv is parked).

## Findings

- **S01, S07, S08** — `initNULL`/`init`/`clear` triads, four of them empty in the graphs; destructors that only
  call `clear()`, which `hcSetStorage`'s destructor does anyway. Constructors that construct, rule of zero.
- **S02** — the node and graph constructors taking a count are implicit. `explicit`.
- **C01** — the edge counts and `dump()` const (`dump()` also hides `hcSet::dump() const` with a non-const
  virtual).
- **L** — the edge struct is `struct ... {} typedef ...;`, members uninitialised; `printf` errors; the
  `setNeighbor` failure branches are unreachable (`hcSet::appendElement` always succeeds, growing first), so
  the `new` there always reaches its owner; commented-out `printf`s; guard `GRAPH_H`.

## Plan

| # | Findings | Change | Behaviour | API / call sites | Pass |
| --- | --- | --- | --- | --- | --- |
| 1 | T01 | characterization tests | — | — | tests |
| 2 | Y1–Y3 | as decided | per decision | per decision | fixes / A |
| 3 | S01, S07, S08, S02 | constructors that construct, rule of zero, `explicit`, initialised edge struct | preserved | `initNULL`/`init`/`clear` removed where nothing outside calls them | A |
| 4 | C01 | const counts and `dump()`; `[[nodiscard]]` | preserved | — | C |
| 5 | L | errors through `PRINTERR`, the dead branches and comments, `using`-free struct, guard, C headers | output only | — | D |
| 6 | D | `\file`, the two flavours, ownership, edge directions, every member | — | — | E |
| 7 | | the new contract | — | — | F |

## Questions for the user

Y1 (the reference members, used by hcCSP), Y2 (the name buffers), Y3.

## Decided, 2026-09-27

**Y1: an accessor** `numNeighbors()` (hcCSP.cpp:335, 337 follow). **Y2: `std::string`** (hcCSP's writes and prints
follow), its own commit. **Y3: removed** — `clear()` is hcSet's. Y1 and Y3 go with pass A.
