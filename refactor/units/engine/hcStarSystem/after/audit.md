# Audit: engine/hcStarSystem.h + engine/hcStarSystem.cpp

Score **11** (high 0 · medium 1 · low 9 · info 1) · classes: hcStarSystem, hcSolarSystem, Body · public API documented 100% (34/34) · tests: tests/test_hcStarSystem.cpp:13

Project conventions: build `make` (+CUDA) · C++20 · docs `qt` · guards `ifndef` · null `mixed` · indent `mixed` · float alias `hcFloat` · errors `mixed (24 throw, 639 error returns)`

## Structure (3)
- **S09 low** `engine/hcStarSystem.h:48` hcStarSystem — 3 public data member(s) (testlight, path, ssObjects) next to 11 member functions that maintain them: invariants cannot hold. Make them private with accessors — or, if this is a plain value type, say so in the class doc and keep it a struct. *(verify)*
- **S06 low** `engine/hcStarSystem.h:81` hcStarSystem — 3 virtual function(s) in a derived class without `override` (update, draw, control): verify which ones override a base member and mark them.
- **S09 low** `engine/hcStarSystem.h:133` hcSolarSystem — 10 public data member(s) (sun, mercury, venus, earth, mars, jupiter …) next to 1 member functions that maintain them: invariants cannot hold. Make them private with accessors — or, if this is a plain value type, say so in the class doc and keep it a struct. *(verify)*

## Memory (1)
- **M08 low** `engine/hcStarSystem.h:102` hcStarSystem — 1 raw pointer parameter(s) in the public API (control(GLFWwindow *window)): document ownership and nullability, or use references / std::span / std::vector&.

## Const-correctness (3)
- **C01 medium** `engine/hcStarSystem.h:79` hcStarSystem — 1 member function(s) look const-correct but are not declared const (verify each): removeElement (L79, body reads only).
- **C02 low** `engine/hcStarSystem.h:86` hcStarSystem — 2 class-type parameter(s) passed by value (draw(GLuint programID), draw(GLuint programID)): `const T&` unless the function stores/moves it (verify: enums are fine by value).
- **C05 low** `engine/hcStarSystem.h:108` hcStarSystem — 1 function(s) whose result is the point of calling them lack `[[nodiscard]]` (handle) — e.g. a dropped `bool` from an I/O function is a silent failure.

## Cleanup (2)
- **L10 low** `engine/hcStarSystem.h:47` hcStarSystem::hcDate — 6 parameters: group them in a struct (options object).
- **L01 info** `engine/hcStarSystem.cpp:9` hcStarSystem.cpp — `using namespace std` at file scope in a source file (acceptable; keep it out of headers).

## Documentation (2)
- **D05 low** `engine/hcStarSystem.h:33` hcStarSystem — identical brief on several members ('one system, owning its bodies' ×4): say what each one does differently.
- **D05 low** `engine/hcStarSystem.h:130` hcSolarSystem — identical brief on several members ('one system' ×4): say what each one does differently.

Next: `tu.py check` (compiler warnings), `tu.py tidy` (misc-const-correctness for locals, modernize-*), `doxy_check.py` (the real Doxygen warnings), `usages.py` before any signature change.
