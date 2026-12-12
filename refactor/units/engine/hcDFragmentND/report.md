# Refactored: engine/hcDFragmentND

## engine/hcDFragmentND — before → after

| | before | after |
| --- | ---: | ---: |
| audit score | 41 | 17 |
| high / medium / low | 2 / 6 / 19 | 1 / 3 / 6 |
| public members documented | 8 / 28 | 28 / 28 |
| compiler warnings (target files) | 30 | 0 |
| compiler warnings (other headers) | 0 | 0 |
| clang-tidy diagnostics | 51 | 20 |
| doxygen warnings | 29 | 2 |
| tests referencing the unit | 0 | 1 |

before: 2026-09-28T23:53:41 @ 05107f0
after: 2026-09-29T00:51:21 @ 9efee2d (dirty tree: 7 files)

### Audit findings by id

| id | before | after |
| --- | ---: | ---: |
| C01 | 1 | 1 |
| C02 | 0 | 1 |
| C03 | 1 | 1 |
| C05 | 1 | 1 |
| D01 | 2 | 0 |
| D02 | 0 | 1 |
| D04 | 1 | 0 |
| L04 | 1 | 0 |
| L05 | 1 | 0 |
| L06 | 7 | 0 |
| M01 | 1 | 1 |
| M02 | 1 | 1 |
| M04 | 1 | 0 |
| M05 | 1 | 0 |
| M08 | 1 | 1 |
| S01 | 1 | 0 |
| S04 | 2 | 0 |
| S07 | 1 | 1 |
| S08 | 1 | 0 |
| S09 | 1 | 1 |
| T01 | 1 | 0 |

### Compiler warnings in the target files: 12 fixed, 0 new, 0 unchanged

**fixed**
- `engine/hcDFragmentND.h:80` declaration of ‘numIndices’ shadows a member of ‘hcDFragmentND<dim, vboDim>’ [-Wshadow]
- `engine/hcDFragmentND.h:80` declaration of ‘numVertices’ shadows a member of ‘hcDFragmentND<dim, vboDim>’ [-Wshadow]
- `engine/hcDFragmentND.h:271` use of old-style cast to ‘void*’ [-Wold-style-cast]
- `engine/hcDFragmentND.h:270` conversion to ‘GLsizei’ {aka ‘int’} from ‘uint’ {aka ‘unsigned int’} may change the sign of the result [-Wsign-conversion]
- `engine/hcDFragmentND.h:408` use of old-style cast to ‘uint’ {aka ‘unsigned int’} [-Wold-style-cast]
- `engine/hcDFragmentND.h:501` use of old-style cast to ‘long unsigned int’ [-Wold-style-cast]
- `engine/hcDFragmentND.h:415` conversion to ‘GLsizeiptr’ {aka ‘long int’} from ‘long unsigned int’ may change the sign of the result [-Wsign-conversion]
- `engine/hcDFragmentND.h:311` unused parameter ‘vbo_data’ [-Wunused-parameter]
- `engine/hcDFragmentND.h:311` unused parameter ‘ibo_data’ [-Wunused-parameter]
- `engine/hcDFragmentND.h:311` unused parameter ‘numVert’ [-Wunused-parameter]
- `engine/hcDFragmentND.h:311` unused parameter ‘numInd’ [-Wunused-parameter]
- `engine/hcDFragmentND.h:311` unused parameter ‘draw’ [-Wunused-parameter]

### clang-tidy by check

| check | before | after |
| --- | ---: | ---: |
| cppcoreguidelines-avoid-magic-numbers | 18 | 6 |
| cppcoreguidelines-owning-memory | 4 | 4 |
| cppcoreguidelines-narrowing-conversions | 6 | 0 |
| misc-unused-parameters | 5 | 0 |
| misc-const-correctness | 0 | 5 |
| modernize-use-nullptr | 5 | 0 |
| cppcoreguidelines-pro-type-cstyle-cast | 4 | 0 |
| cppcoreguidelines-pro-type-member-init | 3 | 0 |
| cppcoreguidelines-prefer-member-initializer | 0 | 3 |
| bugprone-implicit-widening-of-multiplication-result | 2 | 0 |
| cppcoreguidelines-special-member-functions | 1 | 1 |
| performance-no-int-to-ptr | 0 | 1 |
| cert-err33-c | 1 | 0 |
| readability-non-const-parameter | 1 | 0 |
| readability-inconsistent-declaration-parameter-name | 1 | 0 |

### doxygen by category

| category | before | after |
| --- | ---: | ---: |
| config | 2 | 2 |
| incomplete | 1 | 0 |
| undocumented | 26 | 0 |

## What changed, by pass

One class template, `hcDFragmentND<dim, vboDim>` (2D, 3D, 4D): a mesh of vertices and indices and, in 2D and 3D, its
vertex array and buffers on the GPU — the base of every fragment.

- **tests** — 9 characterization tests in the headless GL context, every buffer read back from the GPU: fragments
  of each dimension made from adopted arrays, no vertices, copies and assignment with GL objects of their own,
  clearing, the copying `createFragment`, `dump()`; FN1 skipped (`b65d416`).
- **fixes** — FN2 (`146272a`): the vertices are held, made and freed as the dimension's own type
  (`hcFragmentVertex<dim>`, the alias `Vertex`), not through the base — both creators take it, the 19 callers
  unchanged; the raw arrays stay, as decided. FN1 (`1a424ff`): `setColor` colours every vertex, every dimension,
  as decided.
- **A structure** — default member initializers for `initNULL()`; `numFloatsPerVertex` `static constexpr`; a copy
  constructor that constructs, copy-and-swap assignment, `noexcept` moves over the arrays and the GL objects; one
  `removeFromGPU` for all dimensions; **the explicit instantiation definitions removed** — every includer compiled
  every member of all three (460 of the full build's 816 warnings were one of them) and they broke the
  one-definition rule (`ea75a5a`).
- **B memory** — decided otherwise: the raw arrays stay (the storage write-up).
- **C const** — the vertex-array offsets as `slotOffset(slot)` and `stride()` instead of `(void*)8`…; parameters
  that shadowed members renamed; the stubs' unused parameters unnamed; no casts of values to their own type;
  `dump()` prints `this` through `%p` (`15b5514`). 30 warnings → 0 (with all three dimensions instantiated and the
  strict set).
- **D cleanup** — errors through `PRINTERR`; a stray `fflush`, two blocks of commented-out skeletal code, a
  mid-file `<iostream>` and a dead dimension check gone; the misleading "probably not necessary" markers replaced by
  what the binding does; the global `glLineWidth` marked for the scenes (`9c6772f`).
- **E docs** — `\file`, the vertex-type trait, the class (ownership, GL context, dimensions, the open storage
  question) and every member, the specialisations included (`b7c0c56`). doxygen 29 → 0.
- **F tests** — moves, the static contract, and the fact behind the storage write-up: the vertex array holds byte
  for byte what `vbo_GPU_data` is made of (`b008195`). 11 tests.
- **the storage write-up** — `storage-proposal.pdf` (two pages, as asked; source `storage-proposal.tex`).
- **residue** — the array sizes computed in `std::size_t`; `init()`'s parameter names the same in declaration and
  definition; the copying `createFragment` takes `const` arrays; why the copy constructor assigns after `init()`
  (`9efee2d`).

## API changes and the call sites updated

- `createFragmentByArrayTF` and `createFragment` take the dimension's own vertex type; `vbo_frag_data` is of that
  type. The 19 callers passed it already; `hcDObjectND::appendFragment(vertices, …)` (no caller) takes it too.
- `initNULL()` removed (no outside use); moves added; assignment by value.
- `numFloatsPerVertex` is `static constexpr` (no outside use).
- `setColor` does what it says (no caller).

## Behaviour changes (each one deliberate)

- FN1, FN2 (decided).
- `removeFromGPU` in 4D reports "not on the GPU" instead of "not supported" (it has never had GL objects; nothing
  calls it there).
- Messages through `PRINTERR`, on stderr.

## Deliberately left, with reason

- **M01/M02/M08, the raw arrays and the GPU copy** — decided: open for a later pass (BUGS.md, the write-up).
- **S07** — `init()`/`clear()` stay public: the derived fragments call them.
- **C01** — `pushToGPU` writes the fragment's GPU buffers: logically not const.
- **C02/special-member-functions** — copy-and-swap takes its argument by value on purpose.
- **C03** — the 2D/4D `createFragment` stub and the generic `initGL` use no state: they only report.
- **`glLineWidth` in the 2D `initGL`** — global state, recorded for the scene units.
- **clang-tidy 20** — `avoid-magic-numbers` 6 (the specialisations' `<2, 5>`, `<3, 9>`, `<4, 7>` and the slots 5
  and 8: the layout itself), `misc-const-correctness` 5 (inside `PRINTERR`), `owning-memory` 4 (the arrays, decided),
  `prefer-member-initializer` 3 (the copy constructor: `init()` resets the transformation and the texture slot,
  so they are assigned after it, the draw options beside them — goes with the storage pass), `performance-no-int-to-ptr` 1 (`slotOffset`: GL
  takes offsets as pointers), special members 1 (copy-and-swap).

## Verification

- full build: `make -j all test`, 0 errors; the header at 0 warnings with all three dimensions instantiated
  (`-Wshadow -Wconversion -Wold-style-cast` … — compiled alone it instantiates nothing).
- tests: `make check` — 44 of 44 binaries passed (before the residue and after it); `test_hcDFragmentND` 11/11.
- sanitizers: `make check-asan` — 44 of 44 passed, no AddressSanitizer, LeakSanitizer or UBSan report; after the
  residue `test_hcDFragmentND` again under ASan/UBSan: 11/11, no report.
- frame time, scene 2 (`<perf>`, 60 s after a two-minute cool-down): median 156 fps, mean 155.4 — the
  158 before the level's first unit, within the 156–158 the A/B of hcVecVertexData measured for no change.
  Fragments are built at start-up; nothing of this unit runs per frame but the draw calls, unchanged.
- full-build warnings (`track.py build`, clean `make -j16`, at `9efee2d`): **816 → 356**; `engine/hcDFragmentND.h`
  460 → 0 — the stub `createFragment` every includer instantiated three times (`refactor/build/2026-09-29T005135`).
- doxygen: 0 (the two left are the Doxyfile's config notices).

## Commits

- tests `b65d416` · fixes FN2 `146272a` · FN1 `1a424ff`
- passes: A `ea75a5a` · C `15b5514` · D `9c6772f` · E `b7c0c56` · F `b008195` · residue `9efee2d`
