# Refactored: engine/math/hcHline

## engine/math/hcHline — before → after

| | before | after |
| --- | ---: | ---: |
| audit score | 18 | 4 |
| high / medium / low | 0 / 5 / 8 | 0 / 1 / 2 |
| public members documented | 0 / 8 | 6 / 6 |
| compiler warnings (target files) | 7 | 0 |
| compiler warnings (other headers) | 2 | 2 |
| clang-tidy diagnostics | 26 | 7 |
| doxygen warnings | 11 | 2 |
| tests referencing the unit | 1 | 1 |

before: 2026-09-27T00:55:57 @ c694ae5 (dirty tree: 1 files)
after: 2026-09-27T01:19:10 @ 7ff3805 (dirty tree: 1 files)

### Audit findings by id

| id | before | after |
| --- | ---: | ---: |
| D01 | 2 | 0 |
| D04 | 1 | 0 |
| L02 | 1 | 0 |
| L03 | 2 | 0 |
| L04 | 1 | 0 |
| L09 | 1 | 1 |
| S01 | 1 | 0 |
| S02 | 1 | 0 |
| S07 | 1 | 1 |
| S08 | 1 | 0 |
| S09 | 1 | 1 |

### Compiler warnings in the target files: 1 fixed, 0 new, 0 unchanged

**fixed**
- `engine/math/hcHline.cpp:153` conversion from ‘double’ to ‘float’ may change value [-Wfloat-conversion]

### clang-tidy by check

| check | before | after |
| --- | ---: | ---: |
| misc-const-correctness | 6 | 3 |
| cppcoreguidelines-avoid-magic-numbers | 4 | 4 |
| cppcoreguidelines-narrowing-conversions | 7 | 0 |
| cppcoreguidelines-init-variables | 2 | 0 |
| cppcoreguidelines-prefer-member-initializer | 2 | 0 |
| cppcoreguidelines-pro-type-member-init | 1 | 0 |
| modernize-deprecated-headers | 1 | 0 |
| readability-simplify-boolean-expr | 1 | 0 |
| cppcoreguidelines-special-member-functions | 1 | 0 |
| google-explicit-constructor | 1 | 0 |

### doxygen by category

| category | before | after |
| --- | ---: | ---: |
| config | 2 | 2 |
| incomplete | 1 | 0 |
| undocumented | 8 | 0 |

## What changed, by pass

- **Tests first** (`a849c43`) — ten characterization tests; the arc through (0.5, 0) and (0, 0.5) worked by
  hand (centre (1.25, 1.25), r^2 = 2.125), orthogonality |c|^2 = r^2 + 1, the diameter's line parameters.
- **Fixes, as decided** — L1 (`2c16a56`): the collinearity test divided by |a||b|, so a point at the origin was
  0/0 and built a radius-0 "arc"; multiplied out, threshold unchanged. L3 (`d82395c`): the end angles from
  `atan2` instead of `acos(x / (r + num_eps))`, whose guard biased them by up to 6.9E-4 near 0 and pi.
- **Line endings** (`6976318`) — the header was the one CRLF file in `engine/math`; converted alone.
- **A structure** (`a70a1ed`) — rule of zero: the hand-written copy constructor and assignment gone,
  trivially copyable; `phi_i`/`phi_f` start at 0, which fixes L2 (indeterminate after a refused construction);
  the constructor `explicit`.
- **B memory** — nothing to do: no pointers, no allocation.
- **C + D** (`2738f50`) — errors through `PRINTERR`, reworded (they named `HLine2D::createLineThroughPoints`,
  which no longer exists); `const` locals, `std::fabs`, float literals; `orderPhi()` names its condition and uses
  `std::swap`; every float narrowing explicit; guard `HCHLINE_H`; `<stdlib.h>` and the commented-out include
  gone. Compiler warnings in the pair 3 → 0.
- **A fix found while documenting** (`327127e`) — two points both at the origin reach the diameter branch since
  L1, which set `radius` and `phi_f` before refusing them: a refused `init()` half-changed the line. The refusal
  comes first; recorded under L1 in BUGS.md, as the completion of that decided fix.
- **E docs** (`314ef1c`) — `\file`; the class: the two shapes of a geodesic (an arc orthogonal to the unit circle,
  or a diameter, signalled by `radius == 0`), what `phi_i`/`phi_f` mean in each, the construction's source,
  value type; every member. 0/8 → 6/6 documented.
- **F tests** (`7ff3805`) — the documented contract: the counterclockwise arc from `phi_i` to `phi_f` is shorter
  than pi, its middle inside the disc, both points on it — four quadrants, both orders; order-independence; a
  diameter's ends on the unit circle. 15 tests.

## API changes and the call sites updated

- The constructor is `explicit`. The copy constructor and assignment are now the implicit ones, same
  signatures. The one user, `hcDHypLineSeg2D` (`engine/hcDFragment2D.cpp:589, 602, 611`), compiles unchanged:
  0 call sites edited.

## Behaviour changes (each one deliberate)

- L1, L3 — as decided (BUGS.md, with their tests).
- L2 — a refused construction leaves the ends at 0 instead of indeterminate.
- A refused `init()` with both points at the origin leaves the line as it was (L1's completion).
- Output only: the three error messages go to stderr through `PRINTERR`, reworded — as in hcPlane.

## Deliberately left, with reason

- **L4** (BUGS.md, open): step 4 turns each bisector's direction a quarter through a `float` temporary, rounding
  one component. Simulated over 20000 pairs the centre moves by a median 1.7E-8 of the radius, p99 8E-7, worst
  2E-5 for nearly collinear pairs. Kept, the narrowing made explicit: fixing it moves every arc's centre, a
  behaviour change for the user to decide.
- **S07** `init()` stays public: `hcDHypLineSeg2D::init` re-sets the line through it and uses its status.
- **S09** public `phi_i`/`phi_f`: a value type, said in the class doc; the drawing code reads them.
- **L09** `init()` is 114 lines: one construction in five commented steps plus the diameter branch. Splitting
  the branch out is possible; left so the diff stays reviewable against the source it follows.
- tidy's 7: four `0.5` (the midpoint of a segment, and the default points) and three `const` on the local
  inside the `PRINTERR` macro.

## Verification

- full build: `make -k -j16 all` clean, 0 errors.
- tests: 18 suites green (`make check`); `test_hcHline` 15.
- sanitizers: `make check-asan`, 18 suites green.
- `tu.py check --werror` on the pair: 0 in the target files. `doxy_check.py`: 0 besides the Doxyfile's 2 config
  notices. `genmakedeps.py --check`: up to date (regenerated for `hcTools.h`).

## Commits

`a849c43` tests · `7ddcbc3` plan · `2c16a56` L1 · `d82395c` L3 · `6976318` LF · `a70a1ed` A · `2738f50` C + D ·
`327127e` fix · `314ef1c` E · `7ff3805` F
