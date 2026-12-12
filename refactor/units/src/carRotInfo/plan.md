# Refactoring plan: src/carRotInfo

Files: `src/carRotInfo.h`, `src/carRotInfo.cpp`. Classes: crInfo, crInfoList, crListElement.
Snapshot `before` taken 2026-10-03T17:48:13 @ bcb2d96.

| | before |
| --- | ---: |
| audit score (high / medium / low) | 80 (3 / 21 / 23) |
| public members documented | 31 / 66 |
| compiler warnings in the target files | 18 |
| clang-tidy diagnostics | 116 |
| doxygen warnings | 63 |
| tests referencing the unit | none |

Call sites: crInfo is the base of SynopticInfo (src/synPhotMagfield, which calls its comparisons, binary I/O and
dump) and so of PFSSsolutionInfo; crInfoList's table is loaded by main.cpp (`:78`, cleared `:86`) and testEnv,
read by helioMagfield, interpMagField and crInfo; the list itself is scene 2's HelioMagfield's (`crInfo`
member: every loaded solution filed under its rotation, `helioMagfield.cpp:109`), read through
`crListElement`'s arrays in helioMagfield.cpp (15 lines) and interpMagField.cpp (14). **Live.**

## Findings that decide the plan

- **CR1, an own solution is counted as HMI's** (`src/carRotInfo.cpp:546`): `appendObservatory` grows
  `OWN_solution` with `numHMI` as its count. `numOWN` stays 0, `numHMI` grows, so `HMI_solution` is read past its
  end; and an own solution after an HMI one in the same rotation copies `numHMI` entries out of the empty
  `OWN_solution` - a null pointer read (UBSan, `:529`): the program crashes loading such solutions.
- **CR3, a blank line in the rotation list overflows the table** (`:288-329`): the first pass counts lines up to
  the first empty one and allocates that many; the second reads every record of the file. A blank line before the
  end: a heap buffer overflow (ASan, `:308`). Latent: config/crlist has none.
- **CR5, the table is freed but not forgotten** (`:335-341`): `clearStaticMembers()` deletes the arrays and keeps
  `numCRinList` and the pointers - a read after it is a use after free (ASan), a second call frees twice. And
  `getCRnumber()` of a table never loaded reads `listCRNum[0]` through a null pointer.
- **CR4, the list's last rotation holds no date** (`:416-430`): `getCRnumber()` returns INT_MAX for every date
  after the last rotation's start - its own 25.38 days included (`ADateOutsideTheListHasNoRotation`).
- **Every default crInfo looks up rotation 0** (`:32-36`, `:98-104`): `crInfo(uint crNum = 0)` asks the table
  for rotation 0's dates; with the table not loaded, two error lines per record - every PFSSsolutionInfo in the
  tests prints them. Rotation 0 is no rotation anyone means.
- **Storage by hand:** the table as five static `new[]` arrays (two of them, the Julian day's parts, read by
  nothing but the loader); the list as a doubly linked list of `new`ed elements with `first`/`last`/`prev`/`next`
  (no user outside); each element's solutions as seven `int*` arrays grown by one with `new[]`/copy/`delete[]`,
  and seven counts beside them. Copies of a list or an element `exit(1)`.
- **The rest:** five non-const comparisons by rotation (SynopticInfo calls them by name); C strings,
  `strncpy`/`atoi` and a 1000-character line buffer in the loader; `printf` errors; `NULL`; a C-style cast to the
  base for `init`.
- **Audit:** T01 (tests), M01/M02/M03 (B), S01/S07 (A), C01 (C), D01 (E). 18 warnings.

## Decided at the gate (2026-10-03)

- **CR1, CR3, CR5, CR4 fixed**, each in its own commit with its test failing first.
- **The arrays' API kept:** callers unchanged. Inside, vectors: the table's and each element's solutions; the
  public pointers (`listCRNum`, `dateStart`, the Julian day's parts, `WSO_solution` ...) and counts stay, as views
  onto them kept in step. The linked list and its `first`/`last`/`prev`/`next` stay. Copies of a list or an
  element are deleted instead of calling `exit(1)`.
- **Not chosen,** so kept as it is: a default crInfo still looks up rotation 0 (and reports when the table is not
  loaded).

## Plan

| # | Findings | Change | Behaviour | API / call sites | Pass |
| --- | --- | --- | --- | --- | --- |
| 1 | T01 | tests: the table against the list's own dates and hcDate's Carrington count, a record, binary I/O, the list | — | — | tests |
| 2 | CR1, CR3, CR5, CR4 | as decided | **changed** | — | fix |
| 3 | S01, S07 | default member initialisers; crInfo by the rule of zero; the list's and element's copies deleted | preserved (no `exit(1)`) | — | A |
| 4 | M01-M03 | vectors inside: the table, each element's solutions; the public pointers and counts kept as views | preserved | none, as decided | B |
| 5 | C01 | comparisons, `exportBinary`, `dump` const; `[[nodiscard]]` | preserved | — | C |
| 6 | L | PRINTERR; the loader on `std::string`; `nullptr` | preserved | — | D |
| 7 | D01 | `\file`, the three classes | — | — | E |
| 8 | T | the contract; the binary layout pinned | — | — | F |

## Risks

- crInfo's binary layout is part of every solution file (SynopticInfo writes it): pinned by a test before the
  first edit.
- Scene 2 files its solutions in the list and finds them by date: a smoke run of scene 2 at the end.
