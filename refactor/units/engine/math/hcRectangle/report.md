# Refactored: engine/math/hcRectangle

## engine/math/hcRectangle — before → after

| | before | after |
| --- | ---: | ---: |
| audit score | 20 | 1 |
| high / medium / low | 1 / 5 / 5 | 0 / 0 / 1 |
| public members documented | 2 / 7 | 5 / 5 |
| compiler warnings (target files) | 4 | 0 |
| compiler warnings (other headers) | 0 | 0 |
| clang-tidy diagnostics | 6 | 0 |
| doxygen warnings | 11 | 2 |
| tests referencing the unit | 0 | 1 |

before: 2026-09-27T01:51:01 @ 5e4bbb6
after: 2026-09-27T01:54:30 @ 68503e0 (dirty tree: 1 files)

### Audit findings by id

| id | before | after |
| --- | ---: | ---: |
| D01 | 2 | 0 |
| D04 | 1 | 0 |
| L02 | 1 | 0 |
| L03 | 1 | 0 |
| S01 | 1 | 0 |
| S02 | 1 | 0 |
| S07 | 1 | 0 |
| S08 | 1 | 0 |
| S09 | 1 | 1 |
| T01 | 1 | 0 |

### Compiler warnings in the target files: 2 fixed, 0 new, 0 unchanged

**fixed**
- `engine/math/hcRectangle.cpp:24` declaration of ‘height’ shadows a member of ‘hcRectangleFlat’ [-Wshadow]
- `engine/math/hcRectangle.cpp:24` declaration of ‘width’ shadows a member of ‘hcRectangleFlat’ [-Wshadow]

### clang-tidy by check

| check | before | after |
| --- | ---: | ---: |
| cppcoreguidelines-pro-type-member-init | 2 | 0 |
| readability-inconsistent-declaration-parameter-name | 1 | 0 |
| modernize-deprecated-headers | 1 | 0 |
| cppcoreguidelines-special-member-functions | 1 | 0 |
| google-explicit-constructor | 1 | 0 |

### doxygen by category

| category | before | after |
| --- | ---: | ---: |
| config | 2 | 2 |
| incomplete | 1 | 0 |
| other | 1 | 0 |
| undocumented | 7 | 0 |

## What changed, by pass

- **Tests first** (`73d29f0`, with the plan) — four characterization tests; `dump()`'s output pinned exactly.
- **A + D + E** (`d78a834`) — rule of zero (the hand-written copy constructor and assignment copied two
  floats), `= 1.0f` initialisers, a defaulted default constructor beside an `explicit` one for the one- and
  two-float forms, parameters `w`/`h` (4 `-Wshadow`; the declaration's `widht`), guard `HCRECTANGLE_H`,
  `<cstdio>`, `\file`, class and member docs.
- **F** (`68503e0`) — `static_assert`s (trivially copyable, not convertible from a float); the default from the
  initialisers in dirtied storage; `= {}` still compiles. 5 tests.

## API changes and the call sites updated

- `explicit` on the one- and two-float constructor: `hcRectangleFlat r = 2.0f;` no longer compiles. No call site
  did it; `engine/hcDFragment2D.cpp`'s uses of the copy constructor, `operator=`, `init()` and `dump()` compile
  unchanged against the implicit members.

## Behaviour changes (each one deliberate)

- none.

## Deliberately left, with reason

- **S07** `init()` public: the drawables re-set the extent through it (`hcDFragment2D.cpp:353, 442`).
- **S09** public `width`/`height`: a value type, said in the class doc.

## Verification

- full build: `make -k -j16 all`, 0 errors. tests: 20 suites green, plain and under ASan/UBSan.
- `tu.py check --werror` 0, `tu.py tidy` 0, `doxy_check.py` 0 besides the Doxyfile's 2 config notices.

## Commits

`73d29f0` tests + plan · `d78a834` A + D + E · `68503e0` F
