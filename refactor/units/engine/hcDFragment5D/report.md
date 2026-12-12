# Refactored: engine/hcDFragment5D

## engine/hcDFragment5D — before → after

| | before | after |
| --- | ---: | ---: |
| audit score | 3 | 3 |
| high / medium / low | 0 / 1 / 1 | 0 / 1 / 1 |
| public members documented | 8 / 8 | 8 / 8 |
| compiler warnings (target files) | 0 | 0 |
| compiler warnings (other headers) | 0 | 0 |
| clang-tidy diagnostics | 28 | 27 |
| doxygen warnings | 2 | 2 |
| tests referencing the unit | 1 | 1 |

before: 2026-10-12T16:38:02 @ ef60ace (dirty tree: 11 files)
after: 2026-10-12T16:38:37 @ db4af5e (dirty tree: 10 files)

### Audit findings by id

| id | before | after |
| --- | ---: | ---: |
| M02 | 1 | 1 |
| S09 | 1 | 1 |

### Compiler warnings in the target files: 0 fixed, 0 new, 0 unchanged

### clang-tidy by check

| check | before | after |
| --- | ---: | ---: |
| cppcoreguidelines-avoid-magic-numbers | 18 | 18 |
| cppcoreguidelines-owning-memory | 4 | 4 |
| bugprone-derived-method-shadowing-base-method | 3 | 3 |
| misc-const-correctness | 2 | 2 |
| modernize-avoid-c-arrays | 1 | 0 |

### doxygen by category

| category | before | after |
| --- | ---: | ---: |
| config | 2 | 2 |

## What changed, by pass

5D fragments, their projection into 4D and the penteract - added as a feature at level 6 (scene 1's penteract),
tested then (tests/test_hcDFragment5D.cpp, 9), documented, warning-free; never a unit of its own. Read in full.

- **D** (`db4af5e`): rotateFixingAxis' C array of the four turned axes is a std::array.

## API changes and the call sites updated

None.

## Behaviour changes (each one deliberate)

None.

## Deliberately left, with reason

- **M02 / tidy owning-memory (4)**: the `new` arrays are handed to createFragmentByArrayTF(), which takes them over -
  the fragment storage, left open by decision for a later pass (hcDFragmentND, 2026-09-29; BUGS.md).
- **S09** the public `original` and `projection`: a value type, said in the class documentation.
- **tidy derived-method-shadowing (3)**: dump() hides the base's, as hcDFragment4D's does - the siblings' pattern.
- **tidy magic numbers (18)**: the corner colours and the draw options' grey; **const-correctness (2)**: PRINTERR's
  `mess`.

## Verification

- `tu.py check --werror` 0; doxy_check 0 besides the Doxyfile's notices; `make -j16`; test_hcDFragment5D 9 passed;
  the full suites at the batch's end.

## Commits

`db4af5e`.
