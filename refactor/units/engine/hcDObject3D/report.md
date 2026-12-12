# Refactored: engine/hcDObject3D

## engine/hcDObject3D — before → after

| | before | after |
| --- | ---: | ---: |
| audit score | 89 | 31 |
| high / medium / low | 2 / 20 / 39 | 1 / 7 / 12 |
| public members documented | 24 / 67 | 55 / 55 |
| compiler warnings (target files) | 43 | 0 |
| compiler warnings (other headers) | 3 | 3 |
| clang-tidy diagnostics | 233 | 74 |
| doxygen warnings | 61 | 2 |
| tests referencing the unit | 1 | 2 |

before: 2026-09-29T18:52:53 @ b60cfd2
after: 2026-10-01T10:07:04 @ f474f2c (dirty tree: 3 files)

### Audit findings by id

| id | before | after |
| --- | ---: | ---: |
| C01 | 3 | 1 |
| C05 | 3 | 3 |
| D01 | 3 | 0 |
| D02 | 1 | 0 |
| D04 | 1 | 0 |
| L02 | 1 | 0 |
| L03 | 1 | 0 |
| L04 | 1 | 1 |
| L05 | 5 | 0 |
| L06 | 13 | 0 |
| L09 | 1 | 0 |
| L13 | 1 | 0 |
| M01 | 2 | 1 |
| M02 | 1 | 1 |
| M03 | 4 | 0 |
| M04 | 1 | 0 |
| M07 | 1 | 0 |
| M08 | 1 | 1 |
| S01 | 3 | 3 |
| S02 | 1 | 0 |
| S04 | 4 | 3 |
| S05 | 0 | 1 |
| S06 | 1 | 0 |
| S07 | 3 | 2 |
| S08 | 2 | 0 |
| S09 | 3 | 3 |

### Compiler warnings in the target files: 23 fixed, 0 new, 0 unchanged

**fixed**
- `engine/hcDObject3D.h:18` ‘hcDObject3D::globalInverseTransformation’ will be initialized after [-Wreorder]
- `engine/hcDObject3D.h:17`   ‘MatrixNxN<4, float>& hcDObject3D::TFmodel’ [-Wreorder]
- `engine/hcDObject3D.cpp:28`   when initialized here [-Wreorder]
- `engine/hcDObject3D.cpp:85` enumerated and non-enumerated type in conditional expression [-Wextra]
- `engine/hcDObject3D.cpp:120` unused variable ‘key’ [-Wunused-variable]
- `engine/hcDObject3D.cpp:122` unused variable ‘numValues’ [-Wunused-variable]
- `engine/hcDObject3D.cpp:123` unused variable ‘data’ [-Wunused-variable]
- `engine/hcDObject3D.cpp:300` use of old-style cast to ‘class hcAnimation**’ [-Wold-style-cast]
- `engine/hcDObject3D.cpp:312` variable ‘numVert’ set but not used [-Wunused-but-set-variable=]
- `engine/hcDObject3D.cpp:313` variable ‘numInd’ set but not used [-Wunused-but-set-variable=]
- `engine/hcDObject3D.cpp:492` conversion from ‘double’ to ‘float’ may change value [-Wfloat-conversion]
- `engine/hcDObject3D.cpp:516` unknown escape sequence: ‘\(’ 
- `engine/hcDObject3D.cpp:684` declaration of ‘compound’ shadows a member of ‘hcDCompoundFragment3D’ [-Wshadow]
- `engine/hcDObject3D.cpp:670` declaration of ‘object’ shadows a member of ‘hcDCompoundFragment3D’ [-Wshadow]
- `engine/hcDObject3D.cpp:814` conversion to ‘uint’ {aka ‘unsigned int’} from ‘int’ may change the sign of the result [-Wsign-conversion]
- `engine/hcDObject3D.cpp:740` conversion to ‘int’ from ‘uint’ {aka ‘unsigned int’} may change the sign of the result [-Wsign-conversion]
- `engine/hcDObject3D.cpp:733` comparison of integer expressions of different signedness: ‘uint’ {aka ‘unsigned int’} and ‘int’ [-Wsign-compare]
- `engine/hcDObject3D.cpp:739` use of old-style cast to ‘class hcDObject3D*’ [-Wold-style-cast]
- `engine/hcDObject3D.cpp:759` use of old-style cast to ‘class hcSetStorage<hcDFragmentND<3, 9> >*’ [-Wold-style-cast]
- `engine/hcDObject3D.cpp:1044` use of old-style cast to ‘long unsigned int’ [-Wold-style-cast]
- `engine/hcDObject3D.cpp:822` format ‘%lX’ expects argument of type ‘long unsigned int’, but argument 2 has type ‘hcDObject3D*’ [-Wformat=]
- `engine/hcDObject3D.cpp:846` base class ‘class hcDObject3D’ should be explicitly initialized in the copy constructor [-Wextra]
- `engine/hcDObject3D.cpp:581` ‘void free(void*)’ called on pointer returned from a mismatched allocation function [-Wmismatched-new-delete]

### clang-tidy by check

| check | before | after |
| --- | ---: | ---: |
| cppcoreguidelines-avoid-magic-numbers | 41 | 26 |
| cppcoreguidelines-owning-memory | 39 | 9 |
| misc-const-correctness | 19 | 8 |
| cert-err33-c | 14 | 10 |
| bugprone-implicit-widening-of-multiplication-result | 11 | 7 |
| modernize-use-nullptr | 15 | 0 |
| bugprone-derived-method-shadowing-base-method | 7 | 3 |
| cppcoreguidelines-pro-bounds-array-to-pointer-decay | 7 | 1 |
| cppcoreguidelines-narrowing-conversions | 8 | 0 |
| cppcoreguidelines-init-variables | 8 | 0 |
| cppcoreguidelines-pro-type-member-init | 6 | 0 |
| cppcoreguidelines-special-member-functions | 3 | 3 |
| cppcoreguidelines-explicit-virtual-functions,modernize-use-override | 5 | 0 |
| cppcoreguidelines-no-malloc | 5 | 0 |
| modernize-use-auto | 4 | 1 |
| clang-analyzer-cplusplus.NewDeleteLeaks | 5 | 0 |
| clang-analyzer-core.NullDereference | 5 | 0 |
| readability-make-member-function-const | 4 | 0 |
| bugprone-multi-level-implicit-pointer-conversion | 4 | 0 |
| bugprone-exception-escape | 2 | 2 |
| cppcoreguidelines-pro-type-cstyle-cast | 3 | 0 |
| clang-analyzer-security.insecureAPI.strcpy | 3 | 0 |
| modernize-avoid-c-arrays | 3 | 0 |
| clang-analyzer-core.UndefinedBinaryOperatorResult | 3 | 0 |
| modernize-use-nodiscard | 0 | 2 |
| bugprone-unused-return-value | 0 | 2 |
| clang-analyzer-core.CallAndMessage | 1 | 0 |
| google-explicit-constructor | 1 | 0 |
| clang-analyzer-unix.Stream | 1 | 0 |
| clang-analyzer-unix.MismatchedDeallocator | 1 | 0 |
| bugprone-copy-constructor-init | 1 | 0 |
| clang-analyzer-security.ArrayBound | 1 | 0 |
| clang-analyzer-core.NonNullParamChecker | 1 | 0 |
| clang-analyzer-core.uninitialized.Assign | 1 | 0 |
| modernize-deprecated-headers | 1 | 0 |

### doxygen by category

| category | before | after |
| --- | ---: | ---: |
| config | 2 | 2 |
| incomplete | 20 | 0 |
| undocumented | 39 | 0 |

## What changed, by pass

Three classes. `hcDObject3D`: every 3D object of every scene, plus the parked mesh pipeline (loading with assimp,
export as OBJ, skeleton and animations — reached only from commented-out apps). `hcDCompoundFragment3D` and
`hcDCompoundObject3D`: the parts and compounds every planet, spacecraft and field view is made of, live from the
star system's first frame. 1236 → 1036 lines, 311 of them the header's documentation.

- **Gate** (`391209d`) — O3D1, `fragmentAt`'s downcast: deferred, explained in `fragmentAt-downcast.pdf` (2 pages,
  in this directory, source `.tex`), as asked. Fixed as decided: C1–C4; the mesh pipeline refactored and fixed;
  hcDObject4D next.
- **Fixes**, each test shown failing first:
  - C2 the texture map by slot, not by count (`59ce741`; the fragment pointed at an empty slot).
  - C1 a part's texture copies leave the compound with it, its fragments pointed back at its own textures, and the
    compound's assignment no longer duplicates them (`c55fbd7`; 2 textures where 1 belongs).
  - C3 no backup leak on a second append (`3abdcf2`, LeakSanitizer). C4 a part not appended is not visible
    (`10e0daf`, was a crash).
  - **C5**, found writing the tests: `extractCompoundFrag` leaked the part's wrapper — the field views extract and
    append whenever they change (`54e7f50`, LeakSanitizer). **C6**, found in pass F: an appended part given to
    `appendCompoundFragAtPos` crashed through a null object (`a71ecad`).
  - L1 a loaded model's animations owned and freed (`b20ac8b`; the array was malloc'd even for none). L2 a map's
    path of any length — a `char[1000]` stack overflow — and a model without a directory no longer lending the
    map its first letter (`b4b7ff8`). **L6**, found writing the tests: each mesh coloured by its own material, not
    the first (`04825b3`).
  - E1–E7 `exportObj` rewritten (`c53e3e0`): read past its arrays, `free()` on `new[]`, the model written into the
    object's vertices, normals translated, faces numbered per fragment, slots after a hole left out, and — E7,
    found writing the tests — the fragments' own transformations left out.
- **A structure** (`49fcd29`) — hcDObject3D's `TFmodel`, a reference member under the base member's name, gone; the
  no-op destructor, `clear()` and `initNULL()`, and the `init()`s repeating the base's, gone (no caller used the
  object's `clear()` — checked by deleting it and building everything); copies stay written out, as the skeleton
  and animations stay with their object; `explicit`; the pipeline's helpers private. The part: default member
  initializers, its exiting default constructor gone. Its virtual destructor kept — test_flares' double free showed
  why: FlareContainer derives from it behind another base and compounds delete parts as the base.
- **B memory** (`d80e2f9`) — the part's mapping and backups `std::vector`; `unique_ptr` until the set takes a new
  part or fragment.
- **C const** (`4af13e6`) — 43 → 0 warnings; 14 locals const.
- **D cleanup** (`434fda0`) — `loadMesh` and `appendToCompound` report instead of exiting; the loader's eleven lines
  of output one `PRINTMSG`; the part's and the compound's `update()`, which copied draw options onto themselves,
  gone; commented-out code, unused material reads and includes gone. 1064 → 726 lines.
- **E docs** (`745bf94`) — the file, who owns what, what copies carry, the export's order, `fragmentAt`'s deferred
  finding. doxygen 61 → 0.
- **F tests** (`677f973`) — a part derived behind another base destroyed by its compound; export → import round
  trip; a missing file reported; static_asserts. 30 tests.
- **residue** (`f474f2c`) — a part moved between compounds without a null object (clang-analyzer); `nullptr`; the
  include guard named after the file.

## API changes and the call sites updated

None outside the pair needed a change.
- hcDObject3D: `TFmodel` (reference), `init()`, `init(uint)`, `init(hcDFragment3D &)`, `clear()`, `initNULL()` gone
  — the base's members of the same names serve every caller; the fragment constructor `explicit`, taking
  `hcDFragmentND<3, 9> &`; `lastOccSlot()`, `isOccupied()` const; `loadFragmentFromMesh` (new parameter: the
  texture slot) and `loadMaterials` (returns each material's slot) private; `animations` a vector of `unique_ptr`.
- hcDCompoundFragment3D: default constructor and `initNULL()` gone; `update()` gone; `mapping` and `TFfrag_bu`
  vectors (`mapping` of `uint`) — flares.cpp indexes them unchanged; `textureSlots` new.
- hcDCompoundObject3D: `initNULL()` and `update()` gone.

## Behaviour changes (each one deliberate)

- C1–C6, L1, L2, L6, E1–E7 as decided or reported. Visible: the star system's compounds no longer hold duplicate
  textures; an extracted part's fragments name its own textures again.
- `loadMesh` returns false instead of exiting on an unreadable file; `appendToCompound` reports and appends nothing
  instead of exiting when a texture cannot be copied; loading prints one `PRINTMSG` line instead of eleven.
- A map that cannot be read gets the grey texture (before: no texture, every later material's slot shifted).
- `exportObj` writes line strips as polylines (`l`), no `mtllib`/`usemtl` lines, and no longer deletes
  `<file>.mtl`.

## Deliberately left, with reason

- **O3D1 `fragmentAt`'s downcast** — deferred by decision; `fragmentAt-downcast.pdf`. The copied-compound tests skipped
  under the sanitizers, naming it. **Fixed after the level** (2026-10-01, `a78d2be`), at the user's request, as the
  PDF proposed: the override gone, the base's `fragmentAt` serves; the skips gone, each shown failing first.
- **M01 the part's `object`** — an owning raw pointer: FlareContainer (`src/flares.cpp:235`) assigns it, so its
  type is the API; the class doc says it owns.
- **The mesh arrays' `new[]` (owning-memory 9)** — `createFragmentByArrayTF`, the storage decision.
- **Copies of hcDObject3D and the compounds** stay written out (S01): the skeleton and animations point into their
  own object; the compound's copy re-appends its parts. No moves while hcDObjectND has none.
- **S07 `clear()`/`init()`** of the part and the compound — used outside (`hcSSObjects.cpp:67`, `flares.cpp:221`).
- **C01 `bakeTF`, `restoreTFfrag` const** — they change the part's fragments, through the object pointer.
- **[[nodiscard]]** on the bool results — callers outside drop them today; adding it is their change.
- **cert-err33-c 10** — the export's `fprintf`s; **implicit-widening 7** — `mapping[2*i]` indices;
  **magic numbers 26** — colours, slot counts; **mess** inside `PRINTERR` (hcTools).
- **The rendering mode** of a loaded mesh of mixed faces is its last face's — documented; splitting a mesh by face
  kind is a feature.

## Verification

- full build: `make -j16 all test`, 0 errors; the pair at 0 warnings (3 in other headers, unchanged).
- tests: `make check` — 51 of 51 binaries; `test_hcDObject3D` 30/30; `test_flares`, `test_hcStarSystem` green.
- sanitizers: `make check-asan` — 51 of 51 passed, no report (at pass F; the residue's binaries again: clean).
- doxygen: 0 (the two left are the Doxyfile's config notices).
- frame time: not measured — after the level (the user's decision, 2026-09-29).

## Commits

- plan and the PDF `391209d` · tests `df00fbf`
- fixes: C2 `59ce741` · C1 `c55fbd7` · C3 `3abdcf2` · C4 `10e0daf` · C5 `54e7f50` · L1 `b20ac8b` · L2 `b4b7ff8` ·
  L6 `04825b3` · E1–E7 `c53e3e0` · C6 `a71ecad`
- passes: A `49fcd29` · B `d80e2f9` · C `4af13e6` · D `434fda0` · E `745bf94` · F `677f973` · residue `f474f2c`
- after the level: O3D1 `a78d2be` (`fragmentAt`'s downcast, the deferred finding)
