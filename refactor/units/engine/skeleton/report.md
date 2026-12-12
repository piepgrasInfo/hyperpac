# Refactored: engine/skeleton

## engine/skeleton — before → after

| | before | after |
| --- | ---: | ---: |
| audit score | 152 | 18 |
| high / medium / low | 10 / 29 / 44 | 0 / 5 / 8 |
| public members documented | 11 / 95 | 74 / 74 |
| compiler warnings (target files) | 24 | 0 |
| compiler warnings (other headers) | 1 | 1 |
| clang-tidy diagnostics | 210 | 27 |
| doxygen warnings | 87 | 2 |
| tests referencing the unit | 0 | 1 |

before: 2026-09-27T13:38:48 @ d05ea08
after: 2026-09-27T14:14:13 @ 763f74d (dirty tree: 4 files)

### Audit findings by id

| id | before | after |
| --- | ---: | ---: |
| C01 | 2 | 1 |
| C02 | 1 | 0 |
| C03 | 1 | 0 |
| C04 | 1 | 0 |
| D01 | 13 | 0 |
| D04 | 1 | 0 |
| L01 | 1 | 1 |
| L04 | 1 | 0 |
| L05 | 2 | 0 |
| L06 | 11 | 0 |
| L13 | 1 | 0 |
| M01 | 5 | 0 |
| M02 | 1 | 1 |
| M03 | 4 | 0 |
| M04 | 1 | 0 |
| M05 | 1 | 0 |
| M06 | 4 | 0 |
| M07 | 1 | 0 |
| M08 | 3 | 2 |
| S01 | 5 | 4 |
| S02 | 1 | 0 |
| S04 | 1 | 0 |
| S07 | 7 | 0 |
| S08 | 7 | 0 |
| S09 | 7 | 5 |
| T01 | 1 | 0 |

### Compiler warnings in the target files: 14 fixed, 0 new, 0 unchanged

**fixed**
- `engine/skeleton.cpp:38` declaration of ‘parent’ shadows a member of ‘hcTransformationNode’ [-Wshadow]
- `engine/skeleton.cpp:159` unused parameter ‘other’ [-Wunused-parameter]
- `engine/skeleton.cpp:730` use of old-style cast to ‘uint*’ {aka ‘unsigned int*’} [-Wold-style-cast]
- `engine/skeleton.cpp:731` use of old-style cast to ‘float*’ [-Wold-style-cast]
- `engine/skeleton.cpp:320` declaration of ‘numBones’ shadows a member of ‘hcShaderBoneStructure’ [-Wshadow]
- `engine/skeleton.cpp:327` use of old-style cast to ‘float**’ [-Wold-style-cast]
- `engine/skeleton.cpp:367` use of old-style cast to ‘class hcAnimNode**’ [-Wold-style-cast]
- `engine/skeleton.cpp:368` use of old-style cast to ‘struct aiMeshAnim**’ [-Wold-style-cast]
- `engine/skeleton.cpp:469` use of old-style cast to ‘double*’ [-Wold-style-cast]
- `engine/skeleton.cpp:484` use of old-style cast to ‘class Vec4D*’ [-Wold-style-cast]
- `engine/skeleton.cpp:652` format ‘%s’ expects argument of type ‘char*’, but argument 2 has type ‘std::string’ {aka ‘std::__cxx11::basic_string<char>’} [-Wformat=]
- `engine/skeleton.cpp:720` declaration of ‘rootNode’ shadows a member of ‘hcSkeletalAnimator’ [-Wshadow]
- `engine/skeleton.cpp:720` declaration of ‘numVertices’ shadows a member of ‘hcSkeletalAnimator’ [-Wshadow]
- `engine/skeleton.cpp:784` conversion to ‘int’ from ‘uint’ {aka ‘unsigned int’} may change the sign of the result [-Wsign-conversion]

### clang-tidy by check

| check | before | after |
| --- | ---: | ---: |
| cppcoreguidelines-owning-memory | 37 | 5 |
| misc-const-correctness | 20 | 11 |
| modernize-use-nullptr | 30 | 0 |
| cppcoreguidelines-no-malloc | 26 | 0 |
| cppcoreguidelines-pro-bounds-array-to-pointer-decay | 18 | 5 |
| cppcoreguidelines-prefer-member-initializer | 20 | 0 |
| cppcoreguidelines-pro-type-cstyle-cast | 13 | 0 |
| cppcoreguidelines-pro-type-member-init | 11 | 0 |
| cppcoreguidelines-special-member-functions | 4 | 4 |
| cppcoreguidelines-avoid-magic-numbers | 5 | 0 |
| modernize-avoid-c-arrays | 5 | 0 |
| bugprone-multi-level-implicit-pointer-conversion | 3 | 0 |
| google-build-using-namespace | 1 | 1 |
| readability-make-member-function-const | 2 | 0 |
| bugprone-derived-method-shadowing-base-method | 2 | 0 |
| cppcoreguidelines-narrowing-conversions | 2 | 0 |
| bugprone-implicit-widening-of-multiplication-result | 2 | 0 |
| readability-avoid-const-params-in-decls | 1 | 0 |
| bugprone-suspicious-string-compare | 1 | 0 |
| clang-diagnostic-non-pod-varargs | 1 | 0 |
| readability-convert-member-functions-to-static | 1 | 0 |
| cppcoreguidelines-macro-usage | 1 | 0 |
| readability-non-const-parameter | 1 | 0 |
| google-explicit-constructor | 1 | 0 |
| bugprone-copy-constructor-init | 0 | 1 |
| modernize-use-auto | 1 | 0 |
| misc-unused-parameters | 1 | 0 |

### doxygen by category

| category | before | after |
| --- | ---: | ---: |
| config | 2 | 2 |
| incomplete | 1 | 0 |
| undocumented | 84 | 0 |

## What changed, by pass

- **Tests first** (`95117e0`) — 13 characterization tests on a model built in memory from Assimp's structures
  (root → arm → hand, a bone on the arm, a walk), since the application's one model file is not in the
  checkout. hcAnimNode's leak (B11) suppressed for LeakSanitizer, named by its finding.
- **B1** (`3747963`) — the mesh-channel loop that tested the count; the array dropped, the count kept.
- **B5** (`240c456`) — no `exit(1)` at vertex 9977; a missing node reported, the bone or channel unattached; a
  vertex beyond the animator's count refused.
- **B6** (`ae8ce87`) — names are `std::string`; with them B10, the `%s` of a `std::string`.
- **B9** (`724b3ba`) — outside a channel's keys the end keys hold.
- **A + B** (`f3559bd`) — every array a `std::vector`, the channels `unique_ptr`s (B11's leak and its
  suppression gone, B2's mis-sized arrays gone); the re-registering copies decided (B4, B12): the tree's own
  deep copy, bone copies registering only where the node is free, animation copies registering their
  channels, `attachTo()`; bones and animations unregister when destroyed (B14); the triads gone; the two unused
  classes refactored as decided. Bit for bit the same numerics.
- **C + D** (`5547d13`) — const traversal and interpolation, const locals, `emplace_back`, the shadowing
  parameters, `NUM_BONES_PER_VERTEX` an `inline constexpr`, errors through `PRINTERR`, commented-out code, guard.
  Warnings 24 → 0 over A–D.
- **E** (`0172438`, `763f74d`) — `\file` with the model, registration, copying a model and units; every
  member. 11/95 → 74/74.
- **F** (`8035c09`) — the documented contract. 29 tests.

The numerics were checked bit for bit: interpolations and every bone's final matrix over a range of times
hashed identically (`d2168aa185928c17`) before pass A and after passes B, C and D.

## API changes and the call sites updated

- Names `char[100]` → `std::string`; key arrays, vertex arrays, bone weights → `std::vector`; `channels` a vector
  of `unique_ptr`; counts (`numWeights`, `numChannels`, `num*Keys`) are sizes (`numWeights()` kept as a
  function); `meshChannels` gone; `findIndex` static on a span; `boneTransform` takes the matrix by reference;
  `attachTo()` new on bones, animations and the animator; the `initNULL`/`init`/`clear` triads gone
  (`hcSkeletalAnimator::init` stays). `hcDObject3D`, `hcScene3D` and `hcDFragmentND.h` compile unchanged;
  their `.cpp` warnings are unchanged, compared per Step 5.

## Behaviour changes (each one deliberate)

- **B1, B5, B6, B9** (decided) — as above.
- **Copies** (decided) — they work, and re-register; bones and animations leave the tree when destroyed.
- `hcAnimNode`'s pre- and post-states come from Assimp (they were indeterminate; nothing reads them);
  `hcShaderBoneStructure`'s line is zeroed (it was indeterminate).
- Output — errors on stderr, reworded.

## Deliberately left, with reason

- **B13** — the declared-only animator constructor: kept, documented, recorded (as M7, X8).
- **No moves** for the tree, bones, animations and the animator: a move would have to re-register, and the
  animator's `hcSetStorage` has hcSet's moved-from crash (BUGS.md). tidy's and the audit's S01 say so.
- **S09** — public data: the renderer and the loader read and write it directly; documented.
- **M02** — the `new`s build hcNode's owning `children` array; hcNode's design, for its unit (whose copy is
  broken: BUGS.md).
- `hcShaderBoneStructure` does not do what it was meant to — documented as a `\warning` with a `\todo`, kept
  as decided.
- tidy's 27: hcNode's owning pointers (5), the matrices' arrays decaying to pointers (6), the rule-of-five
  notes above (4), the `const` inside `PRINTERR` (8), and four smaller notes.

## Found for other units

`hcNode::copy` loses every subtree; `hcScene3D.cpp` defines `NUM_BONES_PER_VERTEX` a second time;
`hcDObject3D::initFromScene` never appends bones and never frees its animations (BUGS.md).

## Verification

- full build `make -j16 all`: 0 errors. tests: 26 suites, plain and under ASan/UBSan/LSan, no suppression.
- `tu.py check --werror` 0 in the pair; `doxy_check.py` 0 besides the Doxyfile's 2 config notices.

## Commits

`95117e0` tests · `46fc8a2` plan · `3747963` B1 · `240c456` B5 · `ae8ce87` B6 · `724b3ba` B9 · `f3559bd` A + B ·
`5547d13` C + D · `0172438`, `763f74d` E · `8035c09` F
