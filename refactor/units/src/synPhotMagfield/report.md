# Refactored: src/synPhotMagfield

## src/synPhotMagfield — before → after

| | before | after |
| --- | ---: | ---: |
| audit score | 58 | 7 |
| high / medium / low | 0 / 13 / 32 | 0 / 1 / 5 |
| public members documented | 30 / 45 | 31 / 31 |
| compiler warnings (target files) | 52 | 0 |
| compiler warnings (other headers) | 0 | 0 |
| clang-tidy diagnostics | 217 | 77 |
| doxygen warnings | 48 | 2 |
| tests referencing the unit | 8 | 9 |

before: 2026-10-10T18:51:08 @ 74216c4
after: 2026-10-10T20:34:53 @ ac5587b (dirty tree: 3 files)

### Audit findings by id

| id | before | after |
| --- | ---: | ---: |
| C01 | 1 | 0 |
| C05 | 2 | 2 |
| D01 | 2 | 0 |
| D04 | 1 | 0 |
| D05 | 2 | 0 |
| L01 | 1 | 1 |
| L03 | 1 | 0 |
| L04 | 1 | 0 |
| L06 | 11 | 0 |
| L08 | 1 | 0 |
| L09 | 1 | 0 |
| L13 | 1 | 0 |
| M02 | 1 | 0 |
| M03 | 2 | 0 |
| M04 | 1 | 0 |
| M05 | 1 | 0 |
| M07 | 1 | 0 |
| M09 | 1 | 1 |
| S01 | 3 | 0 |
| S03 | 4 | 0 |
| S04 | 1 | 0 |
| S06 | 1 | 0 |
| S07 | 2 | 1 |
| S08 | 1 | 0 |
| S09 | 2 | 2 |

### Compiler warnings in the target files: 19 fixed, 0 new, 0 unchanged

**fixed**
- `src/synPhotMagfield.cpp:35` base class ‘class crInfo’ should be explicitly initialized in the copy constructor [-Wextra]
- `src/synPhotMagfield.cpp:143` declaration of ‘dailyID’ shadows a member of ‘SynopticInfo’ [-Wshadow]
- `src/synPhotMagfield.cpp:143` declaration of ‘maxSinLat’ shadows a member of ‘SynopticInfo’ [-Wshadow]
- `src/synPhotMagfield.cpp:151` use of old-style cast to ‘class crInfo*’ [-Wold-style-cast]
- `src/synPhotMagfield.cpp:143` declaration of ‘CRnum’ shadows a member of ‘SynopticInfo’ [-Wshadow]
- `src/synPhotMagfield.cpp:157` conversion to ‘int’ from ‘uint’ {aka ‘unsigned int’} may change the sign of the result [-Wsign-conversion]
- `src/synPhotMagfield.cpp:183` base class ‘class hcImageFITS’ should be explicitly initialized in the copy constructor [-Wextra]
- `src/synPhotMagfield.cpp:183` unused parameter ‘other’ [-Wunused-parameter]
- `src/synPhotMagfield.cpp:884` declaration of ‘filename’ shadows a member of ‘SynPhotMagfield’ [-Wshadow]
- `src/synPhotMagfield.cpp:873` conversion to ‘uint’ {aka ‘unsigned int’} from ‘int’ may change the sign of the result [-Wsign-conversion]
- `src/synPhotMagfield.cpp:900` conversion from ‘double’ to ‘float’ may change value [-Wfloat-conversion]
- `src/synPhotMagfield.cpp:911` conversion from ‘uint’ {aka ‘unsigned int’} to ‘float’ may change value [-Wconversion]
- `src/synPhotMagfield.cpp:465` conversion from ‘double’ to ‘uint’ {aka ‘unsigned int’} may change value [-Wfloat-conversion]
- `src/synPhotMagfield.cpp:832` use of old-style cast to ‘int’ [-Wold-style-cast]
- `src/synPhotMagfield.cpp:652` use of old-style cast to ‘class hcImageFloat*’ [-Wold-style-cast]
- `src/synPhotMagfield.cpp:663` use of old-style cast to ‘double’ [-Wold-style-cast]
- `src/synPhotMagfield.cpp:620` variable ‘gridPos’ set but not used [-Wunused-but-set-variable=]
- `src/synPhotMagfield.cpp:638` unused parameter ‘dipole’ [-Wunused-parameter]
- `src/synPhotMagfield.cpp:793` conversion from ‘std::streamoff’ {aka ‘long int’} to ‘int’ may change value [-Wconversion]

### clang-tidy by check

| check | before | after |
| --- | ---: | ---: |
| misc-const-correctness | 66 | 32 |
| cppcoreguidelines-avoid-magic-numbers | 57 | 31 |
| cppcoreguidelines-pro-bounds-array-to-pointer-decay | 29 | 0 |
| bugprone-derived-method-shadowing-base-method | 8 | 7 |
| cert-err33-c | 9 | 0 |
| cppcoreguidelines-narrowing-conversions | 7 | 0 |
| modernize-avoid-c-arrays | 6 | 1 |
| cppcoreguidelines-explicit-virtual-functions,modernize-use-override | 7 | 0 |
| cppcoreguidelines-init-variables | 4 | 0 |
| modernize-raw-string-literal | 2 | 2 |
| bugprone-unchecked-string-to-number-conversion | 2 | 1 |
| cppcoreguidelines-pro-type-member-init | 3 | 0 |
| cppcoreguidelines-special-member-functions | 2 | 1 |
| readability-static-accessed-through-instance | 2 | 0 |
| google-build-using-namespace | 1 | 1 |
| bugprone-copy-constructor-init | 2 | 0 |
| misc-unused-parameters | 2 | 0 |
| modernize-use-nullptr | 1 | 1 |
| modernize-use-equals-default | 1 | 0 |
| cppcoreguidelines-owning-memory | 1 | 0 |
| performance-unnecessary-copy-initialization | 1 | 0 |
| clang-analyzer-deadcode.DeadStores | 1 | 0 |
| bugprone-implicit-widening-of-multiplication-result | 1 | 0 |
| modernize-use-using | 1 | 0 |
| modernize-deprecated-headers | 1 | 0 |

### doxygen by category

| category | before | after |
| --- | ---: | ---: |
| config | 2 | 2 |
| incomplete | 31 | 0 |
| undocumented | 15 | 0 |

## What changed, by pass

**SynopticInfo, SynPhotMagfield** (synPhotMagfield.h/.cpp): a synoptic magnetogram's record - rotation, instrument,
latitude format and range, part of every stored solution - and the magnetogram itself, a FITS image in Gauss read from
the observatories' files, cropped, remeshed and freed of its monopole for the PFSS solver's boundary.
synPhotMagfield.h 112 -> 226 lines, synPhotMagfield.cpp 964 -> 841.

- **Gate** (`801cd2e`'s plan): SP1-SP6 fixed; the parked stubs (createLOSfromGrid, loadDipole) and the WSO
  converter's smoothing block kept, marked.
- **Tests** (`801cd2e`), 0 -> 13 (17 at the end): SynopticInfo's defaults, values, order (SP6 pinned) and binary
  layout (73 bytes) with its round trip; a WSO text chart converted - mirrored, micro Tesla to Gauss - and loaded by
  its name; an own-format map saved with its keys and reopened; the poles cropped; a uniform map's monopole removed;
  a remesh; an unknown instrument refused. Under ASan the round trip skipped naming SP1.
- **SP1** (`bd6991f`): SynopticInfo's latitude read at the record's precision, the stream asked - the six
  test_pfssSolutionInfo tests that skipped under ASan run there now. **SP2** (`e43de73`): the copies that ended the
  program deleted. **SP3** (`b931b9e`): a failed remesh keeps the map. **SP4** (`4db15c2`): a WSO chart's numbers read
  as written - 1080 of 2160 pixels carried a stray digit. **SP5** (`fb8a8e4`): save's NaN check reports - reading
  only. **SP6** (`2f5c9e5`): one order for SynopticInfo.
- **A** (`4cac802`): SynopticInfo's fields initialised where declared, rule of zero, initNULL into clear();
  SynPhotMagfield's initNULL and empty destructor gone. **B** (`b224b00`): the C strings std::strings - load()'s
  extension, openOwnFormat's names, openWSO's intermediate name, the converter's lines (its "CT" prefix read once per
  longitude, as before - the charts' tests caught a first version that did not), save's comments. **C** (`c489b30`):
  exportBinary const, load and save `override`, createLOSfromGrid's grid const, 60 const locals. **D** (`d2427d3`):
  PRINTERR, named casts, `<cmath>`, the uint typedef and an unused include gone (the Makefile regenerated), a
  self-assigning loop and three pass-through noise overrides removed, the TODOs `\todo`, the parked code marked.
  **E** (`af6fe00`): the file, both classes, every member - the binary layout, the openers' crops, save's keys.
  **Strict warnings** (`ce9bdc0`) 52 -> 0: the `filename` parameters (shadowing hcImageFITS's member) `path`.
  **F** (`4530cea`): the contract's static_asserts, const records compared. **Remainder** (`ac5587b`).

## API changes and the call sites updated

- SynopticInfo's `operator==`, `>`, `<` -> `operator<=>` and `operator==`, const (SP6); its copies, assignment and
  destructor the compiler's; `initNULL()` gone (nothing outside called it); `exportBinary` const.
- SynPhotMagfield: the copies deleted (SP2; nothing copies one); `initNULL()` gone; `load`, `save` `override`;
  `addHomWhiteNoise`, `addPixelNoise`, `addSignedFractionNoise` no longer redeclared - hcImageFloat's virtuals, which
  they only called; `createLOSfromGrid` takes a const grid.
- Parameter names only: the openers' and save's `filename` -> `path`; SynopticInfo's constructor and init take
  `maxSinLatIn`, `CRnumIn`, `dailyIDIn`.
- Tests of other units: test_pfssSolutionInfo's six ASan skips lifted (its `underASan()` gone);
  test_DPFSSsolution's load skip names only sphericalPadding.

## Behaviour changes (each one deliberate)

- **SP1-SP6**, as listed in BUGS.md. WSO text charts convert to their own values now (SP4).
- **The messages**: errors through PRINTERR, saying what is not loaded and why; the old class name MagCRHandler gone.

## Deliberately left, with reason

- **SynopticInfo's init()/clear() public** (the audit's S07): the loaders set a record in place through them.
- **The parked stubs** (createLOSfromGrid, loadDipole - no callers, the dipole writes zeros) and the WSO converter's
  smoothing block: kept at the gate, marked; their TODOs `\todo`.
- **The science TODOs** (KPVT's latitude range and scaling, the remesh methods without maxSinLat): need the
  instruments' documentation.
- **clang-tidy's remainder**: the method names shadowing the bases' (SynopticInfo's binary I/O wraps crInfo's,
  non-virtual by design), atof (an unreadable number reads as 0, as it did), the regexes' escapes, the image's
  `unique_ptr<hcFloat[]>`, magic numbers (the instruments' crops and ranges), PRINTERR's `mess`, and a false positive
  (the 0 of a `<=>` comparison read as a pointer).

## Verification

- full build (`ac5587b`): `make -j` clean; `tu.py check --werror` on synPhotMagfield.cpp 0; `genmakedeps.py --check` up
  to date.
- tests: `make check` 92/92 binaries, 1906 tests; tests/test_synPhotMagfield.cpp 17, all under the sanitizers too.
- sanitizers: `make check-asan` 92 binaries, 1881 tests, clean - test_pfssSolutionInfo's six stored-record tests
  running there for the first time.
- doxy_check 0 besides the Doxyfile's two config notices.
- scene 2's frame at 5 s byte-identical to level 11's reference; scene 2 with a stored solution (key I, read through
  SynopticInfo::importBinary) byte-identical to level 13's; no hyperpac process left.

## Commits

`801cd2e` tests, `bd6991f` SP1, `e43de73` SP2, `b931b9e` SP3, `4db15c2` SP4, `fb8a8e4` SP5, `2f5c9e5` SP6, `4cac802` A,
`b224b00` B, `c489b30` C, `d2427d3` D, `af6fe00` E, `ce9bdc0` strict warnings, `4530cea` F, `ac5587b` the tidy
remainder.
