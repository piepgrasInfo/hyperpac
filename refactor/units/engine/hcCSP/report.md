# Refactored: engine/hcCSP

## engine/hcCSP — before → after

| | before | after |
| --- | ---: | ---: |
| audit score | 153 | 9 |
| high / medium / low | 11 / 31 / 36 | 0 / 0 / 9 |
| public members documented | 21 / 97 | 68 / 68 |
| compiler warnings (target files) | 24 | 0 |
| compiler warnings (other headers) | 0 | 0 |
| clang-tidy diagnostics | 141 | 33 |
| doxygen warnings | 88 | 2 |
| tests referencing the unit | 0 | 1 |

before: 2026-09-27T12:45:33 @ 9573537
after: 2026-09-27T13:12:27 @ 241db0b (dirty tree: 4 files)

### Audit findings by id

| id | before | after |
| --- | ---: | ---: |
| C01 | 4 | 0 |
| C05 | 4 | 2 |
| D01 | 10 | 0 |
| D04 | 1 | 0 |
| L02 | 1 | 0 |
| L04 | 1 | 0 |
| L05 | 2 | 0 |
| L06 | 7 | 0 |
| M01 | 5 | 0 |
| M02 | 1 | 0 |
| M03 | 4 | 0 |
| M04 | 1 | 0 |
| M08 | 2 | 1 |
| S01 | 6 | 0 |
| S02 | 3 | 0 |
| S04 | 3 | 0 |
| S05 | 3 | 0 |
| S06 | 3 | 1 |
| S07 | 6 | 0 |
| S08 | 5 | 0 |
| S09 | 5 | 5 |
| T01 | 1 | 0 |

### Compiler warnings in the target files: 12 fixed, 0 new, 0 unchanged

**fixed**
- `engine/hcCSP.cpp:69` base class ‘class hcCSP_node’ should be explicitly initialized in the copy constructor [-Wextra]
- `engine/hcCSP.cpp:352` unused parameter ‘other’ [-Wunused-parameter]
- `engine/hcCSP.cpp:114` declaration of ‘initialDomain’ shadows a member of ‘hcCSP_variableNode’ [-Wshadow]
- `engine/hcCSP.cpp:849` use of old-style cast to ‘using uint = unsigned int*’ {aka ‘unsigned int*’} [-Wold-style-cast]
- `engine/hcCSP.cpp:256` declaration of ‘arity’ shadows a member of ‘hcCSP_allowedCombination’ [-Wshadow]
- `engine/hcCSP.cpp:325` declaration of ‘arity’ shadows a member of ‘hcCSP_constraintNode’ [-Wshadow]
- `engine/hcCSP.cpp:846` use of old-style cast to ‘class hcCSP_variableNode**’ [-Wold-style-cast]
- `engine/hcCSP.cpp:352` unused parameter ‘setOtherNeighbor’ [-Wunused-parameter]
- `engine/hcCSP.cpp:848` use of old-style cast to ‘bool*’ [-Wold-style-cast]
- `engine/hcCSP.cpp:785` declaration of ‘variables’ shadows a member of ‘hcCSP_assignment’ [-Wshadow]
- `engine/hcCSP.cpp:843` declaration of ‘numVariables’ shadows a member of ‘hcCSP_assignment’ [-Wshadow]
- `engine/hcCSP.cpp:679` control reaches end of non-void function [-Wreturn-type]

### clang-tidy by check

| check | before | after |
| --- | ---: | ---: |
| misc-const-correctness | 7 | 15 |
| cppcoreguidelines-owning-memory | 19 | 0 |
| cppcoreguidelines-no-malloc | 16 | 0 |
| bugprone-derived-method-shadowing-base-method | 11 | 3 |
| modernize-use-nullptr | 11 | 0 |
| cppcoreguidelines-pro-type-cstyle-cast | 10 | 0 |
| cppcoreguidelines-pro-type-member-init | 10 | 0 |
| cppcoreguidelines-prefer-member-initializer | 8 | 0 |
| readability-make-member-function-const | 7 | 1 |
| cppcoreguidelines-avoid-magic-numbers | 4 | 4 |
| cppcoreguidelines-special-member-functions | 6 | 1 |
| modernize-avoid-c-arrays | 0 | 6 |
| cppcoreguidelines-explicit-virtual-functions,modernize-use-override | 6 | 0 |
| readability-inconsistent-declaration-parameter-name | 3 | 1 |
| bugprone-multi-level-implicit-pointer-conversion | 4 | 0 |
| cppcoreguidelines-init-variables | 3 | 1 |
| misc-unused-parameters | 3 | 0 |
| google-explicit-constructor | 3 | 0 |
| readability-convert-member-functions-to-static | 1 | 1 |
| readability-avoid-const-params-in-decls | 2 | 0 |
| modernize-use-auto | 2 | 0 |
| bugprone-copy-constructor-init | 1 | 0 |
| clang-analyzer-unix.MallocSizeof | 1 | 0 |
| readability-non-const-parameter | 1 | 0 |
| clang-analyzer-optin.portability.UnixAPI | 1 | 0 |
| bugprone-bitwise-pointer-cast | 1 | 0 |

### doxygen by category

| category | before | after |
| --- | ---: | ---: |
| config | 2 | 2 |
| incomplete | 15 | 0 |
| undocumented | 71 | 0 |

## What changed, by pass

- **Tests first** (`aede8ac`) — 15 characterization tests built on testEnv's example, the map colouring of
  Australia: solved, every border respected, the first solution in search order pinned; an unsolvable
  triangle; each part alone. The assignments' leak (X6) suppressed for LeakSanitizer, named by its finding.
- **X1 + X3** (`744574a`) — the arc-consistency functions return; the whole-problem pass loops while a domain
  changed instead of forever.
- **X2** (`abdb6b6`) — the revision tests the other variable's value `j`, not `i`.
- **X4** (`28602c1`) — `consistencyCheck(values)` resets its flag per combination.
- **X5** (`2bd2d3a`) — `initialize()` refuses the wrong number of neighbours instead of writing past its array.
- **A + B** (`144f3a5`) — the arrays owned (`std::vector`; `unique_ptr<bool[]>` for the two the variables point
  into): no `malloc`/`free`/`memcpy`, X6's leak and its suppression gone, X9's zero-length write gone; the stubs
  implemented (X7): rule of zero for nodes and combinations, the five with copy-and-swap for the assignment;
  `solution` a `unique_ptr`, the graph not copyable (X10); the triads gone; `explicit`; testEnv's six
  combination constructions follow. Warnings 24 → 2.
- **C + D** (`e8a36bb`, `241db0b`) — const checks and dumps, `[[nodiscard]]` where callers use the result, a
  span for the values; the trace through `PRINTMSG` level 3 (decided), no dump from inside the search; errors
  through `PRINTERR`; commented-out code; the TODOs as notes; guard. Warnings 2 → 0.
- **E** (`e939765`) — `\file` with the model and the linking, ownership, a `\todo` for what the search does
  not do; every member. 21/97 → 68/68.
- **F** (`9a7422b`) — the documented contract; the graph made non-movable too (below). 27 tests.

## API changes and the call sites updated

- `hcCSP_allowedCombination(uint, uint *)` → `(std::span<const uint>)`; `arity` → `arity()`: `engine/testEnv.cpp`'s
  six constructions.
- The arrays are vectors or `unique_ptr<bool[]>`, read with the same `[]`; `solution` a `unique_ptr`
  (testEnv's `!= NULL` and `->` compile unchanged); `consistencyCheck` takes a span.
- Removed: every `initNULL`/`init`/`clear` (nothing outside called them). `hcCSP_graph` cannot be copied or
  moved.
- testEnv.cpp's warnings are unchanged (8), compared per the skill's new Step 5 rule.

## Behaviour changes (each one deliberate)

- **X1–X5** (decided) — as above. solve() is unchanged: Australia gets the same colouring.
- **X7** (decided) — constructors, copies and assignment work; a copied constraint keeps `initialized` and
  `variables` (it has the same neighbours) where the stub left `variables` indeterminate and `initialized`
  false.
- **X6, X9, X10** — a leak, a heap overflow and a latent double delete gone.
- Output (decided) — stdout is silent at the default verbosity; errors go to stderr.

## Deliberately left, with reason

- **X8** — three functions declared and not implemented, documented; as M7 and `HAE2Car_s`.
- **X11** — `hcCSP_constraintNode::enforceArcConsistency` ignores its variable's failure; not on `solve()`'s
  path; for a decision.
- **hcSet's moves** — a moved-from `hcSetStorage` crashes when destroyed (BUGS.md); a bug in hcSet, not
  here. `hcCSP_graph` is non-movable so as not to expose it.
- **S09** — public data throughout: the search reads and writes it across classes by design; documented.
- **M08** — `enforceArcConsistencyFrom/To(hcCSP_variableNode *)`: the nodes are compared by address with the
  neighbour slots.
- tidy's 33: the `const` inside `PRINTERR`/`PRINTMSG` (16), the `unique_ptr<bool[]>`s (6), slot counts (4),
  the hiding `dump`/`setNeighbor` (3, documented).

## Detachment

A separate project sharing the engine: it needs `engine/math/hcGraph` (the plain node and graph) and
`engine/hcSet` (the slot containers), and `PRINTERR`/`PRINTMSG` from `engine/hcTools.h`. Its example lives in
`engine/testEnv.cpp` (`testCSP()`); the tests rebuild it.

## Verification

- full build `make -j16 all`: 0 errors. tests: 25 suites, plain and under ASan/UBSan/LSan with no suppression.
- `tu.py check --werror` 0; `doxy_check.py` 0 besides the Doxyfile's 2 config notices.
- The audit misread four idioms here (`= delete`, template arguments with `*`/`[]`, a by-value `operator=`,
  `unique_ptr` members needing a written copy); fixed in the skill (skills repo `161de31`), snapshot retaken:
  18 → 9.

## Commits

`aede8ac` tests · `6f46c7c` plan · `744574a` X1+X3 · `abdb6b6` X2 · `28602c1` X4 · `2bd2d3a` X5 · `144f3a5` A + B ·
`e8a36bb` C + D · `e939765` E · `9a7422b` F · `241db0b` nodiscard
