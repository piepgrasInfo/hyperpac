# Audit: engine/hcDObject3D.h + engine/hcDObject3D.cpp

Score **89** (high 2 · medium 20 · low 39 · info 0) · classes: hcDObject3D, hcDCompoundFragment3D, hcDCompoundObject3D · public API documented 35% (24/67) · tests: tests/test_flares.cpp:14

Project conventions: build `make` (+CUDA) · C++20 · docs `qt` · guards `ifndef` · null `mixed` · indent `mixed` · float alias `hcFloat` · errors `mixed (27 throw, 609 error returns)`

## Structure (17)
- **S01 medium** `engine/hcDObject3D.h:13` hcDObject3D — rule of five incomplete: user-defined copy_assign/copy_ctor/dtor; missing move_assign/move_ctor (no move operations: every return/insert copies the owned buffers) — prefer the rule of zero (std::vector/unique_ptr members, then `= default` or nothing); otherwise declare all five.
- **S02 medium** `engine/hcDObject3D.h:32` hcDObject3D — constructor `hcDObject3D(hcDFragment3D &fragment)` is callable with one argument and not `explicit`: `hcDObject3D x = fragment;` compiles silently.
- **S07 medium** `engine/hcDObject3D.h:37` hcDObject3D — two-phase initialisation (init(), init(), init(), clear(), initNULL()): objects exist in a not-yet-initialised state and every path must remember to call clear(). Initialise in the constructor's initializer list / default member initializers, free in the destructor (RAII), and drop the public init/clear pair or make it private.
- **S01 medium** `engine/hcDObject3D.h:79` hcDCompoundFragment3D — rule of five incomplete: user-defined copy_assign/copy_ctor/dtor; missing move_assign/move_ctor (no move operations: every return/insert copies the owned buffers) — prefer the rule of zero (std::vector/unique_ptr members, then `= default` or nothing); otherwise declare all five.
- **S07 medium** `engine/hcDObject3D.h:96` hcDCompoundFragment3D — two-phase initialisation (clear(), initNULL(), init()): objects exist in a not-yet-initialised state and every path must remember to call clear(). Initialise in the constructor's initializer list / default member initializers, free in the destructor (RAII), and drop the public init/clear pair or make it private.
- **S01 medium** `engine/hcDObject3D.h:127` hcDCompoundObject3D — rule of five incomplete: user-defined copy_assign/copy_ctor/dtor; missing move_assign/move_ctor — the class owns no resource: remove or `= default` the user-provided ones so copy and move are generated (rule of zero).
- **S07 medium** `engine/hcDObject3D.h:161` hcDCompoundObject3D — two-phase initialisation (clear(), initNULL(), init()): objects exist in a not-yet-initialised state and every path must remember to call clear(). Initialise in the constructor's initializer list / default member initializers, free in the destructor (RAII), and drop the public init/clear pair or make it private.
- **S09 low** `engine/hcDObject3D.h:16` hcDObject3D — 9 public data member(s) (physObj, TFmodel, globalInverseTransformation, rootNode, skeleton, numBones …) next to 13 member functions that maintain them: invariants cannot hold. Make them private with accessors — or, if this is a plain value type, say so in the class doc and keep it a struct. *(verify)*
- **S08 low** `engine/hcDObject3D.h:24` hcDObject3D — 3 fundamental/pointer member(s) without default member initializer (numBones, numAnimations, animations): `T x{};` / `T* p = nullptr;` makes every constructor safe by construction.
- **S04 low** `engine/hcDObject3D.h:35` hcDObject3D — copy assignment is hand-written over owning pointers: copy-and-swap (or value members) gives the strong exception guarantee for free.
- **S08 low** `engine/hcDObject3D.h:82` hcDCompoundFragment3D — 6 fundamental/pointer member(s) without default member initializer (object, compound, numFragments, mapping, TFfrag_bu, isAppended): `T x{};` / `T* p = nullptr;` makes every constructor safe by construction.
- **S09 low** `engine/hcDObject3D.h:82` hcDCompoundFragment3D — 6 public data member(s) (object, compound, numFragments, mapping, TFfrag_bu, isAppended) next to 11 member functions that maintain them: invariants cannot hold. Make them private with accessors — or, if this is a plain value type, say so in the class doc and keep it a struct. *(verify)*
- **S04 low** `engine/hcDObject3D.h:90` hcDCompoundFragment3D — copy constructor delegates to operator=: the assignment must then cope with an unconstructed object. Initialise members in the initializer list instead.
- **S04 low** `engine/hcDObject3D.h:94` hcDCompoundFragment3D — copy assignment is hand-written over owning pointers: copy-and-swap (or value members) gives the strong exception guarantee for free.
- **S09 low** `engine/hcDObject3D.h:130` hcDCompoundObject3D — 1 public data member(s) (compoundFragments) next to 13 member functions that maintain them: invariants cannot hold. Make them private with accessors — or, if this is a plain value type, say so in the class doc and keep it a struct. *(verify)*
- **S04 low** `engine/hcDObject3D.h:133` hcDCompoundObject3D — copy constructor delegates to operator=: the assignment must then cope with an unconstructed object. Initialise members in the initializer list instead.
- **S06 low** `engine/hcDObject3D.h:165` hcDCompoundObject3D — 1 virtual function(s) in a derived class without `override` (update): verify which ones override a base member and mark them.

## Memory (10)
- **M01 high** `engine/hcDObject3D.h:27` hcDObject3D — owning raw pointer member(s): animations (hcAnimation **). Replace with std::vector / std::array / std::unique_ptr so copy, move and destruction are generated correctly.
- **M01 high** `engine/hcDObject3D.h:82` hcDCompoundFragment3D — owning raw pointer member(s): object (hcDObject3D *), mapping (int *), TFfrag_bu (MatrixNxN<4, float> *). Replace with std::vector / std::array / std::unique_ptr so copy, move and destruction are generated correctly.
- **M03 medium** `engine/hcDObject3D.cpp:180` hcDObject3D.cpp — 2 call(s) to strcat (L180, L574): std::string.
- **M02 medium** `engine/hcDObject3D.cpp:205` hcDObject3D.cpp — 22 `new` and 14 `delete` expression(s) (L205, L206, L207, L305, L377, L378 … (+30)): each is an ownership decision made by hand — std::vector / std::make_unique / std::array.
- **M03 medium** `engine/hcDObject3D.cpp:300` hcDObject3D.cpp — 1 call(s) to malloc (L300): std::vector / std::make_unique.
- **M03 medium** `engine/hcDObject3D.cpp:573` hcDObject3D.cpp — 1 call(s) to strcpy (L573): std::string.
- **M03 medium** `engine/hcDObject3D.cpp:578` hcDObject3D.cpp — 4 call(s) to free (L578, L579, L580, L581): RAII owner instead.
- **M07 low** `engine/hcDObject3D.cpp:120` hcDObject3D.cpp — 3 fixed char buffer(s) (L120, L168, L572): std::string / std::array<char, N>.
- **M04 low** `engine/hcDObject3D.cpp:166` hcDObject3D.cpp — 11 use(s) of NULL: `nullptr` (L166, L276, L401, L413 … (+7)).
- **M08 low** `engine/hcDObject3D.h:41` hcDObject3D — 3 raw pointer parameter(s) in the public API (loadFragmentFromMesh(const aiMesh *paiMesh), loadMaterials(const aiScene *scene), initFromScene(const aiScene *scene)): document ownership and nullability, or use references / std::span / std::vector&.

## Const-correctness (6)
- **C01 medium** `engine/hcDObject3D.h:41` hcDObject3D — 3 member function(s) look const-correct but are not declared const (verify each): loadFragmentFromMesh (L41, body reads only), lastOccSlot (L47, body reads only), initNULL (L56, body reads only).
- **C01 medium** `engine/hcDObject3D.h:102` hcDCompoundFragment3D — 2 member function(s) look const-correct but are not declared const (verify each): restoreTFfrag (L102, body reads only), bakeTF (L105, body reads only).
- **C01 medium** `engine/hcDObject3D.h:162` hcDCompoundObject3D — 1 member function(s) look const-correct but are not declared const (verify each): initNULL (L162, body reads only).
- **C05 low** `engine/hcDObject3D.h:41` hcDObject3D — 5 function(s) whose result is the point of calling them lack `[[nodiscard]]` (loadFragmentFromMesh, loadMaterials, loadMesh, initFromScene, isOccupied) — e.g. a dropped `bool` from an I/O function is a silent failure.
- **C05 low** `engine/hcDObject3D.h:111` hcDCompoundFragment3D — 3 function(s) whose result is the point of calling them lack `[[nodiscard]]` (isVisible, appendToCompound, removeFromCompound) — e.g. a dropped `bool` from an I/O function is a silent failure.
- **C05 low** `engine/hcDObject3D.h:144` hcDCompoundObject3D — 5 function(s) whose result is the point of calling them lack `[[nodiscard]]` (removeCompoundFrag, extractCompoundFrag, appendCompoundFragAtPos, appendCompoundFragAtPos, removeCompoundFragFromPos) — e.g. a dropped `bool` from an I/O function is a silent failure.

## Cleanup (23)
- **L13 medium** `engine/hcDObject3D.cpp:103` hcDObject3D.cpp — exit() inside library code: return an error / throw so callers (and tests) can react (4, L103, L621, L719, L811).
- **L09 medium** `engine/hcDObject3D.cpp:357` hcDObject3D::exportObj — 228-line function: extract the phases into named helpers (only with the characterization tests green).
- **L03 low** `engine/hcDObject3D.cpp:10` hcDObject3D.cpp — 1 C / quoted standard header include(s) (L10): `<cstdio>`, `<cmath>` … in angle brackets.
- **L05 low** `engine/hcDObject3D.cpp:89` hcDObject3D.cpp — commented-out code L89–L90: delete it (git remembers).
- **L05 low** `engine/hcDObject3D.cpp:95` hcDObject3D.cpp — commented-out code L95–L96: delete it (git remembers).
- **L04 low** `engine/hcDObject3D.cpp:102` hcDObject3D.cpp — 32 write(s) to std streams outside dump/print functions (L102, L118, L245, L266, L267, L277 … (+26)): route errors through one logging function or return/throw them; library code should not decide where messages go.
- **L06 low** `engine/hcDObject3D.cpp:234` hcDObject3D.cpp — marker: TODO: this only considers a fragment with constant rendering mode (which should be fine, though only
- **L06 low** `engine/hcDObject3D.cpp:270` hcDObject3D.cpp — marker: TODO
- **L06 low** `engine/hcDObject3D.cpp:314` hcDObject3D.cpp — marker: TODO: bring this to top
- **L05 low** `engine/hcDObject3D.cpp:349` hcDObject3D.cpp — commented-out code L349–L350: delete it (git remembers).
- **L06 low** `engine/hcDObject3D.cpp:356` hcDObject3D.cpp — marker: TODO: This functions has to be adapted according to the "new" template / fragment structure
- **L06 low** `engine/hcDObject3D.cpp:500` hcDObject3D.cpp — marker: TODO!!! be really careful here when using 3D textures
- **L06 low** `engine/hcDObject3D.cpp:507` hcDObject3D.cpp — marker: TODO: dive in here when using multiple textures per vertex
- **L06 low** `engine/hcDObject3D.cpp:711` hcDObject3D.cpp — marker: TODO
- **L06 low** `engine/hcDObject3D.cpp:712` hcDObject3D.cpp — marker: TODO! appendToCompound\n");
- **L06 low** `engine/hcDObject3D.cpp:714` hcDObject3D.cpp — marker: TODO: here a texture is copied from object, but it is never deleted
- **L05 low** `engine/hcDObject3D.cpp:789` hcDObject3D.cpp — commented-out code L789–L790: delete it (git remembers).
- **L05 low** `engine/hcDObject3D.cpp:793` hcDObject3D.cpp — commented-out code L793–L794: delete it (git remembers).
- **L02 low** `engine/hcDObject3D.h:1` hcDObject3D.h — include guard `OBJECTS3D_T_H` does not contain the file name `hcDObject3D`: collisions are silent.
- **L06 low** `engine/hcDObject3D.h:20` hcDObject3D.h — marker: TODO!! these objects are not considered in assignment op!
- **L06 low** `engine/hcDObject3D.h:28` hcDObject3D.h — marker: TODO
- **L06 low** `engine/hcDObject3D.h:41` hcDObject3D.h — marker: TODO: const &aiMesh?
- **L06 low** `engine/hcDObject3D.h:76` hcDObject3D.h — marker: TODO: 	manipulating drawOptions of an hcDFragment3D of an hcObject3D which is a fragment

## Documentation (5)
- **D01 medium** `engine/hcDObject3D.h:16` hcDObject3D — 24/27 public members undocumented: physObj (L16), TFmodel (L17), globalInverseTransformation (L18), rootNode (L22), skeleton (L23), numBones (L24), boneStorage (L25), numAnimations (L26), animations (L27), ~hcDObject3D (L33), operator= (L35), init (L37) ….
- **D01 medium** `engine/hcDObject3D.h:89` hcDCompoundFragment3D — 10/22 public members undocumented: hcDCompoundFragment3D (L89), hcDCompoundFragment3D (L90), hcDCompoundFragment3D (L91), ~hcDCompoundFragment3D (L92), operator= (L94), clear (L96), initNULL (L97), init (L98), update (L100), dump (L120).
- **D01 medium** `engine/hcDObject3D.h:130` hcDCompoundObject3D — 9/18 public members undocumented: compoundFragments (L130), ~hcDCompoundObject3D (L134), operator= (L136), appendCompoundFragAtPos (L153), clear (L161), initNULL (L162), init (L163), update (L165), dump (L167).
- **D04 low** `engine/hcDObject3D.h:1` hcDObject3D.h — no `\file` block: without it Doxygen documents none of the file's free functions.
- **D02 low** `engine/hcDObject3D.h:56` hcDObject3D — 1 non-public member(s) undocumented.

Next: `tu.py check` (compiler warnings), `tu.py tidy` (misc-const-correctness for locals, modernize-*), `doxy_check.py` (the real Doxygen warnings), `usages.py` before any signature change.
