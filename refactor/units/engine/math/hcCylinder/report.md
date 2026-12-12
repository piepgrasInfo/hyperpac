# Refactored: engine/math/hcCylinder

## engine/math/hcCylinder — before → after

| | before | after |
| --- | ---: | ---: |
| audit score | 21 | 1 |
| high / medium / low | 1 / 5 / 6 | 0 / 0 / 1 |
| public members documented | 2 / 7 | 5 / 5 |
| compiler warnings (target files) | 4 | 0 |
| compiler warnings (other headers) | 0 | 0 |
| clang-tidy diagnostics | 6 | 0 |
| doxygen warnings | 9 | 2 |
| tests referencing the unit | 0 | 1 |

before: 2026-09-27T01:55:54 @ 93a9f37
after: 2026-09-27T02:15:04 @ 725b8cd (dirty tree: 2 files)

### Audit findings by id

| id | before | after |
| --- | ---: | ---: |
| C01 | 1 | 0 |
| D01 | 1 | 0 |
| D04 | 1 | 0 |
| L02 | 1 | 0 |
| L03 | 1 | 0 |
| S01 | 1 | 0 |
| S02 | 1 | 0 |
| S04 | 1 | 0 |
| S07 | 1 | 0 |
| S08 | 1 | 0 |
| S09 | 1 | 1 |
| T01 | 1 | 0 |

### Compiler warnings in the target files: 2 fixed, 0 new, 0 unchanged

**fixed**
- `engine/math/hcCylinder.cpp:24` declaration of ‘height’ shadows a member of ‘hcCylinder’ [-Wshadow]
- `engine/math/hcCylinder.cpp:24` declaration of ‘radius’ shadows a member of ‘hcCylinder’ [-Wshadow]

### clang-tidy by check

| check | before | after |
| --- | ---: | ---: |
| cppcoreguidelines-pro-type-member-init | 2 | 0 |
| modernize-deprecated-headers | 1 | 0 |
| readability-make-member-function-const | 1 | 0 |
| cppcoreguidelines-special-member-functions | 1 | 0 |
| google-explicit-constructor | 1 | 0 |

### doxygen by category

| category | before | after |
| --- | ---: | ---: |
| config | 2 | 2 |
| incomplete | 2 | 0 |
| undocumented | 5 | 0 |

## What changed, by pass

- **Tests first** (`171eb33`, with the plan) — four characterization tests; Z1 pinned (assignment assigned
  nothing).
- **A** (`080344a`) — rule of zero, which is Z1's fix as decided: the hand-written `operator=` passed the object's
  own members to `init()`, and the copy constructor delegated to it. `= 1.0` initialisers, a defaulted default
  constructor beside an `explicit` one, as in hcRectangle.
- **C + D + E** (`0894e62`) — `dump()` const; parameters `r`/`h` (4 `-Wshadow`); guard `HCCYLINDER_H`; `<cstdio>`;
  `\file`, class and member docs.
- **F** (`725b8cd`) — `dump()` on a const cylinder; with A's `static_assert`s and Z1's copy into dirtied storage.

## API changes and the call sites updated

- `explicit` on the one- and two-number constructor; no call site converted implicitly.
  `engine/hcDFragment3D.cpp`'s constructor, copy, assignment, `init()` and `dump()` calls compile unchanged.

## Behaviour changes (each one deliberate)

- **Z1** (decided) — assignment and copies carry radius and height; they reach `hcDCylinder3D`'s copy and
  assignment. Latent: the program creates one with `new` and never copies it.

## Deliberately left, with reason

- **S07** `init()` public: `hcDCylinder3D::init` and `scale` re-set the extent through it.
- **S09** public `radius`/`height`: a value type, said in the class doc.
- `hcFloat` is used without an include: it is a macro from the compile line, project-wide.

## Verification

- full build: `make -k -j16 all`, 0 errors. tests: 21 suites green, plain and under ASan/UBSan.
- `tu.py check --werror` 0, `tu.py tidy` 0, `doxy_check.py` 0 besides the Doxyfile's 2 config notices.

## Commits

`171eb33` tests + plan · `080344a` A (Z1) · `0894e62` C + D + E · `725b8cd` F
