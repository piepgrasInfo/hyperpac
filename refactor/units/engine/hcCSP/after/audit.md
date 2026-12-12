# Audit: engine/hcCSP.h + engine/hcCSP.cpp

Score **9** (high 0 · medium 0 · low 9 · info 0) · classes: hcCSP_node, hcCSP_variableNode, hcCSP_allowedCombination, hcCSP_constraintNode, hcCSP_graph, hcCSP_assignment · public API documented 100% (68/68) · tests: tests/test_hcCSP.cpp:16

Project conventions: build `make` (+CUDA) · C++20 · docs `qt` · guards `ifndef` · null `NULL` · indent `mixed` · float alias `hcFloat` · errors `mixed (18 throw, 558 error returns)`

## Structure (6)
- **S06 low** `engine/hcCSP.h:44` hcCSP_node — 1 virtual function(s) in a derived class without `override` (dump): verify which ones override a base member and mark them.
- **S09 low** `engine/hcCSP.h:56` hcCSP_variableNode — 6 public data member(s) (initialDomain, numValuesInDomain, valuesAvailable, domainChanged, assigned, assignedValue) next to 6 member functions that maintain them: invariants cannot hold. Make them private with accessors — or, if this is a plain value type, say so in the class doc and keep it a struct. *(verify)*
- **S09 low** `engine/hcCSP.h:108` hcCSP_allowedCombination — 1 public data member(s) (values) next to 2 member functions that maintain them: invariants cannot hold. Make them private with accessors — or, if this is a plain value type, say so in the class doc and keep it a struct. *(verify)*
- **S09 low** `engine/hcCSP.h:136` hcCSP_constraintNode — 4 public data member(s) (arity, relation, variables, initialized) next to 11 member functions that maintain them: invariants cannot hold. Make them private with accessors — or, if this is a plain value type, say so in the class doc and keep it a struct. *(verify)*
- **S09 low** `engine/hcCSP.h:225` hcCSP_graph — 5 public data member(s) (constraints, variables, assignments, initialized, solution) next to 10 member functions that maintain them: invariants cannot hold. Make them private with accessors — or, if this is a plain value type, say so in the class doc and keep it a struct. *(verify)*
- **S09 low** `engine/hcCSP.h:304` hcCSP_assignment — 7 public data member(s) (numVariables, variables, offsets, assigned, assignedValues, numDomainBools …) next to 4 member functions that maintain them: invariants cannot hold. Make them private with accessors — or, if this is a plain value type, say so in the class doc and keep it a struct. *(verify)*

## Memory (1)
- **M08 low** `engine/hcCSP.h:190` hcCSP_constraintNode — 2 raw pointer parameter(s) in the public API (enforceArcConsistencyFrom(hcCSP_variableNode *fromNode), enforceArcConsistencyTo(hcCSP_variableNode *toNode)): document ownership and nullability, or use references / std::span / std::vector&.

## Const-correctness (2)
- **C05 low** `engine/hcCSP.h:74` hcCSP_variableNode — 2 function(s) whose result is the point of calling them lack `[[nodiscard]]` (enforceIncomingArcConsistency, assign) — e.g. a dropped `bool` from an I/O function is a silent failure.
- **C05 low** `engine/hcCSP.h:270` hcCSP_graph — 2 function(s) whose result is the point of calling them lack `[[nodiscard]]` (solutionReachable, solve) — e.g. a dropped `bool` from an I/O function is a silent failure.

Next: `tu.py check` (compiler warnings), `tu.py tidy` (misc-const-correctness for locals, modernize-*), `doxy_check.py` (the real Doxygen warnings), `usages.py` before any signature change.
