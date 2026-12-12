# Refactoring plan: engine/hcQuaternion

Files: `engine/hcQuaternion.h`, `engine/hcQuaternion.cpp`. Classes: hcQuaternion.
Snapshot `before` taken 2026-09-27T01:22:16 @ 9a35e1f.

| | before |
| --- | ---: |
| audit score (high / medium / low) | 12 (0 / 4 / 4) |
| public members documented | 7 / 13 |
| compiler warnings in the target files | 4 |
| clang-tidy diagnostics | 17 |
| doxygen warnings | 14 |
| tests referencing the unit | tests/test_hcMatrix.cpp:21 |

Call sites (`usages.py`): 3 files outside the unit — `engine/skeleton.{h,cpp}` (rotation keys: `new
hcQuaternion[n]`, `set`, `interpolate`, `normalize`), `engine/physicsWrapper.cpp:318` (from Bullet, then
`toMatrix`), `engine/math/hcMatrix.{h,cpp}` (`Matrix4x4::scaleRotTrans` takes one). No file outside the class
reads `x`/`y`/`z`/`w` or calls the free operators.

## What this unit is

`hcQuaternion`: a rotation as a quaternion (x, y, z, w — the scalar part last, as in Bullet and Assimp),
derived from `Vec4D` for the arithmetic; spherical interpolation between two (`interpolate`) and the rotation
matrix (`toMatrix`). Compiled by nvcc (`-x cu`), the members annotated device-callable.

## Findings that decide the plan

- [x] **S01 medium** confirmed, and the reason is worse than a missing move: the class has four **reference
  members** `x`, `y`, `z`, `w` bound to `content[0..3]`. They make the implicit copy wrong (a copy's references
  would name the original's components), so copy constructor and assignment had to be written; they add 32
  bytes to a 32-byte vector and make it not trivially copyable. Remove them — `q[0..3]` is what every `Vec4D`
  uses — and the special members go with them (rule of zero). Q1 below is what the hand-written copy did.
- [x] **S02 medium** confirmed: the Bullet constructor converts implicitly. `explicit`; its one caller
  (`physicsWrapper.cpp:318`) initialises directly.
- [ ] **C01 medium** dismissed: `set()` writes `*this` through `Vec4D::set`.
- [x] **D01 medium** confirmed: 6 of 13 undocumented; the rest is "std constructor", "cpy constructor".
- 4 `-Wshadow` (the constructor's `x, y, z, w` parameters shadow the reference members) — gone with them.

## Defects (confirmed by the characterization tests)

| id | where | what |
| --- | --- | --- |
| **Q1** | `cpp:31-39` | the **copy constructor normalises**; assignment and `set()` do not. So a copy of a non-unit quaternion differs from it, copying the default (null) one prints `Vec::normalize`'s error, and — because the free operators take their left operand by value and return it by value, two copies — `q * 2`, `2 * q`, `q / 2` all return `q` normalised, and `a + b` is `normalise(normalise(a) + b)`. `interpolate` copies its end, so it normalises the end and not the start. Tests: `ACopyIsNormalised`, `TheArithmeticOperatorsNormalise`, `InterpolationNormalisesOnlyTheEnd`, `CopyingTheDefaultPrintsAnError`. |
| **Q2** | `cpp:14-20` | the default is the null vector, which is no rotation: `toMatrix` makes it a zero rotation block. `skeleton.cpp:69` default-constructs the node's rotation and keeps it when the node has no rotation keys (after printing an error) — the node collapses to a point. Test: `TheDefaultIsZeroNotTheIdentity`, `ToMatrixAssumesAUnitQuaternion`. |
| **Q4** | `cpp:41` | the Bullet constructor is declared under `#ifdef GUI` but defined unconditionally: **without `-DGUI` the file does not compile** (`'btQuaternion' does not name a type`) — H7's shape. Doxygen, which does not define `GUI`, reports it as "no matching class member". |

Not a defect: `operator*` of two quaternions is their **dot product**, not the Hamilton product — surprising
for a quaternion, but it is what `operator*` of two `Vec`s means throughout the project (`hcVec.h:261`).
Documented, kept.

## Plan

| # | Findings | Change | Behaviour | API / call sites | Pass |
| --- | --- | --- | --- | --- | --- |
| 1 | T01 | characterization tests (`da564aa`) | — | — | tests |
| 2 | Q4 | the Bullet constructor's definition under `#ifdef GUI` | preserved (a GUI build) | — | fix |
| 3 | S01, S02, Q1?, Q2? | reference members removed; rule of zero; Bullet constructor `explicit`; the default as decided | **changed if Q1/Q2 are fixed** | 4 public members removed, 0 uses outside the class; `explicit`, 0 call sites | A |
| 4 | tidy, L | `interpolate`'s locals named (its `TODO: change var names`), initialised and `const`; `std::` math; the 1E-4 threshold named; `toMatrix`'s locals `const`; the banner comment | preserved (bit-identical: `sp()` sums in the same order) | — | C + D |
| 5 | D01 | `\file`, class doc (layout, unit or not, what `*` means, device-callable), every member | — | — | E |
| 6 | | `static_assert`s (trivially copyable, `explicit`, same size as `Vec4D`), tests for the new contract | — | — | F |

## Behaviour changes proposed

- **Q1** — copies copy. The operators then scale, add and subtract as they say; `interpolate` stops
  normalising its end (the skeleton normalises the result anyway, `skeleton.cpp:620`).
- **Q2** — the default is the identity (0, 0, 0, 1). What changes outside: a skeleton node with no
  rotation keys keeps its shape instead of collapsing; `new hcQuaternion[n]` is overwritten key by key.

## Deferred, with reason

- A Hamilton product (composing rotations) — a feature; nothing asks for it.
- `skeleton.cpp:487` sets the keys through `((Vec4D*)(&valueRotKeys[i]))->set(...)`, a C cast to the base —
  for the skeleton unit.

## Questions for the user

Q1 and Q2, together.

## Decided, 2026-09-27

**Q1: copies copy** — the reference members and the hand-written special members go (rule of zero), with
pass A, whose tests change from pinning the normalisation to the plain arithmetic. **Q2: the identity** —
its own commit, before pass A.

## Risks

- nvcc compiles the pair; the device annotations stay on what is device-safe, and the build of every kernel
  checks it.
