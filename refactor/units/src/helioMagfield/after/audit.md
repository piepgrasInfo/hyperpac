# Audit: src/helioMagfield.h + src/helioMagfield.cpp

Score **6** (high 0 · medium 0 · low 6 · info 1) · classes: HelioMagfield · public API documented 100% (14/14) · tests: tests/test_helioMagfield.cpp:10

Project conventions: build `make` (+CUDA) · C++20 · docs `qt` · guards `ifndef` · null `nullptr` · indent `mixed` · float alias `hcFloat` · errors `mixed (30 throw, 709 error returns)`

## Structure (1)
- **S09 low** `src/helioMagfield.h:37` HelioMagfield — 5 public data member(s) (workDir, crInfo, preferredObservatory, activeSolutionPtr, solutions) next to 8 member functions that maintain them: invariants cannot hold. Make them private with accessors — or, if this is a plain value type, say so in the class doc and keep it a struct. *(verify)*

## Memory (1)
- **M08 low** `src/helioMagfield.h:98` HelioMagfield — 2 raw pointer parameter(s) in the public API (update(hcCamera3D *cam=nullptr), control(GLFWwindow *window)): document ownership and nullability, or use references / std::span / std::vector&.

## Const-correctness (1)
- **C05 low** `src/helioMagfield.h:64` HelioMagfield — 2 function(s) whose result is the point of calling them lack `[[nodiscard]]` (loadSolutionFromConfigFile, loadSolutionsFromSuperconfig) — e.g. a dropped `bool` from an I/O function is a silent failure.

## Cleanup (4)
- **L09 low** `src/helioMagfield.cpp:225` HelioMagfield::batchRotationComputing — 169-line function.
- **L04 low** `src/helioMagfield.cpp:285` helioMagfield.cpp — 3 write(s) to std streams outside dump/print functions (L285, L304, L392): route errors through one logging function or return/throw them; library code should not decide where messages go.
- **L05 low** `src/helioMagfield.cpp:308` helioMagfield.cpp — commented-out code L308–L317: delete it (git remembers).
- **L01 info** `src/helioMagfield.cpp:9` helioMagfield.cpp — `using namespace std` at file scope in a source file (acceptable; keep it out of headers).

Next: `tu.py check` (compiler warnings), `tu.py tidy` (misc-const-correctness for locals, modernize-*), `doxy_check.py` (the real Doxygen warnings), `usages.py` before any signature change.
