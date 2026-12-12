# Refactoring plan: src/synPhotMagfield

Files: `src/synPhotMagfield.h`, `src/synPhotMagfield.cpp`. Classes: SynopticInfo, SynPhotMagfield.
Snapshot `before` taken 2026-10-10T18:51:08 @ 74216c4.

| | before |
| --- | ---: |
| audit score (high / medium / low) | 58 (0 / 13 / 32) |
| public members documented | 30 / 45 |
| compiler warnings in the target files | 52 |
| clang-tidy diagnostics | 217 |
| doxygen warnings | 48 |
| tests referencing the unit | tests/test_DPFSSsolution.cpp:65, tests/test_XuBorovskyCompare.cpp:460, tests/test_euv.cpp:201, tests/test_filenames.cpp:30, tests/test_footpointData.cpp:26, tests/test_pfss.cpp:111, tests/test_pfssSolution.cpp:376, tests/test_pfssSolutionInfo.cpp:39 |

Call sites (`usages.py`): SynPhotMagfield - pfss.h/.cpp (the solver's photospheric boundary), pfssSolution.h,
test_pfss; SynopticInfo - 17 files: PFSSsolutionInfo derives from it, footpointData, XuBorovskyCompare,
pfssSolution, carRotInfo's docs and eight tests. Nothing copies a SynPhotMagfield (its copies deleted for a build:
only the pair's own definitions failed).

## Findings that decide the plan

Read in full; a scratch probe (deleted) wrote a WSO text chart, remeshed, saved and reopened maps.

- **SP1, SynopticInfo::importBinary** (`synPhotMagfield.cpp:113-127`; BUGS.md, from pfssSolutionInfo): its float
  read through a `new float`/`new double` deleted as a `char *` - ASan stops there (new-delete-type-mismatch) - and
  no stream state asked. test_pfssSolutionInfo skips two tests under ASan naming it (`:292`, `:316`).
- **SP2, the copies end the program** (`:183-199`): "not implemented", `exit(1)`. Nothing copies one.
- **SP3, remeshImage keeps nothing on failure** (`:718-755`): an unknown method (or a failed rescale) returns false,
  but the map is already replaced by the new, empty image of the new size (probe: 20 x 16 zeros).
- **SP4, the WSO text converter** (`:780-882`): each number is copied with `strncpy` of its own length into a buffer
  still holding the line's previous, longer number - no terminator - so atof reads the old digits after it: "-6.71"
  after "-123.45" reads "-6.715" (1080 of 2160 pixels in the probe). Real charts (one decimal): "-0.4" after "-13.1"
  reads "-0.41".
- **SP5, save's NaN check ends the program** (`:897-906`): `exit(1)`. hcImageFITS::save reloads the file before it,
  and in the probe a NaN pixel did not reach it.
- **SP6, SynopticInfo's order** (`:67-98`): == compares sinLatFormat, > and < do not - two infos that differ only
  there are each less than the other. PFSSsolutionInfo has its own `<=>` (PI6); nothing else compares SynopticInfos.
- **Not a bug, probed:** a saved map reopens through openOwnFormat with its keys, size and rotation.
- **Parked:** loadDipole (writes zeros: a stub) and createLOSfromGrid have no callers; the WSO converter's commented
  "use the last column to smooth the first" with its `lastColumn` flag; createLOSfromGrid's commented sign lines.
- **Science TODOs, kept as \todo:** KPVT's maxSinLat and its cos(latitude) scaling; the remesh methods 2-7 not
  using maxSinLat; createLOSfromGrid's and loadDipole's TODOs.

**Structure:** SynopticInfo's initNULL/clear/init and hand-written copies over plain values (rule of zero), non-const
comparisons; SynPhotMagfield's initNULL; `typedef uint`; C strings (sprintf, strncpy, strcmp) in load(), openWSO(),
openOwnFormat(), the converter and save(); cerr/printf errors; C casts; a no-op loop in openWSOconverted; the
unused gridPos (BUGS.md's eight-locals row).

## Plan

| # | Findings | Change | Behaviour | API / call sites | Pass |
| --- | --- | --- | --- | --- | --- |
| 1 | T01 | characterization: SynopticInfo's values, order, binary layout and round trip; a WSO chart converted; an own-format map saved and reopened; monopole removal, cropping, remeshing | - | - | tests |
| 2 | SP1 | read into a float or double of the file's precision; the stream asked | changed | - | fix |
| 3 | SP2 | the copies deleted | changed | none copies | fix |
| 4 | SP3 | remeshed into the new image first, kept only on success | changed | - | fix |
| 5 | SP4 | each number parsed from the line itself (strtod) | changed | - | fix |
| 6 | SP5 | reported, false, no exit | changed | - | fix |
| 7 | SP6 | one `<=>` over the fields == compares, == from it | changed | - | fix |
| 8 | S01, S07 | SynopticInfo rule of zero, default member initialisers; initNULL gone | preserved | (init used: PFSSsolutionInfo, pfss) | A |
| 9 | M02, M03 | std::string for the C strings, no new | preserved | - | B |
| 10 | S03, C01 | const comparisons and readers, [[nodiscard]], const locals | preserved | - | C |
| 11 | L13, M05 | PRINTERR, named casts, the no-op loop and gridPos out, typedef gone, TODOs | preserved | - | D |
| 12 | D01 | \file, both classes, every member, the binary layout | - | - | E |
| 13 | - | strict warnings (52), the contract | - | - | F |

## Behaviour changes proposed

SP1-SP6 as above.

## Deferred, with reason

- The science TODOs (KPVT's latitude range and scaling; the remesh's maxSinLat): need the instruments' documentation.

## Questions for the user

- Which of SP1-SP6 to fix.
- The parked stubs (loadDipole, createLOSfromGrid) and the WSO converter's smoothing block: refactor or go.

## Risks

- WSO charts are read by the solver's boundary: SP4's fix changes their pixel values (the stray digits gone).
