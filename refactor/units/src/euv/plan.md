# Refactoring plan: src/euv

Files: `src/euv.h`, `src/euv.cpp`. Classes: EUVdata, EUVmapSolution, DEUVdata, EITobservation, EITcontainer.
Snapshot `before` taken 2026-10-03T18:24:51 @ 0c89ac3.

| | before |
| --- | ---: |
| audit score (high / medium / low) | 104 (2 / 31 / 32) |
| public members documented | 56 / 74 |
| compiler warnings in the target files | 27 |
| clang-tidy diagnostics | 124 |
| doxygen warnings | 9 |
| tests referencing the unit | none |

Call sites: `EUVdata` - pfssSolution's EUV footpoint analysis (`pfssSolution.cpp:671-672`, `:819-823`, by `new`).
The GUI classes - `EUVmapSolution`, `DEUVdata`, `EITobservation`, `EITcontainer` - have no live user: interpMagField's
`EITobs` is commented out (`interpMagField.h:25`, `.cpp:226`, `:284`, `:583-593` inside a comment). **The GUI part is
parked**; its EIT maps (`../data/photMaps/eit/`) are not in the repository.

## Findings that decide the plan

- **EU1, a failed map's report passes a `std::string` to `%s`** (`src/euv.cpp:78`): undefined behaviour - garbage
  printed, or worse; the compiler warns (`-Wformat`), the sanitizers do not see it.
- **EUVdata's copies** (`:25-51`): the copy constructor prints and calls `exit(1)`, the assignment prints and copies
  nothing (`ACopyExitsAndAnAssignmentCopiesNothing`). hcImageFITS copies itself: the rule of zero would copy.
- **The GUI part never worked as written:**
  - **EU4** (`:382-399`, `:368-380`): `EITobservation::init` makes its four EUV spheres with `new` and never adds
    them to the star system - they are never drawn; `clear()` asks the system to remove objects it never held, and
    the spheres leak; with no system it dereferences a null pointer;
  - **EU3** (`:174-182`): `EUVmapSolution::init` computes the field-line mapping at the EUV height with an empty
    `PFSSsolutionInfo` ("TODO: substitue") instead of the solution's, and writes it under the solution's name;
  - **EU5** (`:531-553`): `EITcontainer::footpointAnalysis` reports success when no rotation matched (it checks
    the last element visited, not a match);
  - `DEUVdata`'s default and copy constructors call `exit(1)`; the other classes' print "not implemented"; the
    maximum sine latitude 14.5/15 and the EUV height 1300 km are fixed ("TODO").
- **The rest:** `boost::lexical_cast` for two integers; `sprintf` into 1000-byte buffers; a regex per file; `NULL`;
  non-const comparisons; `typedef unsigned int uint` again; `printf` errors.
- **Audit:** T01 (tests), M (new/delete, raw arrays), S01/S07, C01, D01. 27 warnings in the pair (and 21 in headers
  it includes).

## Decided at the gate (2026-10-03)

- **The GUI part refactored**, parked as it is, and fixed so it would work once turned on again.
- **Fixed**, each in its own commit with its test failing first: EU1 (the report's `%s`); EUVdata's copies (the
  rule of zero); EU4 (the observation's spheres added to the star system, which owns them); EU3 (the mapping with
  the solution's info); EU5 (no rotation found is reported as such).
- **Probe before the fixes:** EU3 run with a solver over a small grid and a radial field (1.2 s): the mapping
  carries rotation 0, the empty info. The first probe, with the default data directory, wrote
  `data/data/PFSS/output/2100/...map.map` through pfssSolution's doubled mapping path (BUGS.md) - removed; the
  tests use a temporary data directory.

## Plan

| # | Findings | Change | Behaviour | API / call sites | Pass |
| --- | --- | --- | --- | --- | --- |
| 1 | T01 | tests: a map read with its rotation and wavelength, negative pixels, a name or file that is none | — | — | tests |
| 2 | EU1, EU3-EU5, copies | as decided | **changed** | — | fix |
| 3 | S01, S07 | the rule of zero where values; constructors that construct | as decided | — | A |
| 4 | M | `from_chars` for lexical_cast; strings for `sprintf`; `make_unique`; the regex once | preserved | — | B |
| 5 | C | const, `[[nodiscard]]` | preserved | — | C |
| 6 | L | PRINTERR; the typedef; includes | preserved | — | D |
| 7 | D | `\file`, the classes | — | — | E |
| 8 | T | the contract | — | — | F |

## Risks

- The GUI classes need a star system, DPFSSsolutions and the EIT maps: their tests are of what can be built
  without them (the observation's spheres, the container's bookkeeping).
