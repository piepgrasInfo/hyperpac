# Audit: engine/math/hcGraph.h + engine/math/hcGraph.cpp

Score **79** (high 2 · medium 24 · low 21 · info 0) · classes: hcGraphNodeStruct_YdirYweight_struct, hcGraphNode_YdirYweight, hcGraph_YdirYweight, hcGraphNode_NdirNweight, hcGraph_NdirNweight · public API documented 17% (7/40) · tests: none

Project conventions: build `make` (+CUDA) · C++20 · docs `qt` · guards `ifndef` · null `NULL` · indent `mixed` · float alias `hcFloat` · errors `mixed (18 throw, 555 error returns)`

## Structure (22)
- **S05 high** `engine/math/hcGraph.h:26` hcGraphNode_YdirYweight — public non-virtual destructor in a class with virtual functions: deleting through a base pointer is undefined behaviour.
- **S01 medium** `engine/math/hcGraph.h:17` hcGraphNode_YdirYweight — rule of five incomplete: user-defined dtor; missing copy_assign/copy_ctor/move_assign/move_ctor — the class owns no resource: remove or `= default` the user-provided ones so copy and move are generated (rule of zero).
- **S02 medium** `engine/math/hcGraph.h:25` hcGraphNode_YdirYweight — constructor `hcGraphNode_YdirYweight(uint numMaxNeighbors)` is callable with one argument and not `explicit`: `hcGraphNode_YdirYweight x = numMaxNeighbors;` compiles silently.
- **S07 medium** `engine/math/hcGraph.h:28` hcGraphNode_YdirYweight — two-phase initialisation (clear(), initNULL(), init()): objects exist in a not-yet-initialised state and every path must remember to call clear(). Initialise in the constructor's initializer list / default member initializers, free in the destructor (RAII), and drop the public init/clear pair or make it private.
- **S01 medium** `engine/math/hcGraph.h:44` hcGraph_YdirYweight — rule of five incomplete: user-defined dtor; missing copy_assign/copy_ctor/move_assign/move_ctor — the class owns no resource: remove or `= default` the user-provided ones so copy and move are generated (rule of zero).
- **S02 medium** `engine/math/hcGraph.h:49` hcGraph_YdirYweight — constructor `hcGraph_YdirYweight(uint numNodes)` is callable with one argument and not `explicit`: `hcGraph_YdirYweight x = numNodes;` compiles silently.
- **S07 medium** `engine/math/hcGraph.h:52` hcGraph_YdirYweight — two-phase initialisation (clear(), initNULL(), init()): objects exist in a not-yet-initialised state and every path must remember to call clear(). Initialise in the constructor's initializer list / default member initializers, free in the destructor (RAII), and drop the public init/clear pair or make it private.
- **S01 medium** `engine/math/hcGraph.h:58` hcGraphNode_NdirNweight — rule of five incomplete: user-defined copy_ctor/dtor; missing copy_assign/move_assign/move_ctor — the class owns no resource: remove or `= default` the user-provided ones so copy and move are generated (rule of zero).
- **S07 medium** `engine/math/hcGraph.h:68` hcGraphNode_NdirNweight — two-phase initialisation (clear(), initNULL(), init()): objects exist in a not-yet-initialised state and every path must remember to call clear(). Initialise in the constructor's initializer list / default member initializers, free in the destructor (RAII), and drop the public init/clear pair or make it private.
- **S01 medium** `engine/math/hcGraph.h:81` hcGraph_NdirNweight — rule of five incomplete: user-defined dtor; missing copy_assign/copy_ctor/move_assign/move_ctor — the class owns no resource: remove or `= default` the user-provided ones so copy and move are generated (rule of zero).
- **S07 medium** `engine/math/hcGraph.h:89` hcGraph_NdirNweight — two-phase initialisation (clear(), initNULL(), init()): objects exist in a not-yet-initialised state and every path must remember to call clear(). Initialise in the constructor's initializer list / default member initializers, free in the destructor (RAII), and drop the public init/clear pair or make it private.
- **S08 low** `engine/math/hcGraph.h:21` hcGraphNode_YdirYweight — 2 fundamental/pointer member(s) without default member initializer (name, forwardCost): `T x{};` / `T* p = nullptr;` makes every constructor safe by construction.
- **S09 low** `engine/math/hcGraph.h:21` hcGraphNode_YdirYweight — 3 public data member(s) (name, forwardCost, numNeighbors) next to 9 member functions that maintain them: invariants cannot hold. Make them private with accessors — or, if this is a plain value type, say so in the class doc and keep it a struct. *(verify)*
- **S06 low** `engine/math/hcGraph.h:40` hcGraphNode_YdirYweight — 1 virtual function(s) in a derived class without `override` (dump): verify which ones override a base member and mark them.
- **S08 low** `engine/math/hcGraph.h:47` hcGraph_YdirYweight — 1 fundamental/pointer member(s) without default member initializer (name): `T x{};` / `T* p = nullptr;` makes every constructor safe by construction.
- **S09 low** `engine/math/hcGraph.h:47` hcGraph_YdirYweight — 1 public data member(s) (name) next to 3 member functions that maintain them: invariants cannot hold. Make them private with accessors — or, if this is a plain value type, say so in the class doc and keep it a struct. *(verify)*
- **S08 low** `engine/math/hcGraph.h:61` hcGraphNode_NdirNweight — 1 fundamental/pointer member(s) without default member initializer (name): `T x{};` / `T* p = nullptr;` makes every constructor safe by construction.
- **S09 low** `engine/math/hcGraph.h:61` hcGraphNode_NdirNweight — 2 public data member(s) (name, numNeighbors) next to 6 member functions that maintain them: invariants cannot hold. Make them private with accessors — or, if this is a plain value type, say so in the class doc and keep it a struct. *(verify)*
- **S05 low** `engine/math/hcGraph.h:66` hcGraphNode_NdirNweight — 1 class(es) derive from hcGraphNode_NdirNweight but nothing is virtual: fine for value-type inheritance as long as nothing is deleted through a base pointer — say so in the class doc, or make the destructor protected. *(verify)*
- **S08 low** `engine/math/hcGraph.h:84` hcGraph_NdirNweight — 1 fundamental/pointer member(s) without default member initializer (name): `T x{};` / `T* p = nullptr;` makes every constructor safe by construction.
- **S09 low** `engine/math/hcGraph.h:84` hcGraph_NdirNweight — 1 public data member(s) (name) next to 3 member functions that maintain them: invariants cannot hold. Make them private with accessors — or, if this is a plain value type, say so in the class doc and keep it a struct. *(verify)*
- **S05 low** `engine/math/hcGraph.h:87` hcGraph_NdirNweight — 1 class(es) derive from hcGraph_NdirNweight but nothing is virtual: fine for value-type inheritance as long as nothing is deleted through a base pointer — say so in the class doc, or make the destructor protected. *(verify)*

## Memory (8)
- **M03 medium** `engine/math/hcGraph.cpp:38` hcGraph.cpp — 5 call(s) to sprintf (L38, L50, L166, L182 … (+1)): std::format / std::ostringstream / snprintf.
- **M02 medium** `engine/math/hcGraph.cpp:56` hcGraph.cpp — 1 `new` and 0 `delete` expression(s) (L56): each is an ownership decision made by hand — std::vector / std::make_unique / std::array.
- **M06 low** `engine/math/hcGraph.h:21` hcGraphNode_YdirYweight — raw fixed-size array member(s) (name[100]): std::array<T, N> gives value semantics, bounds-checked at(), and iterators.
- **M07 low** `engine/math/hcGraph.h:21` hcGraph.h — 4 fixed char buffer(s) (L21, L47, L61, L84): std::string / std::array<char, N>.
- **M08 low** `engine/math/hcGraph.h:33` hcGraphNode_YdirYweight — 1 raw pointer parameter(s) in the public API (setNeighbor(hcGraphNode_YdirYweight *other)): document ownership and nullability, or use references / std::span / std::vector&.
- **M06 low** `engine/math/hcGraph.h:47` hcGraph_YdirYweight — raw fixed-size array member(s) (name[100]): std::array<T, N> gives value semantics, bounds-checked at(), and iterators.
- **M06 low** `engine/math/hcGraph.h:61` hcGraphNode_NdirNweight — raw fixed-size array member(s) (name[100]): std::array<T, N> gives value semantics, bounds-checked at(), and iterators.
- **M06 low** `engine/math/hcGraph.h:84` hcGraph_NdirNweight — raw fixed-size array member(s) (name[100]): std::array<T, N> gives value semantics, bounds-checked at(), and iterators.

## Const-correctness (3)
- **C01 medium** `engine/math/hcGraph.h:36` hcGraphNode_YdirYweight — 3 member function(s) look const-correct but are not declared const (verify each): getNumOutgoingEdges (L36, body reads only), getNumIncomingEdges (L37, body reads only), getNumOmnidirectionalEdges (L38, body reads only).
- **C01 medium** `engine/math/hcGraph.h:53` hcGraph_YdirYweight — 2 member function(s) look const-correct but are not declared const (verify each): initNULL (L53, body reads only), init (L54, body reads only).
- **C01 medium** `engine/math/hcGraph.h:90` hcGraph_NdirNweight — 2 member function(s) look const-correct but are not declared const (verify each): initNULL (L90, body reads only), init (L91, body reads only).

## Cleanup (3)
- **L05 low** `engine/math/hcGraph.cpp:76` hcGraph.cpp — commented-out code L76–L77: delete it (git remembers).
- **L04 low** `engine/math/hcGraph.cpp:85` hcGraph.cpp — 2 write(s) to std streams outside dump/print functions (L85, L93): route errors through one logging function or return/throw them; library code should not decide where messages go.
- **L02 low** `engine/math/hcGraph.h:1` hcGraph.h — include guard `GRAPH_H` does not contain the file name `hcGraph`: collisions are silent.

## Documentation (10)
- **D01 medium** `engine/math/hcGraph.h:8` hcGraphNodeStruct_YdirYweight_struct — class hcGraphNodeStruct_YdirYweight_struct has no Doxygen block: say what it models, its invariants, ownership and thread-safety.
- **D01 medium** `engine/math/hcGraph.h:17` hcGraphNode_YdirYweight — class hcGraphNode_YdirYweight has no Doxygen block: say what it models, its invariants, ownership and thread-safety.
- **D01 medium** `engine/math/hcGraph.h:25` hcGraphNode_YdirYweight — 10/14 public members undocumented: hcGraphNode_YdirYweight (L25), ~hcGraphNode_YdirYweight (L26), clear (L28), initNULL (L29), init (L30), setName (L32), getNumOutgoingEdges (L36), getNumIncomingEdges (L37), getNumOmnidirectionalEdges (L38), dump (L40).
- **D01 medium** `engine/math/hcGraph.h:44` hcGraph_YdirYweight — class hcGraph_YdirYweight has no Doxygen block: say what it models, its invariants, ownership and thread-safety.
- **D01 medium** `engine/math/hcGraph.h:47` hcGraph_YdirYweight — 6/6 public members undocumented: name (L47), hcGraph_YdirYweight (L49), ~hcGraph_YdirYweight (L50), clear (L52), initNULL (L53), init (L54).
- **D01 medium** `engine/math/hcGraph.h:58` hcGraphNode_NdirNweight — class hcGraphNode_NdirNweight has no Doxygen block: say what it models, its invariants, ownership and thread-safety.
- **D01 medium** `engine/math/hcGraph.h:61` hcGraphNode_NdirNweight — 11/11 public members undocumented: name (L61), numNeighbors (L62), hcGraphNode_NdirNweight (L64), hcGraphNode_NdirNweight (L65), ~hcGraphNode_NdirNweight (L66), clear (L68), initNULL (L69), init (L70), setName (L72), setNeighbor (L74), removeNeighbor (L77).
- **D01 medium** `engine/math/hcGraph.h:81` hcGraph_NdirNweight — class hcGraph_NdirNweight has no Doxygen block: say what it models, its invariants, ownership and thread-safety.
- **D01 medium** `engine/math/hcGraph.h:84` hcGraph_NdirNweight — 6/6 public members undocumented: name (L84), hcGraph_NdirNweight (L86), ~hcGraph_NdirNweight (L87), clear (L89), initNULL (L90), init (L91).
- **D04 low** `engine/math/hcGraph.h:1` hcGraph.h — no `\file` block: without it Doxygen documents none of the file's free functions.

## Tests (1)
- **T01 high** `engine/math/hcGraph.h:1` hcGraphNodeStruct_YdirYweight_struct, hcGraphNode_YdirYweight, hcGraph_YdirYweight, hcGraphNode_NdirNweight, hcGraph_NdirNweight — no test file references hcGraphNodeStruct_YdirYweight_struct, hcGraphNode_YdirYweight, hcGraph_YdirYweight, hcGraphNode_NdirNweight, hcGraph_NdirNweight (project test framework: gtest; installed: gtest, gtest_main, boost).

Next: `tu.py check` (compiler warnings), `tu.py tidy` (misc-const-correctness for locals, modernize-*), `doxy_check.py` (the real Doxygen warnings), `usages.py` before any signature change.
