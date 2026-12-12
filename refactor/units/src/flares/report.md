# Refactored: src/flares

## src/flares — before → after

| | before | after |
| --- | ---: | ---: |
| audit score | 60 | 5 |
| high / medium / low | 1 / 15 / 25 | 0 / 0 / 5 |
| public members documented | 23 / 36 | 26 / 26 |
| compiler warnings (target files) | 58 | 0 |
| compiler warnings (other headers) | 0 | 0 |
| clang-tidy diagnostics | 183 | 5 |
| doxygen warnings | 27 | 2 |
| tests referencing the unit | 1 | 1 |

before: 2026-10-03T11:42:06 @ 0aea6f4
after: 2026-10-03T12:21:09 @ fefb3ed (dirty tree: 6 files)

### Audit findings by id

| id | before | after |
| --- | ---: | ---: |
| C01 | 2 | 0 |
| C02 | 2 | 0 |
| D01 | 6 | 0 |
| D04 | 1 | 0 |
| L04 | 1 | 0 |
| L06 | 1 | 0 |
| L09 | 1 | 0 |
| L10 | 6 | 4 |
| M01 | 1 | 0 |
| M02 | 1 | 0 |
| M03 | 2 | 0 |
| M04 | 1 | 0 |
| M05 | 1 | 0 |
| M07 | 1 | 0 |
| S01 | 5 | 0 |
| S02 | 1 | 0 |
| S04 | 2 | 0 |
| S05 | 1 | 0 |
| S07 | 2 | 0 |
| S08 | 1 | 0 |
| S09 | 1 | 1 |
| S10 | 1 | 0 |

### Compiler warnings in the target files: 28 fixed, 0 new, 0 unchanged

**fixed**
- `src/flares.cpp:81` declaration of ‘mag’ shadows a member of ‘Flare’ [-Wshadow]
- `src/flares.cpp:81` declaration of ‘type’ shadows a member of ‘Flare’ [-Wshadow]
- `src/flares.cpp:81` declaration of ‘pos’ shadows a member of ‘Flare’ [-Wshadow]
- `src/flares.cpp:81` declaration of ‘timeMax’ shadows a member of ‘Flare’ [-Wshadow]
- `src/flares.cpp:81` declaration of ‘timeStop’ shadows a member of ‘Flare’ [-Wshadow]
- `src/flares.cpp:81` declaration of ‘timeStart’ shadows a member of ‘Flare’ [-Wshadow]
- `src/flares.cpp:111` conversion from ‘double’ to ‘float’ changes value from ‘6.2831853071795862e+0’ to ‘6.28318548e+0f’ [-Wfloat-conversion]
- `src/flares.cpp:111` conversion from ‘double’ to ‘float’ may change value [-Wfloat-conversion]
- `src/flares.cpp:143` format ‘%u’ expects argument of type ‘unsigned int’, but argument 2 has type ‘long int’ [-Wformat=]
- `src/flares.cpp:165` base class ‘class hcScribbleDot’ should be explicitly initialized in the copy constructor [-Wextra]
- `src/flares.cpp:165` base class ‘class Flare’ should be explicitly initialized in the copy constructor [-Wextra]
- `src/flares.cpp:165` unused parameter ‘other’ [-Wunused-parameter]
- `src/flares.cpp:172` base ‘Flare’ will be initialized after [-Wreorder]
- `src/flares.cpp:172`   base ‘hcScribbleDot’ [-Wreorder]
- `src/flares.cpp:170`   when initialized here [-Wreorder]
- `src/flares.cpp:213` declaration of ‘compound’ shadows a member of ‘FlareContainer’ [-Wshadow]
- `src/flares.cpp:234` declaration of ‘object’ shadows a member of ‘FlareContainer’ [-Wshadow]
- `src/flares.cpp:427` conversion to ‘uint’ {aka ‘unsigned int’} from ‘int’ may change the sign of the result [-Wsign-conversion]
- `src/flares.cpp:402` use of old-style cast to ‘double’ [-Wold-style-cast]
- `src/flares.cpp:402` useless cast to type ‘double’ [-Wuseless-cast]
- `src/flares.cpp:241` variable ‘mStop’ set but not used [-Wunused-but-set-variable=]
- `src/flares.cpp:425` use of old-style cast to ‘class hcSetStorage<Flare>*’ [-Wold-style-cast]
- `src/flares.cpp:426` unused variable ‘ind1’ [-Wunused-variable]
- `src/flares.cpp:429` unused variable ‘frag’ [-Wunused-variable]
- `src/flares.cpp:419` unused parameter ‘date’ [-Wunused-parameter]
- `src/flares.cpp:419` unused parameter ‘photIMG’ [-Wunused-parameter]
- `src/flares.cpp:419` unused parameter ‘minTheta’ [-Wunused-parameter]
- `src/flares.cpp:419` unused parameter ‘maxTheta’ [-Wunused-parameter]

### clang-tidy by check

| check | before | after |
| --- | ---: | ---: |
| cppcoreguidelines-avoid-magic-numbers | 49 | 2 |
| cppcoreguidelines-pro-bounds-array-to-pointer-decay | 45 | 0 |
| misc-const-correctness | 18 | 3 |
| bugprone-unchecked-string-to-number-conversion | 16 | 0 |
| modernize-use-nullptr | 8 | 0 |
| modernize-avoid-c-arrays | 7 | 0 |
| misc-unused-parameters | 5 | 0 |
| bugprone-throwing-static-initialization | 5 | 0 |
| modernize-use-auto | 4 | 0 |
| cppcoreguidelines-owning-memory | 4 | 0 |
| cppcoreguidelines-narrowing-conversions | 4 | 0 |
| cppcoreguidelines-special-member-functions | 3 | 0 |
| cppcoreguidelines-pro-type-member-init | 3 | 0 |
| clang-analyzer-deadcode.DeadStores | 2 | 0 |
| cppcoreguidelines-init-variables | 2 | 0 |
| modernize-use-equals-default | 2 | 0 |
| cppcoreguidelines-explicit-virtual-functions,modernize-use-override | 2 | 0 |
| google-explicit-constructor | 1 | 0 |
| cert-err33-c | 1 | 0 |
| bugprone-copy-constructor-init | 1 | 0 |
| clang-analyzer-optin.cplusplus.UninitializedObject | 1 | 0 |

### doxygen by category

| category | before | after |
| --- | ---: | ---: |
| config | 2 | 2 |
| incomplete | 11 | 0 |
| undocumented | 14 | 0 |

## What changed, by pass

**Flare, FlareScribble, FlareContainer**: the GOES X-ray flare reports the star system (scene 2,
src/interpMagField) reads at start-up into flares at the Sun. **Live, not parked** - my first notes had it wrong:
`engine/application.h:342` makes the star system.

- **Gate** (in `62717cd`'s plan):
  - FL1 and FL2 fixed;
  - `determineVisibility` finished - the flares shown by date;
  - FlareScribble refactored into the flare's dot;
  - the structure as planned.
- **Tests** (`62717cd`), 1 -> 15:
  - the parser: every field, a flare across midnight, a record without coordinates, the century;
  - the arrows: hidden, coloured by class, at the flare, pointing outwards, as wide as the magnitude says;
  - slot 20 of the compound, a flare added later, F3's `setVisible`, `determineVisibility` doing nothing, a dot.
- **FL1** (`462d3fc`): a flare at its Carrington longitude, L0 + W, in radians - it was -L0 in degrees + W.
- **FL2** (`5912e9c`): a missing report: no placeholder sphere in the Sun, the container the compound's.
- **A** (`799d05d`):
  - Flare the event, a plain value: default member initialisers, the rule of zero, `color()` written once;
    its error-printing default constructor, `initNULL/clear/init`, the slot and the scribble handles gone;
  - FlareContainer a part holding its flares in a vector (no longer a `hcSetStorage<Flare>`): `size()`,
    a const `operator[]`, `arrow(n)`; constructed whole by a delegating constructor - the report read, the arrows
    made, the base given them - instead of a placeholder sphere for `init()` to destroy; `operator=` deleted;
  - FlareScribble, as decided: a dot made from a flare, in its class's colour, where it is on a synoptic image.
- **FL4** (`bd3c753`): the parser rewritten on `std::string`, which is the fix: a line of blanks or a cut record
  no longer becomes a flare of the previous record's fields. Found by the rewrite's own test.
- **B** (`10e6a5e`): the arrows and their object as `unique_ptr`, released where the engine takes them over;
  `nullptr`; the C-style casts gone.
- **The feature** (`499875a`): `determineVisibility(date, shown, ...)` - with F3 on, the flares in progress drawn
  and dotted onto the photosphere's image, the dots taken off when a flare ends, placed anew when the image's
  latitudes change. The commented body gone.
- **C** (`c8f4756`): the colours const, `dump() const`, const references, `[[nodiscard]]`.
- **D** (`6a6f384`, and `fefb3ed`: addFlare's guard, which the after-audit named): PRINTERR; the colours `constexpr` hex as hcDrawOptions writes them; the magic
  numbers named; shadowing parameters renamed; FlareContainer declares all five; includes; the Makefile.
- **E** (`c7e5261`): the file, the three classes - frame, units, the GOES class, ownership, the report's format -
  every public member.
- **F** (`fee45d1`): static_asserts (a value; neither copyable nor movable; a part), the colours, the boundaries
  of "in progress", out of range, the star system's own report, the dots outliving the container. 27 tests.

## API changes and the call sites updated

- **`FlareContainer(const std::string &, hcDCompoundObject3D &)`** (was `const char *`): the literal at
  `interpMagField.cpp:283` converts.
- **`determineVisibility(date, shown, image, minTheta, maxTheta)`**: `interpMagField.cpp:616` passes F3's flag;
  its `setVisible(flaresVisible)` at `:596` is gone - the flares' visibility is `determineVisibility`'s.
- **No longer a `hcSetStorage<Flare>`:** `size()`, a const `operator[]`, `arrow(n)`, `dot(n)`. Only the test used
  the set.
- **Gone:** `init()`, `operator=`, `Flare()`, `Flare::initScribble/removeScribble/initNULL/clear/posInObject/
  scrib/scribImg`, FlareScribble's three constructors - none used outside the unit.
- **`addFlare`, `Flare(...)`** by const reference; `Flare::color()`, `isInProgress()` new.

## Behaviour changes (each one deliberate)

- **FL1:** the arrows stand at the flares' Carrington longitude: 258.0, 240.1, 162.2 degrees, not 43.6, 191.8,
  346.4.
- **FL2:** a missing report gives no sphere in the Sun, and the compound owns the container all the same.
- **FL4:** a line of blanks or a cut record is no flare; the latter is reported. Latent: the 2014 report's blank
  line is one character.
- **F3 shows the flares in progress at the scene's date**, each with a dot on the photosphere's image - no longer
  every flare at once. At a date outside July 2014 F3 shows none. Decided at the gate.
- **The errors** go to stderr through PRINTERR; `dump()` no longer prints the slot (garbage outside a container).
- **FlareScribble**, unused before, is the flare's dot rather than a magenta dot without a canvas. Decided.
- **An empty or missing report** now prints the engine's "the part has no fragments" twice (the part's
  constructor, then slot 20) where it printed it once: the base cannot be constructed without appending.

## Deliberately left, with reason

- **Six parameters** of `Flare(...)` and `addFlare(...)` (L10): a record's fields. `addFlare(const Flare &)`
  would change the star system's call; not worth a gate of its own.
- **Flare's public data** (S09): a plain value, said in its doc.
- **The dots on a destroyed container's image:** left there - the star system destroys the image first, so the
  container must not touch it (the class doc).
- **clang-tidy, 5:** `hcDFragmentND<3, 9>`'s 9 (the engine's type, twice), and PRINTERR's `mess` (the project's
  macro, three times).
- **doxygen, 2:** the project Doxyfile's config notices; 0 on the pair.
- **The hand-made X5.0 flare** in `InterplanetaryMagField::init`: its unit's.

## Verification

- full build: `make -j16`, 0 errors; the pair 0 warnings with the strict set (58 before); doxygen 0 but config.
- tests: test_flares 28, plain and under ASan.
- `make check`: 69 of 69 binaries, 1426 tests; `make check-asan`: 69 of 69, 1416, no report - both at `fee45d1`.
  `fefb3ed` changed one message and added one test: test_flares (28) plain and under ASan, and the build, again.
- `tools/genmakedeps.py --check`: up to date.

## Commits

`62717cd` tests, `462d3fc` FL1, `5912e9c` FL2, `799d05d` A, `bd3c753` FL4, `10e6a5e` B, `499875a` the feature,
`c8f4756` C, `6a6f384` D, `c7e5261` E, `fee45d1` F, `fefb3ed` D's last printf, and the record.
