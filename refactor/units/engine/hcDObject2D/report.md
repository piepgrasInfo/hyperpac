# Refactored: engine/hcDObject2D

## engine/hcDObject2D — before → after

| | before | after |
| --- | ---: | ---: |
| audit score | 17 | 0 |
| high / medium / low | 1 / 4 / 4 | 0 / 0 / 0 |
| public members documented | 2 / 9 | 1 / 1 |
| compiler warnings (target files) | 0 | 0 |
| compiler warnings (other headers) | 0 | 0 |
| clang-tidy diagnostics | 16 | 3 |
| doxygen warnings | 9 | 2 |
| tests referencing the unit | 0 | 1 |

before: 2026-09-29T18:30:18 @ 156420f
after: 2026-09-29T18:52:23 @ af57bb6

### Audit findings by id

| id | before | after |
| --- | ---: | ---: |
| D01 | 1 | 0 |
| D04 | 1 | 0 |
| S01 | 2 | 0 |
| S02 | 1 | 0 |
| S06 | 1 | 0 |
| S07 | 1 | 0 |
| S09 | 1 | 0 |
| T01 | 1 | 0 |

### Compiler warnings in the target files: 0 fixed, 0 new, 0 unchanged

### clang-tidy by check

| check | before | after |
| --- | ---: | ---: |
| cppcoreguidelines-avoid-magic-numbers | 10 | 3 |
| cppcoreguidelines-explicit-virtual-functions,modernize-use-override | 2 | 0 |
| modernize-use-equals-default | 1 | 0 |
| google-explicit-constructor | 1 | 0 |
| cppcoreguidelines-special-member-functions | 1 | 0 |
| bugprone-derived-method-shadowing-base-method | 1 | 0 |

### doxygen by category

| category | before | after |
| --- | ---: | ---: |
| config | 2 | 2 |
| incomplete | 1 | 0 |
| undocumented | 6 | 0 |

## What changed, by pass

One class, `hcDObject2D`: hcDObjectND<2, 5> for the 2D fragments — scene 0's eleven objects, the overlays'
rectangles and frames. Live on every frame of scene 0 and of every overlay.

- **A structure** — `modelTransformation`, a public reference member aliasing the base's `TFmodel`, read by nobody
  outside the pair: gone. It had deleted the implicit assignment, which is why the copy constructor, assignment
  and empty destructor were written out: gone with it, rule of zero. The base's constructors inherited (the
  fragment one `explicit`), its `init()`s used instead of the forwarding ones; `dump() override`. Pass D's one
  line with it: a commented-out include (`6e24fae`). 89 → 37 lines; 45 with the docs of pass E.
- **B, C, D** — nothing else: no memory, no warnings, no dead code beyond what A removed.
- **E docs** — `\file` and the class: everything is hcDObjectND's, no data of its own, who holds the objects
  (`10884c6`). doxygen 9 → 0.
- **F tests** — an object held by the overlays' `hcSetStorage<hcDObject2D>` is owned by address and destroyed with
  its fragments; static_asserts: `explicit`, copies, virtual destructor, `sizeof` the base's (`af57bb6`).

## API changes and the call sites updated

None needed a change. `modelTransformation` removed (no user); `init()` and `init(hcDFragment2D &)` are the base's
— `application.cpp`'s `init(*(new hcDPoint2D(...)))` resolve to them; the fragment constructor `explicit`, and the
four construction sites (`overlay.cpp`) construct directly.

## Behaviour changes (each one deliberate)

- none.

## Deliberately left, with reason

- **hcScene2D's `static_cast<hcDObject2D *>`** of its base elements — the scene unit's; hcDObject2D has no data of
  its own now, so the cast reads nothing a base element lacks.
- **avoid-magic-numbers 3** — the `5` of `hcDObjectND<2, 5>`, the 2D vertex's floats.

## Verification

- full build: `make -j16 all test`, 0 errors; the pair at 0 warnings.
- tests: `make check` — 50 of 50 binaries passed; `test_hcDObject2D` 6/6.
- sanitizers: `make check-asan` — 50 of 50 passed, no report.
- doxygen: 0 (the two left are the Doxyfile's config notices).
- frame time: not measured — after the level (the user's decision, 2026-09-29).

## Commits

- tests `f3ad216` · A `6e24fae` · E `10884c6` · F `af57bb6`
