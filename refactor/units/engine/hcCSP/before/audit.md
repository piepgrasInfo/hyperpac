# Audit: engine/hcCSP.h + engine/hcCSP.cpp

Score **153** (high 11 · medium 31 · low 36 · info 0) · classes: hcCSP_node, hcCSP_variableNode, hcCSP_allowedCombination, hcCSP_constraintNode, hcCSP_graph, hcCSP_assignment · public API documented 21% (21/97) · tests: none

Project conventions: build `make` (+CUDA) · C++20 · docs `qt` · guards `ifndef` · null `NULL` · indent `mixed` · float alias `hcFloat` · errors `mixed (18 throw, 553 error returns)`

## Structure (34)
- **S05 high** `engine/hcCSP.h:12` hcCSP_node — public non-virtual destructor in a class with virtual functions and 2 derived class(es): deleting through a base pointer is undefined behaviour.
- **S05 high** `engine/hcCSP.h:39` hcCSP_variableNode — public non-virtual destructor in a class with virtual functions: deleting through a base pointer is undefined behaviour.
- **S01 high** `engine/hcCSP.h:80` hcCSP_constraintNode — rule of five incomplete: user-defined copy_ctor/dtor; missing copy_assign/move_assign/move_ctor (no move operations: every return/insert copies the owned buffers) — prefer the rule of zero (std::vector/unique_ptr members, then `= default` or nothing); otherwise declare all five.
- **S05 high** `engine/hcCSP.h:90` hcCSP_constraintNode — public non-virtual destructor in a class with virtual functions: deleting through a base pointer is undefined behaviour.
- **S01 high** `engine/hcCSP.h:129` hcCSP_graph — rule of five incomplete: user-defined dtor; missing copy_assign/copy_ctor/move_assign/move_ctor (no move operations: every return/insert copies the owned buffers) — prefer the rule of zero (std::vector/unique_ptr members, then `= default` or nothing); otherwise declare all five.
- **S01 medium** `engine/hcCSP.h:7` hcCSP_node — rule of five incomplete: user-defined copy_ctor/dtor; missing copy_assign/move_assign/move_ctor — the class owns no resource: remove or `= default` the user-provided ones so copy and move are generated (rule of zero).
- **S07 medium** `engine/hcCSP.h:14` hcCSP_node — two-phase initialisation (clear(), initNULL(), init()): objects exist in a not-yet-initialised state and every path must remember to call clear(). Initialise in the constructor's initializer list / default member initializers, free in the destructor (RAII), and drop the public init/clear pair or make it private.
- **S01 medium** `engine/hcCSP.h:26` hcCSP_variableNode — rule of five incomplete: user-defined copy_assign/copy_ctor/dtor; missing move_assign/move_ctor (no move operations: every return/insert copies the owned buffers) — prefer the rule of zero (std::vector/unique_ptr members, then `= default` or nothing); otherwise declare all five.
- **S02 medium** `engine/hcCSP.h:38` hcCSP_variableNode — constructor `hcCSP_variableNode(uint initialDomain)` is callable with one argument and not `explicit`: `hcCSP_variableNode x = initialDomain;` compiles silently.
- **S07 medium** `engine/hcCSP.h:43` hcCSP_variableNode — two-phase initialisation (clear(), initNULL(), init()): objects exist in a not-yet-initialised state and every path must remember to call clear(). Initialise in the constructor's initializer list / default member initializers, free in the destructor (RAII), and drop the public init/clear pair or make it private.
- **S01 medium** `engine/hcCSP.h:56` hcCSP_allowedCombination — rule of five incomplete: user-defined copy_assign/copy_ctor/dtor; missing move_assign/move_ctor (no move operations: every return/insert copies the owned buffers) — prefer the rule of zero (std::vector/unique_ptr members, then `= default` or nothing); otherwise declare all five.
- **S07 medium** `engine/hcCSP.h:69` hcCSP_allowedCombination — two-phase initialisation (clear(), initNULL(), init()): objects exist in a not-yet-initialised state and every path must remember to call clear(). Initialise in the constructor's initializer list / default member initializers, free in the destructor (RAII), and drop the public init/clear pair or make it private.
- **S02 medium** `engine/hcCSP.h:88` hcCSP_constraintNode — constructor `hcCSP_constraintNode(uint arity)` is callable with one argument and not `explicit`: `hcCSP_constraintNode x = arity;` compiles silently.
- **S07 medium** `engine/hcCSP.h:92` hcCSP_constraintNode — two-phase initialisation (clear(), initNULL(), init(), initialize()): objects exist in a not-yet-initialised state and every path must remember to call clear(). Initialise in the constructor's initializer list / default member initializers, free in the destructor (RAII), and drop the public init/clear pair or make it private.
- **S07 medium** `engine/hcCSP.h:141` hcCSP_graph — two-phase initialisation (clear(), initNULL(), init(), initialize()): objects exist in a not-yet-initialised state and every path must remember to call clear(). Initialise in the constructor's initializer list / default member initializers, free in the destructor (RAII), and drop the public init/clear pair or make it private.
- **S01 medium** `engine/hcCSP.h:168` hcCSP_assignment — rule of five incomplete: user-defined copy_assign/copy_ctor/dtor; missing move_assign/move_ctor (no move operations: every return/insert copies the owned buffers) — prefer the rule of zero (std::vector/unique_ptr members, then `= default` or nothing); otherwise declare all five.
- **S02 medium** `engine/hcCSP.h:181` hcCSP_assignment — constructor `hcCSP_assignment(hcSet<hcCSP_variableNode> &variables)` is callable with one argument and not `explicit`: `hcCSP_assignment x = variables;` compiles silently.
- **S07 medium** `engine/hcCSP.h:186` hcCSP_assignment — two-phase initialisation (clear(), initNULL(), init()): objects exist in a not-yet-initialised state and every path must remember to call clear(). Initialise in the constructor's initializer list / default member initializers, free in the destructor (RAII), and drop the public init/clear pair or make it private.
- **S06 low** `engine/hcCSP.h:18` hcCSP_node — 1 virtual function(s) in a derived class without `override` (dump): verify which ones override a base member and mark them.
- **S08 low** `engine/hcCSP.h:29` hcCSP_variableNode — 6 fundamental/pointer member(s) without default member initializer (initialDomain, numValuesInDomain, valuesAvailable, domainChanged, assigned, assignedValue): `T x{};` / `T* p = nullptr;` makes every constructor safe by construction.
- **S09 low** `engine/hcCSP.h:29` hcCSP_variableNode — 6 public data member(s) (initialDomain, numValuesInDomain, valuesAvailable, domainChanged, assigned, assignedValue) next to 9 member functions that maintain them: invariants cannot hold. Make them private with accessors — or, if this is a plain value type, say so in the class doc and keep it a struct. *(verify)*
- **S04 low** `engine/hcCSP.h:41` hcCSP_variableNode — copy assignment is hand-written over owning pointers: copy-and-swap (or value members) gives the strong exception guarantee for free.
- **S06 low** `engine/hcCSP.h:53` hcCSP_variableNode — 1 virtual function(s) in a derived class without `override` (dump): verify which ones override a base member and mark them.
- **S08 low** `engine/hcCSP.h:59` hcCSP_allowedCombination — 2 fundamental/pointer member(s) without default member initializer (arity, values): `T x{};` / `T* p = nullptr;` makes every constructor safe by construction.
- **S09 low** `engine/hcCSP.h:59` hcCSP_allowedCombination — 2 public data member(s) (arity, values) next to 4 member functions that maintain them: invariants cannot hold. Make them private with accessors — or, if this is a plain value type, say so in the class doc and keep it a struct. *(verify)*
- **S04 low** `engine/hcCSP.h:67` hcCSP_allowedCombination — copy assignment is hand-written over owning pointers: copy-and-swap (or value members) gives the strong exception guarantee for free.
- **S08 low** `engine/hcCSP.h:83` hcCSP_constraintNode — 3 fundamental/pointer member(s) without default member initializer (arity, variables, initialized): `T x{};` / `T* p = nullptr;` makes every constructor safe by construction.
- **S09 low** `engine/hcCSP.h:83` hcCSP_constraintNode — 4 public data member(s) (arity, relation, variables, initialized) next to 14 member functions that maintain them: invariants cannot hold. Make them private with accessors — or, if this is a plain value type, say so in the class doc and keep it a struct. *(verify)*
- **S06 low** `engine/hcCSP.h:124` hcCSP_constraintNode — 1 virtual function(s) in a derived class without `override` (dump): verify which ones override a base member and mark them.
- **S09 low** `engine/hcCSP.h:132` hcCSP_graph — 5 public data member(s) (constraints, variables, assignments, initialized, solution) next to 13 member functions that maintain them: invariants cannot hold. Make them private with accessors — or, if this is a plain value type, say so in the class doc and keep it a struct. *(verify)*
- **S08 low** `engine/hcCSP.h:135` hcCSP_graph — 2 fundamental/pointer member(s) without default member initializer (initialized, solution): `T x{};` / `T* p = nullptr;` makes every constructor safe by construction.
- **S08 low** `engine/hcCSP.h:171` hcCSP_assignment — 7 fundamental/pointer member(s) without default member initializer (numVariables, variables, offsets, assigned, assignedValues, numDomainBools, domains): `T x{};` / `T* p = nullptr;` makes every constructor safe by construction.
- **S09 low** `engine/hcCSP.h:171` hcCSP_assignment — 7 public data member(s) (numVariables, variables, offsets, assigned, assignedValues, numDomainBools …) next to 6 member functions that maintain them: invariants cannot hold. Make them private with accessors — or, if this is a plain value type, say so in the class doc and keep it a struct. *(verify)*
- **S04 low** `engine/hcCSP.h:184` hcCSP_assignment — copy assignment is hand-written over owning pointers: copy-and-swap (or value members) gives the strong exception guarantee for free.

## Memory (13)
- **M01 high** `engine/hcCSP.h:33` hcCSP_variableNode — owning raw pointer member(s): assigned (bool *). Replace with std::vector / std::array / std::unique_ptr so copy, move and destruction are generated correctly.
- **M01 high** `engine/hcCSP.h:60` hcCSP_allowedCombination — owning raw pointer member(s): values (uint *). Replace with std::vector / std::array / std::unique_ptr so copy, move and destruction are generated correctly.
- **M01 high** `engine/hcCSP.h:85` hcCSP_constraintNode — owning raw pointer member(s): variables (hcCSP_variableNode **). Replace with std::vector / std::array / std::unique_ptr so copy, move and destruction are generated correctly.
- **M01 high** `engine/hcCSP.h:136` hcCSP_graph — owning raw pointer member(s): solution (hcCSP_assignment *). Replace with std::vector / std::array / std::unique_ptr so copy, move and destruction are generated correctly.
- **M01 high** `engine/hcCSP.h:172` hcCSP_assignment — owning raw pointer member(s): variables (hcCSP_variableNode **), offsets (uint *), assigned (bool *), assignedValues (uint *), domains (bool *). Replace with std::vector / std::array / std::unique_ptr so copy, move and destruction are generated correctly.
- **M03 medium** `engine/hcCSP.cpp:215` hcCSP.cpp — 8 call(s) to malloc (L215, L260, L297, L329 … (+4)): std::vector / std::make_unique.
- **M03 medium** `engine/hcCSP.cpp:246` hcCSP.cpp — 6 call(s) to free (L246, L310, L824, L825 … (+2)): RAII owner instead.
- **M02 medium** `engine/hcCSP.cpp:687` hcCSP.cpp — 3 `new` and 2 `delete` expression(s) (L687, L706, L725, L601, L684): each is an ownership decision made by hand — std::vector / std::make_unique / std::array.
- **M03 medium** `engine/hcCSP.cpp:848` hcCSP.cpp — 2 call(s) to calloc (L848, L849): std::vector (value-initialised).
- **M04 low** `engine/hcCSP.cpp:106` hcCSP.cpp — 11 use(s) of NULL: `nullptr` (L106, L110, L111, L245 … (+7)).
- **M03 low** `engine/hcCSP.cpp:775` hcCSP.cpp — 5 call(s) to memcpy (L775, L776, L777, L778 … (+1)): std::copy / assignment (memcpy on non-trivial types is UB).
- **M08 low** `engine/hcCSP.h:71` hcCSP_allowedCombination — 1 raw pointer parameter(s) in the public API (init(uint *values)): document ownership and nullability, or use references / std::span / std::vector&.
- **M08 low** `engine/hcCSP.h:107` hcCSP_constraintNode — 3 raw pointer parameter(s) in the public API (consistencyCheck(const uint *values), enforceArcConsistencyFrom(hcCSP_variableNode *fromNode), enforceArcConsistencyTo(hcCSP_variableNode *toNode)): document ownership and nullability, or use references / std::span / std::vector&.

## Const-correctness (8)
- **C01 medium** `engine/hcCSP.h:73` hcCSP_allowedCombination — 1 member function(s) look const-correct but are not declared const (verify each): dump (L73, body reads only).
- **C01 medium** `engine/hcCSP.h:98` hcCSP_constraintNode — 5 member function(s) look const-correct but are not declared const (verify each): setNeighbor (L98, body reads only), setNeighbor (L101, body reads only), binConsistencyCheck (L104, body reads only), consistencyCheck (L107, body reads only), consistencyCheck (L110, body reads only).
- **C01 medium** `engine/hcCSP.h:153` hcCSP_graph — 2 member function(s) look const-correct but are not declared const (verify each): enforceArcConsistency (L153, body reads only), dump (L165, body reads only).
- **C01 medium** `engine/hcCSP.h:186` hcCSP_assignment — 3 member function(s) look const-correct but are not declared const (verify each): clear (L186, body reads only), isComplete (L190, body reads only), dump (L193, body reads only).
- **C05 low** `engine/hcCSP.h:47` hcCSP_variableNode — 3 function(s) whose result is the point of calling them lack `[[nodiscard]]` (enforceIncomingArcConsistency, isAssignmentAllowed, assign) — e.g. a dropped `bool` from an I/O function is a silent failure.
- **C05 low** `engine/hcCSP.h:104` hcCSP_constraintNode — 6 function(s) whose result is the point of calling them lack `[[nodiscard]]` (binConsistencyCheck, consistencyCheck, consistencyCheck, enforceArcConsistencyFrom, enforceArcConsistencyTo, enforceArcConsistency) — e.g. a dropped `bool` from an I/O function is a silent failure.
- **C05 low** `engine/hcCSP.h:153` hcCSP_graph — 4 function(s) whose result is the point of calling them lack `[[nodiscard]]` (enforceArcConsistency, solutionReachable, solve, recursiveBacktracking) — e.g. a dropped `bool` from an I/O function is a silent failure.
- **C05 low** `engine/hcCSP.h:190` hcCSP_assignment — 1 function(s) whose result is the point of calling them lack `[[nodiscard]]` (isComplete) — e.g. a dropped `bool` from an I/O function is a silent failure.

## Cleanup (11)
- **L04 low** `engine/hcCSP.cpp:66` hcCSP.cpp — 27 write(s) to std streams outside dump/print functions (L66, L71, L87, L119, L175, L209 … (+21)): route errors through one logging function or return/throw them; library code should not decide where messages go.
- **L06 low** `engine/hcCSP.cpp:91` hcCSP.cpp — marker: TODO: implements real assignment
- **L06 low** `engine/hcCSP.cpp:237` hcCSP.cpp — marker: TODO: implements real assignment
- **L05 low** `engine/hcCSP.cpp:418` hcCSP.cpp — commented-out code L418–L419: delete it (git remembers).
- **L06 low** `engine/hcCSP.cpp:712` hcCSP.cpp — marker: TODO: arc consistency here
- **L06 low** `engine/hcCSP.cpp:716` hcCSP.cpp — marker: TODO: here minimum remaining values
- **L06 low** `engine/hcCSP.cpp:719` hcCSP.cpp — marker: TODO: least constraining value
- **L06 low** `engine/hcCSP.cpp:808` hcCSP.cpp — marker: TODO: this has to be changed in order to
- **L06 low** `engine/hcCSP.cpp:836` hcCSP.cpp — marker: TODO: implements real assignment
- **L05 low** `engine/hcCSP.cpp:865` hcCSP.cpp — commented-out code L865–L866: delete it (git remembers).
- **L02 low** `engine/hcCSP.h:1` hcCSP.h — include guard `CSP_H` does not contain the file name `hcCSP`: collisions are silent.

## Documentation (11)
- **D01 medium** `engine/hcCSP.h:7` hcCSP_node — class hcCSP_node has no Doxygen block: say what it models, its invariants, ownership and thread-safety.
- **D01 medium** `engine/hcCSP.h:10` hcCSP_node — 7/7 public members undocumented: hcCSP_node (L10), hcCSP_node (L11), ~hcCSP_node (L12), clear (L14), initNULL (L15), init (L16), dump (L18).
- **D01 medium** `engine/hcCSP.h:33` hcCSP_variableNode — 14/20 public members undocumented: assigned (L33), assignedValue (L34), hcCSP_variableNode (L38), ~hcCSP_variableNode (L39), operator= (L41), clear (L43), initNULL (L44), init (L45), enforceIncomingArcConsistency (L47), isAssignmentAllowed (L48), getLeastConstrainingValue (L49), assign (L50) ….
- **D01 medium** `engine/hcCSP.h:56` hcCSP_allowedCombination — class hcCSP_allowedCombination has no Doxygen block: say what it models, its invariants, ownership and thread-safety.
- **D01 medium** `engine/hcCSP.h:59` hcCSP_allowedCombination — 9/11 public members undocumented: arity (L59), values (L60), hcCSP_allowedCombination (L64), ~hcCSP_allowedCombination (L65), operator= (L67), clear (L69), initNULL (L70), init (L71), dump (L73).
- **D01 medium** `engine/hcCSP.h:86` hcCSP_constraintNode — 12/21 public members undocumented: initialized (L86), hcCSP_constraintNode (L88), hcCSP_constraintNode (L89), ~hcCSP_constraintNode (L90), clear (L92), initNULL (L93), init (L94), initialize (L96), setNeighbor (L98), setNeighbor (L101), consistencyCheck (L110), dump (L124).
- **D01 medium** `engine/hcCSP.h:129` hcCSP_graph — class hcCSP_graph has no Doxygen block: say what it models, its invariants, ownership and thread-safety.
- **D01 medium** `engine/hcCSP.h:132` hcCSP_graph — 18/20 public members undocumented: constraints (L132), variables (L133), assignments (L134), initialized (L135), solution (L136), hcCSP_graph (L138), ~hcCSP_graph (L139), clear (L141), initNULL (L142), init (L143), appendConstraint (L145), removeConstraint (L147) ….
- **D01 medium** `engine/hcCSP.h:168` hcCSP_assignment — class hcCSP_assignment has no Doxygen block: say what it models, its invariants, ownership and thread-safety.
- **D01 medium** `engine/hcCSP.h:171` hcCSP_assignment — 16/18 public members undocumented: numVariables (L171), variables (L172), offsets (L173), assigned (L174), assignedValues (L175), numDomainBools (L176), domains (L177), hcCSP_assignment (L181), ~hcCSP_assignment (L182), operator= (L184), clear (L186), initNULL (L187) ….
- **D04 low** `engine/hcCSP.h:1` hcCSP.h — no `\file` block: without it Doxygen documents none of the file's free functions.

## Tests (1)
- **T01 high** `engine/hcCSP.h:1` hcCSP_node, hcCSP_variableNode, hcCSP_allowedCombination, hcCSP_constraintNode, hcCSP_graph, hcCSP_assignment — no test file references hcCSP_node, hcCSP_variableNode, hcCSP_allowedCombination, hcCSP_constraintNode, hcCSP_graph, hcCSP_assignment (project test framework: gtest; installed: gtest, gtest_main, boost).

Next: `tu.py check` (compiler warnings), `tu.py tidy` (misc-const-correctness for locals, modernize-*), `doxy_check.py` (the real Doxygen warnings), `usages.py` before any signature change.
