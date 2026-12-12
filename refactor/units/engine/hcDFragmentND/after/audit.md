# Audit: engine/hcDFragmentND.h

Score **17** (high 1 · medium 3 · low 6 · info 0) · classes: hcDFragmentND · public API documented 100% (28/28) · tests: tests/test_hcDFragmentND.cpp:14

Project conventions: build `make` (+CUDA) · C++20 · docs `qt` · guards `ifndef` · null `mixed` · indent `mixed` · float alias `hcFloat` · errors `mixed (25 throw, 607 error returns)`

## Structure (2)
- **S07 medium** `engine/hcDFragmentND.h:137` hcDFragmentND — two-phase initialisation (clear(), init()): objects exist in a not-yet-initialised state and every path must remember to call clear(). Initialise in the constructor's initializer list / default member initializers, free in the destructor (RAII), and drop the public init/clear pair or make it private.
- **S09 low** `engine/hcDFragmentND.h:74` hcDFragmentND — 10 public data member(s) (vao, vbo, ibo, vbo_frag_data, vbo_GPU_data, ibo_frag_data …) next to 12 member functions that maintain them: invariants cannot hold. Make them private with accessors — or, if this is a plain value type, say so in the class doc and keep it a struct. *(verify)*

## Memory (3)
- **M01 high** `engine/hcDFragmentND.h:78` hcDFragmentND — owning raw pointer member(s): vbo_frag_data (Vertex *), vbo_GPU_data (float *), ibo_frag_data (uint *). Replace with std::vector / std::array / std::unique_ptr so copy, move and destruction are generated correctly.
- **M02 medium** `engine/hcDFragmentND.h:275` hcDFragmentND.h — 4 `new` and 3 `delete` expression(s) (L275, L276, L277, L437, L256, L257 … (+1)): each is an ownership decision made by hand — std::vector / std::make_unique / std::array.
- **M08 low** `engine/hcDFragmentND.h:158` hcDFragmentND — 4 raw pointer parameter(s) in the public API (createFragment(const Vertex *vbo_data), createFragment(const uint *ibo_data), createFragmentByArrayTF(Vertex *vbo_data), createFragmentByArrayTF(uint *ibo_data)): document ownership and nullability, or use references / std::span / std::vector&.

## Const-correctness (4)
- **C01 medium** `engine/hcDFragmentND.h:183` hcDFragmentND — 1 member function(s) look const-correct but are not declared const (verify each): pushToGPU (L183, body reads only).
- **C02 low** `engine/hcDFragmentND.h:112` hcDFragmentND — 1 class-type parameter(s) passed by value (operator=(hcDFragmentND<dim, vboDim> other)): `const T&` unless the function stores/moves it (verify: enums are fine by value).
- **C03 low** `engine/hcDFragmentND.h:148` hcDFragmentND — 2 member function(s) use no instance state (initGL (L148), createFragment (L158)): make them static or free functions (verify).
- **C05 low** `engine/hcDFragmentND.h:148` hcDFragmentND — 6 function(s) whose result is the point of calling them lack `[[nodiscard]]` (initGL, createFragment, createFragmentByArrayTF, createVBOGPUdata, pushToGPU, removeFromGPU) — e.g. a dropped `bool` from an I/O function is a silent failure.

## Documentation (1)
- **D02 low** `engine/hcDFragmentND.h:195` hcDFragmentND — 3 non-public member(s) undocumented.

Next: `tu.py check` (compiler warnings), `tu.py tidy` (misc-const-correctness for locals, modernize-*), `doxy_check.py` (the real Doxygen warnings), `usages.py` before any signature change.
