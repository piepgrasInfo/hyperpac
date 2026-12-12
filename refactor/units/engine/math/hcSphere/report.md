# Refactored: engine/math/hcSphere

## engine/math/hcSphere — before → after

| | before | after |
| --- | ---: | ---: |
| audit score | 11 | 2 |
| high / medium / low | 0 / 3 / 5 | 0 / 1 / 0 |
| public members documented | 5 / 7 | 3 / 3 |
| compiler warnings (target files) | 0 | 0 |
| compiler warnings (other headers) | 0 | 0 |
| clang-tidy diagnostics | 3 | 0 |
| doxygen warnings | 8 | 2 |
| tests referencing the unit | 1 | 2 |

before: 2026-09-27T00:51:23 @ e492a0d
after: 2026-09-27T00:53:21 @ 076e15b

### Audit findings by id

| id | before | after |
| --- | ---: | ---: |
| C01 | 1 | 1 |
| D01 | 1 | 0 |
| D04 | 1 | 0 |
| L02 | 1 | 0 |
| S01 | 2 | 0 |
| S05 | 1 | 0 |
| S07 | 1 | 0 |

### Compiler warnings in the target files: 0 fixed, 0 new, 0 unchanged

### clang-tidy by check

| check | before | after |
| --- | ---: | ---: |
| modernize-use-equals-default | 2 | 0 |
| cppcoreguidelines-special-member-functions | 1 | 0 |

### doxygen by category

| category | before | after |
| --- | ---: | ---: |
| config | 2 | 2 |
| incomplete | 4 | 0 |
| undocumented | 2 | 0 |

## What changed

- **Tests first** (`59821bd`) — four characterization tests.
- **A + D + E** — rule of zero (the forwarding special members gone), the constructor building its base
  directly, parameters that no longer shadow the base's members, the guard, `\file` and class docs.

No API change a caller sees, no behaviour change, no defect found. The float radius belongs to hcCircle
and H4 (BUGS.md).

## Verification

Full build clean; 17 suites green; 0 strict-set warnings where the template is instantiated; `doxy_check.py` 0.
