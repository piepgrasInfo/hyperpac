# Refactored: engine/hcNode

## engine/hcNode — before → after

| | before | after |
| --- | ---: | ---: |
| audit score | 116 | 20 |
| high / medium / low | 7 / 24 / 33 | 0 / 4 / 12 |
| public members documented | 7 / 67 | 45 / 45 |
| compiler warnings (target files) | 25 | 0 |
| compiler warnings (other headers) | 0 | 0 |
| clang-tidy diagnostics | 113 | 7 |
| doxygen warnings | 63 | 2 |
| tests referencing the unit | 1 | 2 |

before: 2026-10-01T16:18:05 @ 8f82fff
after: 2026-10-01T17:29:01 @ fd7902c (dirty tree: 4 files)

### Audit findings by id

| id | before | after |
| --- | ---: | ---: |
| C01 | 2 | 1 |
| C03 | 1 | 1 |
| C05 | 5 | 1 |
| D01 | 9 | 0 |
| D02 | 0 | 1 |
| D04 | 1 | 0 |
| L02 | 1 | 0 |
| L04 | 1 | 0 |
| L05 | 6 | 0 |
| M01 | 2 | 0 |
| M02 | 2 | 0 |
| M03 | 2 | 0 |
| M04 | 1 | 0 |
| M08 | 4 | 2 |
| S01 | 5 | 1 |
| S02 | 3 | 0 |
| S05 | 3 | 0 |
| S06 | 3 | 2 |
| S07 | 4 | 2 |
| S08 | 4 | 0 |
| S09 | 5 | 5 |

### Compiler warnings in the target files: 16 fixed, 0 new, 0 unchanged

**fixed**
- `engine/hcNode.cpp:69` declaration of ‘numChildren’ shadows a member of ‘hcNode’ [-Wshadow]
- `engine/hcNode.cpp:69` declaration of ‘parent’ shadows a member of ‘hcNode’ [-Wshadow]
- `engine/hcNode.cpp:99` declaration of ‘name’ shadows a member of ‘hcNode’ [-Wshadow]
- `engine/hcNode.cpp:140` base class ‘class hcNode’ should be explicitly initialized in the copy constructor [-Wextra]
- `engine/hcNode.cpp:163` declaration of ‘backwardCost’ shadows a member of ‘hcAstarNode’ [-Wshadow]
- `engine/hcNode.cpp:163` declaration of ‘parent’ shadows a member of ‘hcAstarNode’ [-Wshadow]
- `engine/hcNode.cpp:252` unused parameter ‘other’ [-Wunused-parameter]
- `engine/hcNode.cpp:238` declaration of ‘backwardCost’ shadows a member of ‘hcAstarNode_dirGraph’ [-Wshadow]
- `engine/hcNode.cpp:238` declaration of ‘parent’ shadows a member of ‘hcAstarNode_dirGraph’ [-Wshadow]
- `engine/hcNode.cpp:217` base class ‘class hcAstarNode’ should be explicitly initialized in the copy constructor [-Wextra]
- `engine/hcNode.cpp:316` declaration of ‘numMaxSlots’ shadows a member of ‘hcAstarNodeSet’ [-Wshadow]
- `engine/hcNode.cpp:568` conversion to ‘int’ from ‘uint’ {aka ‘unsigned int’} may change the sign of the result [-Wsign-conversion]
- `engine/hcNode.cpp:378` declaration of ‘root’ shadows a member of ‘hcAstarSearch’ [-Wshadow]
- `engine/hcNode.cpp:532` use of old-style cast to ‘class hcAstarNode*’ [-Wold-style-cast]
- `engine/hcNode.cpp:537` declaration of ‘goalNode’ shadows a member of ‘hcAstarSearch’ [-Wshadow]
- `engine/hcNode.cpp:561` use of old-style cast to ‘using uint = unsigned int*’ {aka ‘unsigned int*’} [-Wold-style-cast]

### clang-tidy by check

| check | before | after |
| --- | ---: | ---: |
| modernize-use-nullptr | 30 | 0 |
| cppcoreguidelines-owning-memory | 18 | 0 |
| cppcoreguidelines-explicit-virtual-functions,modernize-use-override | 11 | 0 |
| cppcoreguidelines-special-member-functions | 5 | 4 |
| cppcoreguidelines-pro-type-member-init | 9 | 0 |
| misc-const-correctness | 3 | 3 |
| bugprone-derived-method-shadowing-base-method | 5 | 0 |
| modernize-use-nodiscard | 5 | 0 |
| cppcoreguidelines-pro-type-cstyle-cast | 3 | 0 |
| clang-analyzer-optin.cplusplus.VirtualCall | 3 | 0 |
| cppcoreguidelines-no-malloc | 3 | 0 |
| google-explicit-constructor | 3 | 0 |
| misc-unused-parameters | 3 | 0 |
| bugprone-copy-constructor-init | 2 | 0 |
| readability-make-member-function-const | 2 | 0 |
| cppcoreguidelines-narrowing-conversions | 2 | 0 |
| readability-simplify-boolean-expr | 2 | 0 |
| cppcoreguidelines-init-variables | 2 | 0 |
| clang-analyzer-security.ArrayBound | 1 | 0 |
| modernize-use-equals-default | 1 | 0 |

### doxygen by category

| category | before | after |
| --- | ---: | ---: |
| config | 2 | 2 |
| incomplete | 8 | 0 |
| undocumented | 53 | 0 |

## What changed, by pass

Six classes in two parts. **The tree**, `hcNode`, is the base of the skeleton's transformation tree
(`engine/skeleton`); it is live only where the skeleton is, which is hcDObject3D's parked mesh pipeline and the tests.
**The A\* search** (`hcAstarNode`, `hcAstarNode_dirGraph`, `hcAstarNodeSet`, `hcAstarSearch`,
`hcAstarGraphSearch`) grows such a tree over `engine/math/hcGraph`'s weighted, directed nodes. It is parked: only
`engine/testEnv.cpp`'s `testAstar()` runs it, and that is commented out in `main.cpp`. 650 + 158 lines became
439 + 313, the header's 313 mostly documentation.

- **Gate** (`84e5ddb`): N1–N7 fixed; the interface changed (an owned vector, `findNodeByName` by reference);
  the A\* search refactored in full and `hcAstarGraphSearch` defined. **After the gate**, found while writing the
  tests: N9 and N10, both fixed (recorded in the plan).
- **Tests** (`7845cb4`): 34 tests against the code as it was, with the bugs' tests skipping until their fixes.
- **Fixes**, each test shown failing first:
  - N1, `4daeb2c`: a copied tree kept only its first level. The children were renamed "noName - copy", had no
    children, and their parent was the original's child; the root was renamed "<name> - copy". The cause:
    `children[i]->copy(other.children[i])` passed a pointer, which the non-explicit `hcNode(hcNode *, uint = 0)`
    made into an empty node.
  - N9, `01f0f5e`: children that `hcNode(parent, n)` and `init()` made had no parent.
  - N2, `6807ed4`: `getNumLeaves` counted every node.
  - N3, `0cefcaa`: a root's dump dereferenced its null parent (exit 139).
  - N10, `c3e5797`: a pruned search tree's null slots were dereferenced by the walks of the tree (exit 139).
  - N7, `216b781`: `expand()` leaked the node's empty child array (LSan). Ten search tests had skipped under the
    sanitizers for it.
  - N4, `5ea874d`: a second search leaked all but the first child of the old root (LSan).
  - N5, `0ec8293`: the graph search with an unreachable goal bound a reference to null (UBSan), and printed
    "should not be possible" for the ordinary result.
  - N6, `c2fd098`: `saveSolution(nullptr)` left the freed path to be freed again (ASan double free).
  - N8, `93560a8`: a default `hcAstarNode_dirGraph` left `graphNode` indeterminate. It read 0xa5a5… over 0xA5
    bytes.
- **A structure** (`260961d`):
  - default member initializers in place of four `initNULL()`s, and constructors in place of the search nodes'
    `init()`/`clear()`;
  - copy constructors in place of the `copy()` virtuals, two of which threw "disabled";
  - assignment deleted; the implicit one copied the owning raw array, a double free;
  - `explicit`, `override`, and parameters that no longer shadow members;
  - `hcAstarSearch` not copyable, with a virtual destructor.
- **B memory** (`55447e1`):
  - children are a `std::vector<std::unique_ptr<hcNode>>`, and `clone()` returns a `unique_ptr`;
  - the search's root is a `unique_ptr`, its path a `std::vector<uint>`, and `numStepsToGoal()` the path's size;
  - no new/delete, malloc/free or `NULL` is left;
  - the reset of a second search, written three times, is one `restart()`.
- **C const** (`f0954ca`):
  - `findNodeByName` takes the name by reference and has a const overload; the const_cast is gone;
  - const and `[[nodiscard]]` throughout.
- **Feature, decided** (`476b25f`): `hcAstarGraphSearch` defined: a constructor, `search()` and the closed set
  kept. `graphSearch()` gained a protected overload that fills a closed set it is given; `dump()` is virtual.
- **D cleanup** (`fbf34d7`):
  - one `takeCheapest()` for both searches;
  - errors through `PRINTERR`, the dumps alike, `static_cast`s;
  - 13 lines of commented-out code deleted, and the include guard is `HCNODE_H`.
- **E docs** (`134fca4`): the file and every class and member, including:
  - what a node owns;
  - the heuristic marks the goals, so there is no uniform-cost search, as the old header claimed;
  - optimality for admissible and consistent heuristics;
  - how long the solution stays valid.

  doxygen 63 → 0. Residue `fd7902c`: blank lines the audit misread.
- **F tests** (`8860f8c`):
  - copies independent of their originals, and a move being a copy;
  - a copied search subtree, a restart, a start given with children, a fringe of infinite costs;
  - static_asserts.

  46 tests.

## API changes and the call sites updated

- `hcNode::children` is `std::vector<std::unique_ptr<hcNode>>`, and `numChildren` is gone. Updated:
  `engine/skeleton.cpp` (`copyTree`, `initTreeFromAssimp`, `computeAnimationTF`) and `tests/test_skeleton.cpp`
  (four places).
- `clone()` returns `std::unique_ptr<hcNode>`: `hcTransformationNode::clone` (`skeleton.h`, `skeleton.cpp`).
- `findNodeByName(const std::string &)`, with a const overload returning `const hcNode *`.
  - `skeleton.cpp`'s `findNode` takes the tree non-const, and so does `hcAnimNode`'s constructor
    (`skeleton.h:277`): its animation channels move the nodes they find. Its one caller passed a non-const tree.
  - `test_skeleton` passes names by reference (three places).
- Gone, with no caller outside the pair:
  - `copy()` (all five), `initNULL()` (all four);
  - `hcAstarNode::init`/`clear`, `hcAstarNode_dirGraph::init`/`clear`;
  - the implicit, shallow assignments.
- `hcAstarSearch`:
  - `numStepsToGoal` is a function;
  - `pathToGoal` is a vector;
  - `root` is a `unique_ptr`;
  - not copyable.
- Added: `hcAstarNode(parent, cost)`; `hcAstarGraphSearch`'s constructor, `search()`, `dump()` and `closed`,
  which is now an `hcAstarNodeSet`; the protected `graphSearch(hcAstarNodeSet &)`.
- `engine/testEnv.cpp`, the A\* search's one user, compiles unchanged.

## Behaviour changes (each one deliberate)

- N1–N10, as decided. Copies keep names and types, and copies are roots. Children know their node. The leaves
  are counted. A pruned tree keeps empty slots, which every walk skips. An unreachable goal is false, quietly.
  `saveSolution(nullptr)` forgets the whole solution.
- Messages: the three errors now go to stderr through `PRINTERR`, with new text. The dumps print
  "parent: none" for a root, and one child per line.
- `hcAstarNode_dirGraph::sameAs` assumes its argument is one too, documented; it no longer casts constness away.

## Deliberately left, with reason

- **Moves (S01, special-member-functions 4).** A move is a copy: children point back at their node, a move would
  have to re-point them, and nothing moves a tree. Pinned by `AMoveIsACopy`, and the same as the skeleton's doc.
- **S07 `init()`/`clear()`** on hcNode and hcAstarSearch: re-initialisation that skeleton (`hcNode::clear()`) and
  the tests use; the constructors construct.
- **S09 public data**: the trees' builders fill them (the skeleton writes `children`), and the search's solution
  is its result; the class docs say so.
- **C05 `[[nodiscard]]` on `treeSearch`/`graphSearch`**: `engine/testEnv.cpp:200-205` drops the results.
- **M08 raw pointer parameters** (`init`'s parent, `saveSolution`'s goal): non-owning and nullable, documented.
- **S06** on `expand`, `sameAs`, `search`: they introduce virtuals and override nothing. **C01**, **C03**: the audit
  misreads the overloads.
- **misc-const-correctness 3**: the `mess` inside hcTools' `PRINTERR` macro.
- **`hcTransformationNode::copyTree`** (skeleton) now does what hcNode's copy does since N1. It is not this
  unit's to simplify: next candidate, with the skeleton.
- **Detaching the A\* search** (parked, a project of its own): it needs from the engine only `engine/hcSet.h`
  (hcSet, and hcTools for `PRINTERR`) and `engine/math/hcGraph` for `hcAstarNode_dirGraph`. hcNode and the search
  could move into a module of their own with hcGraph.

## Verification

- full build: `make -j16`, 0 errors; the pair at 0 warnings with the strict set; `skeleton.cpp` stays at 0.
- tests: `make check` — 56 of 56 binaries; `test_hcNode` 46 (2 skip plainly, needing LeakSanitizer),
  `test_skeleton` 29.
- sanitizers: `make check-asan` — 56 of 56 passed, no report (`test_hcNode_asan` 46, the two leak tests among them).
- doxygen: 0 (the two left are the Doxyfile's config notices).
- frame time: after the level (the user's decision); the unit is off every per-frame path.

## Commits

- plan `84e5ddb` · tests `7845cb4`
- fixes: N1 `4daeb2c` · N9 `01f0f5e` · N2 `6807ed4` · N3 `0cefcaa` · N10 `c3e5797` · N7 `216b781` · N4 `5ea874d` ·
  N5 `0ec8293` · N6 `c2fd098` · N8 `93560a8`
- passes: A `260961d` · B `55447e1` · C `f0954ca` · feature `476b25f` · D `fbf34d7` · E `134fca4` · F `8860f8c` ·
  residue `fd7902c`
