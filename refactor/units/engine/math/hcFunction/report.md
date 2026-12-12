# Refactored: engine/math/hcFunction

## engine/math/hcFunction — before → after

| | before | after |
| --- | ---: | ---: |
| audit score | 68 | 6 |
| high / medium / low | 2 / 21 / 16 | 0 / 2 / 2 |
| public members documented | 22 / 41 | 24 / 24 |
| compiler warnings (target files) | 31 | 0 |
| compiler warnings (other headers) | 0 | 0 |
| clang-tidy diagnostics | 75 | 8 |
| doxygen warnings | 46 | 2 |
| tests referencing the unit | 0 | 1 |

before: 2026-09-27T02:16:51 @ 3f682ef
after: 2026-09-27T02:50:45 @ 9cfba1a (dirty tree: 5 files)

### Audit findings by id

| id | before | after |
| --- | ---: | ---: |
| C01 | 2 | 0 |
| C03 | 1 | 0 |
| D01 | 5 | 0 |
| D04 | 1 | 0 |
| L02 | 1 | 0 |
| L03 | 1 | 0 |
| L04 | 1 | 0 |
| L06 | 1 | 0 |
| L13 | 1 | 0 |
| M01 | 1 | 0 |
| M02 | 1 | 0 |
| M04 | 1 | 0 |
| M05 | 1 | 0 |
| S01 | 4 | 0 |
| S02 | 4 | 0 |
| S04 | 3 | 0 |
| S05 | 1 | 0 |
| S06 | 1 | 0 |
| S07 | 3 | 2 |
| S08 | 2 | 0 |
| S09 | 2 | 2 |
| T01 | 1 | 0 |

### Compiler warnings in the target files: 12 fixed, 0 new, 0 unchanged

**fixed**
- `engine/math/hcFunction.cpp:50` conversion from ‘double’ to ‘float’ changes value from ‘1.0e-2’ to ‘9.99999978e-3f’ [-Wfloat-conversion]
- `engine/math/hcFunction.cpp:338` declaration of ‘n’ shadows a member of ‘Polynomial’ [-Wshadow]
- `engine/math/hcFunction.cpp:276` declaration of ‘factor’ shadows a member of ‘Polynomial’ [-Wshadow]
- `engine/math/hcFunction.cpp:314` use of old-style cast to ‘long double’ [-Wold-style-cast]
- `engine/math/hcFunction.cpp:601` use of old-style cast to ‘double’ [-Wold-style-cast]
- `engine/math/hcFunction.cpp:524` declaration of ‘m’ shadows a member of ‘AssocLegendrePoly’ [-Wshadow]
- `engine/math/hcFunction.cpp:524` declaration of ‘l’ shadows a member of ‘AssocLegendrePoly’ [-Wshadow]
- `engine/math/hcFunction.cpp:484` member ‘AssocLegendrePoly::l’ is used uninitialized [-Wuninitialized]
- `engine/math/hcFunction.cpp:600` use of old-style cast to ‘int’ [-Wold-style-cast]
- `engine/math/hcFunction.cpp:559` declaration of ‘m’ shadows a member of ‘AssocLegendrePoly_sun’ [-Wshadow]
- `engine/math/hcFunction.cpp:559` declaration of ‘l’ shadows a member of ‘AssocLegendrePoly_sun’ [-Wshadow]
- `engine/math/hcFunction.cpp:599` useless cast to type ‘double’ [-Wuseless-cast]

### clang-tidy by check

| check | before | after |
| --- | ---: | ---: |
| misc-const-correctness | 31 | 4 |
| cppcoreguidelines-avoid-magic-numbers | 7 | 3 |
| cppcoreguidelines-pro-type-member-init | 5 | 0 |
| bugprone-derived-method-shadowing-base-method | 3 | 1 |
| cppcoreguidelines-special-member-functions | 4 | 0 |
| google-explicit-constructor | 4 | 0 |
| cppcoreguidelines-owning-memory | 3 | 0 |
| cppcoreguidelines-explicit-virtual-functions,modernize-use-override | 3 | 0 |
| readability-make-member-function-const | 3 | 0 |
| modernize-deprecated-headers | 3 | 0 |
| modernize-use-nullptr | 1 | 0 |
| readability-avoid-const-params-in-decls | 1 | 0 |
| clang-analyzer-core.uninitialized.Assign | 1 | 0 |
| bugprone-copy-constructor-init | 1 | 0 |
| clang-analyzer-security.ArrayBound | 1 | 0 |
| modernize-use-auto | 1 | 0 |
| modernize-use-equals-default | 1 | 0 |
| readability-non-const-parameter | 1 | 0 |
| readability-inconsistent-declaration-parameter-name | 1 | 0 |

### doxygen by category

| category | before | after |
| --- | ---: | ---: |
| config | 2 | 2 |
| incomplete | 25 | 0 |
| undocumented | 19 | 0 |

## What changed, by pass

- **Tests first** (`ab3adaa`) — 19 characterization tests; the Legendre family checked against the three-term
  recurrence, the pfss table pattern, the exits, the pole NaN and the accuracy pinned as they were.
- **F3** (`15742e1`) — the two `exit(1)`s report through `PRINTERR` and return NaN, as decided.
- **Helpers** (`ec57745`) — the five functions the .cpp defined and nothing declared are declared, as decided.
- **A + B** (`b958251`) — `Polynomial` over `std::vector<double>` (`order()` replaces the separately kept `n`),
  rule of zero for `Polynomial` and `LegendrePoly`, defaulted five for the polymorphic `AssocLegendrePoly` —
  which removes A1, the copy constructor that built `dm_1Pl` from its own uninitialised `l`. `initNULL`/`clear`
  gone, `init` kept as the re-setter, `explicit`, inherited constructors and `override` in `_sun`,
  `Polynomial(std::span<const double>)`.
- **C + D** (`e5d9173`) — const evaluation, `[[nodiscard]]`, named casts, `std::` math, const locals; `_sun`'s
  normalisation in one function; the 80-line commented-out `loadCSSScoeff` (a stale copy of `src/pfss.cpp`'s),
  the commented-out `binomial` and debug block, and the includes only they used; errors through `PRINTERR`;
  guard. Compiler warnings 31 → 0 over A–D.
- **E** (`e99a193`) — `\file` with the coordinate convention; every function and member; the Condon-Shortley
  phase the old doc implied and the code never had; `\warning`s for F1 and F2 with their numbers.
- **F** (`9cfba1a`) — the documented contract: virtual dispatch on a const object, moved-from reuse, m > l, the
  domains, the arc continued. 27 tests.

Passes A–D were checked bit for bit: every value and theta derivative of both associated families for l ≤ 40
on a theta grid, their assigned copies, and LegendrePoly derivatives up to order 30 hash identically
(`bf6b5570a9422eba`) before and after.

## API changes and the call sites updated

- `Polynomial::n` → `order()`; `Polynomial(double *, uint)` → `Polynomial(std::span<const double>)`;
  `initNULL()`/`clear()` removed from all four classes; `explicit` on the one-number constructors;
  `getPosOnGreatArc`'s `pos1` by reference; `xpown`'s parameters pointer-to-const. Outside the pair only the
  tests used any of them: 0 call sites edited in `src/`. pfss (`src/pfss.cpp`) compiles unchanged.
- Five helpers newly declared (`max`/`min` for `long double`, `xsquared`, `xpown`, `func_identity`).

## Behaviour changes (each one deliberate)

- **F3** (decided) — no `exit()`: `distOnSphere` of different spheres and a polynomial of NaN give NaN, reported.
- Output only — `getPosOnGreatArc`'s and `LegendrePoly::init`'s messages go to stderr through `PRINTERR`,
  reworded.

## Deliberately left, with reason

- **F1, F2** — open by decision (BUGS.md), documented as `\warning`s, pinned by tests.
- **S07** `init()` stays public on `LegendrePoly` and `AssocLegendrePoly`: the re-setters; the constructors
  construct. `LegendrePoly::init` hides `Polynomial::init` on purpose (documented; tidy's
  `bugprone-derived-method-shadowing-base-method`).
- **S09** public `factor`, `l`, `m`, `dmPl`, `dm_1Pl` — value-type data, documented with how to change it.
- tidy's 8: the `const` inside `PRINTERR` (4), `2.0` in the haversine and the normalisation (3), the hiding
  above.
- `src/instrument.h` includes the header without using it — that unit's to remove.

## Verification

- full build: `make -k -j16 all`, 0 errors; pfss and the five `src/` users compile unchanged.
- tests: 22 suites green (`make check`); `test_hcFunction` 27. Sanitizers: `make check-asan`, 22 green.
- `tu.py check --werror` 0; `doxy_check.py` 0 besides the Doxyfile's 2 config notices.
- The skill's audit misread two idioms here — a write through a range-for reference (C01) and a `std::span`
  by value (C02); fixed in the skill (skills repo `3581839`) and the after-snapshot retaken: 9 → 6.

## Commits

`ab3adaa` tests · `62b110a` plan · `15742e1` F3 · `ec57745` helpers · `b958251` A + B · `e5d9173` C + D ·
`e99a193` E · `9cfba1a` F
