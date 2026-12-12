# Audit: engine/skeleton.h + engine/skeleton.cpp

Score **152** (high 10 · medium 29 · low 44 · info 1) · classes: hcTransformationNode, hcVertexBoneData, hcBone, hcShaderBoneStructure, hcAnimNode, hcAnimation, hcSkeletalAnimator · public API documented 11% (11/95) · tests: none

Project conventions: build `make` (+CUDA) · C++20 · docs `qt` · guards `ifndef` · null `NULL` · indent `mixed` · float alias `hcFloat` · errors `mixed (18 throw, 558 error returns)`

## Structure (28)
- **S01 high** `engine/skeleton.h:83` hcShaderBoneStructure — rule of five incomplete: user-defined dtor; missing copy_assign/copy_ctor/move_assign/move_ctor (no move operations: every return/insert copies the owned buffers) — prefer the rule of zero (std::vector/unique_ptr members, then `= default` or nothing); otherwise declare all five.
- **S01 high** `engine/skeleton.h:100` hcAnimNode — owning raw pointer members (timeTransKeys, valueTransKeys, timeRotKeys, valueRotKeys, timeScaleKeys, valueScaleKeys) with compiler-generated copy: copying double-frees. Use std::vector/std::unique_ptr, or declare copy/move/dtor.
- **S01 high** `engine/skeleton.h:135` hcAnimation — rule of five incomplete: user-defined dtor; missing copy_assign/copy_ctor/move_assign/move_ctor (no move operations: every return/insert copies the owned buffers) — prefer the rule of zero (std::vector/unique_ptr members, then `= default` or nothing); otherwise declare all five.
- **S01 high** `engine/skeleton.h:160` hcSkeletalAnimator — rule of five incomplete: user-defined dtor; missing copy_assign/copy_ctor/move_assign/move_ctor (no move operations: every return/insert copies the owned buffers) — prefer the rule of zero (std::vector/unique_ptr members, then `= default` or nothing); otherwise declare all five.
- **S07 medium** `engine/skeleton.h:25` hcTransformationNode — two-phase initialisation (clear(), initNULL()): objects exist in a not-yet-initialised state and every path must remember to call clear(). Initialise in the constructor's initializer list / default member initializers, free in the destructor (RAII), and drop the public init/clear pair or make it private.
- **S07 medium** `engine/skeleton.h:50` hcVertexBoneData — two-phase initialisation (clear(), initNULL(), init()): objects exist in a not-yet-initialised state and every path must remember to call clear(). Initialise in the constructor's initializer list / default member initializers, free in the destructor (RAII), and drop the public init/clear pair or make it private.
- **S01 medium** `engine/skeleton.h:56` hcBone — rule of five incomplete: user-defined copy_assign/copy_ctor/dtor; missing move_assign/move_ctor (no move operations: every return/insert copies the owned buffers) — prefer the rule of zero (std::vector/unique_ptr members, then `= default` or nothing); otherwise declare all five.
- **S07 medium** `engine/skeleton.h:75` hcBone — two-phase initialisation (clear(), initNULL(), init()): objects exist in a not-yet-initialised state and every path must remember to call clear(). Initialise in the constructor's initializer list / default member initializers, free in the destructor (RAII), and drop the public init/clear pair or make it private.
- **S02 medium** `engine/skeleton.h:92` hcShaderBoneStructure — constructor `hcShaderBoneStructure(uint numBones)` is callable with one argument and not `explicit`: `hcShaderBoneStructure x = numBones;` compiles silently.
- **S07 medium** `engine/skeleton.h:95` hcShaderBoneStructure — two-phase initialisation (clear(), initNULL(), init()): objects exist in a not-yet-initialised state and every path must remember to call clear(). Initialise in the constructor's initializer list / default member initializers, free in the destructor (RAII), and drop the public init/clear pair or make it private.
- **S07 medium** `engine/skeleton.h:123` hcAnimNode — two-phase initialisation (clear(), initNULL(), init()): objects exist in a not-yet-initialised state and every path must remember to call clear(). Initialise in the constructor's initializer list / default member initializers, free in the destructor (RAII), and drop the public init/clear pair or make it private.
- **S07 medium** `engine/skeleton.h:152` hcAnimation — two-phase initialisation (clear(), initNULL(), init()): objects exist in a not-yet-initialised state and every path must remember to call clear(). Initialise in the constructor's initializer list / default member initializers, free in the destructor (RAII), and drop the public init/clear pair or make it private.
- **S07 medium** `engine/skeleton.h:180` hcSkeletalAnimator — two-phase initialisation (clear(), initNULL(), init()): objects exist in a not-yet-initialised state and every path must remember to call clear(). Initialise in the constructor's initializer list / default member initializers, free in the destructor (RAII), and drop the public init/clear pair or make it private.
- **S09 low** `engine/skeleton.h:18` hcTransformationNode — 3 public data member(s) (transform, animationMap, bonePtr) next to 4 member functions that maintain them: invariants cannot hold. Make them private with accessors — or, if this is a plain value type, say so in the class doc and keep it a struct. *(verify)*
- **S08 low** `engine/skeleton.h:20` hcTransformationNode — 1 fundamental/pointer member(s) without default member initializer (bonePtr): `T x{};` / `T* p = nullptr;` makes every constructor safe by construction.
- **S08 low** `engine/skeleton.h:42` hcVertexBoneData — 2 fundamental/pointer member(s) without default member initializer (IDs, weights): `T x{};` / `T* p = nullptr;` makes every constructor safe by construction.
- **S09 low** `engine/skeleton.h:42` hcVertexBoneData — 4 public data member(s) (IDs, weights, boneOffset, finalTransformation) next to 3 member functions that maintain them: invariants cannot hold. Make them private with accessors — or, if this is a plain value type, say so in the class doc and keep it a struct. *(verify)*
- **S08 low** `engine/skeleton.h:59` hcBone — 5 fundamental/pointer member(s) without default member initializer (name, tfNode, numWeights, vertexIDs, weights): `T x{};` / `T* p = nullptr;` makes every constructor safe by construction.
- **S09 low** `engine/skeleton.h:59` hcBone — 7 public data member(s) (name, tfNode, numWeights, vertexIDs, weights, boneOffset …) next to 4 member functions that maintain them: invariants cannot hold. Make them private with accessors — or, if this is a plain value type, say so in the class doc and keep it a struct. *(verify)*
- **S04 low** `engine/skeleton.h:73` hcBone — copy assignment is hand-written over owning pointers: copy-and-swap (or value members) gives the strong exception guarantee for free.
- **S08 low** `engine/skeleton.h:86` hcShaderBoneStructure — 4 fundamental/pointer member(s) without default member initializer (numBones, tfContentData, ptrContentOriginal, finalTFs): `T x{};` / `T* p = nullptr;` makes every constructor safe by construction.
- **S09 low** `engine/skeleton.h:86` hcShaderBoneStructure — 4 public data member(s) (numBones, tfContentData, ptrContentOriginal, finalTFs) next to 3 member functions that maintain them: invariants cannot hold. Make them private with accessors — or, if this is a plain value type, say so in the class doc and keep it a struct. *(verify)*
- **S08 low** `engine/skeleton.h:103` hcAnimNode — 11 fundamental/pointer member(s) without default member initializer (name, tfNode, numTransKeys, timeTransKeys, valueTransKeys, numRotKeys, timeRotKeys, valueRotKeys …): `T x{};` / `T* p = nullptr;` makes every constructor safe by construction.
- **S09 low** `engine/skeleton.h:103` hcAnimNode — 13 public data member(s) (name, tfNode, numTransKeys, timeTransKeys, valueTransKeys, numRotKeys …) next to 8 member functions that maintain them: invariants cannot hold. Make them private with accessors — or, if this is a plain value type, say so in the class doc and keep it a struct. *(verify)*
- **S08 low** `engine/skeleton.h:138` hcAnimation — 8 fundamental/pointer member(s) without default member initializer (name, rootNode, duration, ticksPerSecond, numChannels, channels, numMeshChannels, meshChannels): `T x{};` / `T* p = nullptr;` makes every constructor safe by construction.
- **S09 low** `engine/skeleton.h:138` hcAnimation — 8 public data member(s) (name, rootNode, duration, ticksPerSecond, numChannels, channels …) next to 5 member functions that maintain them: invariants cannot hold. Make them private with accessors — or, if this is a plain value type, say so in the class doc and keep it a struct. *(verify)*
- **S08 low** `engine/skeleton.h:163` hcSkeletalAnimator — 5 fundamental/pointer member(s) without default member initializer (active, rootNode, numVertices, vertexBoneID, vertexBoneWeight): `T x{};` / `T* p = nullptr;` makes every constructor safe by construction.
- **S09 low** `engine/skeleton.h:163` hcSkeletalAnimator — 6 public data member(s) (active, rootNode, boneStructure, numVertices, vertexBoneID, vertexBoneWeight) next to 6 member functions that maintain them: invariants cannot hold. Make them private with accessors — or, if this is a plain value type, say so in the class doc and keep it a struct. *(verify)*

## Memory (20)
- **M01 high** `engine/skeleton.h:63` hcBone — owning raw pointer member(s): vertexIDs (uint *), weights (float *). Replace with std::vector / std::array / std::unique_ptr so copy, move and destruction are generated correctly.
- **M01 high** `engine/skeleton.h:87` hcShaderBoneStructure — owning raw pointer member(s): tfContentData (float *), ptrContentOriginal (float **), finalTFs (MatrixNxN<4, float> *). Replace with std::vector / std::array / std::unique_ptr so copy, move and destruction are generated correctly.
- **M01 high** `engine/skeleton.h:107` hcAnimNode — owning raw pointer member(s): timeTransKeys (double *), valueTransKeys (Vec3D *), timeRotKeys (double *), valueRotKeys (hcQuaternion *), timeScaleKeys (double *), valueScaleKeys (Vec3D *). Replace with std::vector / std::array / std::unique_ptr so copy, move and destruction are generated correctly.
- **M01 high** `engine/skeleton.h:143` hcAnimation — owning raw pointer member(s): channels (hcAnimNode **), meshChannels (aiMeshAnim **). Replace with std::vector / std::array / std::unique_ptr so copy, move and destruction are generated correctly.
- **M01 high** `engine/skeleton.h:169` hcSkeletalAnimator — owning raw pointer member(s): vertexBoneID (uint *), vertexBoneWeight (float *). Replace with std::vector / std::array / std::unique_ptr so copy, move and destruction are generated correctly.
- **M02 medium** `engine/skeleton.cpp:46` skeleton.cpp — 9 `new` and 6 `delete` expression(s) (L46, L54, L325, L372, L378, L471 … (+9)): each is an ownership decision made by hand — std::vector / std::make_unique / std::array.
- **M03 medium** `engine/skeleton.cpp:177` skeleton.cpp — 13 call(s) to malloc (L177, L178, L251, L252 … (+9)): std::vector / std::make_unique.
- **M03 medium** `engine/skeleton.cpp:219` skeleton.cpp — 13 call(s) to free (L219, L220, L266, L267 … (+9)): RAII owner instead.
- **M04 low** `engine/skeleton.cpp:35` skeleton.cpp — 30 use(s) of NULL: `nullptr` (L35, L65, L85, L217 … (+26)).
- **M03 low** `engine/skeleton.cpp:170` skeleton.cpp — 3 call(s) to strncpy (L170, L358, L460): std::string.
- **M05 low** `engine/skeleton.cpp:484` skeleton.cpp — 1 C-style cast(s) (L484): static_cast / narrowing made visible; a cast in numeric code often hides a type choice. *(verify)*
- **M03 low** `engine/skeleton.cpp:733` skeleton.cpp — 2 call(s) to memset (L733, L734): value-initialisation `T x{}` / std::fill.
- **M08 low** `engine/skeleton.h:27` hcTransformationNode — 1 raw pointer parameter(s) in the public API (initTreeFromAssimp(hcNode *parent)): document ownership and nullability, or use references / std::span / std::vector&.
- **M06 low** `engine/skeleton.h:42` hcVertexBoneData — raw fixed-size array member(s) (IDs[NUM_BONES_PER_VERTEX], weights[NUM_BONES_PER_VERTEX]): std::array<T, N> gives value semantics, bounds-checked at(), and iterators.
- **M06 low** `engine/skeleton.h:59` hcBone — raw fixed-size array member(s) (name[100]): std::array<T, N> gives value semantics, bounds-checked at(), and iterators.
- **M07 low** `engine/skeleton.h:59` skeleton.h — 3 fixed char buffer(s) (L59, L103, L138): std::string / std::array<char, N>.
- **M06 low** `engine/skeleton.h:103` hcAnimNode — raw fixed-size array member(s) (name[100]): std::array<T, N> gives value semantics, bounds-checked at(), and iterators.
- **M08 low** `engine/skeleton.h:127` hcAnimNode — 1 raw pointer parameter(s) in the public API (findIndex(double *timeArray)): document ownership and nullability, or use references / std::span / std::vector&.
- **M06 low** `engine/skeleton.h:138` hcAnimation — raw fixed-size array member(s) (name[100]): std::array<T, N> gives value semantics, bounds-checked at(), and iterators.
- **M08 low** `engine/skeleton.h:182` hcSkeletalAnimator — 1 raw pointer parameter(s) in the public API (init(hcTransformationNode *rootNode)): document ownership and nullability, or use references / std::span / std::vector&.

## Const-correctness (5)
- **C04 medium** `engine/skeleton.h:33` skeleton.h — `#define NUM_BONES_PER_VERTEX 4`: an untyped macro — `inline constexpr <type> NUM_BONES_PER_VERTEX = 4;` (in a namespace, typed, scoped, debuggable).
- **C01 medium** `engine/skeleton.h:132` hcAnimNode — 1 member function(s) look const-correct but are not declared const (verify each): dump (L132, body reads only).
- **C01 medium** `engine/skeleton.h:157` hcAnimation — 1 member function(s) look const-correct but are not declared const (verify each): dump (L157, body reads only).
- **C03 low** `engine/skeleton.h:127` hcAnimNode — 1 member function(s) use no instance state (findIndex (L127)): make them static or free functions (verify).
- **C02 low** `engine/skeleton.h:156` hcAnimation — 1 class-type parameter(s) passed by value (boneTransform(const Matrix4x4 globalInverseTF)): `const T&` unless the function stores/moves it (verify: enums are fine by value).

## Cleanup (16)
- **L13 medium** `engine/skeleton.cpp:187` skeleton.cpp — exit() inside library code: return an error / throw so callers (and tests) can react (1, L187).
- **L06 low** `engine/skeleton.cpp:49` skeleton.cpp — marker: TODO: Dont know what that is good for
- **L06 low** `engine/skeleton.cpp:62` skeleton.cpp — marker: TODO
- **L06 low** `engine/skeleton.cpp:77` skeleton.cpp — marker: TODO
- **L06 low** `engine/skeleton.cpp:83` skeleton.cpp — marker: TODO
- **L05 low** `engine/skeleton.cpp:87` skeleton.cpp — commented-out code L87–L89: delete it (git remembers).
- **L04 low** `engine/skeleton.cpp:156` skeleton.cpp — 10 write(s) to std streams outside dump/print functions (L156, L161, L186, L205, L243, L561 … (+4)): route errors through one logging function or return/throw them; library code should not decide where messages go.
- **L06 low** `engine/skeleton.cpp:209` skeleton.cpp — marker: TODO: implements real assignment
- **L06 low** `engine/skeleton.cpp:300` skeleton.cpp — marker: TODO this has to be remedied, wont be working otherwise
- **L05 low** `engine/skeleton.cpp:301` skeleton.cpp — commented-out code L301–L302: delete it (git remembers).
- **L06 low** `engine/skeleton.cpp:331` skeleton.cpp — marker: TODO this has to be remedied, wont be working otherwise
- **L06 low** `engine/skeleton.h:37` skeleton.h — marker: TODO: refine this into some usabale data typedef
- **L06 low** `engine/skeleton.h:46` skeleton.h — marker: TODO: ?? what is that ?
- **L06 low** `engine/skeleton.h:118` skeleton.h — marker: TODO: what is that?
- **L06 low** `engine/skeleton.h:146` skeleton.h — marker: TODO: I dont get these
- **L01 info** `engine/skeleton.cpp:3` skeleton.cpp — `using namespace std` at file scope in a source file (acceptable; keep it out of headers).

## Documentation (14)
- **D01 medium** `engine/skeleton.h:15` hcTransformationNode — class hcTransformationNode has no Doxygen block: say what it models, its invariants, ownership and thread-safety.
- **D01 medium** `engine/skeleton.h:18` hcTransformationNode — 9/9 public members undocumented: transform (L18), animationMap (L19), bonePtr (L20), hcTransformationNode (L22), hcTransformationNode (L23), clear (L25), initNULL (L26), initTreeFromAssimp (L27), computeAnimationTF (L29).
- **D01 medium** `engine/skeleton.h:42` hcVertexBoneData — 8/8 public members undocumented: IDs (L42), weights (L43), boneOffset (L45), finalTransformation (L46), hcVertexBoneData (L48), clear (L50), initNULL (L51), init (L52).
- **D01 medium** `engine/skeleton.h:56` hcBone — class hcBone has no Doxygen block: say what it models, its invariants, ownership and thread-safety.
- **D01 medium** `engine/skeleton.h:59` hcBone — 12/16 public members undocumented: name (L59), tfNode (L60), numWeights (L62), vertexIDs (L63), weights (L64), hcBone (L70), ~hcBone (L71), operator= (L73), clear (L75), initNULL (L76), init (L77), mergeWithBone (L79).
- **D01 medium** `engine/skeleton.h:83` hcShaderBoneStructure — class hcShaderBoneStructure has no Doxygen block: say what it models, its invariants, ownership and thread-safety.
- **D01 medium** `engine/skeleton.h:92` hcShaderBoneStructure — 5/9 public members undocumented: hcShaderBoneStructure (L92), ~hcShaderBoneStructure (L93), clear (L95), initNULL (L96), init (L97).
- **D01 medium** `engine/skeleton.h:100` hcAnimNode — class hcAnimNode has no Doxygen block: say what it models, its invariants, ownership and thread-safety.
- **D01 medium** `engine/skeleton.h:103` hcAnimNode — 22/22 public members undocumented: name (L103), tfNode (L104), numTransKeys (L106), timeTransKeys (L107), valueTransKeys (L108), numRotKeys (L110), timeRotKeys (L111), valueRotKeys (L112), numScaleKeys (L114), timeScaleKeys (L115), valueScaleKeys (L116), mPreState (L118) ….
- **D01 medium** `engine/skeleton.h:135` hcAnimation — class hcAnimation has no Doxygen block: say what it models, its invariants, ownership and thread-safety.
- **D01 medium** `engine/skeleton.h:138` hcAnimation — 16/16 public members undocumented: name (L138), rootNode (L139), duration (L140), ticksPerSecond (L141), numChannels (L142), channels (L143), numMeshChannels (L145), meshChannels (L146), hcAnimation (L148), hcAnimation (L149), ~hcAnimation (L150), clear (L152) ….
- **D01 medium** `engine/skeleton.h:160` hcSkeletalAnimator — class hcSkeletalAnimator has no Doxygen block: say what it models, its invariants, ownership and thread-safety.
- **D01 medium** `engine/skeleton.h:163` hcSkeletalAnimator — 12/15 public members undocumented: active (L163), rootNode (L165), boneStructure (L166), hcSkeletalAnimator (L172), hcSkeletalAnimator (L173), ~hcSkeletalAnimator (L174), appendBone (L176), loadVertexBoneData (L177), appendVertexBoneData (L178), clear (L180), initNULL (L181), init (L182).
- **D04 low** `engine/skeleton.h:1` skeleton.h — no `\file` block: without it Doxygen documents none of the file's free functions.

## Tests (1)
- **T01 high** `engine/skeleton.h:1` hcTransformationNode, hcVertexBoneData, hcBone, hcShaderBoneStructure, hcAnimNode, hcAnimation, hcSkeletalAnimator — no test file references hcTransformationNode, hcVertexBoneData, hcBone, hcShaderBoneStructure, hcAnimNode, hcAnimation, hcSkeletalAnimator (project test framework: gtest; installed: gtest, gtest_main, boost).

Next: `tu.py check` (compiler warnings), `tu.py tidy` (misc-const-correctness for locals, modernize-*), `doxy_check.py` (the real Doxygen warnings), `usages.py` before any signature change.
