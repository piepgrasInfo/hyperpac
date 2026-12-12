# Audit: engine/hcSpacecraft.h + engine/hcSpacecraft.cpp

Score **5** (high 0 · medium 0 · low 5 · info 1) · classes: hcSpacecraft, hcDSpacecraft · public API documented 100% (16/16) · tests: tests/test_hcSpacecraft.cpp:11

Project conventions: build `make` (+CUDA) · C++20 · docs `qt` · guards `ifndef` · null `mixed` · indent `mixed` · float alias `hcFloat` · errors `mixed (24 throw, 641 error returns)`

## Structure (2)
- **S09 low** `engine/hcSpacecraft.h:33` hcSpacecraft — 3 public data member(s) (id, trajectory, instruments) next to 4 member functions that maintain them: invariants cannot hold. Make them private with accessors — or, if this is a plain value type, say so in the class doc and keep it a struct. *(verify)*
- **S09 low** `engine/hcSpacecraft.h:90` hcDSpacecraft — 1 public data member(s) (trajectoryLine) next to 5 member functions that maintain them: invariants cannot hold. Make them private with accessors — or, if this is a plain value type, say so in the class doc and keep it a struct. *(verify)*

## Memory (1)
- **M08 low** `engine/hcSpacecraft.h:129` hcDSpacecraft — 1 raw pointer parameter(s) in the public API (update(hcCamera3D *cam=nullptr)): document ownership and nullability, or use references / std::span / std::vector&.

## Cleanup (1)
- **L01 info** `engine/hcSpacecraft.cpp:6` hcSpacecraft.cpp — `using namespace std` at file scope in a source file (acceptable; keep it out of headers).

## Documentation (2)
- **D05 low** `engine/hcSpacecraft.h:30` hcSpacecraft — identical brief on several members ('one craft, its instruments pointing at i' ×4): say what each one does differently.
- **D05 low** `engine/hcSpacecraft.h:87` hcDSpacecraft — identical brief on several members ('one craft' ×4): say what each one does differently.

Next: `tu.py check` (compiler warnings), `tu.py tidy` (misc-const-correctness for locals, modernize-*), `doxy_check.py` (the real Doxygen warnings), `usages.py` before any signature change.
