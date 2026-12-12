# Refactoring plan: engine/hcNode

Files: `engine/hcNode.h`, `engine/hcNode.cpp`. Classes: hcNode, hcAstarNode, hcAstarNode_dirGraph, hcAstarNodeSet, hcAstarSearch, hcAstarGraphSearch.
Snapshot `before` taken 2026-10-01T16:18:05 @ 8f82fff.

| | before |
| --- | ---: |
| audit score (high / medium / low) | 116 (7 / 24 / 33) |
| public members documented | 7 / 67 |
| compiler warnings in the target files | 25 |
| clang-tidy diagnostics | 113 |
| doxygen warnings | 63 |
| tests referencing the unit | tests/test_skeleton.cpp:598 |

Call sites (`usages.py`): **hcNode** is live through `engine/skeleton` — hcTransformationNode derives from it and
builds its trees through the public `children` array and `numChildren` (`skeleton.cpp:48-92`, `:123`), calls
`hcNode::clear()` (`:49`, `:80`) and `findNodeByName(&name)` (`:16`); `tests/test_skeleton.cpp` reads `children`,
`numChildren` and `parent` (`:103-106`, `:403-410`, `:596-597`). The skeleton runs only in hcDObject3D's parked mesh
pipeline and in the tests. **The A\* search** (hcAstarNode, hcAstarNode_dirGraph, hcAstarNodeSet, hcAstarSearch,
hcAstarGraphSearch) is reached only from `engine/testEnv.cpp:198-207` (`testAstar`), itself parked
(`main.cpp:570-583`, commented out). It walks `engine/math/hcGraph`'s weighted, directed nodes.

## Findings that decide the plan

Confirmed by a scratch program under ASan/UBSan (the snapshot's code, `hcNode.cpp` + `hcGraph.cpp`):

- **N1** `hcNode::copy` (`:90-97`) copies each child with `children[i]->copy(other.children[i])` — a pointer, which
  the non-explicit `hcNode(hcNode *parent, uint = 0)` (S02) turns into an empty temporary. A copied tree keeps only
  its first level: the children are renamed "noName - copy", have no children, and their parent is the
  **original's** child. The root's name gets " - copy". Every derived node's copy builds plain hcNode children,
  which the search then `static_cast`s. BUGS.md (found in skeleton); hcTransformationNode has its own deep copy since.
- **N2** `getNumLeaves` (`:81-88`) counts every node, not the leaves: a root with children a(a1) and b gives 4, not 2.
  No caller.
- **N3** `hcNode::dump` and `hcAstarNode::dump` print `parent->name`: for a root, a null dereference (UBSan:
  "member access within null pointer"). hcAstarNode_dirGraph's dump checks.
- **N4** The reset before a second search (`treeSearch :393-404`, `graphSearch :463-474`, `clearUpSolution
  :595-606`) sets `numChildren = 0` inside the loop that deletes the children: all but the first leak (LSan).
- **N5** `graphSearch` (`:484-517`): when the nodes left on the fringe are all closed, `bestBet` is null and
  `fringe.removeElement(*bestBet)` binds a reference to null (UBSan) — then prints "ERROR! ... This should not be
  possible!" for what is the ordinary result of an unreachable goal.
- **N6** `saveSolution(nullptr)` frees `pathToGoal` and returns without resetting it: the destructor frees it again
  (ASan: double free). Public; the searches pass non-null.
- **N7** `hcAstarNode_dirGraph::expand` (`:273-274`) replaces the node's child array — the empty one `hcNode::init`
  made — without freeing it: one leak per expanded node (LSan).
- **N8** `hcAstarNode_dirGraph()` leaves `graphNode` indeterminate (S08); `initNULL()` is empty. Fixed in pass A
  by a default member initializer, with a test — no behaviour to keep.
- **hcAstarSearch** has the implicit copy of its owning raw pointers (S01): a copy double-frees. Nothing copies it:
  non-copyable in pass A.
- **hcAstarGraphSearch** is declared only — no member is defined, and it cannot be constructed (no constructor; its
  base has no default one). `hcAstarSearch::graphSearch()` is the graph search.
- The goal test is `forwardCost == 0`: the header's "with the heuristic zero this is uniform cost search" is false —
  the root would be the goal. A doc correction (pass E), no behaviour change.
- **Dismissed:** S05 for hcAstarNode and hcAstarNode_dirGraph — their destructors are virtual through hcNode's.
  S05 for hcAstarSearch stands only with hcAstarGraphSearch (its one derived class).
- The rest (S, M, C, L, D in `before/audit.md`): two-phase init in all four classes, `copy()` virtuals of which two
  throw "disabled", owning raw arrays and malloc/free, 30 `NULL`, C-style casts, commented-out code, 4 printf errors,
  include guard `NODES_H`, docs 7/67.

## Plan

| # | Findings | Change | Behaviour | API / call sites | Pass |
| --- | --- | --- | --- | --- | --- |
| 1 | T01 | characterization tests: trees, copies, names, the A\* searches on small graphs (tree and graph search, optimal path, unreachable goal, a second search); bugs skipped | — | — | tests |
| 2 | N1–N7 | each fix its own commit, its test shown failing first | as decided | — | fixes |
| 3 | S01, S02, S07, S08, N8 | constructors that construct; `explicit`; `override`; copy constructors and `clone()` in place of the `copy()` virtuals; hcAstarSearch not copyable; default member initializers | preserved | `copy()` gone (no caller outside) | A |
| 4 | M01–M03 | children owned by a vector of `unique_ptr`; the path a `std::vector<uint>`; the root a `unique_ptr`; `nullptr` | preserved | as decided at the gate: skeleton.cpp, test_skeleton | B |
| 5 | C01, C05 | const, `[[nodiscard]]`, `findNodeByName` by reference with a const overload | preserved | as decided | C |
| 6 | L | commented-out code, include guard `HCNODE_H`, the error prints through the project's `PRINTERR` | messages only | — | D |
| 7 | D | `\file`, class docs (ownership: a node owns its children, not its parent; the goal test), every public member | — | — | E |
| 8 | — | the contract: static_asserts, a copied search tree, moved-from | — | — | F |

## Decided at the gate (2026-10-01)

- **Fixed, each its own commit and test:** N1 (copies: the whole tree, each node its own type and name, the copy's
  root without parent), N2 (`getNumLeaves` counts leaves), N3/N5/N6 (a root's dump; graphSearch's unreachable goal
  — false, quietly; `saveSolution(nullptr)`), N4/N7 (the leaks of a second search and of `expand`).
- **The interface:** `children` an owned `std::vector<std::unique_ptr<hcNode>>` (`numChildren` gone),
  `findNodeByName` by reference with a const overload, copy constructors and `clone()` for the `copy()` virtuals.
  skeleton.cpp and test_skeleton follow.
- **The A\* search:** refactored in full, parked as it is (testEnv); **hcAstarGraphSearch defined** — a
  constructor from a root, `search()` running the graph search and returning the goal, the closed set kept.

## Decided after the gate (2026-10-01), found while writing the tests

- **N9** the children `hcNode(parent, n)` and `init(n, parent)` make have no parent: fixed — every child's parent is
  the node that owns it.
- **N10** `clearUpSolution` leaves the pruned slots null, which `findNodeByName`, `getNumLeaves` and the dumps
  dereference: fixed — the slots stay empty (`pathToGoal` keeps naming the successor taken), and every walk of the
  tree, copies included, skips them.
