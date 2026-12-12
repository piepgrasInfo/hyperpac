# Audit: engine/overlay.h + engine/overlay.cpp

Score **4** (high 0 · medium 0 · low 4 · info 0) · classes: Overlay · public API documented 100% (12/12) · tests: tests/test_overlay.cpp:15, tests/support/globals.cpp:16

Project conventions: build `make` (+CUDA) · C++20 · docs `qt` · guards `ifndef` · null `mixed` · indent `mixed` · float alias `hcFloat` · errors `mixed (24 throw, 640 error returns)`

## Structure (2)
- **S10 low** `engine/overlay.h:41` Overlay — mutable static data (gl_programID): global state that tests cannot isolate and that needs explicit init/clear calls. Prefer an instance passed in, a function-local static, or `static constexpr` for constants.
- **S09 low** `engine/overlay.h:42` Overlay — 2 public data member(s) (visible, font) next to 9 member functions that maintain them: invariants cannot hold. Make them private with accessors — or, if this is a plain value type, say so in the class doc and keep it a struct. *(verify)*

## Const-correctness (1)
- **C02 low** `engine/overlay.h:118` Overlay — 2 class-type parameter(s) passed by value (draw(GLuint programID), appendInFront(std::unique_ptr<hcDObject2D> object)): `const T&` unless the function stores/moves it (verify: enums are fine by value).

## Documentation (1)
- **D02 low** `engine/overlay.h:122` Overlay — 3 non-public member(s) undocumented.

Next: `tu.py check` (compiler warnings), `tu.py tidy` (misc-const-correctness for locals, modernize-*), `doxy_check.py` (the real Doxygen warnings), `usages.py` before any signature change.
