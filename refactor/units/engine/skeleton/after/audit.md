# Audit: engine/skeleton.h + engine/skeleton.cpp

Score **18** (high 0 · medium 5 · low 8 · info 1) · classes: hcTransformationNode, hcVertexBoneData, hcBone, hcShaderBoneStructure, hcAnimNode, hcAnimation, hcSkeletalAnimator · public API documented 100% (74/74) · tests: tests/test_skeleton.cpp:18

Project conventions: build `make` (+CUDA) · C++20 · docs `qt` · guards `ifndef` · null `NULL` · indent `mixed` · float alias `hcFloat` · errors `mixed (18 throw, 559 error returns)`

## Structure (9)
- **S01 medium** `engine/skeleton.h:54` hcTransformationNode — rule of five incomplete: user-defined copy_assign/copy_ctor; missing move_assign/move_ctor — the class owns no resource: remove or `= default` the user-provided ones so copy and move are generated (rule of zero).
- **S01 medium** `engine/skeleton.h:138` hcBone — rule of five incomplete: user-defined copy_assign/copy_ctor/dtor; missing move_assign/move_ctor — the class owns no resource: remove or `= default` the user-provided ones so copy and move are generated (rule of zero).
- **S01 medium** `engine/skeleton.h:316` hcAnimation — rule of five incomplete: user-defined copy_assign/copy_ctor/dtor; missing move_assign/move_ctor — the class owns no resource: remove or `= default` the user-provided ones so copy and move are generated (rule of zero).
- **S09 low** `engine/skeleton.h:57` hcTransformationNode — 3 public data member(s) (transform, animationMap, bonePtr) next to 3 member functions that maintain them: invariants cannot hold. Make them private with accessors — or, if this is a plain value type, say so in the class doc and keep it a struct. *(verify)*
- **S09 low** `engine/skeleton.h:141` hcBone — 6 public data member(s) (name, tfNode, vertexIDs, weights, boneOffset, finalAnimTF) next to 3 member functions that maintain them: invariants cannot hold. Make them private with accessors — or, if this is a plain value type, say so in the class doc and keep it a struct. *(verify)*
- **S01 low** `engine/skeleton.h:206` hcShaderBoneStructure — rule of zero possible: no owning resources, yet copy_assign/copy_ctor are user-defined — `= default` them or remove them (verify they do nothing beyond memberwise copy).
- **S09 low** `engine/skeleton.h:258` hcAnimNode — 10 public data member(s) (name, tfNode, timeTransKeys, valueTransKeys, timeRotKeys, valueRotKeys …) next to 5 member functions that maintain them: invariants cannot hold. Make them private with accessors — or, if this is a plain value type, say so in the class doc and keep it a struct. *(verify)*
- **S09 low** `engine/skeleton.h:319` hcAnimation — 6 public data member(s) (name, rootNode, duration, ticksPerSecond, channels, numMeshChannels) next to 3 member functions that maintain them: invariants cannot hold. Make them private with accessors — or, if this is a plain value type, say so in the class doc and keep it a struct. *(verify)*
- **S09 low** `engine/skeleton.h:382` hcSkeletalAnimator — 6 public data member(s) (active, rootNode, boneStructure, numVertices, vertexBoneID, vertexBoneWeight) next to 5 member functions that maintain them: invariants cannot hold. Make them private with accessors — or, if this is a plain value type, say so in the class doc and keep it a struct. *(verify)*

## Memory (3)
- **M02 medium** `engine/skeleton.cpp:61` skeleton.cpp — 5 `new` and 0 `delete` expression(s) (L61, L68, L72, L88, L92): each is an ownership decision made by hand — std::vector / std::make_unique / std::array.
- **M08 low** `engine/skeleton.h:93` hcTransformationNode — 1 raw pointer parameter(s) in the public API (initTreeFromAssimp(hcNode *parentNode)): document ownership and nullability, or use references / std::span / std::vector&.
- **M08 low** `engine/skeleton.h:435` hcSkeletalAnimator — 1 raw pointer parameter(s) in the public API (init(hcTransformationNode *root)): document ownership and nullability, or use references / std::span / std::vector&.

## Const-correctness (1)
- **C01 medium** `engine/skeleton.h:366` hcAnimation — 2 member function(s) look const-correct but are not declared const (verify each): registerChannels (L366, body reads only), unregisterChannels (L369, body reads only).

## Cleanup (1)
- **L01 info** `engine/skeleton.cpp:7` skeleton.cpp — `using namespace std` at file scope in a source file (acceptable; keep it out of headers).

Next: `tu.py check` (compiler warnings), `tu.py tidy` (misc-const-correctness for locals, modernize-*), `doxy_check.py` (the real Doxygen warnings), `usages.py` before any signature change.
