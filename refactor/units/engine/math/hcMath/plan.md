# Refactoring plan: engine/math/hcMath

Files: `engine/math/hcMath.h`. Classes: none.
Snapshot `before` taken 2026-10-12T16:29:42 @ 8d28c52 (dirty tree: 4 files).

| | before |
| --- | ---: |
| audit score (high / medium / low) | 0 (0 / 0 / 0) |
| public members documented | 0 / 0 |
| compiler warnings in the target files | 0 |
| clang-tidy diagnostics | 0 |
| doxygen warnings | 2 |
| tests referencing the unit | tests/test_flares.cpp:20, tests/test_hcMath.cpp:10, tests/test_solarRotation.cpp:12 |

Call sites (`usages.py`): _fill in: N files outside the unit_.

## Findings that decide the plan

One function, cyclicPhi(); score 0, documented, tested (tests/test_hcMath.cpp). Read in full; probed:

- **HM1** (`hcMath.h:22`): the documented range is [0, 2 pi), but exact negative multiples of 2 pi (-2 pi, -4 pi) and
  tiny negative angles (-1e-17: 2 pi - 1e-17 rounds to 2 pi) return exactly 2 pi.

## Answered at the gate (2026-10-12)

- HM1 fixed: a result of exactly 2 pi becomes 0; every other angle unchanged, bit for bit.

## Plan

| # | Change | Behaviour | Pass |
| --- | --- | --- | --- |
| 1 | HM1's test, failing first | - | tests |
| 2 | 2 pi -> 0 | changed for those inputs only | fix |
