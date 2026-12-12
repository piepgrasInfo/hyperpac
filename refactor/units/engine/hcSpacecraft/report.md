# Refactored: engine/hcSpacecraft

## engine/hcSpacecraft — before → after

| | before | after |
| --- | ---: | ---: |
| audit score | 39 | 5 |
| high / medium / low | 1 / 9 / 16 | 0 / 0 / 5 |
| public members documented | 13 / 24 | 16 / 16 |
| compiler warnings (target files) | 7 | 0 |
| compiler warnings (other headers) | 50 | 50 |
| clang-tidy diagnostics | 36 | 3 |
| doxygen warnings | 16 | 2 |
| tests referencing the unit | 0 | 1 |

before: 2026-10-02T10:24:02 @ ba78461
after: 2026-10-02T12:30:17 @ 2caec2d (dirty tree: 3 files)

### Audit findings by id

| id | before | after |
| --- | ---: | ---: |
| C01 | 1 | 0 |
| C02 | 2 | 0 |
| D01 | 3 | 0 |
| D04 | 1 | 0 |
| D05 | 1 | 2 |
| L01 | 1 | 1 |
| L03 | 1 | 0 |
| L04 | 1 | 0 |
| L06 | 1 | 0 |
| M02 | 1 | 0 |
| M04 | 2 | 0 |
| M08 | 1 | 1 |
| S01 | 4 | 0 |
| S02 | 1 | 0 |
| S04 | 1 | 0 |
| S06 | 1 | 0 |
| S07 | 1 | 0 |
| S09 | 2 | 2 |
| T01 | 1 | 0 |

### Compiler warnings in the target files: 7 fixed, 0 new, 0 unchanged

**fixed**
- `engine/hcSpacecraft.cpp:68` declaration of ‘id’ shadows a member of ‘hcSpacecraft’ [-Wshadow]
- `engine/hcSpacecraft.cpp:104` declaration of ‘name’ shadows a member of ‘hcDSpacecraft’ [-Wshadow]
- `engine/hcSpacecraft.cpp:104` declaration of ‘radius’ shadows a member of ‘hcDSpacecraft’ [-Wshadow]
- `engine/hcSpacecraft.cpp:104` declaration of ‘mass’ shadows a member of ‘hcDSpacecraft’ [-Wshadow]
- `engine/hcSpacecraft.cpp:107` use of old-style cast to ‘class hcSpacecraft*’ [-Wold-style-cast]
- `engine/hcSpacecraft.cpp:158` conversion from ‘double’ to ‘float’ may change value [-Wfloat-conversion]
- `engine/hcSpacecraft.cpp:162` unused parameter ‘date’ [-Wunused-parameter]

### clang-tidy by check

| check | before | after |
| --- | ---: | ---: |
| misc-const-correctness | 5 | 2 |
| cppcoreguidelines-explicit-virtual-functions,modernize-use-override | 6 | 0 |
| performance-unnecessary-value-param | 2 | 0 |
| cppcoreguidelines-avoid-magic-numbers | 2 | 0 |
| bugprone-derived-method-shadowing-base-method | 2 | 0 |
| modernize-use-equals-default | 2 | 0 |
| cppcoreguidelines-special-member-functions | 2 | 0 |
| google-build-using-namespace | 1 | 1 |
| modernize-use-nullptr | 2 | 0 |
| clang-analyzer-optin.cplusplus.VirtualCall | 2 | 0 |
| google-explicit-constructor | 1 | 0 |
| readability-inconsistent-declaration-parameter-name | 1 | 0 |
| cppcoreguidelines-owning-memory | 1 | 0 |
| modernize-use-auto | 1 | 0 |
| misc-unused-parameters | 1 | 0 |
| cppcoreguidelines-narrowing-conversions | 1 | 0 |
| cert-err33-c | 1 | 0 |
| modernize-use-using | 1 | 0 |
| cppcoreguidelines-pro-type-member-init | 1 | 0 |
| modernize-deprecated-headers | 1 | 0 |

### doxygen by category

| category | before | after |
| --- | ---: | ---: |
| config | 2 | 2 |
| incomplete | 11 | 0 |
| stale-doc | 2 | 0 |
| undocumented | 1 | 0 |

## What changed, by pass

Two classes. **hcSpacecraft** is a spacecraft's trajectory and the instruments mounted on it; **hcDSpacecraft** draws
it as a body of the star system with its trajectory's line: Ulysses in scene 2. 75 + 176 lines became 145 + 103.

- **Gate** (`14f77c9`): HS1, not copyable; HS2, the leak fixed.
- **Tests** (`00512df`): 10 tests, the instruments a subclass without observations over an empty directory.
- **Fixes**, each with its test failing first:
  - HS1 (`80b7b2e`): the copies and hcDSpacecraft's "must not be used" default constructor are deleted;
  - HS2 (`d0d3ceb`): no line copy for an empty trajectory.
- **A** (`6177f95`):
  - an explicit constructor from a file, and a default one; the id initialised;
  - hcDSpacecraft `final`, its empty `initNULL`/`clear`/destructor gone, `override`;
  - the line renamed `trajectoryLine`, so that it no longer hides the data.
- **B** (`535f11c`): strings by reference, the model through `unique_ptr`, `nullptr`.
- **C** (`2fd5ecf`): `getPos`/`getOrientation` const and `[[nodiscard]]` along the hierarchy, hcSSobject's included,
  as hcSSObjects left them.
- **D** (`95dbf10`): six unused includes and a typedef out, parameters no longer shadow members, the TODO says the
  attitude is not modelled.
- **E** (`ec1a0f0`): the file, both classes, every member. `Instrument::getPos` moved home to `src/instrument.cpp`,
  where its commented-out copy was.
- **F** (`2f545cd`): the contract as `static_assert`s; hidden outside the trajectory; 11 tests.
- **After the snapshot** (`2caec2d`): the moves deleted in words, `sizeShare` for 0.4, a parameter name.

## API changes and the call sites updated

- **Gone:**
  - hcSpacecraft's and hcDSpacecraft's copy constructors and assignments, and their moves (deleted);
  - hcDSpacecraft's default constructor;
  - hcDSpacecraft's `initNULL()`/`clear()`.
  Nothing outside the pair used them; the program and every test build.
- **Constructors:**
  - hcSpacecraft's from a file is `explicit`, beside a default one;
  - both take `const std::string&`; interpMagField's calls compile unchanged.
- **Renamed:** hcDSpacecraft's line `trajectory` is `trajectoryLine`. Nothing outside the pair named it.
- **Const:** `getPos`/`getOrientation` are const across hcSSobject, hcPlanet, hcSpacecraft and hcDSpacecraft, and
  the test body in test_hcSSObjects.
- **Moved:** `Instrument::getPos` is defined in `src/instrument.cpp`, which now includes hcSpacecraft.h.
- **New:** `hcDSpacecraft::sizeShare`.

## Behaviour changes (each one deliberate)

- HS1: a spacecraft cannot be copied, which nothing did.
- HS2: a craft without trajectory points no longer leaks a line copy.
- Nothing else: the same messages, places and lines.

## Deliberately left, with reason

- **S09, public data:**
  - `id`, `trajectory` and `instruments` are the craft's description, read by the instruments' code (src/);
  - `trajectoryLine` is the drawing's line, which `update()` moves.
  The class docs say so.
- **M08, the camera's raw pointer:** nullable, documented, not owned: as hcSSobject's.
- **D05, the deleted members' shared brief:** they are deleted for one reason, and the brief says it.
- **clang-tidy, 3 left:** two are the `PRINTMSG` macro's `mess`, and one is the using-directive.
- **The 50 warnings in other headers:** src/instrument.h's and src/enum.h's, for their units.

## Verification

- full build: `make -j16`, 0 errors. The pair has 0 warnings with the strict set (7 before), and doxygen reports 0
  (16 before).
- tests: `make check` — 62 of 62 binaries, 1220 tests; `test_hcSpacecraft` 11.
- sanitizers: `make check-asan`, with `float-cast-overflow` — 62 of 62, 1224 tests, no report.
- frame time: at level 8's end.

## Commits

- plan and gate `14f77c9` · tests `00512df` · HS1 `80b7b2e` · HS2 `d0d3ceb`
- passes: A `6177f95` · B `535f11c` · C `2fd5ecf` · D `95dbf10` · E `ec1a0f0` · F `2f545cd` · after-snapshot `2caec2d`
