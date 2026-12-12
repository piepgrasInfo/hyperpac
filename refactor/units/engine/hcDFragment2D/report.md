# Refactored: engine/hcDFragment2D

## engine/hcDFragment2D — before → after

| | before | after |
| --- | ---: | ---: |
| audit score | 95 | 3 |
| high / medium / low | 1 / 32 / 26 | 0 / 1 / 1 |
| public members documented | 14 / 51 | 13 / 13 |
| compiler warnings (target files) | 114 | 0 |
| compiler warnings (other headers) | 1 | 1 |
| clang-tidy diagnostics | 457 | 73 |
| doxygen warnings | 53 | 2 |
| tests referencing the unit | 0 | 1 |

before: 2026-09-29T00:54:13 @ 14c20fe
after: 2026-09-29T02:38:49 @ 89d4e94 (dirty tree: 2 files)

### Audit findings by id

| id | before | after |
| --- | ---: | ---: |
| C01 | 1 | 0 |
| D01 | 9 | 0 |
| D04 | 1 | 0 |
| L04 | 1 | 0 |
| L06 | 1 | 0 |
| L09 | 1 | 0 |
| L13 | 1 | 0 |
| M02 | 1 | 1 |
| M05 | 1 | 0 |
| M08 | 1 | 0 |
| S01 | 14 | 0 |
| S02 | 7 | 0 |
| S06 | 7 | 1 |
| S07 | 6 | 0 |
| S08 | 3 | 0 |
| S09 | 3 | 0 |
| T01 | 1 | 0 |

### Compiler warnings in the target files: 26 fixed, 0 new, 0 unchanged

**fixed**
- `engine/hcDFragment2D.h:114` conversion from ‘double’ to ‘float’ changes value from ‘1.0e-2’ to ‘9.99999978e-3f’ [-Wfloat-conversion]
- `engine/hcDFragment2D.cpp:35` declaration of ‘numIndices’ shadows a member of ‘hcDFragment2D’ [-Wshadow]
- `engine/hcDFragment2D.cpp:35` declaration of ‘numVertices’ shadows a member of ‘hcDFragment2D’ [-Wshadow]
- `engine/hcDFragment2D.cpp:89` use of old-style cast to ‘class Vec2D*’ [-Wold-style-cast]
- `engine/hcDFragment2D.cpp:750` conversion from ‘double’ to ‘float’ may change value [-Wfloat-conversion]
- `engine/hcDFragment2D.cpp:179` declaration of ‘lambda_f’ shadows a member of ‘hcDLineSeg2D’ [-Wshadow]
- `engine/hcDFragment2D.cpp:179` declaration of ‘lambda_i’ shadows a member of ‘hcDLineSeg2D’ [-Wshadow]
- `engine/hcDFragment2D.cpp:262` declaration of ‘radius’ shadows a member of ‘hcDCircle2D’ [-Wshadow]
- `engine/hcDFragment2D.cpp:262` declaration of ‘pos’ shadows a member of ‘hcDCircle2D’ [-Wshadow]
- `engine/hcDFragment2D.cpp:248` base ‘hcCircleFlat<2>’ will be initialized after [-Wreorder]
- `engine/hcDFragment2D.cpp:425`   base ‘hcDFragment2D’ [-Wreorder]
- `engine/hcDFragment2D.cpp:423`   when initialized here [-Wreorder]
- `engine/hcDFragment2D.cpp:774` conversion from ‘int’ to ‘float’ may change value [-Wconversion]
- `engine/hcDFragment2D.cpp:774` conversion from ‘double’ to ‘uint’ {aka ‘unsigned int’} may change value [-Wfloat-conversion]
- `engine/hcDFragment2D.cpp:280` use of old-style cast to ‘float’ [-Wold-style-cast]
- `engine/hcDFragment2D.cpp:351` declaration of ‘height’ shadows a member of ‘hcDRectangle2D’ [-Wshadow]
- `engine/hcDFragment2D.cpp:351` declaration of ‘width’ shadows a member of ‘hcDRectangle2D’ [-Wshadow]
- `engine/hcDFragment2D.cpp:440` declaration of ‘borderWidth’ shadows a member of ‘hcDFrame2D’ [-Wshadow]
- `engine/hcDFragment2D.cpp:440` declaration of ‘height’ shadows a member of ‘hcDFrame2D’ [-Wshadow]
- `engine/hcDFragment2D.cpp:440` declaration of ‘width’ shadows a member of ‘hcDFrame2D’ [-Wshadow]
- `engine/hcDFragment2D.cpp:425` base ‘hcRectangleFlat’ will be initialized after [-Wreorder]
- `engine/hcDFragment2D.cpp:669` declaration of ‘numIndices’ shadows a member of ‘hcDHypLineSeg2D’ [-Wshadow]
- `engine/hcDFragment2D.cpp:669` declaration of ‘numVertices’ shadows a member of ‘hcDHypLineSeg2D’ [-Wshadow]
- `engine/hcDFragment2D.cpp:728` conversion from ‘uint’ {aka ‘unsigned int’} to ‘float’ may change value [-Wconversion]
- `engine/hcDFragment2D.cpp:745` use of old-style cast to ‘unsigned int’ [-Wold-style-cast]
- `engine/hcDFragment2D.cpp:745` useless cast to type ‘unsigned int’ [-Wuseless-cast]

### clang-tidy by check

| check | before | after |
| --- | ---: | ---: |
| cppcoreguidelines-avoid-magic-numbers | 265 | 53 |
| cppcoreguidelines-narrowing-conversions | 79 | 0 |
| cppcoreguidelines-owning-memory | 14 | 14 |
| misc-const-correctness | 25 | 0 |
| cppcoreguidelines-explicit-virtual-functions,modernize-use-override | 13 | 0 |
| modernize-use-equals-default | 10 | 0 |
| cppcoreguidelines-init-variables | 8 | 0 |
| google-explicit-constructor | 7 | 0 |
| cppcoreguidelines-special-member-functions | 7 | 0 |
| cppcoreguidelines-slicing | 6 | 0 |
| bugprone-derived-method-shadowing-base-method | 5 | 1 |
| modernize-avoid-c-arrays | 0 | 5 |
| modernize-use-auto | 5 | 0 |
| cppcoreguidelines-prefer-member-initializer | 5 | 0 |
| cppcoreguidelines-pro-type-member-init | 3 | 0 |
| performance-type-promotion-in-math-fn | 3 | 0 |
| readability-simplify-boolean-expr | 1 | 0 |
| readability-inconsistent-declaration-parameter-name | 1 | 0 |

### doxygen by category

| category | before | after |
| --- | ---: | ---: |
| config | 2 | 2 |
| incomplete | 7 | 0 |
| other | 6 | 0 |
| undocumented | 38 | 0 |

## What changed, by pass

Seven classes: `hcDFragment2D`, the base, and six shapes — a point's cross, a line segment, a circle, a rectangle,
a frame and a segment of a hyperbolic line in the Poincaré disc. Every one is live: scene 0 (`test2Dapp`) makes
all six at start-up and a point and two hyperbolic segments every frame; every overlay and menu makes a rectangle
and a frame.

- **tests** — 10 characterization tests in the headless GL context: every maker's vertices, indices, draw options
  and transformation, the buffers read back from the GPU; copies and assignment; each dump's class. The bugs'
  seven tests skipped (`b9ffd47`).
- **fixes**, as decided, each with its test shown failing first:
  F2D1 (`a8c78cb`) — the circle's centre and radius into its transformation (805 checks failed before);
  F2D2 (`6e28049`) — `segmentAngle()` caps `asin`'s argument at 1 (ASan: heap-buffer-overflow at `:284` and `:744`
  before; the characterization counts 3216 and 366 unchanged);
  F2D3 (`4457ade`) — the hyperbolic segment's transformation from the identity (the scale squared before), its ends
  0 and radius 0 when the points determine no line (the test hung before, on a count made of indeterminate floats);
  F2D4 (`5a20d08`) — the frame's assignment a copy, `dump()`'s label.
- **A structure** — rule of zero for all seven: forwarding copy constructors, assignments and empty destructors
  gone, so copies and `noexcept` moves are generated (`hcDPoint2D`'s copy constructor, declared and never defined,
  exists now); constructors construct — each public `init()`, called only by its constructor, a private
  `makeMesh()`; `explicit`; `lambda_i`, `lambda_f`, `borderWidth` and the hyperbolic helpers private, with
  defaults; `hcDFragment2D`'s default an empty fragment; the straight hyperbolic segment evaluates its line
  instead of making a whole `hcDLineSeg2D` — GL objects uploaded and deleted — for two points (`6bae352`).
- **B memory** — the six allocations `hcDFragment2D::init(n, m)` made for `createFragmentByArrayTF` to free at once,
  gone; the arc's transformation set after the upload, not saved and restored around it. The raw arrays stay: the
  storage decision (`a879a74`).
- **C const** — 83 warnings → 0: points in `hcFloat` reach the float vertices through `Vec<2, float>`; float
  literals; the rotations' rounding of x to float made visible; parameters no longer shadowing; 20 locals const
  (`88752dd`).
- **D cleanup** — the six unreachable `exit(1)` branches; the frame's 126 lines as a table of corners, the
  rectangle's likewise; `turn()` and `joinInOrder()` for the circle's and the arc's three hand-kept counters;
  `flatOptions()` for six copies of the draw options; the arc's second, no-op `orderLambda()`; commented-out code.
  Seven meshes checksummed bit for bit against pass C (`2a13fac`). 786 → 400 lines.
- **E docs** — `\file` (how the shapes are made and drawn, which keep their geometry in the vertices and which in
  `TFfrag`), every class and member (`30293ea`). doxygen 53 → 0.
- **F tests** — `hcDPoint2D` copies; moves take the mesh and the GL objects; the defaults are made; static_asserts:
  explicit, copyable, nothrow moves, a virtual destructor (`62dcbc9`). 20 tests.
- **residue** — `shortArcFirst` named as `hcHLineFlat::orderPhi` names it; `auto` where a cast names the type
  (`89d4e94`).

## API changes and the call sites updated

None outside the pair needed a change: the 16 construction sites (`engine/application.h` 9, `engine/application.cpp`
3, `engine/overlay.cpp` 4) construct directly, which `explicit` allows.
- The makers' `init(...)` private, as `makeMesh()`; `hcDFragment2D::init(n, m)` and the `(n, m)` constructor gone
  — no caller outside.
- `lambda_i`, `lambda_f`, `borderWidth`, `getHypLine2DArrays`, `orderLambda`, `detNumberOfSegments` private — no
  reader outside.
- One-value constructors `explicit`; `hcDPoint2D` has a default (the origin).

## Behaviour changes (each one deliberate)

- F2D1–F2D4, as decided.
- A default-constructed `hcDPoint2D` is its cross about the origin, uploaded; before, a point without a mesh (one
  zero vertex, not uploaded). No caller default-constructs one.
- `hcDFragment2D`'s default is empty instead of one zero vertex and one index, not uploaded — every maker replaced
  them.
- The straight hyperbolic segment no longer makes and deletes a temporary fragment's GL objects: the same vertices.

## Deliberately left, with reason

- **M02/M08, the makers' `new[]` arrays and `getHypLine2DArrays`' out-parameters** — the storage decision
  (hcDFragmentND, BUGS.md, `storage-proposal.pdf`): they go with it.
- **The arc's `TFfrag.scale(radius)`**, which puts the radius into the homogeneous entry too — found in
  verification, latent (BUGS.md); fixing it changes what an instanced arc draws: to decide.
- **`glLineWidth`** in hcDFragmentND's 2D `initGL` — for the scenes.
- **S06** — `hcDFragment2D::dump()` is `virtual` without `override`: it is the first virtual `dump()` of the
  hierarchy (hcDFragmentND's is not virtual); the shapes' override it.
- **`hcDLineSeg2D::dump()`** labels its line's point and direction "v1" and "v2" — debug output, left as it is.
- **clang-tidy 73** — `avoid-magic-numbers` 53 (the shapes' own colours, corners and indices), `owning-memory` 14
  (the arrays, decided), `avoid-c-arrays` 5 (local constant tables, indexed within their bounds),
  `derived-method-shadowing-base-method` 1 (`hcDFragment2D::dump()` prints its name, then the base's).

## Verification

- full build: `make -j16 all test`, 0 errors; the pair at 0 warnings with the project's flags and the strict set
  (`-Wshadow -Wconversion -Wold-style-cast` …). The one warning in another header is `engine/math/hcLine.h:222`.
- tests: `make check` — 45 of 45 binaries passed; `test_hcDFragment2D` 20/20.
- sanitizers: `make check-asan` — 45 of 45 passed, no AddressSanitizer, LeakSanitizer or UBSan report.
- bit for bit: the vertices, indices and transformation of seven meshes (two circles, two arcs, a diameter, a
  point, a frame) checksummed identical before and after pass D; the tests pin the fixed-size makers' vertices
  exactly.
- frame time (`<perf>`, 60 s after a two-minute cool-down, medians):
  - scene 0, which makes a point and two hyperbolic segments every frame: 1010 fps before, 1054 after (a wide
    spread, 695–1376: no loss);
  - scene 2: 154 once, below the level's earlier runs, so measured again against `14c20fe`, alternately:
    155 and 155 before, 155 and 156 after — no change. (The measuring script itself had two faults, found here
    and fixed: an A/B's old tree ran without its data, and after a scene-0 run the next build kept the scene-0
    object. `<perf>/ab.sh`, `work.sh`.)
- doxygen: 0 (the two left are the Doxyfile's config notices).

## Commits

- tests `b9ffd47` · fixes F2D1 `a8c78cb` · F2D2 `6e28049` · F2D3 `4457ade` · F2D4 `5a20d08`
- passes: A `6bae352` · B `a879a74` · C `88752dd` · D `2a13fac` · E `30293ea` · F `62dcbc9` · residue `89d4e94`
