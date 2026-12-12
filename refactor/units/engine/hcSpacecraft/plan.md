# Refactoring plan: engine/hcSpacecraft

Files: `engine/hcSpacecraft.h`, `engine/hcSpacecraft.cpp`. Classes: hcSpacecraft, hcDSpacecraft.
Snapshot `before` taken 2026-10-02T10:24:02 @ ba78461.

| | before |
| --- | ---: |
| audit score (high / medium / low) | 39 (1 / 9 / 16) |
| public members documented | 13 / 24 |
| compiler warnings in the target files | 7 |
| clang-tidy diagnostics | 36 |
| doxygen warnings | 16 |
| tests referencing the unit | none |

Call sites (`usages.py`): 12 files outside the unit.
- **Live:** interpMagField makes Ulysses as an hcDSpacecraft (`interpMagField.cpp:314`, radius 2, mass 370) and
  mounts three instruments (`addInstrument`), then hands it to the star system (`appendObject`). STEREO-A/B, SOHO
  and ACE are made the same way where their files exist.
- **The instruments** (src/instrument*.cpp) hold a non-owning pointer to their spacecraft; `Instrument::getPos` is
  defined in this unit's source and asks the spacecraft.

## Findings that decide the plan

Confirmed by a probe under ASan where marked.
- **HS1, copies:**
  - hcSpacecraft's copy constructor calls its assignment, which prints "not implemented" and copies nothing. A copy
    has no trajectory points and an id of 0 for 4 (probe).
  - hcDSpacecraft's copy prints "must not be used" and leaves its line an empty owner. Its assignment makes the
    line wrap the other craft's trajectory while its own position stays its own.
  - The instruments point back at their spacecraft, so a copy's instruments would point at the original.
  - No code copies a spacecraft.
- **HS2:** `hcDSpacecraft::plotTrajectory` copies the line with `new` and appends the copy only when it has points.
  An empty trajectory leaks it, once at construction (probe: LSan, 200 bytes, `hcSpacecraft.cpp:165`).
- **The line hides the data:** hcDSpacecraft's member `trajectory`, the line, hides hcSpacecraft's `trajectory`, the
  data, by name. Nothing outside the pair reads either.
- **The default constructor** of hcDSpacecraft prints "must not be used" and makes a nameless craft. Nothing uses
  it.
- **Const:** hcSSobject's `getPos`/`getOrientation`, hcSpacecraft's and hcDSpacecraft's can become const together
  (left from hcSSObjects' pass C), and the overrides say `override`.
- The rest (`before/audit.md`, 7 warnings): an unused boost include, `typedef uint`, empty `initNULL`/`clear`, NULL,
  the trajectory documented as "HGC" (it is HAE), `getOrientation`'s TODO (the attitude is not modelled: the
  identity), an implicit constructor from a file name, docs 13/24.

## Decided at the gate (2026-10-02)

- **HS1: not copyable.** The copy constructors and assignments of hcSpacecraft and hcDSpacecraft are deleted, and
  hcDSpacecraft's "must not be used" default constructor with them: a spacecraft is one thing with instruments
  mounted on it.
- **HS2: fixed.** No line is made for an empty trajectory; the copy is held by unique_ptr until the compound takes
  it.
- Without a question (no behaviour, no call site outside):
  - the line renamed so that it no longer hides the data;
  - `getPos`/`getOrientation` const across hcSSobject, hcSpacecraft and hcDSpacecraft, with `override`;
  - the cleanup and the docs.
