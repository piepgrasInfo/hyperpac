# Refactored: engine/math/hcCircle

## engine/math/hcCircle — before → after

| | before | after |
| --- | ---: | ---: |
| audit score | 31 | 3 |
| high / medium / low | 1 / 7 / 12 | 0 / 0 / 3 |
| public members documented | 7 / 19 | 13 / 13 |
| compiler warnings (target files) | 11 | 0 |
| compiler warnings (other headers) | 0 | 0 |
| clang-tidy diagnostics | 20 | 0 |
| doxygen warnings | 22 | 2 |
| tests referencing the unit | 0 | 1 |

before: 2026-09-27T00:35:19 @ 023f137
after: 2026-09-27T00:50:15 @ 75e3d80

### Audit findings by id

| id | before | after |
| --- | ---: | ---: |
| C05 | 1 | 1 |
| D01 | 2 | 0 |
| D04 | 1 | 0 |
| L02 | 1 | 0 |
| L03 | 1 | 0 |
| L05 | 1 | 0 |
| M05 | 1 | 0 |
| S01 | 3 | 0 |
| S02 | 1 | 0 |
| S05 | 1 | 0 |
| S07 | 2 | 0 |
| S08 | 2 | 0 |
| S09 | 2 | 2 |
| T01 | 1 | 0 |

### Compiler warnings in the target files: 5 fixed, 0 new, 0 unchanged

**fixed**
- `engine/math/hcCircle.h:73` declaration of ‘radius’ shadows a member of ‘hcCircle<dim>’ [-Wshadow]
- `engine/math/hcCircle.h:73` declaration of ‘pos’ shadows a member of ‘hcCircle<dim>’ [-Wshadow]
- `engine/math/hcCircle.h:152` declaration of ‘radius’ shadows a member of ‘hcCircleFlat<dim>’ [-Wshadow]
- `engine/math/hcCircle.h:152` declaration of ‘pos’ shadows a member of ‘hcCircleFlat<dim>’ [-Wshadow]
- `engine/math/hcCircle.h:224` use of old-style cast to ‘double’ [-Wold-style-cast]

### clang-tidy by check

| check | before | after |
| --- | ---: | ---: |
| misc-const-correctness | 5 | 0 |
| cppcoreguidelines-narrowing-conversions | 3 | 0 |
| cppcoreguidelines-prefer-member-initializer | 3 | 0 |
| cppcoreguidelines-special-member-functions | 2 | 0 |
| cppcoreguidelines-pro-type-member-init | 2 | 0 |
| cppcoreguidelines-avoid-magic-numbers | 1 | 0 |
| google-explicit-constructor | 1 | 0 |
| performance-type-promotion-in-math-fn | 1 | 0 |
| modernize-use-equals-default | 1 | 0 |
| readability-inconsistent-declaration-parameter-name | 1 | 0 |

### doxygen by category

| category | before | after |
| --- | ---: | ---: |
| config | 2 | 2 |
| incomplete | 9 | 0 |
| other | 1 | 0 |
| undocumented | 10 | 0 |

**Measuring a template header.** `hcCircle.cpp` only includes the header, so the compiler check on it sees
what the class *definitions* produce, not what the member templates produce when instantiated. Those were
measured on the test translation unit: 7 warnings before pass D, 0 after. The table's row is the `.cpp`'s.

## What changed, by pass

- **Tests first** (`4aca25e`) — 11 characterization tests. Two readings settled by running them: `abs` on a
  float does resolve to the float overload (no defect), and C2 is real.
- **C2** (`b24516f`, as decided) — a circle touching the inside of a larger one reported the point on the
  wrong side of its centre.
- **A** (`dea9f51`) — rule of zero on both classes, `explicit`, parameters that no longer shadow.
- **C + D** (`0351706`) — the float arithmetic kept and made explicit, `std::abs`, the square root spelled as
  the double one it always was: **18 intersections bit-identical** against the previous commit.
- **E** — docs, `intersectsL2D`'s return codes flagged as the reverse of `hcLine3D`'s. **F** — the tangent
  leaves the second point alone.

## API changes

None that a caller sees: rule of zero, `explicit hcCircleFlat(centre, r)` (built across the tree),
parameter names.

## Behaviour changes

| id | what changed | commit | test |
| --- | --- | --- | --- |
| C2 | the internal touching point, when this circle is the smaller one, is on the far side of its centre | `b24516f` | `TouchingFromInsideAsTheSmallerCircle` |

## Deliberately left

- **The float radius and the float intersections** — H4's family, left open by decision (BUGS.md).
- **Tangency by exact float equality** — a design choice; documented.
- **audit, 3 low** — public data of value types (documented), status returns without `[[nodiscard]]`
  (hcHline ignores them).

## Verification

- full build clean; the header's strict-set warnings 0 on the test TU; `doxy_check.py` 0; 16 suites green,
  plain and under the sanitizers.
