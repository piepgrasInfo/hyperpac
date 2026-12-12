# Audit: engine/hcNode.h + engine/hcNode.cpp

Score **20** (high 0 · medium 4 · low 12 · info 0) · classes: hcNode, hcAstarNode, hcAstarNode_dirGraph, hcAstarNodeSet, hcAstarSearch, hcAstarGraphSearch · public API documented 100% (45/45) · tests: tests/test_hcNode.cpp:10, tests/test_skeleton.cpp:598

Project conventions: build `make` (+CUDA) · C++20 · docs `qt` · guards `ifndef` · null `mixed` · indent `mixed` · float alias `hcFloat` · errors `mixed (24 throw, 616 error returns)`

## Structure (10)
- **S01 medium** `engine/hcNode.h:32` hcNode — rule of five incomplete: user-defined copy_ctor; missing move_assign/move_ctor — the class owns no resource: remove or `= default` the user-provided ones so copy and move are generated (rule of zero).
- **S07 medium** `engine/hcNode.h:56` hcNode — two-phase initialisation (clear(), init()): objects exist in a not-yet-initialised state and every path must remember to call clear(). Initialise in the constructor's initializer list / default member initializers, free in the destructor (RAII), and drop the public init/clear pair or make it private.
- **S07 medium** `engine/hcNode.h:239` hcAstarSearch — two-phase initialisation (clear(), init()): objects exist in a not-yet-initialised state and every path must remember to call clear(). Initialise in the constructor's initializer list / default member initializers, free in the destructor (RAII), and drop the public init/clear pair or make it private.
- **S09 low** `engine/hcNode.h:35` hcNode — 3 public data member(s) (name, parent, children) next to 7 member functions that maintain them: invariants cannot hold. Make them private with accessors — or, if this is a plain value type, say so in the class doc and keep it a struct. *(verify)*
- **S09 low** `engine/hcNode.h:98` hcAstarNode — 2 public data member(s) (forwardCost, backwardCost) next to 4 member functions that maintain them: invariants cannot hold. Make them private with accessors — or, if this is a plain value type, say so in the class doc and keep it a struct. *(verify)*
- **S06 low** `engine/hcNode.h:123` hcAstarNode — 2 virtual function(s) in a derived class without `override` (expand, sameAs): verify which ones override a base member and mark them.
- **S09 low** `engine/hcNode.h:145` hcAstarNode_dirGraph — 1 public data member(s) (graphNode) next to 4 member functions that maintain them: invariants cannot hold. Make them private with accessors — or, if this is a plain value type, say so in the class doc and keep it a struct. *(verify)*
- **S09 low** `engine/hcNode.h:224` hcAstarSearch — 4 public data member(s) (root, goalNode, pathToGoal, solutionCost) next to 8 member functions that maintain them: invariants cannot hold. Make them private with accessors — or, if this is a plain value type, say so in the class doc and keep it a struct. *(verify)*
- **S09 low** `engine/hcNode.h:298` hcAstarGraphSearch — 1 public data member(s) (closed) next to 2 member functions that maintain them: invariants cannot hold. Make them private with accessors — or, if this is a plain value type, say so in the class doc and keep it a struct. *(verify)*
- **S06 low** `engine/hcNode.h:308` hcAstarGraphSearch — 1 virtual function(s) in a derived class without `override` (search): verify which ones override a base member and mark them.

## Memory (2)
- **M08 low** `engine/hcNode.h:62` hcNode — 1 raw pointer parameter(s) in the public API (init(hcNode *parentNode)): document ownership and nullability, or use references / std::span / std::vector&.
- **M08 low** `engine/hcNode.h:266` hcAstarSearch — 1 raw pointer parameter(s) in the public API (saveSolution(hcAstarNode *goal)): document ownership and nullability, or use references / std::span / std::vector&.

## Const-correctness (3)
- **C01 medium** `engine/hcNode.h:73` hcNode — 1 member function(s) look const-correct but are not declared const (verify each): findNodeByName (L73, body reads only).
- **C05 low** `engine/hcNode.h:255` hcAstarSearch — 2 function(s) whose result is the point of calling them lack `[[nodiscard]]` (treeSearch, graphSearch) — e.g. a dropped `bool` from an I/O function is a silent failure.
- **C03 low** `engine/hcNode.h:261` hcAstarSearch — 1 member function(s) use no instance state (graphSearch (L261)): make them static or free functions (verify).

## Documentation (1)
- **D02 low** `engine/hcNode.h:287` hcAstarSearch — 1 non-public member(s) undocumented.

Next: `tu.py check` (compiler warnings), `tu.py tidy` (misc-const-correctness for locals, modernize-*), `doxy_check.py` (the real Doxygen warnings), `usages.py` before any signature change.
