# Refactoring plan: src/instrument

Files: `src/instrument.h`, `src/instrument.cpp`. Classes: Observation, ObservationMagnetometer, ObservationSpeed, ObservationXuBorovsky, ObservationVelocity, ObservationImage, Instrument, InstrumentMagnetometer, InstrumentSpeed, InstrumentVelocity, InstrumentXuBorovsky, Imager, threadParameterLOS.
Snapshot `before` taken 2026-10-03T19:18:30 @ 5e017e3.

| | before |
| --- | ---: |
| audit score (high / medium / low) | 227 (1 / 64 / 94) |
| public members documented | 25 / 161 |
| compiler warnings in the target files | 110 |
| clang-tidy diagnostics | 520 |
| doxygen warnings | 141 |
| tests referencing the unit | tests/test_hcSpacecraft.cpp:13 |

Call sites: live - scene 2 makes Ulysses' three instruments (`interpMagField.cpp:337-339`) and asks SWICS's speed
every frame (`:601-602`; the list is empty there - data/instruments is not in the repository - so the 450 km/s
fallback). Unreachable - `loadObservations`, `resample`, the getters through `batchXuBorovsky` (after `exit(1)` in
`computeRotationsAndExit`). Parked - `Imager` (SOHO is never made), its drawing (callers in comment blocks in
pfssSolution and magMapping), `renameObservations`, `createConfigFile`, the two download functions (no callers).
Derived: src/instrumentsACE, -STEREO, -Ulysses (whose headers instrument.cpp includes for its factory: the cycle).
The first full read was delegated; every finding below was checked against the code before the gate.

## Findings that decide the plan

**Live and near-live (Instrument, the observations):**

- **IN1, members left uninitialised** (`instrument.cpp:667-673`, `h:192-197`): `init` returns before setting `id`,
  `samplePeriod`, `spacecraft` when there is no mount; the default constructor, a copy of an instrument without
  one, `Imager`'s paths: `hcSpacecraft::getInstrument` then reads a garbage id, `getPos` a garbage pointer.
- **IN2, the observation at a sample's own time is the one before** (`:737-780`): run before the gate with ten
  samples 60 s apart - queries at 120, 300, 540 s return 60, 240, 480; at 0 and 60 their own; 30 s after the last
  sample nothing, within the 90 s allowed. `withinSeconds` 0 means 6 hours; the getters pass `samplePeriod*1.5`,
  0 for Ulysses' SWICS and SWOOPS.
- **IN3, `loadObservations` reports failure when it loaded** (`:733`: `retval &= numElements == 0`). Its one caller
  ignores it.
- **IN4, the compilation file is read on trust** (`:846-898`): the directory name read into `char[1000]` with the
  file's length (a stack overflow for 1000 and more; the export over-reads likewise, `:827-834`); the list sized
  before the id is checked - an unknown id returns false with `numEl` null entries in the list, which the next
  lookup dereferences; the stream never checked; the id in the file overrides the instrument's.
- **IN5, `ObservationVelocity::importBinary` returns `true`, not its result** (`:553`).
- **IN6, `resample` writes past its list for more than 2^20 bins** (`:900-970`: `observations.init(1024*1024)`,
  then `elements[i] =` without insertElement); the bin's date is its first sample, not a grid.
- **IN7, copies:** `Instrument`'s copy re-scans the directory and copies no observations (and with no mount only the
  sample period); `ObservationImage`'s copy drops the file name, so `clone()` does; `Imager`'s copy prints "not
  implemented" and copies nothing.
- **IN8, `Observation::toString()` returns ""** (`:155-160`): the instrument's name computed, nothing written.
- **For src/instrumentsUlysses:** its observations do not override the binary I/O - the compilation keeps only the
  base fields of SWICS's 24 ions (the subagent's B6; for that unit).

**Parked (Imager, drawing, tools):**

- **IN9, `Imager`:** `getObservation` returns the first image within a day, not the nearest; `init` inserts the
  config's invalid lines as 1977 images and names its directory "Imager::init TODO".
- **IN10, drawing:** `drawImage`/`undrawImage` tell an RGBA canvas by `sizeof` - hcImageFloat is the same size, and
  gets packed colours (measured); `drawMagneticLOS_MP` reads and writes its thread counters without the mutex, may
  destroy the mutex while a worker still unlocks it, re-scans all pixels per dispatch (O(N^2)), and calls exit(1).
- **IN11, tools:** `renameObservations` checks `inDir` twice and never `outDir` (an uncaught filesystem_error);
  the download functions pass names from a web page to `std::system` unchecked (shell injection), hard-code
  January for EIT, `sprintf` into 1000 bytes.

**Structure:** the base's binary import builds the derived observations by id (a factory of `new`s) - why
instrument.cpp includes the ACE/STEREO/Ulysses headers, the cycle on the map; constructors call the virtual `init`;
46 missing `override`s; raw `new` into owning lists; char buffers, `sprintf`, `strncpy`; boost (lexical_cast unused,
format); regexes rebuilt per file; magic numbers; the five getters one `dynamic_cast` pattern five times;
commented-out code - stale copies (`getInstrument`, an older `Imager::init`), debug lines, and parked ones
(`getSamplePeriod`, `getTarget`, the irradiance weightings). 110 warnings; 141 doxygen.

## Decided at the gate (2026-10-03)

- **Fixed**, each with its test failing first: IN2 (the lookup), IN1 and IN7 (initialisation, copies), IN3-IN5
  (compilations), IN6 and IN8 (resample, toString).
- **Nothing parked goes:** Imager, its drawing, the tools and the downloads are refactored, and IN9-IN11 fixed.
- **The factory virtual:** each instrument makes its own observations (`Instrument::newObservation()`), overridden in
  ACE, STEREO and Ulysses; instrument.cpp no longer includes their headers - the cycle goes.
- **Found by the characterization tests, after the gate - IN12:** UBSan reports a misaligned `ObservationSpeed` in
  `ObservationXuBorovsky`: the ABI places a virtual base by its non-virtual part's alignment (8: a vptr and a
  double), the type needs 16 (hcDate's int128 in its own virtual base). `alignas(16)` on the class, measured to
  clear it. Fixed as its own item and told.
- **Found after the gate, fixed as their own items and told - IN13:** the rename's characterization test showed an
  image's FITS `TIME-OBS` read as TT (hcDate's default); FITS gives UTC, so the files were named about a minute early.
  **IN14:** every dump left `cout` left-aligned, as IS2 and CR6 did.

## Plan

| # | Findings | Change | Pass |
| --- | --- | --- | --- |
| 1 | T | the observations and their records, the instrument, the lookup, compilations, resampling, the imager's config | tests |
| 2 | IN12, IN2, IN1, IN7, IN3, IN4, IN5, IN6, IN8 | each its own commit | fix |
| 3 | IN9, IN10, IN11 | the parked parts' bugs | fix |
| 4 | the factory | `newObservation()` virtual; the derived units' overrides; the cycle gone | A |
| 5 | structure, memory, const, cleanup, docs, contract | A-F | A-F |
