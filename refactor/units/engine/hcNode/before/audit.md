# Audit: engine/hcNode.h + engine/hcNode.cpp

Score **116** (high 7 · medium 24 · low 33 · info 0) · classes: hcNode, hcAstarNode, hcAstarNode_dirGraph, hcAstarNodeSet, hcAstarSearch, hcAstarGraphSearch · public API documented 10% (7/67) · tests: tests/test_skeleton.cpp:598

Project conventions: build `make` (+CUDA) · C++20 · docs `qt` · guards `ifndef` · null `mixed` · indent `mixed` · float alias `hcFloat` · errors `mixed (27 throw, 618 error returns)`

## Structure (27)
- **S01 high** `engine/hcNode.h:8` hcNode — rule of five incomplete: user-defined copy_ctor/dtor; missing copy_assign/move_assign/move_ctor (no move operations: every return/insert copies the owned buffers) — prefer the rule of zero (std::vector/unique_ptr members, then `= default` or nothing); otherwise declare all five.
- **S05 high** `engine/hcNode.h:41` hcAstarNode — public non-virtual destructor in a class with virtual functions and 1 derived class(es): deleting through a base pointer is undefined behaviour.
- **S05 high** `engine/hcNode.h:66` hcAstarNode_dirGraph — public non-virtual destructor in a class with virtual functions: deleting through a base pointer is undefined behaviour.
- **S01 high** `engine/hcNode.h:100` hcAstarSearch — rule of five incomplete: user-defined dtor; missing copy_assign/copy_ctor/move_assign/move_ctor (no move operations: every return/insert copies the owned buffers) — prefer the rule of zero (std::vector/unique_ptr members, then `= default` or nothing); otherwise declare all five.
- **S05 high** `engine/hcNode.h:113` hcAstarSearch — public non-virtual destructor in a class with virtual functions and 1 derived class(es): deleting through a base pointer is undefined behaviour.
- **S02 medium** `engine/hcNode.h:18` hcNode — constructor `hcNode(hcNode *parent, uint numChildren = 0)` is callable with one argument and not `explicit`: `hcNode x = parent;` compiles silently.
- **S07 medium** `engine/hcNode.h:21` hcNode — two-phase initialisation (clear(), initNULL(), init()): objects exist in a not-yet-initialised state and every path must remember to call clear(). Initialise in the constructor's initializer list / default member initializers, free in the destructor (RAII), and drop the public init/clear pair or make it private.
- **S01 medium** `engine/hcNode.h:33` hcAstarNode — rule of five incomplete: user-defined copy_ctor/dtor; missing copy_assign/move_assign/move_ctor — the class owns no resource: remove or `= default` the user-provided ones so copy and move are generated (rule of zero).
- **S07 medium** `engine/hcNode.h:43` hcAstarNode — two-phase initialisation (clear(), initNULL(), init()): objects exist in a not-yet-initialised state and every path must remember to call clear(). Initialise in the constructor's initializer list / default member initializers, free in the destructor (RAII), and drop the public init/clear pair or make it private.
- **S01 medium** `engine/hcNode.h:58` hcAstarNode_dirGraph — rule of five incomplete: user-defined copy_ctor/dtor; missing copy_assign/move_assign/move_ctor — the class owns no resource: remove or `= default` the user-provided ones so copy and move are generated (rule of zero).
- **S07 medium** `engine/hcNode.h:68` hcAstarNode_dirGraph — two-phase initialisation (clear(), initNULL(), init()): objects exist in a not-yet-initialised state and every path must remember to call clear(). Initialise in the constructor's initializer list / default member initializers, free in the destructor (RAII), and drop the public init/clear pair or make it private.
- **S02 medium** `engine/hcNode.h:90` hcAstarNodeSet — constructor `hcAstarNodeSet(uint numMaxSlots = 1)` is callable with one argument and not `explicit`: `hcAstarNodeSet x = numMaxSlots;` compiles silently.
- **S02 medium** `engine/hcNode.h:112` hcAstarSearch — constructor `hcAstarSearch(const hcAstarNode &root)` is callable with one argument and not `explicit`: `hcAstarSearch x = root;` compiles silently.
- **S07 medium** `engine/hcNode.h:115` hcAstarSearch — two-phase initialisation (clear(), initNULL(), init()): objects exist in a not-yet-initialised state and every path must remember to call clear(). Initialise in the constructor's initializer list / default member initializers, free in the destructor (RAII), and drop the public init/clear pair or make it private.
- **S01 medium** `engine/hcNode.h:139` hcAstarGraphSearch — rule of five incomplete: user-defined dtor; missing copy_assign/copy_ctor/move_assign/move_ctor — the class owns no resource: remove or `= default` the user-provided ones so copy and move are generated (rule of zero).
- **S09 low** `engine/hcNode.h:11` hcNode — 4 public data member(s) (name, parent, children, numChildren) next to 8 member functions that maintain them: invariants cannot hold. Make them private with accessors — or, if this is a plain value type, say so in the class doc and keep it a struct. *(verify)*
- **S08 low** `engine/hcNode.h:12` hcNode — 3 fundamental/pointer member(s) without default member initializer (parent, children, numChildren): `T x{};` / `T* p = nullptr;` makes every constructor safe by construction.
- **S08 low** `engine/hcNode.h:36` hcAstarNode — 2 fundamental/pointer member(s) without default member initializer (forwardCost, backwardCost): `T x{};` / `T* p = nullptr;` makes every constructor safe by construction.
- **S09 low** `engine/hcNode.h:36` hcAstarNode — 2 public data member(s) (forwardCost, backwardCost) next to 9 member functions that maintain them: invariants cannot hold. Make them private with accessors — or, if this is a plain value type, say so in the class doc and keep it a struct. *(verify)*
- **S06 low** `engine/hcNode.h:48` hcAstarNode — 5 virtual function(s) in a derived class without `override` (copy, clone, expand, sameAs, dump): verify which ones override a base member and mark them.
- **S08 low** `engine/hcNode.h:61` hcAstarNode_dirGraph — 1 fundamental/pointer member(s) without default member initializer (graphNode): `T x{};` / `T* p = nullptr;` makes every constructor safe by construction.
- **S09 low** `engine/hcNode.h:61` hcAstarNode_dirGraph — 1 public data member(s) (graphNode) next to 10 member functions that maintain them: invariants cannot hold. Make them private with accessors — or, if this is a plain value type, say so in the class doc and keep it a struct. *(verify)*
- **S06 low** `engine/hcNode.h:74` hcAstarNode_dirGraph — 4 virtual function(s) in a derived class without `override` (copy, clone, sameAs, dump): verify which ones override a base member and mark them.
- **S08 low** `engine/hcNode.h:103` hcAstarSearch — 5 fundamental/pointer member(s) without default member initializer (root, goalNode, numStepsToGoal, pathToGoal, solutionCost): `T x{};` / `T* p = nullptr;` makes every constructor safe by construction.
- **S09 low** `engine/hcNode.h:103` hcAstarSearch — 5 public data member(s) (root, goalNode, numStepsToGoal, pathToGoal, solutionCost) next to 8 member functions that maintain them: invariants cannot hold. Make them private with accessors — or, if this is a plain value type, say so in the class doc and keep it a struct. *(verify)*
- **S09 low** `engine/hcNode.h:142` hcAstarGraphSearch — 1 public data member(s) (closed) next to 2 member functions that maintain them: invariants cannot hold. Make them private with accessors — or, if this is a plain value type, say so in the class doc and keep it a struct. *(verify)*
- **S06 low** `engine/hcNode.h:151` hcAstarGraphSearch — 1 virtual function(s) in a derived class without `override` (search): verify which ones override a base member and mark them.

## Memory (11)
- **M01 high** `engine/hcNode.h:13` hcNode — owning raw pointer member(s): children (hcNode **). Replace with std::vector / std::array / std::unique_ptr so copy, move and destruction are generated correctly.
- **M01 high** `engine/hcNode.h:103` hcAstarSearch — owning raw pointer member(s): root (hcAstarNode *), pathToGoal (uint *). Replace with std::vector / std::array / std::unique_ptr so copy, move and destruction are generated correctly.
- **M02 medium** `engine/hcNode.cpp:75` hcNode.cpp — 4 `new` and 10 `delete` expression(s) (L75, L78, L274, L280, L51, L54 … (+8)): each is an ownership decision made by hand — std::vector / std::make_unique / std::array.
- **M03 medium** `engine/hcNode.cpp:364` hcNode.cpp — 2 call(s) to free (L364, L540): RAII owner instead.
- **M03 medium** `engine/hcNode.cpp:561` hcNode.cpp — 1 call(s) to malloc (L561): std::vector / std::make_unique.
- **M02 medium** `engine/hcNode.h:26` hcNode.h — 3 `new` and 0 `delete` expression(s) (L26, L49, L75): each is an ownership decision made by hand — std::vector / std::make_unique / std::array.
- **M04 low** `engine/hcNode.cpp:42` hcNode.cpp — 30 use(s) of NULL: `nullptr` (L42, L43, L44, L48 … (+26)).
- **M08 low** `engine/hcNode.h:23` hcNode — 2 raw pointer parameter(s) in the public API (init(hcNode *parent), findNodeByName(const std::string *name)): document ownership and nullability, or use references / std::span / std::vector&.
- **M08 low** `engine/hcNode.h:45` hcAstarNode — 1 raw pointer parameter(s) in the public API (init(hcAstarNode *parent)): document ownership and nullability, or use references / std::span / std::vector&.
- **M08 low** `engine/hcNode.h:70` hcAstarNode_dirGraph — 2 raw pointer parameter(s) in the public API (init(hcAstarNode_dirGraph *parent), init(hcGraphNode_YdirYweight *node)): document ownership and nullability, or use references / std::span / std::vector&.
- **M08 low** `engine/hcNode.h:125` hcAstarSearch — 1 raw pointer parameter(s) in the public API (saveSolution(hcAstarNode *goalNode)): document ownership and nullability, or use references / std::span / std::vector&.

## Const-correctness (8)
- **C01 medium** `engine/hcNode.h:131` hcAstarSearch — 1 member function(s) look const-correct but are not declared const (verify each): dump (L131, body reads only).
- **C01 medium** `engine/hcNode.h:154` hcAstarGraphSearch — 1 member function(s) look const-correct but are not declared const (verify each): dump (L154, by name; no body found).
- **C05 low** `engine/hcNode.h:26` hcNode — 2 function(s) whose result is the point of calling them lack `[[nodiscard]]` (clone, findNodeByName) — e.g. a dropped `bool` from an I/O function is a silent failure.
- **C05 low** `engine/hcNode.h:49` hcAstarNode — 2 function(s) whose result is the point of calling them lack `[[nodiscard]]` (clone, sameAs) — e.g. a dropped `bool` from an I/O function is a silent failure.
- **C03 low** `engine/hcNode.h:69` hcAstarNode_dirGraph — 1 member function(s) use no instance state (initNULL (L69)): make them static or free functions (verify).
- **C05 low** `engine/hcNode.h:75` hcAstarNode_dirGraph — 2 function(s) whose result is the point of calling them lack `[[nodiscard]]` (clone, sameAs) — e.g. a dropped `bool` from an I/O function is a silent failure.
- **C05 low** `engine/hcNode.h:84` hcAstarNodeSet — 2 function(s) whose result is the point of calling them lack `[[nodiscard]]` (findElement, hasElement) — e.g. a dropped `bool` from an I/O function is a silent failure.
- **C05 low** `engine/hcNode.h:119` hcAstarSearch — 2 function(s) whose result is the point of calling them lack `[[nodiscard]]` (treeSearch, graphSearch) — e.g. a dropped `bool` from an I/O function is a silent failure.

## Cleanup (8)
- **L04 low** `engine/hcNode.cpp:267` hcNode.cpp — 4 write(s) to std streams outside dump/print functions (L267, L429, L515, L584): route errors through one logging function or return/throw them; library code should not decide where messages go.
- **L05 low** `engine/hcNode.cpp:415` hcNode.cpp — commented-out code L415–L416: delete it (git remembers).
- **L05 low** `engine/hcNode.cpp:437` hcNode.cpp — commented-out code L437–L438: delete it (git remembers).
- **L05 low** `engine/hcNode.cpp:489` hcNode.cpp — commented-out code L489–L490: delete it (git remembers).
- **L05 low** `engine/hcNode.cpp:507` hcNode.cpp — commented-out code L507–L508: delete it (git remembers).
- **L05 low** `engine/hcNode.cpp:521` hcNode.cpp — commented-out code L521–L522: delete it (git remembers).
- **L02 low** `engine/hcNode.h:1` hcNode.h — include guard `NODES_H` does not contain the file name `hcNode`: collisions are silent.
- **L05 low** `engine/hcNode.h:147` hcNode.h — commented-out code L147–L149: delete it (git remembers).

## Documentation (10)
- **D01 medium** `engine/hcNode.h:11` hcNode — 16/16 public members undocumented: name (L11), parent (L12), children (L13), numChildren (L14), hcNode (L16), hcNode (L17), hcNode (L18), ~hcNode (L19), clear (L21), initNULL (L22), init (L23), copy (L25) ….
- **D01 medium** `engine/hcNode.h:36` hcAstarNode — 14/14 public members undocumented: forwardCost (L36), backwardCost (L37), hcAstarNode (L39), hcAstarNode (L40), ~hcAstarNode (L41), clear (L43), initNULL (L44), init (L45), copy (L47), copy (L48), clone (L49), expand (L50) ….
- **D01 medium** `engine/hcNode.h:61` hcAstarNode_dirGraph — 15/15 public members undocumented: graphNode (L61), hcAstarNode_dirGraph (L63), hcAstarNode_dirGraph (L64), hcAstarNode_dirGraph (L65), ~hcAstarNode_dirGraph (L66), clear (L68), initNULL (L69), init (L70), copy (L72), copy (L73), copy (L74), clone (L75) ….
- **D01 medium** `engine/hcNode.h:81` hcAstarNodeSet — class hcAstarNodeSet has no Doxygen block: say what it models, its invariants, ownership and thread-safety.
- **D01 medium** `engine/hcNode.h:100` hcAstarSearch — class hcAstarSearch has no Doxygen block: say what it models, its invariants, ownership and thread-safety.
- **D01 medium** `engine/hcNode.h:103` hcAstarSearch — 11/15 public members undocumented: root (L103), goalNode (L107), numStepsToGoal (L108), pathToGoal (L109), solutionCost (L110), hcAstarSearch (L112), ~hcAstarSearch (L113), clear (L115), initNULL (L116), init (L117), dump (L131).
- **D01 medium** `engine/hcNode.h:139` hcAstarGraphSearch — class hcAstarGraphSearch has no Doxygen block: say what it models, its invariants, ownership and thread-safety.
- **D01 medium** `engine/hcNode.h:142` hcAstarGraphSearch — 3/4 public members undocumented: closed (L142), ~hcAstarGraphSearch (L145), dump (L154).
- **D04 low** `engine/hcNode.h:1` hcNode.h — no `\file` block: without it Doxygen documents none of the file's free functions.
- **D01 low** `engine/hcNode.h:90` hcAstarNodeSet — 1/3 public members undocumented: hcAstarNodeSet (L90).

Next: `tu.py check` (compiler warnings), `tu.py tidy` (misc-const-correctness for locals, modernize-*), `doxy_check.py` (the real Doxygen warnings), `usages.py` before any signature change.
