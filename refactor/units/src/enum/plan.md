# Refactoring plan: src/enum

Files: `src/enum.h`. Classes: none.
Snapshot `before` taken 2026-10-03T01:48:40 @ 357752e (dirty tree: 4 files).

| | before |
| --- | ---: |
| audit score (high / medium / low) | 21 (1 / 0 / 16) |
| public members documented | 0 / 0 |
| compiler warnings in the target files | 0 |
| clang-tidy diagnostics | 15 |
| doxygen warnings | 2 |
| tests referencing the unit | none |

Call sites: 16 files include the header, about 150 uses of its seven type names and 80 of its fourteen functions:
- **the file names** (src/filenames.cpp): every `getStringFrom*` and `get*fromString` but the spacecraft's builds or
  parses a data file's name;
- footpointData, pfssSolution, pfssSolutionInfo, magMapping, interpMagField, synPhotMagfield, XuBorovskyCompare,
  instrument and the three instruments name methods, models, groups, origins and instruments;
- **engine/hcSpacecraft** includes it for `spacecraftID`: one of the map's engine → src edges.

Nothing converts the enums to or from integers, streams them or casts to them: the names are their only text.

## Findings that decide the plan

- **EN1, Voyager 2 has no name.** `getStringFromSpacecraftID` tests `SC_VOYAGER1` twice: `SC_VOYAGER2` is
  "UnknownSpacecraft", and does not round-trip through `getSpacecrraftIDFromString`. Only a commented-out line
  names Voyager 2 today.
- **EN2, "UnkownOrigin":** the unknown origin's name is misspelled, and filenames.cpp:100 writes it into data file
  names, so correcting it renames those files.
- **EN3, `getSpacecrraftIDFromString`:** misspelled, and called by nothing; its last test returns SC_NONE either
  way.
- **EN4, found by the tests (after the gate):** `ORIGIN_OWN` is written "OWN", but the reader has no case for it:
  "OWN" reads back as `ORIGIN_UNKNOWN`. EN1's kind; kept with the deferred two, being no change.
- **Fourteen nested ternaries**, 7 to 16 deep, are written twice per enum, once each way. A name added on one side
  only is EN1's kind of bug. One table per enum, read in both directions, makes the round trip hold by construction;
  the method parser's two older spellings ("GridSpheric", "GridElliptic") stay accepted.
- **C idioms:** `typedef enum X Y`, the `X` names used nowhere; `<iostream>` unused; a TODO to rename `originID`
  ("origin of photospheric magnetograms").
- **Unscoped enums:** their enumerators carry prefixes (`METH_`, `SC_`, `INST_`, `ORIGIN_`) and convert to `int`
  silently. `enum class` would make every use `methodID::METH_NUMERIC`, about 150 places in 16 files.
- **No tests.**

## Decided at the gate (2026-10-03)

- **EN1 and EN2 deferred:** explained (BUGS.md); the names stay exactly as written today. The tables reproduce
  them - Voyager 2's gap an explicit, marked exception - and tests pin them, a skipped test each describing the
  correct name.
- **`getSpacecrraftIDFromString` refactored**, renamed `getSpacecraftIDFromString` (no caller).
- **The enums stay unscoped:** their prefixes scope them; the `typedef enum` idiom goes.

## Plan

| # | Findings | Change | Behaviour | API / call sites | Pass |
| --- | --- | --- | --- | --- | --- |
| 1 | T01 | tests/test_enum.cpp: every name both ways, spelled out; the older method names; the unknown; EN1, EN2 pinned and their correct behaviour skipped | — | — | tests |
| 2 | the ternaries | one table per enum, read both ways; two function templates | preserved, EN1 and EN2 kept | — | B |
| 3 | C | `[[nodiscard]]`; `std::string_view` comparisons | preserved | — | C |
| 4 | L, EN3 | `enum X {...}` for `typedef enum Y {...} X`; `<iostream>` out; the rename; the TODO a doc | preserved | `getSpacecraftIDFromString` (0 calls) | D |
| 5 | D | `\file`, every enum, table and function | — | — | E |
| 6 | T | the contract: the tables' names unique, every enumerator but the unknown named | — | — | F |

Passes A (no class) has nothing to do.

## Deferred, with reason

- **EN1, EN2:** as decided, BUGS.md; **EN4**, the same kind, with them.
- **engine/hcSpacecraft's include of this header:** an engine → src edge; `spacecraftID` would have to move to the
  engine. For hcSpacecraft's next pass, or the detachment of the observations.

## Risks

- A name written differently would break the data files' names: every name is spelled out in the tests, both ways,
  before the tables replace the ternaries.
