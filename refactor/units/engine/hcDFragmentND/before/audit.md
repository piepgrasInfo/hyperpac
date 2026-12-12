# Audit: engine/hcDFragmentND.h

Score **41** (high 2 · medium 6 · low 19 · info 0) · classes: hcDFragmentND · public API documented 28% (8/28) · tests: none

Project conventions: build `make` (+CUDA) · C++20 · docs `qt` · guards `ifndef` · null `mixed` · indent `mixed` · float alias `hcFloat` · errors `mixed (24 throw, 605 error returns)`

## Structure (6)
- **S01 medium** `engine/hcDFragmentND.h:21` hcDFragmentND — rule of five incomplete: user-defined copy_assign/copy_ctor/dtor; missing move_assign/move_ctor (no move operations: every return/insert copies the owned buffers) — prefer the rule of zero (std::vector/unique_ptr members, then `= default` or nothing); otherwise declare all five.
- **S07 medium** `engine/hcDFragmentND.h:48` hcDFragmentND — two-phase initialisation (initNULL(), clear(), init()): objects exist in a not-yet-initialised state and every path must remember to call clear(). Initialise in the constructor's initializer list / default member initializers, free in the destructor (RAII), and drop the public init/clear pair or make it private.
- **S09 low** `engine/hcDFragmentND.h:25` hcDFragmentND — 12 public data member(s) (vao, vbo, ibo, numFloatsPerVertex, vbo_frag_data, vbo_GPU_data …) next to 11 member functions that maintain them: invariants cannot hold. Make them private with accessors — or, if this is a plain value type, say so in the class doc and keep it a struct. *(verify)*
- **S08 low** `engine/hcDFragmentND.h:28` hcDFragmentND — 7 fundamental/pointer member(s) without default member initializer (numFloatsPerVertex, vbo_frag_data, vbo_GPU_data, ibo_frag_data, numVertices, numIndices, texturePointer): `T x{};` / `T* p = nullptr;` makes every constructor safe by construction.
- **S04 low** `engine/hcDFragmentND.h:41` hcDFragmentND — copy constructor delegates to operator=: the assignment must then cope with an unconstructed object. Initialise members in the initializer list instead.
- **S04 low** `engine/hcDFragmentND.h:46` hcDFragmentND — copy assignment is hand-written over owning pointers: copy-and-swap (or value members) gives the strong exception guarantee for free.

## Memory (5)
- **M01 high** `engine/hcDFragmentND.h:30` hcDFragmentND — owning raw pointer member(s): vbo_frag_data (VecVertexData<dim,vboDim> *), vbo_GPU_data (float *), ibo_frag_data (uint *). Replace with std::vector / std::array / std::unique_ptr so copy, move and destruction are generated correctly.
- **M02 medium** `engine/hcDFragmentND.h:166` hcDFragmentND.h — 4 `new` and 3 `delete` expression(s) (L166, L167, L168, L342, L152, L153 … (+1)): each is an ownership decision made by hand — std::vector / std::make_unique / std::array.
- **M08 low** `engine/hcDFragmentND.h:53` hcDFragmentND — 4 raw pointer parameter(s) in the public API (createFragment(VecVertexData<dim, vboDim> *vbo_data), createFragment(uint *ibo_data), createFragmentByArrayTF(VecVertexData<dim, vboDim> *vbo_data), createFragmentByArrayTF(uint *ibo_data)): document ownership and nullability, or use references / std::span / std::vector&.
- **M04 low** `engine/hcDFragmentND.h:138` hcDFragmentND.h — 3 use(s) of NULL: `nullptr` (L138, L139, L140).
- **M05 low** `engine/hcDFragmentND.h:408` hcDFragmentND.h — 1 C-style cast(s) (L408): static_cast / narrowing made visible; a cast in numeric code often hides a type choice. *(verify)*

## Const-correctness (3)
- **C01 medium** `engine/hcDFragmentND.h:60` hcDFragmentND — 1 member function(s) look const-correct but are not declared const (verify each): pushToGPU (L60, body reads only).
- **C03 low** `engine/hcDFragmentND.h:51` hcDFragmentND — 4 member function(s) use no instance state (initGL (L51), createFragment (L53), setColor (L57), removeFromGPU (L61)): make them static or free functions (verify).
- **C05 low** `engine/hcDFragmentND.h:51` hcDFragmentND — 6 function(s) whose result is the point of calling them lack `[[nodiscard]]` (initGL, createFragment, createFragmentByArrayTF, createVBOGPUdata, pushToGPU, removeFromGPU) — e.g. a dropped `bool` from an I/O function is a silent failure.

## Cleanup (9)
- **L04 low** `engine/hcDFragmentND.h:131` hcDFragmentND.h — 12 write(s) to std streams outside dump/print functions (L131, L174, L313, L362, L368, L383 … (+6)): route errors through one logging function or return/throw them; library code should not decide where messages go.
- **L06 low** `engine/hcDFragmentND.h:187` hcDFragmentND.h — marker: TODO: this does not belong here
- **L06 low** `engine/hcDFragmentND.h:195` hcDFragmentND.h — marker: TODO: this is probably not necessary
- **L06 low** `engine/hcDFragmentND.h:218` hcDFragmentND.h — marker: TODO: this is probably not necessary
- **L06 low** `engine/hcDFragmentND.h:235` hcDFragmentND.h — marker: TODO: this is probably not necessary
- **L06 low** `engine/hcDFragmentND.h:304` hcDFragmentND.h — marker: TODO: this is probably not necessary
- **L06 low** `engine/hcDFragmentND.h:392` hcDFragmentND.h — marker: TODO template
- **L05 low** `engine/hcDFragmentND.h:394` hcDFragmentND.h — commented-out code L394–L395: delete it (git remembers).
- **L06 low** `engine/hcDFragmentND.h:424` hcDFragmentND.h — marker: TODO: *numVertices

## Documentation (3)
- **D01 medium** `engine/hcDFragmentND.h:21` hcDFragmentND — class hcDFragmentND has no Doxygen block: say what it models, its invariants, ownership and thread-safety.
- **D01 medium** `engine/hcDFragmentND.h:33` hcDFragmentND — 20/28 public members undocumented: numVertices (L33), numIndices (L34), drawOptions (L36), texturePointer (L37), TFfrag (L38), hcDFragmentND (L40), hcDFragmentND (L41), hcDFragmentND (L42), ~hcDFragmentND (L44), operator= (L46), initNULL (L48), clear (L49) ….
- **D04 low** `engine/hcDFragmentND.h:1` hcDFragmentND.h — no `\file` block: without it Doxygen documents none of the file's free functions.

## Tests (1)
- **T01 high** `engine/hcDFragmentND.h:1` hcDFragmentND — no test file references hcDFragmentND (project test framework: gtest; installed: gtest, gtest_main, boost).

Next: `tu.py check` (compiler warnings), `tu.py tidy` (misc-const-correctness for locals, modernize-*), `doxy_check.py` (the real Doxygen warnings), `usages.py` before any signature change.
