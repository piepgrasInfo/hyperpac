# Refactoring plan: src/pfss

Files: `src/pfss.h`, `src/pfss.cpp`. Classes: PFSSsolution_SHC, PFSSsolution_SHC_sun, PFSSsolution_SHC_hoek, CSSS_magfield, PFSS_visualization.
Snapshot `before` taken 2026-10-04T16:51:39 @ a012209.

| | before |
| --- | ---: |
| audit score (high / medium / low) | 131 (7 / 33 / 30) |
| public members documented | 46 / 80 |
| compiler warnings in the target files | 96 |
| clang-tidy diagnostics | 696 |
| doxygen warnings | 40 |
| tests referencing the unit | none |

Call sites: **live on demand, partly parked.** PFSSsolution computes spherical-harmonic coefficients from a magnetogram
with `PFSSsolution_SHC_sun`, exports them, imports Stanford's, and evaluates them on its grid (`pfssSolution.cpp:263-275`,
`:1102-1115`, the batches); SphericalGrid evaluates a CSSS file (`grids.cpp:807-819`, from `pfssSolution.cpp:350`).
Parked: `PFSSsolution_SHC_hoek`, `getDipoleField` and `getDipoleCurrentField` are used nowhere, `PFSS_visualization`
(GUI) is made nowhere, grids' `harmSolution` is never set. Commented out: CSSS's FITS routine, the Altschuler-Newkirk
normalisation beside Sun's, debug prints. No scene's start computes or loads a solution.

## Findings that decide the plan

Run in a scratch probe before the gate (coefficient files written by exportCoefficients).

- **PF1, `clear` leaves the last row** (`cpp:113-129`): it frees rows 0 to coeffOrder-1 of g, h and the polynomials,
  which have coeffOrder+1 - every solution leaks three arrays (LeakSanitizer).
- **PF2, the coefficient reader** (`cpp:182-293`):
  - the h coefficients lose their last digit - a token's end is cut one short (`tempstr[i-1-z]`, the g's
    `tempstr[i-z]`): an export read back is 9.2e-6 off in h, 1.4e-8 in g (strtof's float);
  - it copies by the token's position in the line, not its length, into a 100-byte stack buffer: an order-12 file
    (lines of 109+ characters) overflows it (AddressSanitizer: stack-buffer-overflow, WRITE of 109 bytes, `cpp:237`);
  - a file without a blank line after the g's dies (strcmp on fgets' null);
  - the values are read as floats (strtof).
- **PF3, a difference's source surface** (`cpp:383`, `:503`): `operator-` passes the factor (2.5) where init takes a
  radius in m - the difference's factor is 3.6e-9.
- **PF4, the copies:** `_sun`'s copy of a default solution reads its null coefficients and dies (the factor is never set
  by default); hoek's copy prints "not implemented" and copies nothing; CSSS's default and copy print "ERROR! ... not
  implemented", the copy copying nothing.
- **PF5, CSSS's `clear` deletes an array with `delete`** (`cpp:624`): AddressSanitizer's alloc-dealloc-mismatch for every
  CSSS set up.
- **PF6, CSSS's dump** prints m under "l:" and l under "m:", and starts at l = 1.
- **Parked, read:** PFSS_visualization's `compareCoeffFiles` repeats the reader four times (with the cut in g too),
  leaves its files open on its early returns and names the first file for the second; `initFromSynopticWSO` calls
  `exit(1)` on a misaligned file.

**Structure:** initNULL/init/clear on all four; owning `T**`; C file I/O, sprintf/strcat into fixed buffers, a
boost regex recompiled per line; a 1576-line source with three copies of one formula (`_sun`, CSSS). 96 warnings,
40 doxygen.

## Decided at the gate (2026-10-04)

- **Refactored, all of it**, the parked parts too.
- **Fixed**, each its own commit with its test failing first: the coefficient reader (PF2), the leaks and the delete
  (PF1, PF5), the copies and the difference (PF3, PF4), CSSS's dump (PF6).
- **The commented-out code kept, all of it**, each block marked parked.

## Plan

| # | Findings | Change | Behaviour | API / call sites | Pass |
| --- | --- | --- | --- | --- | --- |
| 1 | T01 | characterization tests: init, eval (a dipole's coefficients against getDipoleField), the export's format, the reader, operator-, CSSS | - | - | tests |
| 2 | asked | the fixes chosen at the gate, each its own commit, test first | changed | - | fix |
| 3 | S01, S07 | the coefficients as vectors, rule of zero where possible, constructors | per the gate | pair only | A |
| 4 | M | no new/delete/malloc, std::string/streams for the files | per the gate | - | B |
| 5 | C | const (eval, export) | preserved | - | C |
| 6 | L | the reader once, regex once, printf, the commented parts per the gate | per the gate | - | D |
| 7 | D01 | every class: the coefficients' units and files, the models | - | - | E |
| 8 | T | the contract | - | - | F |

## Questions for the user

- Refactor or go for the parked parts; which fixes; the commented-out code - asked and decided.
