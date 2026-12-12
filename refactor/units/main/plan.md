# Refactoring plan: main

Files: `main.cpp`. Classes: UlyssesTrajEl.
Snapshot `before` taken 2026-10-12T01:31:32 @ 36fb77a.

| | before |
| --- | ---: |
| audit score (high / medium / low) | 27 (2 / 5 / 7) |
| public members documented | 0 / 18 |
| compiler warnings in the target files | 7 |
| clang-tidy diagnostics | 257 |
| doxygen warnings | 33 |
| tests referencing the unit | none |

Call sites (`usages.py`): none - nothing outside `main.cpp` calls its functions or names UlyssesTrajEl. What other
files depend on is what it **defines**: the engine `hyperpac` and the references into it (negotiator.h), `dirData` and
`dirConfig` (filenames.h), and the static members of hcCheckbox, hcMenuLabel, DelVert and DelPoint - each defined a
second time in `tests/support/globals.cpp`, since the tests cannot link main.cpp.

**The program's entry point**, 650 lines: the globals, initStatics()/clearStatics(), two parked Xu-Borovsky
post-processing functions, a parked class, and main() - which starts the GUI and keeps the author's other "programs"
as commented-out blocks between its start and the draw loop. Read in full.

## Findings that decide the plan

- **MA1, a leak** (`main.cpp:270-281, 376-379`): createSingleRotXBanalysisFile frees score[k][i] and score, never
  the five score[k].
- **MA2, values carried over** (`:299-374`): its score table is not reset per rotation - a rotation missing from a
  file is written with the previous rotation's values, as if measured.
- **MA3, uninitialised output** (`:196-240`): createXBplotFile writes fracCorr when a file has "std. error" (which
  ends the read) without "ave. corr." before it.
- **MA4, a shell** (`:252-254`): an empty result is deleted with `system("rm " + name)` - names with spaces or
  shell characters break it (L13 high).
- **exit(1)** inside both functions (`:180, :231`) ends the program on a missing file (L13 medium); VLAs (`:104`),
  a shadowed `i` (`:238`), raw arrays (M02).
- **Parked:** createXBplotFile and createSingleRotXBanalysisFile have no caller; UlyssesTrajEl is used only in a
  commented-out block. They post-process analyzeXuBorovsky()'s files (src/XuBorovskyCompare) - "ave. corr." and
  "std. error" are what XuBorovskyCompare::dump() writes; the names are getFilenameAnalysisXB()'s.
- **Commented-out scenarios in main()**: ACE instruments, a Ulysses trajectory check (with UlyssesTrajEl), a duty
  roster solver (hcDienstplan), 14 test calls (11 to testEnv.h's functions, 3 to functions that no longer exist:
  testMP, testChallenge01, testTemplate), convertUlysses. Each ends in exit(1); main.cpp is how the author chose
  which program to run.
- **initStatics(path)** ignores the path (crInfoList finds its list itself, `carRotInfo.cpp:240`); main builds
  "..//data/crlist" for it.
- **Not findings:** `using namespace std` in a source (44 of 82 sources keep it); C01 (dump() would be const - the
  class's fate is the gate's); D01/T01 (the same).

## Plan

| # | Findings | Change | Behaviour | API / call sites | Pass |
| --- | --- | --- | --- | --- | --- |
| 1 | T01 | main()'s behaviour pinned by the smoke run (scene 2 at 5 s, key I at 20 s, byte-identical) - main.cpp cannot be linked into a test (it starts the engine when loaded) | — | — | tests |
| 2 | gate Q1 | the XB functions: as decided | — | — | — |
| 3 | gate Q2 | the commented scenarios: as decided | — | — | — |
| 4 | gate Q3 | the other units' definitions: as decided | — | tests/support/globals.cpp | A |
| 5 | -Wunused-parameter | initStatics() without its path, the dead path gone | preserved | main.cpp only | C |
| 6 | L03, L04 | C++ headers, includes trimmed to what is used, printf/cout of progress through PRINTMSG | preserved (the output) | — | D |
| 7 | D | `\file` (the entry point: the engine started before main(), what main() runs, the globals it defines) | — | — | E |

## Deferred, with reason

- **The engine as a global started before main()** (its window opens during static initialisation): negotiator.h's
  references into it are the engine-state question deferred with negotiator (2026-09-25).

## Answered at the gate (2026-10-12)

- Q1: **moved into XuBorovskyCompare**, refactored and tested there; MA1-MA4 fixed, exit(1) a reported failure.
- Q2: the commented-out scenarios **kept commented**, tidied and labelled parked.
- Q3: the other units' definitions **into their own units**, once; main.cpp and the tests' globals keep the engine
  and the window's values.

## Questions for the user (as asked)

- Q1: the two XB functions (parked): move into XuBorovskyCompare, refactor and test (MA1-MA4 fixed) / refactor in
  main.cpp (untestable there) / go.
- Q2: the commented-out scenarios: selectable by a command-line argument, compiled / kept commented / go.
- Q3: the definitions of other units' globals and statics, in main.cpp and again in the tests' globals.cpp: into
  their own units (once) / kept.

## Risks

- main() runs only as the program: every change to it is checked by the smoke run and by building, not by a unit test.
