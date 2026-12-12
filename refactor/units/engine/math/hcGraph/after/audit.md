# Audit: engine/math/hcGraph.h + engine/math/hcGraph.cpp

Score **4** (high 0 · medium 0 · low 4 · info 0) · classes: hcGraphNodeStruct_YdirYweight, hcGraphNode_YdirYweight, hcGraph_YdirYweight, hcGraphNode_NdirNweight, hcGraph_NdirNweight · public API documented 100% (24/24) · tests: tests/test_hcGraph.cpp:11

Project conventions: build `make` (+CUDA) · C++20 · docs `qt` · guards `ifndef` · null `NULL` · indent `mixed` · float alias `hcFloat` · errors `mixed (18 throw, 553 error returns)`

## Structure (3)
- **S09 low** `engine/math/hcGraph.h:37` hcGraphNode_YdirYweight — 2 public data member(s) (name, forwardCost) next to 7 member functions that maintain them: invariants cannot hold. Make them private with accessors — or, if this is a plain value type, say so in the class doc and keep it a struct. *(verify)*
- **S01 low** `engine/math/hcGraph.h:104` hcGraphNode_NdirNweight — rule of zero possible: no owning resources, yet copy_ctor are user-defined — `= default` them or remove them (verify they do nothing beyond memberwise copy).
- **S09 low** `engine/math/hcGraph.h:107` hcGraphNode_NdirNweight — 1 public data member(s) (name) next to 4 member functions that maintain them: invariants cannot hold. Make them private with accessors — or, if this is a plain value type, say so in the class doc and keep it a struct. *(verify)*

## Memory (1)
- **M08 low** `engine/math/hcGraph.h:62` hcGraphNode_YdirYweight — 1 raw pointer parameter(s) in the public API (setNeighbor(hcGraphNode_YdirYweight *other)): document ownership and nullability, or use references / std::span / std::vector&.

Next: `tu.py check` (compiler warnings), `tu.py tidy` (misc-const-correctness for locals, modernize-*), `doxy_check.py` (the real Doxygen warnings), `usages.py` before any signature change.
