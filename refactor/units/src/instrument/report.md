# Refactored: src/instrument

## src/instrument — before → after

| | before | after |
| --- | ---: | ---: |
| audit score | 227 | 47 |
| high / medium / low | 1 / 64 / 94 | 0 / 2 / 43 |
| public members documented | 25 / 161 | 117 / 117 |
| compiler warnings (target files) | 110 | 0 |
| compiler warnings (other headers) | 1 | 1 |
| clang-tidy diagnostics | 520 | 115 |
| doxygen warnings | 141 | 2 |
| tests referencing the unit | 1 | 2 |

before: 2026-10-03T19:18:30 @ 5e017e3
after: 2026-10-03T22:20:15 @ d965d8c (dirty tree: 5 files)

### Audit findings by id

| id | before | after |
| --- | ---: | ---: |
| C01 | 1 | 0 |
| C02 | 2 | 1 |
| C05 | 11 | 7 |
| C08 | 0 | 2 |
| D01 | 26 | 0 |
| D02 | 1 | 0 |
| D03 | 0 | 1 |
| D04 | 1 | 0 |
| L01 | 1 | 1 |
| L03 | 1 | 0 |
| L04 | 2 | 1 |
| L05 | 6 | 2 |
| L06 | 6 | 3 |
| L09 | 2 | 0 |
| L10 | 6 | 6 |
| L13 | 3 | 0 |
| M02 | 1 | 1 |
| M03 | 2 | 0 |
| M04 | 2 | 0 |
| M05 | 2 | 0 |
| M07 | 1 | 0 |
| M08 | 3 | 2 |
| M09 | 1 | 1 |
| S01 | 24 | 2 |
| S02 | 13 | 0 |
| S03 | 6 | 0 |
| S04 | 11 | 0 |
| S06 | 10 | 8 |
| S07 | 2 | 0 |
| S08 | 5 | 0 |
| S09 | 8 | 8 |

### Compiler warnings in the target files: 74 fixed, 0 new, 0 unchanged

**fixed**
- `src/instrument.h:408` use of old-style cast to ‘double’ [-Wold-style-cast]
- `src/instrument.cpp:51` declaration of ‘pos’ shadows a member of ‘threadParameterLOS’ [-Wshadow]
- `src/instrument.cpp:51` declaration of ‘cam’ shadows a member of ‘threadParameterLOS’ [-Wshadow]
- `src/instrument.cpp:51` declaration of ‘sizeVert’ shadows a member of ‘threadParameterLOS’ [-Wshadow]
- `src/instrument.cpp:51` declaration of ‘sizeHor’ shadows a member of ‘threadParameterLOS’ [-Wshadow]
- `src/instrument.cpp:50` declaration of ‘radiusAroundTarget’ shadows a member of ‘threadParameterLOS’ [-Wshadow]
- `src/instrument.cpp:50` declaration of ‘date’ shadows a member of ‘threadParameterLOS’ [-Wshadow]
- `src/instrument.cpp:50` declaration of ‘occ’ shadows a member of ‘threadParameterLOS’ [-Wshadow]
- `src/instrument.cpp:50` declaration of ‘canvas’ shadows a member of ‘threadParameterLOS’ [-Wshadow]
- `src/instrument.cpp:50` declaration of ‘imager’ shadows a member of ‘threadParameterLOS’ [-Wshadow]
- `src/instrument.cpp:49` declaration of ‘height’ shadows a member of ‘threadParameterLOS’ [-Wshadow]
- `src/instrument.cpp:49` declaration of ‘width’ shadows a member of ‘threadParameterLOS’ [-Wshadow]
- `src/instrument.cpp:49` declaration of ‘grid’ shadows a member of ‘threadParameterLOS’ [-Wshadow]
- `src/instrument.cpp:49` declaration of ‘threadRunning’ shadows a member of ‘threadParameterLOS’ [-Wshadow]
- `src/instrument.cpp:48` declaration of ‘runningMutex’ shadows a member of ‘threadParameterLOS’ [-Wshadow]
- `src/instrument.cpp:48` declaration of ‘numRunningThreads’ shadows a member of ‘threadParameterLOS’ [-Wshadow]
- `src/instrument.cpp:72` declaration of ‘workID’ shadows a member of ‘threadParameterLOS’ [-Wshadow]
- `src/instrument.cpp:48` declaration of ‘threadID’ shadows a member of ‘threadParameterLOS’ [-Wshadow]
- `src/instrument.cpp:102` declaration of ‘instrument’ shadows a member of ‘Observation’ [-Wshadow]
- `src/instrument.cpp:102` declaration of ‘date’ shadows a member of ‘Observation’ [-Wshadow]
- `src/instrument.cpp:170` unused parameter ‘sizeofFloat’ [-Wunused-parameter]
- `src/instrument.cpp:195` declaration of ‘instrument’ shadows a member of ‘ObservationMagnetometer’ [-Wshadow]
- `src/instrument.cpp:195` declaration of ‘date’ shadows a member of ‘ObservationMagnetometer’ [-Wshadow]
- `src/instrument.cpp:279` declaration of ‘instrument’ shadows a member of ‘ObservationSpeed’ [-Wshadow]
- `src/instrument.cpp:279` declaration of ‘date’ shadows a member of ‘ObservationSpeed’ [-Wshadow]
- `src/instrument.cpp:368` declaration of ‘instrument’ shadows a member of ‘ObservationXuBorovsky’ [-Wshadow]
- `src/instrument.cpp:368` declaration of ‘date’ shadows a member of ‘ObservationXuBorovsky’ [-Wshadow]
- `src/instrument.cpp:473` declaration of ‘instrument’ shadows a member of ‘ObservationVelocity’ [-Wshadow]
- `src/instrument.cpp:473` declaration of ‘date’ shadows a member of ‘ObservationVelocity’ [-Wshadow]
- `src/instrument.cpp:593` declaration of ‘filename’ shadows a member of ‘ObservationImage’ [-Wshadow]
- `src/instrument.cpp:574` declaration of ‘instrument’ shadows a member of ‘ObservationImage’ [-Wshadow]
- `src/instrument.cpp:574` declaration of ‘date’ shadows a member of ‘ObservationImage’ [-Wshadow]
- `src/instrument.cpp:667` declaration of ‘spacecraft’ shadows a member of ‘Instrument’ [-Wshadow]
- `src/instrument.cpp:667` declaration of ‘directory’ shadows a member of ‘Instrument’ [-Wshadow]
- `src/instrument.cpp:900` declaration of ‘samplePeriod’ shadows a member of ‘Instrument’ [-Wshadow]
- `src/instrument.cpp:667` declaration of ‘id’ shadows a member of ‘Instrument’ [-Wshadow]
- `src/instrument.cpp:1421` use of old-style cast to ‘int’ [-Wold-style-cast]
- `src/instrument.cpp:825` conversion from ‘std::__cxx11::basic_string<char>::size_type’ {aka ‘long unsigned int’} to ‘uint’ {aka ‘unsigned int’} may change value [-Wconversion]
- `src/instrument.cpp:942` conversion from ‘double’ to ‘int128’ {aka ‘__int128’} may change value [-Wfloat-conversion]
- `src/instrument.cpp:961` declaration of ‘i’ shadows a previous local [-Wshadow]
- … +34 more

### clang-tidy by check

| check | before | after |
| --- | ---: | ---: |
| misc-const-correctness | 165 | 31 |
| cppcoreguidelines-avoid-magic-numbers | 102 | 46 |
| cppcoreguidelines-explicit-virtual-functions,modernize-use-override | 46 | 0 |
| modernize-use-nullptr | 22 | 0 |
| modernize-use-auto | 17 | 5 |
| cppcoreguidelines-pro-bounds-array-to-pointer-decay | 18 | 0 |
| cppcoreguidelines-special-member-functions | 12 | 4 |
| cppcoreguidelines-owning-memory | 9 | 6 |
| cppcoreguidelines-narrowing-conversions | 14 | 0 |
| cert-err33-c | 13 | 0 |
| google-explicit-constructor | 13 | 0 |
| modernize-use-equals-default | 13 | 0 |
| modernize-use-nodiscard | 8 | 1 |
| cppcoreguidelines-init-variables | 9 | 0 |
| performance-inefficient-string-concatenation | 0 | 9 |
| cppcoreguidelines-pro-type-member-init | 8 | 0 |
| modernize-avoid-c-arrays | 7 | 0 |
| modernize-raw-string-literal | 4 | 2 |
| cppcoreguidelines-prefer-member-initializer | 6 | 0 |
| readability-make-member-function-const | 5 | 0 |
| performance-unnecessary-value-param | 4 | 0 |
| clang-analyzer-optin.cplusplus.VirtualCall | 3 | 0 |
| clang-analyzer-deadcode.DeadStores | 2 | 1 |
| bugprone-command-processor | 3 | 0 |
| bugprone-integer-division | 1 | 2 |
| modernize-return-braced-init-list | 1 | 2 |
| cppcoreguidelines-pro-type-cstyle-cast | 2 | 0 |
| google-build-using-namespace | 1 | 1 |
| modernize-use-using | 2 | 0 |
| readability-container-size-empty | 2 | 0 |
| readability-inconsistent-declaration-parameter-name | 2 | 0 |
| performance-inefficient-vector-operation | 0 | 2 |
| modernize-deprecated-headers | 1 | 0 |
| modernize-pass-by-value | 0 | 1 |
| misc-unused-parameters | 1 | 0 |
| bugprone-unchecked-string-to-number-conversion | 1 | 0 |
| readability-simplify-boolean-expr | 1 | 0 |
| readability-redundant-string-init | 1 | 0 |
| bugprone-signed-bitwise | 0 | 1 |
| bugprone-unused-local-non-trivial-variable | 1 | 0 |
| performance-avoid-endl | 0 | 1 |

### doxygen by category

| category | before | after |
| --- | ---: | ---: |
| config | 2 | 2 |
| incomplete | 47 | 0 |
| stale-doc | 7 | 0 |
| undocumented | 85 | 0 |

## What changed, by pass

**The observations** (Observation and its kinds: magnetometer, speed, Xu-Borovsky density and temperature,
velocity, image) and **the instruments** (Instrument and its kinds) - live: scene 2 makes Ulysses' three
instruments and asks SWICS's speed every frame. **Imager**, its drawing and the download tools are parked.

- **Gate** (in `bf31438`'s plan): IN2, IN1 + IN7, IN3-IN5, IN6 + IN8 fixed; nothing parked goes - IN9-IN11 fixed;
  the factory virtual.
- **Tests** (`bf31438`), 0 -> 30: the records and their binary form, the instrument's files, the lookup, the getters,
  compilations, resampling, the imager's config, drawing; the findings pinned as they were.
- **IN12** (`50a4ba7`), found by the tests under UBSan: `alignas(16)` on ObservationSpeed.
- **IN2** (`7d3a856`): a bisection for the last observation not after the date.
- **IN1, IN7** (`012d8d8`): the fields set with or without a mount; copies that copy (observations cloned, the image's
  name kept, the imager's copy).
- **IN3, IN5** (`2ac6d66`): loading says it loaded; a record cut short is not read.
- **IN4** (`9f21795`): a compilation's header read and checked, its records read into a list of their own, and only
  then taken; the directory name as long as it is.
- **IN6, IN8** (`5bd95c4`): the bins a list of their own; toString writes its text.
- **IN9** (`455447e`), **IN10** (`c1af1d9`), **IN11** (`316768b`): the parked parts - the nearest image, the config's
  invalid lines skipped; drawing by the canvas's type, a joined thread pool; renaming checks its target, the links
  matched whole and wget run through `posix_spawnp`, EIT's every month.
- **IN13** (`3542b67`), found by the rename's test: TIME-OBS read as UTC.
- **The factory** (`e64c6a1`): `Instrument::newObservation()`, overridden by the eight instruments of ACE, STEREO and
  Ulysses that keep compilations; instrument.cpp no longer includes their headers - the cycle gone.
- **IN14** (`e554032`): a guard restores cout's format after each dump.
- **A** (`9074944`): constructors with initializer lists; the observations' copies implicit; `==` and `<=>` by date;
  the instruments construct without the virtual init, which is not virtual any more; the kinds of instrument and the
  imager by the rule of zero; the diamonds' shared bases copy only; explicit constructors.
- **B** (`aef8218`): make_unique into the lists; `from_chars` for strtol/strtof; streams for printf; nullptr; a
  static_assert on the stored id.
- **C** (`96fd3f7`): the virtual interface const - forced into the overrides in ACE, STEREO and Ulysses (their
  commented-out copies untouched); `+=` takes a const record and throws on another kind; 134 locals const (of 138 diagnostics; the other 4 are inside PRINTERR).
- **D** (`f3c3631`): boost out; the stale commented copies and debug lines gone, the parked ones said to be parked;
  dead computations out; regexes made once; PRINTERR/PRINTMSG; one template for the five getters.
- **E** (`3d687ee`), **F** (`cb212a2`): every class and public member documented - units, ownership, the binary
  layouts; the contract, 48 tests. `d54c32f`: the strict warnings (shadowing parameters renamed, conversions
  explicit); `d965d8c`: the source's helper types documented.

## API changes and the call sites updated

- **New:** `Instrument::newObservation()` (virtual; eight overrides in instrumentsACE/-STEREO/-Ulysses);
  `findLASCOdownloads`, `findEITdownloads`, `struct Download`.
- **Const:** the observations' `clone`, `toString`, `exportBinary`, `dump` and getters; `operator+=` takes a const
  record; the instruments' `getPos`, `dump`, `exportBinary`. The overrides in instrumentsACE, -STEREO and -Ulysses
  follow: 103 lines changed in the six files (pass C), 64 added for the factory's overrides; compile-checked with
  `-Woverloaded-virtual=2`.
- **Explicit:** every constructor. ObservationImage's line constructor has no default (there were two default
  constructors).
- **Removed:** Observation's five non-const comparisons (now `==`, `<=>`); the hand-written copies of the
  observations and of the kinds of instrument (now implicit); Imager's copy, assignment and destructor (implicit).
- **The download tools** return `bool` and take `const std::string &`.
- Callers elsewhere (interpMagField, XuBorovskyCompare, hcSpacecraft) compile unchanged.

## Behaviour changes (each one deliberate)

- **IN1-IN14** as listed in BUGS.md.
- **An instrument reads only its own compilation:** the base read any known kind into any instrument, which became
  that one. Each instrument has its own directory, so no caller read another's.
- **Adding a record of another kind throws `std::bad_cast`** - it dereferenced a null pointer.
- **The reports** go through PRINTERR/PRINTMSG; the multi-threaded drawing's per-pixel debug line is at level 3,
  quiet at the build's level 2.

## Deliberately left, with reason

- **Instrument's copy** (S01): it clones the observations, so it cannot be the rule of zero; there is no move - a
  copy is made instead, documented.
- **`clone()` returns a raw pointer** (M02, 6 `new`s): covariant returns need one; the caller owns it, documented,
  and every caller hands it to an owner at once.
- **The lookups' whole seconds** (bugprone-integer-division): as before; the windows are seconds.
- **The occulter `hcImageBool &` is not const:** hcImage has no const `operator()` - a next candidate for that unit.
- **`[[nodiscard]]` on exportBinary/loadObservations:** XuBorovskyCompare and interpMagField drop their results.
- **Magic numbers in the parked drawing** (cppcoreguidelines-avoid-magic-numbers, 46): the weights and step counts
  of the author's experiments, parked with them.
- **The parked code:** getSamplePeriod, getTarget, the bin dated by its middle, the weights tried before the sine.
- **One warning in a header the pair includes:** engine/hcDObjectND.h's hidden `update()`, its unit's.
- **The audit's D03 on Observation's constructor:** it misreads the default `hcDate(...)` argument; doxygen matches.

## Verification

- full build: `make -j16`, 0 errors; the pair 0 warnings with the strict set (110 before); doxygen 0 but config.
- tests: test_instrument 48, test_hcSpacecraft 11, plain and under ASan/UBSan (the whole log grepped).
- `make check`: 75 of 75 binaries, 1570 tests; `make check-asan`: 75 of 75, 1559, no report (the whole log grepped) -
  at `cb212a2`, and all of it again at `d54c32f`; `d965d8c` is comments only.
- `tools/genmakedeps.py --check`: up to date (the instrument.o rule lost the three derived headers).
- Scene 2 smoke run (`shots.sh`, a frame 5 s in): byte-identical to level 10's end
  (`<perf>/shots/level10_work_s2/shot_00_005.0s.ppm`); the Ulysses instruments report their missing data
  directories, as before, through PRINTERR.

## Commits

`bf31438` tests, `50a4ba7` IN12, `7d3a856` IN2, `012d8d8` IN1/IN7, `2ac6d66` IN3/IN5, `9f21795` IN4, `5bd95c4`
IN6/IN8, `455447e` IN9, `c1af1d9` IN10, `316768b` IN11, `3542b67` IN13, `e64c6a1` the factory, `e554032` IN14,
`9074944` A, `aef8218` B, `96fd3f7` C, `f3c3631` D, `3d687ee` E, `cb212a2` F, `d54c32f` the strict warnings,
`d965d8c` the helper types' docs, and the record.
