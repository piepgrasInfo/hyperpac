# Refactored: engine/input

## engine/input — before → after

| | before | after |
| --- | ---: | ---: |
| audit score | 6 | 4 |
| high / medium / low | 0 / 1 / 4 | 0 / 1 / 2 |
| public members documented | 25 / 25 | 25 / 25 |
| compiler warnings (target files) | 0 | 0 |
| compiler warnings (other headers) | 0 | 0 |
| clang-tidy diagnostics | 1 | 1 |
| doxygen warnings | 2 | 2 |
| tests referencing the unit | 5 | 5 |

before: 2026-10-12T16:36:58 @ 376f0c1 (dirty tree: 8 files)
after: 2026-10-12T16:37:53 @ ef60ace (dirty tree: 7 files)

### Audit findings by id

| id | before | after |
| --- | ---: | ---: |
| C01 | 1 | 1 |
| C02 | 1 | 1 |
| C03 | 1 | 1 |
| D05 | 1 | 0 |
| S08 | 1 | 0 |

### Compiler warnings in the target files: 0 fixed, 0 new, 0 unchanged

### clang-tidy by check

| check | before | after |
| --- | ---: | ---: |
| bugprone-signed-bitwise | 1 | 1 |

### doxygen by category

| category | before | after |
| --- | ---: | ---: |
| config | 2 | 2 |

## What changed, by pass

The keyboard, mouse-button and scroll events as a queue, and tables of keys bound to actions - written during the run
(level 9, when the polled key flags of the scenes became events), tested then (tests/test_input.cpp, 12), never a unit
of its own. Read in full.

- **A/E** (`ef60ace`): InputQueue's four pointer members get default initializers (S08); its four deleted special
  members had one brief between them (D05), each now says its own reason.

## API changes and the call sites updated

None.

## Behaviour changes (each one deliberate)

None.

## Deliberately left, with reason

- **C01 `take()` const**: it moves the events out (`std::exchange`) - not const.
- **C03 `onPress()` static**: both overloads add to the table (one through the other) - not static.
- **C02 by-value parameters**: `what` and the actions are sinks, moved into the table.
- **tidy bugprone-signed-bitwise** (`input.cpp:131`): GLFW's modifier bits are ints, non-negative.

## Verification

- `tu.py check --werror` 0; doxy_check 0 besides the Doxyfile's notices; `make -j16`; test_input 12 and
  test_drawfunc 11 passed; the full suites at the batch's end.

## Commits

`ef60ace`.
