# Refactoring plan: engine/skeleton

Files: `engine/skeleton.h`, `engine/skeleton.cpp`. Classes: hcTransformationNode, hcVertexBoneData, hcBone, hcShaderBoneStructure, hcAnimNode, hcAnimation, hcSkeletalAnimator.
Snapshot `before` taken 2026-09-27T13:38:48 @ d05ea08.

| | before |
| --- | ---: |
| audit score (high / medium / low) | 152 (10 / 29 / 44) |
| public members documented | 11 / 95 |
| compiler warnings in the target files | 24 |
| clang-tidy diagnostics | 210 |
| doxygen warnings | 87 |
| tests referencing the unit | none |

Call sites: `engine/hcDObject3D.{h,cpp}` — an object holds a transformation tree, a skeletal animator, a
set of bones and an array of animations, built from an Assimp scene in `initFromScene` (cpp:257-340:
`initTreeFromAssimp`, `skeleton.init`, `new hcAnimation`, `loadVertexBoneData`); its copy constructor and
assignment leave them out (its own TODO). `engine/hcDFragmentND.h:419-430` uploads `vertexBoneID` and
`vertexBoneWeight` to OpenGL; `engine/hcScene3D.cpp` walks `boneStructure` and redefines
`NUM_BONES_PER_VERTEX` itself (cpp:7). The only model the application loads, `3dm-flacon.3ds`
(`application.cpp:392`), is not in the checkout. `hcVertexBoneData` and `hcShaderBoneStructure` have no users.

## What this unit is

Skeletal animation from Assimp's data. `hcTransformationNode` mirrors the scene's node tree (an `hcNode`, which
owns its children). An `hcBone` names a node and lists the vertices it moves, with weights; it registers itself
in its node (`bonePtr`). An `hcAnimation` has one `hcAnimNode` channel per animated node — keyframes of
translation, rotation and scaling — and registers each in its node's `animationMap`. `boneTransform()` walks
the tree at a time, composing each node's animated transform with its parent's, and sets every bone's
`finalAnimTF`. `hcSkeletalAnimator` collects the bones and turns their weights into four (bone, weight) slots
per vertex for the shaders.

## Defects (confirmed by the tests, the sanitizers or reading)

| id | where | what |
| --- | --- | --- |
| **B1** | `cpp:377-378` | `for(uint i=0;numMeshChannels;++i)` — the condition is the count, not `i <` it: with any mesh channel it writes past `meshChannels` until it crashes. The loop fills the array with empty `aiMeshAnim`s anyway; mesh animation is not supported. |
| **B2** | `cpp:367-368` | the pointer arrays are sized with `sizeof(hcAnimNode)` and `sizeof(aiMeshAnim)` instead of their pointers' — too much, harmless. |
| **B4** | `cpp:154-213` | `hcBone`'s default and copy constructors and `operator=` only print "not implemented": pointers left indeterminate for the destructor to `free()`. |
| **B5** | `cpp:184-192` | a vertex ID above **9977** calls `exit(1)` — a debugging limit left in (`ABoneBeyondVertex9977Exits`); a bone whose node is not in the tree is dereferenced as null (`ABoneWithoutANodeCrashes`); and the animator writes the vertex slots unchecked, past its arrays for a vertex ID beyond its count (`cpp:774-786`). The channel constructor looks its node up the same way. |
| **B6** | `cpp:169-171, 357-359, 459-461` | names are `strncpy`'d into `char[100]` with Assimp's length, which goes to 1023: a name of 100 characters or more overflows. |
| **B9** | `cpp:550-564` | `findIndex` finds no segment at or past a channel's last key, reports "Index not found" and answers 0: the first segment is extrapolated — keys (0: 0), (10: 2), (20: 2) give 5 at 25 (`PastTheLastKeyTheFirstSegmentIsExtrapolated`). Channels whose last key comes before the animation's end hit it every loop. Before the first key the first segment is extrapolated backwards too. |
| **B10** | `cpp:652` | `hcAnimNode::dump` passes the node's `std::string` name to `printf`'s `%s`: undefined behaviour (recorded after the Math full build). |
| **B11** | `h:100-133` | `hcAnimNode` has no destructor: its six key arrays leak with every channel (LeakSanitizer; suppressed until the fix). |
| **B12** | `h:15-31` | copying an `hcTransformationNode` copies its children through `hcNode::clone()`, which makes plain `hcNode`s; `computeAnimationTF` then `static_cast`s them to transformation nodes. Latent: `hcDObject3D` does not copy its tree. |
| **B13** | `h:173` | `hcSkeletalAnimator(uint, hcTransformationNode *)` is declared and defined nowhere (as M7, X8). |

Also: `malloc`/`free`/`memset` and `new[]`/`delete[]` for every array; the `initNULL`/`init`/`clear` triads; the
classes that register themselves by address (bones in their nodes, channels in theirs) are copyable by the
compiler's rules, and a copy leaves the tree pointing at the original; `NUM_BONES_PER_VERTEX` a macro;
`printf` errors; commented-out code and debug blocks; 24 compiler warnings (14 old-style casts, 6 shadowing).

## Plan

| # | Findings | Change | Behaviour | API / call sites | Pass |
| --- | --- | --- | --- | --- | --- |
| 1 | T01 | characterization tests (`95117e0`) | — | — | tests |
| 2 | B1, B5, B6, B9 | as decided | per decision | per decision | fixes |
| 3 | B2, B4, B11, B12, M, S | arrays owned by `std::vector` (B11's leak and its suppression go); channels owned; the self-registering classes non-copyable; constructors that construct; the triads gone | per decision (B4) | `vertexBoneID`/`vertexBoneWeight` vectors: `hcDFragmentND.h`'s `&v[0]` compiles unchanged | A + B |
| 4 | C | const where it holds, `[[nodiscard]]`, parameter names, `NUM_BONES_PER_VERTEX` `inline constexpr` | preserved | — | C |
| 5 | L, B10 | errors through `PRINTERR`, B10's `.c_str()`, commented-out code, guard | output only | — | D |
| 6 | D | `\file`, the model, registration, ownership, units of time (ticks), every member | — | — | E |
| 7 | | the new contract | — | — | F |

B13: kept declared, documented, recorded open — as M7, `HAE2Car_s`, X8.

## Questions for the user

B1, B5, B6, B9; ownership and copies (B4, B12); the two classes without users.
