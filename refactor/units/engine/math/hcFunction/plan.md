# Refactoring plan: engine/math/hcFunction

Files: `engine/math/hcFunction.h`, `engine/math/hcFunction.cpp`. Classes: Polynomial, LegendrePoly, AssocLegendrePoly, AssocLegendrePoly_sun.
Snapshot `before` taken 2026-09-27T02:16:51 @ 3f682ef.

| | before |
| --- | ---: |
| audit score (high / medium / low) | 68 (2 / 21 / 16) |
| public members documented | 22 / 41 |
| compiler warnings in the target files | 31 |
| clang-tidy diagnostics | 75 |
| doxygen warnings | 46 |
| tests referencing the unit | none |

Call sites: `src/pfss.{h,cpp}` — tables of `AssocLegendrePoly_sun`, default-constructed with `new[]`, each element
assigned from a temporary, then only `operator()` and `getDeriv()` (pfss.cpp:156, 408-450, 523-559, 638-650);
`distOnUnitSphere` in four `src/` files and `getPosOnGreatArc` in two (delaunay*, fluxtube, magline). Nothing
outside reads `Polynomial::factor`/`n`, `dmPl`/`dm_1Pl`, calls `initNULL`/`clear`, `distOnSphere`, `haversin`,
`factorial` or `binomial`. `src/instrument.h` includes the header without using it.

## What this unit is

Free functions for great-circle geometry on a sphere (spherical coordinates `(r, theta, phi)`, theta from the
pole) and small numerics (haversine, factorial, binomial, min/max), plus a polynomial class and the Legendre
family built on it: `LegendrePoly` (P_l as monomial coefficients), `AssocLegendrePoly` (P_l^m without the
Condon-Shortley phase, from the m-th derivative of P_l) and `AssocLegendrePoly_sun` (Schmidt semi-normalised,
Xudong Sun's convention for WSO data) — the functions pfss's spherical-harmonic solutions are evaluated with.

## Defects (confirmed by the characterization tests or the compiler)

| id | where | what |
| --- | --- | --- |
| **F1** | `cpp:537`, `cpp:600` | `getDeriv(theta)` for **m = 0** at a pole: the first term is `m cos sin^(m-1) P^(m)` = 0 * 1/0 = **NaN** where the derivative is 0 (`TheDerivativeAtThePoleIsNaNForMZero`). pfss sums `getDeriv` into the theta component (pfss.cpp:444, 559): a grid point on the axis gets NaN. |
| **F2** | `cpp:437-452`, `cpp:505-509` | the functions are evaluated from P_l **expanded in powers of x**: alternating coefficients that grow like 2^l and cancel. Largest error relative to the function's size, against the three-term recurrence: 4E-14 at l = 9, 5E-10 at 20, **3E-6 at 30, 4.4E-4 at 35**; P_l alone is off by 6E-3 at 40 and 1E5 at 60, and past 85 the factorials overflow to inf/NaN. pfss's batches use order 9 (`pfssSolution_batches.cpp:63`), `compareSHCorders` goes to 35 (`:426`), and file names allow two digits (`filenames.cpp:105`). |
| **A1** | `cpp:482-484` | `AssocLegendrePoly`'s copy constructor builds `dm_1Pl(l)` from **its own, uninitialised `l`** (`-Wuninitialized`), which sizes an allocation and a factorial recursion before `init()` repairs it. Latent (pfss copies through assignment and the `_sun` constructors); removed by the rule of zero with no observable change — the copy's values were always re-initialised. |

Also, not defects: `distOnSphere`'s 1% same-sphere tolerance is a `float` (its `TODO: make more accurate`);
`getPosOnGreatArc` takes `pos1` by value; `factorial` of a negative or non-integer argument recurses without
end (documented: callers pass `l - m` with `m <= l`).

## Plan

| # | Findings | Change | Behaviour | API / call sites | Pass |
| --- | --- | --- | --- | --- | --- |
| 1 | T01 | characterization tests (`ab3adaa`) | — | — | tests |
| 2 | F1, F2, exit, helpers | as decided below | per decision | — | fixes |
| 3 | M01, M02, S01, S04, S07, S08, A1, S02, S06 | `Polynomial` over `std::vector<double>`; rule of zero in all four classes (A1 goes with it); constructors that construct, `initNULL`/`clear` gone, `init` kept as the re-setter; `explicit`; `override` | preserved | `initNULL`/`clear` removed (0 uses outside), `Polynomial(double *, uint)` → `std::span<const double>` (tests only) | A + B |
| 4 | C01, M05, casts | `operator()`, `getDeriv`, `dump` const; `[[nodiscard]]`; named casts; `getPosOnGreatArc`'s `pos1` by reference; const locals | preserved | 0 call-site edits | C |
| 5 | L02, L03, L06, L13?, dead includes | guard; C headers; the 80-line commented-out `loadCSSScoeff` (a stale copy — the live one is `src/pfss.cpp:790`), the commented-out `binomial` and debug block; `boost/lexical_cast`, `<fstream>` (used only by those); `src/instrument.h`'s unused include stays (not this pair) | preserved | — | D |
| 6 | D01, D04 | `\file`, the coordinate convention, the normalisations, accuracy, every member | — | — | E |
| 7 | | the new contract | — | — | F |

## Questions for the user

F1/F2 together, the two `exit()`s, the five helpers the .cpp defines and nothing declares (`max`/`min` for
`long double`, `xsquared`, `xpown`, `func_identity`).

## Decided, 2026-09-27

- **F1, F2: kept**, recorded open in BUGS.md with their numbers.
- **The two `exit()`s: `PRINTERR` and NaN** — its own commit, before pass A.
- **The five undeclared helpers: declared and kept**, documented like the rest.
