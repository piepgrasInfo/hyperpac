# Refactored: engine/hcDObject4D

## engine/hcDObject4D — before → after

| | before | after |
| --- | ---: | ---: |
| audit score | 15 | 0 |
| high / medium / low | 1 / 3 / 4 | 0 / 0 / 0 |
| public members documented | 2 / 7 | 1 / 1 |
| compiler warnings (target files) | 0 | 0 |
| compiler warnings (other headers) | 0 | 0 |
| clang-tidy diagnostics | 13 | 3 |
| doxygen warnings | 7 | 2 |
| tests referencing the unit | 0 | 1 |

before: 2026-10-01T10:08:26 @ 76bc6e0
after: 2026-10-01T10:23:43 @ bf5eb22

### Audit findings by id

| id | before | after |
| --- | ---: | ---: |
| D01 | 1 | 0 |
| D04 | 1 | 0 |
| L03 | 1 | 0 |
| S01 | 2 | 0 |
| S06 | 1 | 0 |
| S07 | 1 | 0 |
| T01 | 1 | 0 |

### Compiler warnings in the target files: 0 fixed, 0 new, 0 unchanged

### clang-tidy by check

| check | before | after |
| --- | ---: | ---: |
| cppcoreguidelines-avoid-magic-numbers | 6 | 3 |
| modernize-use-equals-default | 2 | 0 |
| cppcoreguidelines-explicit-virtual-functions,modernize-use-override | 2 | 0 |
| cppcoreguidelines-special-member-functions | 1 | 0 |
| bugprone-derived-method-shadowing-base-method | 1 | 0 |
| modernize-deprecated-headers | 1 | 0 |

### doxygen by category

| category | before | after |
| --- | ---: | ---: |
| config | 2 | 2 |
| incomplete | 1 | 0 |
| undocumented | 4 | 0 |

## What changed, by pass

One class, `hcDObject4D`: hcDObjectND<4, 7> for 4D fragments. Parked — nothing uses it; refactored as decided at
hcDObject3D's gate (2026-09-29), as hcDObject2D was.

- **A structure** — the forwarding copy constructor, assignment and empty destructor, the default constructor's
  `loadIdentity()` on the base's identity and the `init()`s repeating the base's: gone, rule of zero; the base's
  constructors inherited (which adds an explicit one from a fragment); `dump() override`; `<cstdio>` (`4bef49a`).
  62 → 26 lines.
- **E docs** — `\file` and the class: all hcDObjectND's, no data of its own, parked (`fb6e125`). doxygen 7 → 0.
- **F tests** — made from a fragment; static_asserts: explicit, copies, virtual destructor, `sizeof` the base's
  (`bf5eb22`). 5 tests.

## API changes and the call sites updated

None: no caller. `init()` and `init(hcDFragment4D &)` are the base's; a constructor from a fragment is added.

## Behaviour changes (each one deliberate)

- none.

## Deliberately left, with reason

- **avoid-magic-numbers 3** — the `7` of `hcDObjectND<4, 7>`, the 4D vertex's floats.

## Verification

- full build: `make -j16 all test`, 0 errors; the pair at 0 warnings.
- tests: `make check` — 52 of 52 binaries; `test_hcDObject4D` 5/5.
- sanitizers: `make check-asan` — 52 of 52 passed, no report.
- doxygen: 0 (the two left are the Doxyfile's config notices).
- frame time: not measured — after the level; and nothing draws it.

## Commits

- tests `cd4d883` · A `4bef49a` · E `fb6e125` · F `bf5eb22`
