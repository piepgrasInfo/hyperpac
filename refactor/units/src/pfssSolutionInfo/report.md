# Refactored: src/pfssSolutionInfo

## src/pfssSolutionInfo — before → after

| | before | after |
| --- | ---: | ---: |
| audit score | 34 | 15 |
| high / medium / low | 0 / 9 / 16 | 0 / 0 / 15 |
| public members documented | 25 / 28 | 22 / 22 |
| compiler warnings (target files) | 24 | 0 |
| compiler warnings (other headers) | 0 | 0 |
| clang-tidy diagnostics | 39 | 25 |
| doxygen warnings | 22 | 2 |
| tests referencing the unit | 5 | 5 |

before: 2026-10-04T12:51:21 @ 7c2b334 (dirty tree: 1 files)
after: 2026-10-04T14:23:28 @ 6038030 (dirty tree: 1 files)

### Audit findings by id

| id | before | after |
| --- | ---: | ---: |
| C01 | 1 | 0 |
| C02 | 1 | 0 |
| C05 | 1 | 1 |
| C08 | 0 | 2 |
| D01 | 2 | 0 |
| D04 | 1 | 0 |
| D05 | 1 | 0 |
| L01 | 2 | 1 |
| L04 | 0 | 1 |
| L06 | 0 | 2 |
| L08 | 1 | 0 |
| L10 | 4 | 5 |
| M02 | 1 | 0 |
| M03 | 0 | 1 |
| M05 | 1 | 0 |
| M09 | 1 | 1 |
| S01 | 2 | 1 |
| S03 | 4 | 0 |
| S04 | 1 | 0 |
| S07 | 1 | 0 |
| S08 | 1 | 0 |
| S09 | 1 | 1 |

### Compiler warnings in the target files: 12 fixed, 0 new, 0 unchanged

**fixed**
- `src/pfssSolutionInfo.cpp:145` declaration of ‘numPhi’ shadows a member of ‘PFSSsolutionInfo’ [-Wshadow]
- `src/pfssSolutionInfo.cpp:145` declaration of ‘numTheta’ shadows a member of ‘PFSSsolutionInfo’ [-Wshadow]
- `src/pfssSolutionInfo.cpp:145` declaration of ‘numR’ shadows a member of ‘PFSSsolutionInfo’ [-Wshadow]
- `src/pfssSolutionInfo.cpp:145` declaration of ‘orderSHC’ shadows a member of ‘PFSSsolutionInfo’ [-Wshadow]
- `src/pfssSolutionInfo.cpp:145` declaration of ‘ell’ shadows a member of ‘PFSSsolutionInfo’ [-Wshadow]
- `src/pfssSolutionInfo.cpp:145` declaration of ‘rss’ shadows a member of ‘PFSSsolutionInfo’ [-Wshadow]
- `src/pfssSolutionInfo.cpp:144` declaration of ‘group’ shadows a member of ‘PFSSsolutionInfo’ [-Wshadow]
- `src/pfssSolutionInfo.cpp:144` declaration of ‘method’ shadows a member of ‘PFSSsolutionInfo’ [-Wshadow]
- `src/pfssSolutionInfo.cpp:144` declaration of ‘model’ shadows a member of ‘PFSSsolutionInfo’ [-Wshadow]
- `src/pfssSolutionInfo.cpp:144` declaration of ‘sizeofFloat’ shadows a member of ‘PFSSsolutionInfo’ [-Wshadow]
- `src/pfssSolutionInfo.cpp:147` use of old-style cast to ‘class SynopticInfo*’ [-Wold-style-cast]
- `src/pfssSolutionInfo.cpp:224` conversion to ‘int’ from ‘uint’ {aka ‘unsigned int’} may change the sign of the result [-Wsign-conversion]

### clang-tidy by check

| check | before | after |
| --- | ---: | ---: |
| cppcoreguidelines-avoid-magic-numbers | 19 | 19 |
| bugprone-derived-method-shadowing-base-method | 5 | 3 |
| google-build-using-namespace | 2 | 1 |
| cppcoreguidelines-pro-type-member-init | 3 | 0 |
| performance-unnecessary-value-param | 2 | 0 |
| cert-err33-c | 1 | 1 |
| cppcoreguidelines-owning-memory | 1 | 0 |
| cppcoreguidelines-special-member-functions | 1 | 0 |
| cppcoreguidelines-narrowing-conversions | 1 | 0 |
| modernize-use-nodiscard | 1 | 0 |
| modernize-use-using | 1 | 0 |
| modernize-use-equals-default | 1 | 0 |
| cppcoreguidelines-explicit-virtual-functions,modernize-use-override | 1 | 0 |
| modernize-use-nullptr | 0 | 1 |

### doxygen by category

| category | before | after |
| --- | ---: | ---: |
| config | 2 | 2 |
| incomplete | 16 | 0 |
| undocumented | 4 | 0 |

## What changed, by pass

**PFSSsolutionInfo**: what describes a PFSS solution - its synoptic map, the model and method, the source surface,
the grid, the computation. Live but not at start: solutions load on demand. Its binary record is part of every map file.

- **Gate** (in `72c1bc9`'s plan): the defaults and copies, the order and cout fixed; the binary record (PI3, PI4, PI5)
  deferred, its problem and fix on two pages as asked (`binary-record.pdf`, measured).
- **Tests** (`72c1bc9`), 0 -> 12: construction and init, copies, toString's columns, the dump, the order, and the record
  - its 153 bytes in order and the deferred bugs pinned. The readers skip under ASan: SynopticInfo's reader, which
  runs first, deletes a `new double` as a `char *` (open, for synPhotMagfield).
- **PI1 + PI2** (`89f4dd9`): the default's model, group and steps; the copies' steps.
- **PI6** (`a2dce23`): one `<=>` - the old `>`'s order, then model, group, sine format - and `==` over it.
- **PI7** (`e49bbc2`): the dump restores cout's format.
- **A** (`f7a6adc`): default member initialisers, a constructor that constructs, the rule of zero; initNULL and clear
  out, init kept. **B** (`726bb7f`): the read through one zeroed buffer, no `char *` delete. **C**: nothing left (0
  const diagnostics; exportBinary waits for SynopticInfo's). **D** (`1fee6c7`): the typedef and the unused boost out,
  the deferred bugs marked.
- **E** (`25b67f8`), the strict warnings (`6308398`), **F** (`6038030`): the class, its record and every member
  documented; the parameters renamed from the members; the contract, 18 tests - the record is the old code's byte for
  byte.

## API changes and the call sites updated

- **The comparisons:** `operator==` const, `operator>` and `operator<` replaced by a const `operator<=>`
  (`std::partial_ordering`) - nothing compared infos.
- **initNULL and clear** went (no callers); **init** and the constructor take the SynopticInfo by const reference,
  their parameters renamed - filenames' and the solution's calls compile unchanged.
- **toString** is [[nodiscard]].

## Behaviour changes (each one deliberate)

- **PI1, PI2, PI6, PI7**, as listed in BUGS.md.
- **The read** no longer allocates; what it reads, and leaves on a short read, is the same.

## Deliberately left, with reason

- **PI3, PI4, PI5:** deferred at the gate as asked; explained in the PDF, pinned by tests, marked TODO.
- **exportBinary is not const:** it calls SynopticInfo's, which is not (open, for synPhotMagfield).
- **The readers' tests skip under ASan** until SynopticInfo's reader stops deleting a `double` as a `char *`.
- **CoutFormat**, a third copy (instrument's, STEREO's): one in engine/hcTools is a recorded next candidate.

## Verification

- full build: `make -j16`, 0 errors; the pair 0 warnings with the strict set (24 before); doxygen 0 but the
  Doxyfile's 2 config notices (22 before).
- tests: test_pfssSolutionInfo 18, plain; under ASan/UBSan 12, the six that read a record skipped (the whole log
  grepped).
- the record's bytes the same as the code before pass B wrote (F's expected hex).
- `make check`: 80 of 80 binaries, 1695 tests; `make check-asan`: 80 of 80, 1678, no report (the whole log grepped) -
  at `6038030`.
- `tools/genmakedeps.py --check`: up to date.
- scene 2 smoke run: the frame byte for byte level 11's end (no solution is loaded at start).

## Commits

`72c1bc9` tests, the plan and the PDF, `89f4dd9` PI1/PI2, `a2dce23` PI6, `e49bbc2` PI7, `f7a6adc` A, `726bb7f` B,
`1fee6c7` D (C: no change), `25b67f8` E, `6308398` strict warnings, `6038030` F, and the record.
