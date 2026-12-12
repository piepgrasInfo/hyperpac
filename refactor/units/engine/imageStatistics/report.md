# Refactored: engine/imageStatistics

## engine/imageStatistics — before → after

| | before | after |
| --- | ---: | ---: |
| audit score | 14 | 1 |
| high / medium / low | 0 / 4 / 6 | 0 / 0 / 1 |
| public members documented | 7 / 13 | 9 / 9 |
| compiler warnings (target files) | 5 | 0 |
| compiler warnings (other headers) | 0 | 0 |
| clang-tidy diagnostics | 16 | 5 |
| doxygen warnings | 12 | 2 |
| tests referencing the unit | 1 | 2 |

before: 2026-10-03T02:36:38 @ 7ae0c7e
after: 2026-10-03T09:06:23 @ fe44959

### Audit findings by id

| id | before | after |
| --- | ---: | ---: |
| C05 | 1 | 0 |
| D01 | 2 | 0 |
| D04 | 1 | 0 |
| L01 | 1 | 1 |
| L08 | 1 | 0 |
| S01 | 1 | 0 |
| S04 | 1 | 0 |
| S07 | 1 | 0 |
| S08 | 1 | 0 |
| S09 | 1 | 1 |

### Compiler warnings in the target files: 5 fixed, 0 new, 0 unchanged

**fixed**
- `src/imageStatistics.cpp:22` declaration of ‘stddev’ shadows a member of ‘ImageStatistics’ [-Wshadow]
- `src/imageStatistics.cpp:22` declaration of ‘mean’ shadows a member of ‘ImageStatistics’ [-Wshadow]
- `src/imageStatistics.cpp:22` declaration of ‘numPixels’ shadows a member of ‘ImageStatistics’ [-Wshadow]
- `src/imageStatistics.cpp:22` declaration of ‘perc’ shadows a member of ‘ImageStatistics’ [-Wshadow]
- `src/imageStatistics.cpp:52` conversion from ‘double’ to ‘uint’ {aka ‘unsigned int’} may change value [-Wfloat-conversion]

### clang-tidy by check

| check | before | after |
| --- | ---: | ---: |
| cppcoreguidelines-avoid-magic-numbers | 4 | 4 |
| cppcoreguidelines-prefer-member-initializer | 4 | 0 |
| google-build-using-namespace | 1 | 1 |
| modernize-use-using | 2 | 0 |
| cppcoreguidelines-pro-type-member-init | 2 | 0 |
| modernize-use-nodiscard | 1 | 0 |
| cppcoreguidelines-special-member-functions | 1 | 0 |
| cppcoreguidelines-narrowing-conversions | 1 | 0 |

### doxygen by category

| category | before | after |
| --- | ---: | ---: |
| config | 2 | 2 |
| incomplete | 4 | 0 |
| undocumented | 6 | 0 |

## What changed, by pass

**ImageStatistics**, an image's pixel count, percentiles, mean and standard deviation, and their sum and average
over several images. Moved from src/ to engine/ in pass D, as decided.

- **Gate** (`9f5d0b3`): IS1 and IS2 fixed; the move to engine/; `initNULL()` gone, the operators returning the
  object.
- **Tests** (`4838c7f`), 8:
  - an empty default, construction and copies;
  - a sum, an average with the count truncated;
  - `toString()`'s columns spelled out, `dump()`'s lines.
  IS1 and IS2 were skipped by id, each failing un-skipped.
- **Fixes:**
  - IS1 (`9e1b8a9`): `+=` adds the standard deviations; it added the other's mean;
  - IS2 (`57d23df`): `dump()` restores `cout`'s flags.
- **A** (`505ac94`):
  - default member initializers, the compiler's copies;
  - `initNULL()` gone; footpointData.cpp's five calls are assignments.
- **C** (`2578de4`):
  - the operators return the object, the percentiles by const reference;
  - the parameters named apart from the members;
  - `[[nodiscard]]`, the count's truncation an explicit cast.
- **D** (`258bff0`):
  - to engine/imageStatistics.{h,cpp}: hcImageFITS.h no longer includes src/;
  - footpointData.h, the test, the Makefile rule and the map's module list follow;
  - the duplicate typedef and a commented-out line gone.
- **E** (`5b15e64`): the file, the class, every member.
- **F** (`fe44959`): the value type and the operators' return types as `static_assert`s; an average in one
  expression.

## API changes and the call sites updated

- **The header's path** is `engine/imageStatistics.h`: engine/hcImageFITS.h, src/footpointData.h, the test.
- **`initNULL()` gone:** src/footpointData.cpp's five calls are `= ImageStatistics()`.
- **The operators** return `ImageStatistics &`; the constructor takes `const percentiles &`.

## Behaviour changes (each one deliberate)

- **IS1:** a sum adds the standard deviations. pfssSolution's average over 50 random footpoint sets now has the
  mean of their deviations, not of their means. Footpoint files written after the fix carry it; those written
  before keep theirs.
- **IS2:** `dump()` leaves `cout`'s alignment as it found it.

## Deliberately left, with reason

- **S09, the public figures:** a value type with no invariant among its four figures, documented.
- **The truncated count of an average:** a count; the runs averaged take the same number of pixels.
- **`percentiles`' `+=` and `/=` return `void`:** engine/hcTools', a done unit; the class's own operators don't
  depend on it.
- **clang-tidy, 5:** the magic numbers of `toString()`'s widths and `dump()`'s columns.

## Verification

- full build: `make -j16`, 0 errors; the pair 0 warnings with the strict set (5 before); doxygen 0 but config.
- tests: test_imageStatistics 9, test_hcImageFITS 41; `make check` 68 of 68 binaries, 1391
  tests; `make check-asan` 68 of 68, 1381, no report.
- `tools/genmakedeps.py --check`: up to date.

## Commits

- plan and gate `9f5d0b3` · tests `4838c7f` · IS1 `9e1b8a9` · IS2 `57d23df`
- passes: A `505ac94` · C `2578de4` · D `258bff0` · E `5b15e64` · F `fe44959`
