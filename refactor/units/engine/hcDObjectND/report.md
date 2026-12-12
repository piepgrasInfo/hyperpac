# Refactored: engine/hcDObjectND

## engine/hcDObjectND — before → after

| | before | after |
| --- | ---: | ---: |
| audit score | 32 | 11 |
| high / medium / low | 1 / 7 / 13 | 0 / 4 / 3 |
| public members documented | 16 / 23 | 22 / 22 |
| compiler warnings (target files) | 6 | 0 |
| compiler warnings (other headers) | 0 | 0 |
| clang-tidy diagnostics | 48 | 7 |
| doxygen warnings | 23 | 2 |
| tests referencing the unit | 0 | 1 |

before: 2026-09-29T10:05:19 @ 4ef7a6b
after: 2026-09-29T11:58:16 @ c5614a8 (dirty tree: 1 files)

### Audit findings by id

| id | before | after |
| --- | ---: | ---: |
| C01 | 1 | 1 |
| C05 | 1 | 0 |
| D01 | 1 | 0 |
| D02 | 1 | 0 |
| D04 | 1 | 0 |
| L03 | 1 | 0 |
| L04 | 1 | 0 |
| L06 | 2 | 0 |
| L08 | 1 | 0 |
| M02 | 1 | 1 |
| M04 | 1 | 0 |
| M05 | 1 | 0 |
| M08 | 1 | 1 |
| S01 | 1 | 1 |
| S02 | 1 | 0 |
| S06 | 1 | 1 |
| S07 | 1 | 1 |
| S08 | 1 | 0 |
| S09 | 1 | 1 |
| T01 | 1 | 0 |

### Compiler warnings in the target files: 2 fixed, 0 new, 0 unchanged

**fixed**
- `engine/hcDObjectND.h:106` use of old-style cast to ‘int’ [-Wold-style-cast]
- `engine/hcDObjectND.h:290` conversion to ‘uint’ {aka ‘unsigned int’} from ‘int’ may change the sign of the result [-Wsign-conversion]

### clang-tidy by check

| check | before | after |
| --- | ---: | ---: |
| cppcoreguidelines-owning-memory | 16 | 2 |
| cppcoreguidelines-avoid-magic-numbers | 11 | 1 |
| modernize-use-auto | 4 | 0 |
| misc-const-correctness | 1 | 3 |
| cppcoreguidelines-prefer-member-initializer | 4 | 0 |
| cppcoreguidelines-special-member-functions | 1 | 1 |
| cppcoreguidelines-pro-type-member-init | 2 | 0 |
| modernize-use-nullptr | 2 | 0 |
| google-explicit-constructor | 1 | 0 |
| cppcoreguidelines-explicit-virtual-functions,modernize-use-override | 1 | 0 |
| readability-inconsistent-declaration-parameter-name | 1 | 0 |
| modernize-deprecated-headers | 1 | 0 |
| cert-err33-c | 1 | 0 |
| modernize-use-nodiscard | 1 | 0 |
| modernize-use-using | 1 | 0 |

### doxygen by category

| category | before | after |
| --- | ---: | ---: |
| config | 2 | 2 |
| incomplete | 15 | 0 |
| undocumented | 6 | 0 |

## What changed, by pass

One class template, `hcDObjectND<dim, vboDim>` — a drawable object: the fragments it owns, the textures they are
coloured by, its model transformation and its place in a scene; the base of hcDObject2D, 3D, 4D, and so of every
drawn thing — and the unit n-cube helpers of the same header, which make hcDFragment3D's cube and hcDFragment4D's
hypercube.

- **tests** — 15 characterization tests, twelve in the headless GL context: the default object; one made from a
  fragment (taken over, its colour made a texture); `init()`; the appends — handed over, copied with or without
  their texture, made from vertices; removal; copies and assignment (fragments and textures of their own, no
  scene; their fragments sliced to the base, pinned with `typeid`); `dump()`; the n-cubes, the cube's 36 indices
  listed by hand. OB1 and OB2 skipped (`8cd3642`). gdb at start-up: three copy constructions, none assigned.
- **fixes**, as decided, each test shown failing first: OB1 (`3e4501e`) — a copy as visible as its original;
  OB2 (`73850e4`) — vertices outside 3D append nothing, -1.
- **A structure** — default member initializers for `initNULL()`; the default constructor defaulted; the destructor
  gone (hcSetStorage's clears); the copy operations kept, written once — a copy claims no scene; no moves while
  hcSetStorage's leave a set that crashes when destroyed; `explicit` for the constructor that takes a fragment over;
  `init()` and `init(fragment)` through `init(16)`; **the explicit instantiation definitions removed**, as in
  hcDFragmentND (`1f1a95f`).
- **B memory** — the n-cube said directly: vertex i's coordinate k is bit k of i, not a recursion with a temporary
  array per level and `pow(2, …)` in every loop condition; the neighbours `i ^ (1 << k)`, not `i ± 2^k` in
  `hcFloat`; `createSimpleNCube_new` fills its arrays through `createSimpleNCube`; `numberOf1sEven` is
  `std::popcount`; dim ≥ 2 asserted — the faces are triangles, which settles the dim-1 "Todo: correct?"
  (`8f0e298`).
- **C const** — the texture slot's sign; `[[nodiscard]]` (`199431b`). With all three dimensions instantiated and the
  strict set: 6 → 0 warnings.
- **D cleanup** — messages through `PRINTERR`, the misleading "no more free slots" (under an old class name) saying
  what happens instead; the TODO turned into the fact it hinted at; the stray `fflush`; `using` for the typedef;
  `negotiator.h` no longer included (`4dc786e`).
- **E docs** — `\file`, the class (ownership, GL context, the scene's use of the public data, copies and slicing,
  no moves), every member, the n-cube helpers (`d930644`). doxygen 23 → 0.
- **F tests** — a move copies, pinned to flip with hcSet's fix; every dimension instantiates where used;
  static_asserts: explicit, copyable, a virtual destructor (`974da2b`). 19 tests.
- **residue** — the appended fragments made with `std::make_unique` and released to the set that takes them over;
  `defaultSlots` for the 16 (`c5614a8`).

## API changes and the call sites updated

None needed a change outside the pair: the three derived constructors construct directly, which `explicit` allows.
- `initNULL()` removed (private); the destructor implicit (still virtual, hcSetStorage's).
- `createSimpleNCubeVertices` returns nothing instead of a constant 1 — no caller outside the header.
- `hcDObjectND.h` no longer includes `negotiator.h`: the whole build and every test build without it.
- `defaultSlots` added.

## Behaviour changes (each one deliberate)

- OB1, OB2, as decided.
- Messages on stderr through `PRINTERR`, worded for what happens.
- `createSimpleNCube*<1>` no longer compiles (dim ≥ 2 asserted): nothing instantiates it; its indices were two
  unwritten values.

## Deliberately left, with reason

- **Moves** — none, while hcSetStorage's defaulted moves leave a moved-from set that crashes when destroyed
  (BUGS.md, hcSet, open: two written moves there). `std::move` copies meanwhile; the test pins it and flips with
  that fix.
- **Copies slice the fragments** — hcSetStorage copies the element type; the mesh is in the base, so drawing is
  unaffected; hcDObject3D's downcast of them is open for that unit (BUGS.md).
- **`createSimpleNCube_new`'s `new[]`** — hcDFragment4D adopts the arrays: the storage decision.
- **clang-tidy 7** (all three dimensions instantiated) — `special-member-functions` 1 (copies without moves, above),
  `owning-memory` 2 (the n-cube's arrays), `misc-const-correctness` 3 (inside `PRINTERR`), `avoid-magic-numbers` 1
  (the unit cube's 0.5).
- **Audit 11** — S01 (copies without moves, above); S07 (`init()` stays public: the derived objects and `DGrid`
  empty and refill live objects with it); S09 (the public data are the scenes' and the derived objects', documented);
  S06 (`update()` and `dump()` are the first virtual ones: hcSet declares neither); M02 (the n-cube's arrays, the
  storage decision); M08 (the parked `appendFragment(vertices, indices, …)` takes arrays as `createFragment` does);
  C01 (the `appendFragment`s change the object — dismissed).

## Verification

- full build: `make -j16 all test`, 0 errors. Warnings: the header instantiates nothing by itself since pass A, so
  it is checked through a scratch translation unit that instantiates all three dimensions and both n-cube makers,
  with the project's flags and the strict set (`-Wshadow -Wconversion -Wsign-conversion -Wold-style-cast` …):
  6 → 0.
- tests: `make check` — 46 of 46 binaries passed; `test_hcDObjectND` 19/19.
- sanitizers: `make check-asan` — 46 of 46 passed, no AddressSanitizer, LeakSanitizer or UBSan report.
- frame time (`<perf>`, medians of 60 s after a two-minute cool-down). The machine was no longer idle —
  an IDE, a browser, a mail client and another CLI running, 8 GB in swap — so each scene was measured against the
  state before the unit (`4ef7a6b`), alternately:
  - scene 2: 143 and 142 fps before, 144 and 153 after (the quiet machine's 155 an hour earlier, for both);
  - scene 0: 979 and 1050 before, 975 and 1030 after.
  No change: nothing of the unit runs per frame but reading the flags.
- doxygen: 0 (the two left are the Doxyfile's config notices).

## Commits

- tests `8cd3642` · fixes OB1 `3e4501e` · OB2 `73850e4`
- passes: A `1f1a95f` · B `8f0e298` · C `199431b` · D `4dc786e` · E `d930644` · F `974da2b` · residue `c5614a8`
