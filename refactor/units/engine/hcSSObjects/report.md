# Refactored: engine/hcSSObjects

## engine/hcSSObjects — before → after

| | before | after |
| --- | ---: | ---: |
| audit score | 53 | 7 |
| high / medium / low | 1 / 12 / 24 | 0 / 1 / 5 |
| public members documented | 27 / 50 | 40 / 40 |
| compiler warnings (target files) | 37 | 0 |
| compiler warnings (other headers) | 1 | 0 |
| clang-tidy diagnostics | 111 | 32 |
| doxygen warnings | 51 | 2 |
| tests referencing the unit | 0 | 1 |

before: 2026-10-02T01:52:58 @ 74babb0
after: 2026-10-02T10:22:34 @ 2f0c261 (dirty tree: 5 files)

### Audit findings by id

| id | before | after |
| --- | ---: | ---: |
| C01 | 2 | 1 |
| C05 | 1 | 1 |
| D01 | 4 | 0 |
| D04 | 1 | 0 |
| D05 | 1 | 0 |
| L01 | 1 | 1 |
| L04 | 1 | 0 |
| L05 | 3 | 0 |
| L06 | 3 | 0 |
| M02 | 1 | 0 |
| M03 | 1 | 0 |
| M04 | 2 | 0 |
| M06 | 1 | 0 |
| M07 | 1 | 0 |
| M08 | 2 | 1 |
| S01 | 4 | 0 |
| S04 | 1 | 0 |
| S06 | 2 | 1 |
| S07 | 2 | 0 |
| S08 | 1 | 0 |
| S09 | 2 | 2 |
| T01 | 1 | 0 |

### Compiler warnings in the target files: 17 fixed, 0 new, 0 unchanged

**fixed**
- `engine/hcSSObjects.h:53` unused parameter ‘date’ [-Wunused-parameter]
- `engine/hcSSObjects.cpp:238` declaration of ‘name’ shadows a member of ‘hcSSobject’ [-Wshadow]
- `engine/hcSSObjects.cpp:254` declaration of ‘radius’ shadows a member of ‘hcSSobject’ [-Wshadow]
- `engine/hcSSObjects.cpp:249` declaration of ‘mass’ shadows a member of ‘hcSSobject’ [-Wshadow]
- `engine/hcSSObjects.cpp:244` declaration of ‘orbit’ shadows a member of ‘hcSSobject’ [-Wshadow]
- `engine/hcSSObjects.cpp:87` unused parameter ‘date’ [-Wunused-parameter]
- `engine/hcSSObjects.cpp:471` conversion from ‘double’ to ‘float’ may change value [-Wfloat-conversion]
- `engine/hcSSObjects.cpp:175` conversion from ‘double’ to ‘float’ changes value from ‘1.3e+0’ to ‘1.29999995e+0f’ [-Wfloat-conversion]
- `engine/hcSSObjects.cpp:209` declaration of ‘posHAE_c’ shadows a previous local [-Wshadow]
- `engine/hcSSObjects.cpp:210` declaration of ‘posHAE_s’ shadows a previous local [-Wshadow]
- `engine/hcSSObjects.cpp:273` declaration of ‘visible’ shadows a member of ‘hcSSobject’ [-Wshadow]
- `engine/hcSSObjects.cpp:340` declaration of ‘name’ shadows a member of ‘hcPlanet’ [-Wshadow]
- `engine/hcSSObjects.cpp:340` declaration of ‘radius’ shadows a member of ‘hcPlanet’ [-Wshadow]
- `engine/hcSSObjects.cpp:340` declaration of ‘mass’ shadows a member of ‘hcPlanet’ [-Wshadow]
- `engine/hcSSObjects.cpp:340` declaration of ‘orbit’ shadows a member of ‘hcPlanet’ [-Wshadow]
- `engine/hcSSObjects.cpp:363` conversion to ‘std::vector<bool>::size_type’ {aka ‘long unsigned int’} from ‘int’ may change the sign of the result [-Wsign-conversion]
- `engine/hcSSObjects.cpp:388` conversion to ‘uint’ {aka ‘unsigned int’} from ‘int’ may change the sign of the result [-Wsign-conversion]

### clang-tidy by check

| check | before | after |
| --- | ---: | ---: |
| cppcoreguidelines-avoid-magic-numbers | 31 | 17 |
| misc-const-correctness | 23 | 12 |
| cppcoreguidelines-explicit-virtual-functions,modernize-use-override | 9 | 0 |
| modernize-use-auto | 6 | 0 |
| cppcoreguidelines-owning-memory | 5 | 0 |
| readability-inconsistent-declaration-parameter-name | 4 | 0 |
| clang-analyzer-optin.cplusplus.VirtualCall | 4 | 0 |
| cppcoreguidelines-narrowing-conversions | 4 | 0 |
| cppcoreguidelines-pro-bounds-array-to-pointer-decay | 4 | 0 |
| bugprone-derived-method-shadowing-base-method | 4 | 0 |
| modernize-use-nullptr | 3 | 0 |
| cppcoreguidelines-pro-type-member-init | 3 | 0 |
| modernize-use-equals-default | 2 | 0 |
| modernize-return-braced-init-list | 1 | 1 |
| cert-err33-c | 2 | 0 |
| google-build-using-namespace | 1 | 1 |
| cppcoreguidelines-special-member-functions | 2 | 0 |
| misc-unused-parameters | 2 | 0 |
| modernize-avoid-c-arrays | 1 | 0 |
| modernize-pass-by-value | 0 | 1 |

### doxygen by category

| category | before | after |
| --- | ---: | ---: |
| config | 2 | 2 |
| incomplete | 25 | 0 |
| stale-doc | 1 | 0 |
| undocumented | 23 | 0 |

## What changed, by pass

Two classes. **hcSSobject** is a body of the star system as a compound object, its parts in fixed slots, placed,
scaled and turned every frame; hcDSpacecraft (Ulysses) derives from it. **hcPlanet** is a body on an hcOrbit turning
about an hcObliquity: hcStarSystem's Sun to Pluto, and the base of HelioMagfield and DEUVdata. 130 + 500 lines became
231 + 356, the header mostly documentation.

- **Gate** (`524b824`):
  - SO1-SO4 fixed;
  - the orbit line is hcOrbit's `createDrawableOrbit` (SO5/SO6);
  - constructors only, euv.cpp assigning instead of `init`;
  - the Parker spiral refactored with its differential variant restored.

  **Beyond the unit**, the user had the deferred findings of hcOrbit and hcTrajectory fixed as their pages propose
  (OR1/OR2, OR3, OR5, OR6, TR6, TR14: `b27b05d`..`0ad3fed`, recorded in those units' addenda). That brought:
  - check-asan's `float-cast-overflow`, which found hcMenu's 0/0 (`5ce39ab`) and a test's unset pixel scale
    (`4e4168c`);
  - OR5's IAU orientation (Jupiter 40.9°, Pluto 35.0° off before);
  - the ecliptic constants shared from hcConstants (`3f0d74e`).
- **Tests** (`896b876`): 26 tests of the unit as it was, positions and transformations re-derived in the test.
- **Follow-up**: SO7 asked after the tests, fixed.
- **Fixes**, each with its test failing first:
  - SO1 (`3579150`): a copied planet's axis;
  - SO2 (`ae6f07b`): the name's overflow, now a std::string;
  - SO3 (`2c876ab`): NaN for radius 0;
  - SO7 (`43d2b96`): the position in metres without a camera;
  - SO4 (`50b7b43`): the texture id unchecked;
  - SO5/SO6 (`bfdc2e2`): hcOrbit's line, and the orbit slot optional.
- **Feature** (`7a863be`): `plotParkerSpiral(..., differentialRotation)`, the commented-out variant restored, blue, in
  slot 4.
- **A** (`c6ffcf6`):
  - `initNULL`/`clear`/`init` gone, constructors constructing;
  - the rule of zero for both classes;
  - the unread `orientation` member gone;
  - `override`.
- **B** (`cb47e5f`): parts held in `unique_ptr` until handed to the compound; strings for names and file names; one
  `addTexture` for both.
- **C** (`48bc8f8`): `getMass`/`getRadius` defined and const; a const `getOrbit`; `[[nodiscard]]`; locals const.
- **D** (`8154c35`):
  - the slots named;
  - `update()`'s three placements one lambda;
  - `PRINTERR`;
  - the redundant overrides and commented code gone;
  - the parameters no longer shadow the members.
- **E** (`c7db12a`): the file, both classes, the slots, `update`'s scaler, every member.
- **F** (`a07a601`): the slot numbers and copyability asserted, copies' parts their own, moves; 28 tests.
- **After the snapshot** (`2f0c261`): matching parameter names, the constructors' calls named, and
  `using hcDCompoundObject3D::update`.

## API changes and the call sites updated

**Constructors and two-phase init:**
- `initNULL()`, `clear()`, `init(...)` gone from both classes. `src/euv.cpp` (DEUVdata::init) assigns a new hcPlanet
  in place of `hcPlanet::init`. hcDSpacecraft, HelioMagfield and DEUVdata define their own `initNULL`/`clear` and
  are unaffected.

**Members:**
- `char name[1000]` is `std::string name`. Nothing outside read it.
- `orientation` is gone: never read.
- `hcPlanet::update` and `hcPlanet::appendCoordinateSystem` are gone. They only called the base's, and the qualified
  calls `hcPlanet::update(...)` in HelioMagfield and DEUVdata reach the inherited one.

**Signatures:**
- The constructors, `setName`, `addTexture` (one overload of two) and `addFITSTexture` take `const std::string&`.
  The call sites pass literals, strings or `.data()`.
- `plotParkerSpiral` gained `differentialRotation`, defaulted.
- `getMass()`/`getRadius()` are defined, and `getOrbit()` has a const overload.
- New: the slot constants, `modelSlot` … `flaresSlot`, and `using hcDCompoundObject3D::update`.

## Behaviour changes (each one deliberate)

**From the fixes:**
- SO1-SO4, SO7: as listed, none live: the program copies no planet, names its bodies briefly, has no body of radius
  0, gives valid texture ids, and always passes the camera.
- SO5/SO6: the Sun, Sun_h and the EUV spheres have no orbit line, where they had an invisible one at the origin. No
  message for a body without an orbit line.

**From the passes:**
- Error messages go to stderr through `PRINTERR`. The base's `getOrientation` says it is the identity, once a frame
  where it said "not implemented" up to three times. No live body uses the base's.

**From the feature:**
- `plotParkerSpiral(..., true)` draws a second spiral.

## Deliberately left, with reason

- **C01, `setVisible_coordinateSystem` and `setVisibility` const**: they change the parts' visibility through the
  compound's pointers. Logically not const.
- **S09, public data**: name, orbit, mass, radius and rotAxis are the body's description. The class doc says so;
  hcDSpacecraft reads `radius`.
- **getPos and getOrientation not const**: hcDSpacecraft overrides them without `override` and calls hcSpacecraft's
  non-const versions. Changing the base alone would turn those overrides into hiding functions. That is for
  hcSpacecraft's unit, next.
- **C05, `[[nodiscard]]` on `setActiveTexture`**: `addTexture` calls it after a successful load and needs no result.
- **The slots' users outside** (DPFSSsolution's `compoundFragments[0]`, interpMagField's 20): those units may use the
  names.
- **clang-tidy, 32 left**:
  - 12 are the `PRINTMSG`/`PRINTERR` macros' `mess`, hcTools' code;
  - 17 magic numbers are the arrows' colours and length, the spiral's points, colours and defaults, each
    documented;
  - the rest are style: the using-directive, pass-by-value, a braced return.

## Verification

- full build: `make -j16`, 0 errors. The pair has 0 warnings with the strict set (37 before), and none in other
  headers since the using-declaration. doxygen reports 0 (51 before).
- tests: `make check` — 61 of 61 binaries, 1209 tests; `test_hcSSObjects` 28.
- sanitizers: `make check-asan`, now with `float-cast-overflow` — 61 of 61, 1213 tests, no report.
- frame time: at level 8's end. `update()` is per-frame work: one `getOrientation` per body now, not three.

## Commits

- plan and gate `524b824` · tests `896b876`
- the deferred findings of hcOrbit and hcTrajectory, as the user decided here: `b27b05d` `4e4168c` `5ce39ab`
  `176b2a2` `9100119` `90d861c` `3f0d74e` `d85586b` `8f94bfd`, recorded `0ad3fed`
- fixes: SO1 `3579150` · SO2 `ae6f07b` · SO3 `2c876ab` · SO7 `43d2b96` · SO4 `50b7b43` · SO5/SO6 `bfdc2e2` ·
  feature `7a863be`
- passes: A `c6ffcf6` · B `cb47e5f` · C `48bc8f8` · D `8154c35` · E `c7db12a` · F `a07a601` · after-snapshot
  `2f0c261`
