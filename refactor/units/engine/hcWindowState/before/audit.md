# Audit: engine/hcWindowState.h + engine/hcWindowState.cpp

Score **1** (high 0 · medium 0 · low 1 · info 0) · classes: hcWindowState · public API documented 100% (14/14) · tests: tests/test_hcCamera.cpp:16, tests/test_hcDFragment2D.cpp:20, tests/test_hcMenu.cpp:21, tests/test_hcProjection.cpp:15, tests/test_hcScene3D.cpp:15, tests/test_hcWindowState.cpp:7, tests/test_overlay.cpp:17

Project conventions: build `make` (+CUDA) · C++20 · docs `qt` · guards `ifndef` · null `nullptr` · indent `mixed` · float alias `hcFloat` · errors `mixed (31 throw, 726 error returns)`

## Structure (1)
- **S09 low** `engine/hcWindowState.h:29` hcWindowState — 8 public data member(s) (width, height, framebufferWidth, framebufferHeight, aspectRatio, viewAspectRatio …) next to 6 member functions that maintain them: invariants cannot hold. Make them private with accessors — or, if this is a plain value type, say so in the class doc and keep it a struct. *(verify)*

Next: `tu.py check` (compiler warnings), `tu.py tidy` (misc-const-correctness for locals, modernize-*), `doxy_check.py` (the real Doxygen warnings), `usages.py` before any signature change.
