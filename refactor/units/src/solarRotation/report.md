# Refactored: src/solarRotation

## src/solarRotation — before → after

| | before | after |
| --- | ---: | ---: |
| audit score | 1 | 0 |
| high / medium / low | 0 / 0 / 1 | 0 / 0 / 0 |
| public members documented | 0 / 0 | 0 / 0 |
| compiler warnings (target files) | 3 | 0 |
| compiler warnings (other headers) | 0 | 0 |
| clang-tidy diagnostics | 5 | 5 |
| doxygen warnings | 3 | 2 |
| tests referencing the unit | 2 | 2 |

before: 2026-09-27T19:07:32 @ 807e20d (dirty tree: 3 files)
after: 2026-09-27T19:10:55 @ d76b5cd (dirty tree: 3 files)

### Audit findings by id

| id | before | after |
| --- | ---: | ---: |
| L01 | 1 | 1 |
| M05 | 1 | 0 |

### Compiler warnings in the target files: 2 fixed, 0 new, 0 unchanged

**fixed**
- `src/solarRotation.cpp:61` use of old-style cast to ‘double’ [-Wold-style-cast]
- `src/solarRotation.cpp:61` useless cast to type ‘double’ [-Wuseless-cast]

### clang-tidy by check

| check | before | after |
| --- | ---: | ---: |
| modernize-return-braced-init-list | 2 | 2 |
| misc-const-correctness | 2 | 2 |
| google-build-using-namespace | 1 | 1 |

### doxygen by category

| category | before | after |
| --- | ---: | ---: |
| config | 2 | 2 |
| markup | 1 | 0 |

## What changed, by pass

- **A structure** — nothing: four free functions, no classes.
- **B memory** — nothing: no owned memory.
- **C const** — `parkerBackmapHGC_s` lost two casts that converted `hcFloat` to `hcFloat`
  (`cpp:61`); the pair compiles without a warning on the strict set (`adb6ee6`).
- **D cleanup** — `<iostream>` out (unused: `PRINTERR` brings its own through `engine/hcTools.h`),
  `<string>` in for `to_string` (`da8fb6b`).
- **E docs** — `\ref solarSiderealRotSpeed` became `\c`: the constant is in `engine/hcConstants.h`, which
  the unit's doxygen run does not read, and the sentence names the file (`d76b5cd`). Everything else was
  documented when the unit was split out of hcTools.
- **F tests** — nothing new: the eight tests of `tests/test_solarRotation.cpp` (one of them the HAE pair,
  built under `GUI`) cover every function, and no pass changed a contract.

## API changes and the call sites updated

- none. `src/XuBorovskyCompare.cpp:1089` and the tests are untouched.

## Behaviour changes (each one deliberate)

- none.

## Deliberately left, with reason

- `using namespace std` in the source (L01, tidy `google-build-using-namespace`): the project allows it in
  a `.cpp` (NOTES.md, conventions).
- `return Vec3D(0.0, 0.0, 0.0)` twice (tidy `modernize-return-braced-init-list`): it names the sentinel
  the documentation promises; `return {}` would hide it.
- `misc-const-correctness` twice: inside the `PRINTERR` macro, as in every unit.
- `engine/hcConstants.h:38` still says `solarDiffRotSpeed()` is in `engine/hcTools.cpp`; it has been here
  since the split. A neighbour's comment, left for the next edit of hcConstants (NOTES.md).

## Verification

- full build: `make -j all`, 0 errors; the pair at 0 warnings on `tu.py check --werror`.
- tests: `make check` — 32 binaries, all passed; `test_solarRotation` 8/8.
- sanitizers: `test_solarRotation_asan` 8/8 before the first edit, clean.
- doxygen: 0 for the pair (the two left are the project Doxyfile's config notices).
- `tools/genmakedeps.py --check`: up to date.

## Commits

- `432e6ba` plan · `adb6ee6` pass C · `da8fb6b` pass D · `d76b5cd` pass E
