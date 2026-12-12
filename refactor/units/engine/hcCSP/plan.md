# Refactoring plan: engine/hcCSP

Files: `engine/hcCSP.h`, `engine/hcCSP.cpp`. Classes: hcCSP_node, hcCSP_variableNode, hcCSP_allowedCombination, hcCSP_constraintNode, hcCSP_graph, hcCSP_assignment.
Snapshot `before` taken 2026-09-27T12:45:33 @ 9573537.

| | before |
| --- | ---: |
| audit score (high / medium / low) | 153 (11 / 31 / 36) |
| public members documented | 21 / 97 |
| compiler warnings in the target files | 24 |
| clang-tidy diagnostics | 141 |
| doxygen warnings | 88 |
| tests referencing the unit | none |

Call sites: `engine/testEnv.cpp:210-340` only — `testCSP()`, the map colouring of Australia, unreachable (testEnv is
parked). It constructs combinations as `(2, array)` (6×), constraints by copying one (8×), variables, the
graph, calls `setNeighbor`, `initialize`, `setName`, `appendConstraint`/`appendVariable`, `solve`, and reads
`problem.solution` (`!= NULL`, `->dump()`). A separate project sharing the engine: what it needs from it is
`engine/math/hcGraph` (the plain node and graph) and `engine/hcSet` (the slot containers), nothing else.

## What this unit is

A constraint satisfaction solver: variable nodes with the domain {0, ..., n-1}, constraint nodes listing the
allowed combinations of their variables' values, a graph that owns both and searches by chronological
backtracking. A variable's state — available values, assigned or not, the value — lives in an
`hcCSP_assignment`; the variable holds pointers into the one it is "linked" to, and the search copies the
assignment at each level and relinks. Arc consistency is written but not used by `solve()` (its own `TODO`).

## Defects (confirmed by the tests, the compiler or reading)

| id | where | what |
| --- | --- | --- |
| **X1** | `cpp:444-514` | `enforceArcConsistencyFrom` falls off its end when the domain stays non-empty: undefined behaviour (`-Wreturn-type`). |
| **X2** | `cpp:481` | the revision asks whether *to*'s value `i` is available, `i` being *from*'s value; it means `j`. Values get removed that are supported, and kept that are not (`ArcRevisionLooksAtTheWrongValue`). |
| **X3** | `cpp:647-679` | `hcCSP_graph::enforceArcConsistency` sets `changed` whenever the graph has a variable, so the loop never ends; and it falls off its end too. |
| **X4** | `cpp:384-408` | `consistencyCheck(values)` never resets its `breaker`: after the first combination that does not match, none can (`ConsistencyCheckOfValuesSeesOnlyTheFirstCombination`). The no-argument overload has it right. |
| **X5** | `cpp:333-350` | `initialize()` reports a neighbour count that differs from the arity, then writes every neighbour into `variables` — **past its end** when there are more — and sets `initialized` regardless (`InitialisingWithTooFewNeighboursStillSaysInitialised`). |
| **X6** | `cpp:822-828` | `hcCSP_assignment::clear()` frees four of its five arrays: `domains` leaks with every assignment the search copies (LeakSanitizer; suppressed in `tests/sanitizer.supp` until the fix). |
| **X7** | `cpp:64-95, 207-241, 763-840` | the default constructors of variables, combinations and assignments, the variable's copy constructor, and three `operator=`s only print "not implemented": the objects keep indeterminate pointers, which the destructors then `free()`; the assignments do nothing (`AssigningACombinationDoesNothing`). |
| **X8** | `h:49, 121, 156` | `getLeastConstrainingValue`, `enforceGeneralizedArcConsitency`, `solutionReachable`: declared, defined nowhere. |
| **X9** | `cpp:785-815` | an assignment built from no variables writes `offsets[0]` into a zero-length allocation. |

Also: the variable nodes' state pointers are null until a search links them, and `assign()`,
`isAssignmentAllowed()` dereference them unchecked; `malloc`/`free`/`memcpy` for the arrays; the search's
trace on stdout ("AssPtr: 3", "Hell yeah, solution found! Copy it!", "Jepp, true!", a debug line in a
constructor) and a dump of the solution from inside the search; 24 compiler warnings (10 old-style casts,
8 shadowing, 2 missing returns, 3 unused parameters); the `initNULL`/`init`/`clear` triads everywhere.

## Plan

| # | Findings | Change | Behaviour | API / call sites | Pass |
| --- | --- | --- | --- | --- | --- |
| 1 | T01 | characterization tests (`aede8ac`) | — | — | tests |
| 2 | X1–X5 | as decided | per decision | — | fixes |
| 3 | X6, X7, X9, M, S | the arrays owned by `std::vector` (the assignment's two `bool` arrays by `std::unique_ptr<bool[]>`: the variables point into them, and `std::vector<bool>` has no addressable elements); `solution` a `unique_ptr`; constructors that construct; working copies and assignment; the triads gone | per decision (X7) | per decision | A + B |
| 4 | C | const checks and dumps, `[[nodiscard]]`, named casts, parameter names | preserved | — | C |
| 5 | L, output | the trace as decided; errors through `PRINTERR`; commented-out code; guard | output only | — | D |
| 6 | D | `\file`, the model (domains, relations, the linking), ownership, every member | — | — | E |
| 7 | | the new contract | — | — | F |

X8, like hcMatrix's M7 and hcCoordTransform's `HAE2Car_s`: kept declared, documented as not implemented,
recorded open.

## Questions for the user

X1–X5; X7 with the ownership and API change; the trace.

## Decided, 2026-09-27

- **X1–X5: all fixed**, each in its own commit with its test.
- **X7: implemented** — the arrays owned (vectors; `unique_ptr<bool[]>` where the variables point in), working
  constructors, copies and assignment; with it X6 and X9. The API changes as planned; testEnv.cpp's six
  combination constructions follow.
- **The trace: `PRINTMSG` at level 3**, hidden at the build's `VERBOSITY_LEVEL` 2; no dump from inside the search.
