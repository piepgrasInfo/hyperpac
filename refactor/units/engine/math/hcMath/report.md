# Refactored: engine/math/hcMath

## engine/math/hcMath — before → after

| | before | after |
| --- | ---: | ---: |
| audit score | 0 | 0 |
| high / medium / low | 0 / 0 / 0 | 0 / 0 / 0 |
| public members documented | 0 / 0 | 0 / 0 |
| compiler warnings (target files) | 0 | 0 |
| compiler warnings (other headers) | 0 | 0 |
| clang-tidy diagnostics | 0 | 0 |
| doxygen warnings | 2 | 2 |
| tests referencing the unit | 3 | 3 |

before: 2026-10-12T16:29:42 @ 8d28c52 (dirty tree: 4 files)
after: 2026-10-12T16:36:43 @ 376f0c1 (dirty tree: 3 files)

### Compiler warnings in the target files: 0 fixed, 0 new, 0 unchanged

### doxygen by category

| category | before | after |
| --- | ---: | ---: |
| config | 2 | 2 |

## What changed, by pass

One header-only function, cyclicPhi(), split out of hcTools at level 1 and never a unit of its own. Documented,
warning-free and tested already; reading and a probe found HM1.

- **Fix** (`376f0c1`, decided at the gate): **HM1** - the documented range is [0, 2 pi), but -2 pi, -4 pi and negative
  angles too small to move 2 pi (-1e-17) returned exactly 2 pi; they return 0 now. Its test failed first
  (`hcMath.CyclicPhiNeverReturnsTwoPi`), and pins that an angle which does move 2 pi is kept bit for bit.

## API changes and the call sites updated

None.

## Behaviour changes (each one deliberate)

- HM1: a result of exactly 2 pi is 0. Every other input's result unchanged, bit for bit.

## Deliberately left, with reason

- The formula itself (trunc arithmetic rather than std::fmod): a different formula moves results by ulps, which the
  callers' pinned values and the screens would show; HM1's fix touches only the out-of-range case.

## Verification

- `make -j16` (with the CUDA objects, hcVec.cpp among them), exit 0; tests of hcMath (4), flares (28), solarRotation
  (10), hcVec (39), hcOrbit (23), interpMagField (7), hcSSObjects (28) passed; the full suites at the batch's end.

## Commits

`376f0c1`.
