# Audit: engine/hcSSObjects.h + engine/hcSSObjects.cpp

Score **7** (high 0 · medium 1 · low 5 · info 1) · classes: hcSSobject, hcPlanet · public API documented 100% (40/40) · tests: tests/test_hcSSObjects.cpp:13

Project conventions: build `make` (+CUDA) · C++20 · docs `qt` · guards `ifndef` · null `mixed` · indent `mixed` · float alias `hcFloat` · errors `mixed (24 throw, 641 error returns)`

## Structure (3)
- **S09 low** `engine/hcSSObjects.h:48` hcSSobject — 4 public data member(s) (name, orbit, mass, radius) next to 18 member functions that maintain them: invariants cannot hold. Make them private with accessors — or, if this is a plain value type, say so in the class doc and keep it a struct. *(verify)*
- **S06 low** `engine/hcSSObjects.h:67` hcSSobject — 7 virtual function(s) in a derived class without `override` (getPos, getOrientation, update, appendModel, appendCoordinateSystem, plotTrajectory): verify which ones override a base member and mark them.
- **S09 low** `engine/hcSSObjects.h:173` hcPlanet — 1 public data member(s) (rotAxis) next to 8 member functions that maintain them: invariants cannot hold. Make them private with accessors — or, if this is a plain value type, say so in the class doc and keep it a struct. *(verify)*

## Memory (1)
- **M08 low** `engine/hcSSObjects.h:81` hcSSobject — 1 raw pointer parameter(s) in the public API (update(hcCamera3D *cam=nullptr)): document ownership and nullability, or use references / std::span / std::vector&.

## Const-correctness (2)
- **C01 medium** `engine/hcSSObjects.h:153` hcSSobject — 2 member function(s) look const-correct but are not declared const (verify each): setVisible_coordinateSystem (L153, body reads only), setVisibility (L158, body reads only).
- **C05 low** `engine/hcSSObjects.h:191` hcPlanet — 1 function(s) whose result is the point of calling them lack `[[nodiscard]]` (setActiveTexture) — e.g. a dropped `bool` from an I/O function is a silent failure.

## Cleanup (1)
- **L01 info** `engine/hcSSObjects.cpp:9` hcSSObjects.cpp — `using namespace std` at file scope in a source file (acceptable; keep it out of headers).

Next: `tu.py check` (compiler warnings), `tu.py tidy` (misc-const-correctness for locals, modernize-*), `doxy_check.py` (the real Doxygen warnings), `usages.py` before any signature change.
